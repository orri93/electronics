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
for a unit with that module. In continuous mode, the sensor read and MQTT
reporting intervals default to 1 s and 60 s.

### Enable the optional display

The display is disabled by default. For a unit fitted with the DOGS102N-6,
enable it with `idf.py menuconfig`:

1. Open **Indoor Ambient Monitoring**.
2. Select **DOGS102N-6 display**.
3. Save the configuration, exit menuconfig, and run `idf.py build` before
   flashing.

Alternatively, set `CONFIG_IAM_DISPLAY=y` in the local `sdkconfig`. To disable
the display again, deselect the option in menuconfig or set
`# CONFIG_IAM_DISPLAY is not set`, then rebuild and flash. This option is
independent of the display contrast setting, which is available only when the
display is enabled.

### Enable deep-sleep reporting (headless units)

Deep-sleep reporting is off by default. In `idf.py menuconfig`, open **Indoor
Ambient Monitoring**, enable **Deep-sleep reporting**, and set **Deep-sleep
duration (seconds)**. Use `60` (the default) for one minute or `600` for
ten minutes. The equivalent local `sdkconfig` settings are:

```text
CONFIG_IAM_DEEP_SLEEP=y
CONFIG_IAM_SLEEP_INTERVAL_SECONDS=60
```

Save, rebuild, and flash. This mode disables the display and replaces the
continuous sensor/reporting intervals. Disable **Deep-sleep reporting** and
rebuild and flash to return to continuous operation.

On power-up and every timer wake, the ESP32 starts Wi-Fi and triggers one
BME280 measurement in forced mode. The BME280 returns to sleep when the
measurement is complete. After Wi-Fi gets an IP address, the ESP32 connects to
MQTT and publishes one non-retained QoS 1 report to
`iam/<device-id>/measurements` (with the configured topic prefix), for example:

```json
{"temperature_c":23.4500,"pressure_pa":101325.0000,"humidity_pct":45.6000}
```

The ESP32 waits for the broker acknowledgment before stopping MQTT and Wi-Fi.
If the attempt fails or exceeds its 30-second budget, it logs the failure,
shuts down the connections, and sleeps anyway. The next wake takes a fresh
measurement; missed reports are not stored. QoS 1 can deliver duplicates.
Deep-sleep units do not publish on the three continuous-mode topics or
subscribe to `/control`. The configured duration is time **asleep**, so the
time between reports also includes the time spent awake.

To check a unit, use the [serial monitor](#flash-and-monitor) and subscribe to
`iam/<device-id>/measurements`. Verify a report and acknowledgment on wake,
then verify the next boot follows the configured sleep interval. Repeat with
the AP or broker unavailable or the sensor absent: the unit should still sleep
and report again after the fault is cleared. Measure current at the board's
power input to check sleep current and energy per cycle.

## Operation

When deep-sleep reporting is off:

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
  GPIO13/14/15, with A0 on GPIO16 and reset on GPIO17. The top row shows the
  full IPv4 address, with a checkmark at the right when MQTT is connected. If
  Wi-Fi is connected but MQTT isn't, the second row shows `MQTT: Down`;
  otherwise it stays blank. When Wi-Fi is offline, `Wi-Fi offline` replaces
  the address. Temperature, pressure in inHg, and humidity are shown below.
- Serial diagnostics are optional and on by default; see
  [Serial diagnostic output](#serial-diagnostic-output).

## Flash and monitor

Use a USB-to-UART adapter with **3.3 V logic**. With the board viewed from the
component side and J2 at the top right, connect the adapter as follows:

| J2 pin (top to bottom) | Board signal | USB-to-UART adapter |
|---|---|---|
| 1 (square pad) | +3.3 V | Leave unconnected when powering the board separately |
| 2 | UART TX (GPIO1) | RX |
| 3 | UART RX (GPIO3) | TX |
| 4 | GND | GND |

Power the board separately and share ground with the adapter. Do not connect
the adapter's 5 V or VCC lead to J2.

Unlike the World Clock's push buttons, **SW1 (RESET)** and **SW2 (BOOT)** are
two-pin headers. Installing a jumper cap shorts the pins; removing it opens
them. Leave both headers open for normal operation. J2 does not provide
automatic reset or boot control.

In `idf.py menuconfig`, open **Serial flasher config**, set **Before flashing**
to **No reset** and **After flashing** to **Stay in bootloader**, and save.
Replace `COMx` below with the adapter's port.

### Enter programming mode

With the board powered and both headers open, follow this order:

1. **Install the cap on SW2 (BOOT).** Leave it on during the next two steps.
2. **Install the cap on SW1 (RESET)** to hold the ESP32 in reset.
3. **Remove the SW1 cap first**, with SW2 still shorted. The ESP32 enters
   programming mode because BOOT is held low when RESET is released.
4. **Remove the SW2 cap.** Both headers are now open, and the ESP32 stays in
   programming mode until the next reset.

### Flash and view the boot log

```text
idf.py -p COMx -b 115200 flash
```

After flashing succeeds, start the monitor:

```text
idf.py -p COMx monitor
```

With **SW2** open, briefly install and remove a cap on **SW1** to start the
application and see its boot log.

If flashing reports `No serial data received`, check that the board is powered,
the adapter is on the selected COM port, and TX and RX are crossed with a shared
ground. Then repeat the jumper sequence before retrying.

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
