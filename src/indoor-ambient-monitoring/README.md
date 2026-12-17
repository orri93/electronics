# Indoor Ambient Monitoring (ESP-IDF)

Native ESP-IDF firmware for the ESP32-WROOM-32UE-N4 and BME280 on the
[esp32htv1 board](../../circuits/esp32htv1/esp32htv1.kicad_pro), ported from the
[Arduino firmware](https://github.com/orri93/indoor-ambient-monitoring). The
optional EA DOGS102N-6 display is supported by a separate Kconfig option.

## Configure and build

Open `src/indoor-ambient-monitoring` as the ESP-IDF project in VS Code, or use
an ESP-IDF 6.0.1 terminal in that directory:

```text
idf.py set-target esp32
idf.py menuconfig
idf.py build
```

The project manifest declares ESP-MQTT from the ESP Component Registry because
ESP-IDF 6.0 moved MQTT out of the framework components.

In **Indoor Ambient Monitoring**, set the device ID, Wi-Fi credentials, and
MQTT broker settings. These replace `secrets.h` and are stored in the local,
git-ignored `sdkconfig`:

```text
CONFIG_IAM_DEVICE_ID="indambmon1"
CONFIG_IAM_WIFI_SSID="YourSSID"
CONFIG_IAM_WIFI_PASSWORD="YourPassword"
CONFIG_IAM_MQTT_SERVER="192.168.1.23"
CONFIG_IAM_MQTT_PORT=1883
CONFIG_IAM_MQTT_CLIENT_ID=""
CONFIG_IAM_MQTT_USERNAME="username"
CONFIG_IAM_MQTT_PASSWORD="password"
CONFIG_IAM_MQTT_TOPIC_PREFIX="iam/"
```

An empty MQTT client ID uses the device ID. Keep real credentials out of
tracked files and do not share `sdkconfig` or built firmware; credentials are
compiled into the image. `sdkconfig.defaults` selects the ESP32 target and 4 MB
flash. The optional display defaults off; enable **DOGS102N-6 display** only
for a unit with that module. The sensor read and MQTT reporting intervals
default to 1 s and 60 s.

## Operation

- The BME280 is read over SPI at GPIOs 23/19/18 with CS on GPIO5. It is
  configured for normal mode, x16 oversampling, no IIR filter, and 0.5 ms
  standby, matching the Arduino defaults.
- Wi-Fi and MQTT reconnect in the background. With Wi-Fi or MQTT unset, the
  device continues to sample locally and logs the relevant offline state.
- The first MQTT report is scheduled after one report interval. Reports are
  QoS 0, not retained, and publish temperature (°C), pressure (Pa), and
  humidity (%) with four decimal places to
  `iam/<device-id>/temperature`, `/pressure`, and `/humidity`. The device
  subscribes to `iam/<device-id>/control` and logs the topic of received
  messages. The topic prefix is configurable.
- If BME280 initialization fails, the firmware logs the chip ID and retries
  every five seconds rather than halting.
- Enable `CONFIG_IAM_DISPLAY` for the DOGS102N-6 unit. Its SPI pins are
  GPIO13/14/15, with A0 on GPIO16 and reset on GPIO17. The display shows
  connection status, temperature, pressure in inHg, and humidity.
- Serial diagnostics are optional and on by default; see
  [Serial diagnostic output](#serial-diagnostic-output).

## Flash and monitor

Use the ESP-IDF extension's flash/monitor actions, or run:

```text
idf.py -p COMx flash monitor
```

Replace `COMx` with the UART adapter port. If you use the BOOT and RESET
buttons manually, select **No reset** before flashing and **Stay in bootloader**
after flashing in **Serial flasher config**. Enter download mode with BOOT held
while pressing and releasing RESET, release BOOT, flash, start the monitor, and
tap RESET to run the application.

To check that the right firmware was uploaded, compare the
`diag: Firmware version <version>, git <sha>[-dirty], built <UTC time>` line in
the monitor with your build. The version comes from [version.txt](version.txt)
(ESP-IDF also shows it as `App version` in the boot log). The git revision and
UTC build time are regenerated on every build. This line requires serial
diagnostics.

To observe reports on the broker, subscribe with:

```text
mosquitto_sub -t "iam/#" -v
```

## Serial diagnostic output

The optional diagnostic output is the counterpart of defining `SERIAL_BAUD` in
the Arduino sketch. It is controlled by the Kconfig option
`CONFIG_IAM_SERIAL_DEBUG` and is **on by default** (the Arduino sketch ships
with `SERIAL_BAUD` commented out).

- **On:** the firmware logs, with the `diag` tag, the startup banner and
  firmware version, the BME280 chip ID when the sensor is found, every sensor
  sample (temperature in °C, pressure in hPa, humidity in %), Wi-Fi connect
  attempts, IP address, and lost/re-established connections, and MQTT
  connecting, connected, lost, and re-established events. With the default
  1 s read interval, this prints one sample line per second.
- **Off:** the diagnostic functions in [serialdebug.c](main/serialdebug.c) are
  built as empty stubs, so none of those messages or strings are in the
  firmware. Warnings and errors from the other modules (for example BME280
  initialization failures, read failures, and unconfigured Wi-Fi or MQTT), the
  `Message arrived on topic` log for control messages, and the ESP-IDF boot log
  are not affected. The Wi-Fi and MQTT lost-connection warnings are `diag`
  messages and are removed too.

To change it on an existing configuration, use either method, then rebuild and
flash:

1. Run `idf.py menuconfig`, open **Indoor Ambient Monitoring**, and toggle
   **Enable serial diagnostic output**.
2. Or edit the local `sdkconfig`, replacing one line with the other:

   ```text
   CONFIG_IAM_SERIAL_DEBUG=y
   # CONFIG_IAM_SERIAL_DEBUG is not set
   ```

For a fresh configuration with diagnostics off, add
`CONFIG_IAM_SERIAL_DEBUG=n` to [sdkconfig.defaults](sdkconfig.defaults) before
the first `idf.py set-target esp32`. Defaults are only applied when `sdkconfig`
is generated; the existing `sdkconfig` holds your credentials, so change it with
one of the two methods above rather than deleting it.

The console baud rate is the ESP-IDF console setting (115200 by default), not
part of this option.

## Host-side sensor math check

The compensation test uses the BME280 datasheet example temperature and
pressure values. With a C17 compiler:

```text
cc -std=c17 -Wall -Wextra -Werror -Imain main/sensor_math.c tests/sensor_math_test.c -o sensor_math_test
./sensor_math_test
```

Physical bring-up still requires checking the BME280 chip ID, Wi-Fi IP, MQTT
topics, and (on the fitted unit) the display on the actual board.
