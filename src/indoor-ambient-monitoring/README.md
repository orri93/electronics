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
- `CONFIG_IAM_SERIAL_DEBUG` controls the optional `diag` startup and sample
  messages; warnings and errors remain enabled.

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

To observe reports on the broker, subscribe with:

```text
mosquitto_sub -t "iam/#" -v
```

## Host-side sensor math check

The compensation test uses the BME280 datasheet example temperature and
pressure values. With a C17 compiler:

```text
cc -std=c17 -Wall -Wextra -Werror -Imain main/sensor_math.c tests/sensor_math_test.c -o sensor_math_test
./sensor_math_test
```

Physical bring-up still requires checking the BME280 chip ID, Wi-Fi IP, MQTT
topics, and (on the fitted unit) the display on the actual board.
