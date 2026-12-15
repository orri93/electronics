# World Clock (ESP-IDF)

Native ESP-IDF firmware for the [World Clock v1 PCB](../../circuits/worldclockv1/worldclockv1.kicad_pro), ported from the [Arduino sketch](https://github.com/orri93/world-clock). The top, middle, and bottom displays show Houston (US Central with DST), Bangkok (UTC+7), and Iceland (UTC), respectively.

## Configure and build

Open `src/worldclock` as the ESP-IDF project in VS Code, or open an ESP-IDF 6.0.1 terminal in that directory. For a fresh configuration:

```text
idf.py set-target esp32
idf.py menuconfig
idf.py build
```

### Wi-Fi credentials

The ESP-IDF equivalent of the Arduino project's `secrets.h` is the local, git-ignored `sdkconfig`. The tracked [Kconfig.projbuild](main/Kconfig.projbuild) defines the `WORLDCLOCK_WIFI_SSID` and `WORLDCLOCK_WIFI_PASSWORD` options; they default to empty, which leaves the clock in RTC-only/offline mode.

To configure Wi-Fi, run `idf.py menuconfig`, open **World Clock**, enter the SSID and password, and save. You can also edit the generated `sdkconfig` directly:

```text
CONFIG_WORLDCLOCK_WIFI_SSID="YourSSID"
CONFIG_WORLDCLOCK_WIFI_PASSWORD="YourPassword"
```

Then build and flash the firmware. These credentials are compiled into the firmware image, so do not share your `sdkconfig` or built firmware. Do not put credentials in the tracked [sdkconfig.defaults](sdkconfig.defaults). If you delete `sdkconfig` to regenerate the project configuration, you will need to enter the credentials again.

Project defaults select the 4 MB ESP32-WROOM-32UE-N4 flash size and two NTP servers. If you already have a generated `sdkconfig`, check **Serial flasher config → Flash size** and **Component config → LWIP → SNTP → Maximum number of SNTP servers**, since existing settings take precedence. Serial diagnostics are optional and on by default; see [Serial diagnostic output](#serial-diagnostic-output).

### Flash and monitor

If your 3.3 V UART adapter can control BOOT and RESET, replace `COMx` with its port and run:

```text
idf.py -p COMx flash monitor
```

If you use the BOOT and RESET buttons instead, don't wait for a prompt. In `idf.py menuconfig`, open **Serial flasher config**, set **Before flashing** to **No reset** and **After flashing** to **Stay in bootloader**, and save. Then:

1. Hold **BOOT**, press and release **RESET** (EN), then release **BOOT**. The ESP32 stays in download mode until reset.
2. Run `idf.py -p COMx -b 115200 flash`.
3. After flashing succeeds, run `idf.py -p COMx monitor` and tap **RESET** without holding **BOOT** to start the application and see its boot log.

If flashing still reports `No serial data received`, verify that `COMx` is the adapter's port and that the powered board and adapter share ground, with adapter TX connected to ESP32 RX and adapter RX connected to ESP32 TX.

To check that the right firmware was uploaded, compare the `diag: Firmware version <version>, git <sha>[-dirty], built <UTC time>` line in the monitor with your build. The version comes from [version.txt](version.txt) (edit it to release a new version; ESP-IDF also shows it as `App version` in the boot log). The git revision (with `-dirty` when tracked files have uncommitted changes) and the UTC build time are regenerated on every build, so commit before building a release. The `diag` line needs serial diagnostics to be enabled.

## Serial diagnostic output

The optional diagnostic output is the counterpart of defining `SERIAL_BAUD` in the Arduino sketch. It is controlled by the Kconfig option `CONFIG_WORLDCLOCK_SERIAL_DEBUG` and is **on by default**.

- **On:** the firmware logs, with the `diag` tag, the banner and firmware version, a feature summary, Wi-Fi connect/retry/lost events, SNTP start and time sync, RTC probe/epoch/alarm events, the web interface port, and mode, brightness, alarm, and alarm-sound changes.
- **Off:** every diagnostic call is compiled out of the firmware (no code and no strings), so none of those messages exist. Warnings and errors (`ESP_LOGW`/`ESP_LOGE`), the `Web interface: http://<ip>/` line, and the ESP-IDF boot log are not affected.

To turn it on or off, use either method, then rebuild (`idf.py build`; changing the option rebuilds the affected files automatically):

1. Run `idf.py menuconfig`, open **World Clock**, and toggle **Enable serial diagnostic output**.
2. Edit the local `sdkconfig` and set one of these lines:

   ```text
   CONFIG_WORLDCLOCK_SERIAL_DEBUG=y
   # CONFIG_WORLDCLOCK_SERIAL_DEBUG is not set
   ```

For a fresh configuration with diagnostics off, add `CONFIG_WORLDCLOCK_SERIAL_DEBUG=n` to [sdkconfig.defaults](sdkconfig.defaults) before the first `idf.py set-target esp32`. Defaults are only applied when `sdkconfig` is generated; with an existing `sdkconfig`, use one of the two methods above or delete `sdkconfig` to regenerate it.

The console baud rate is the ESP-IDF console setting (115200 by default; **Component config → ESP-STDIO → UART console baud rate**, available with a custom UART console), not part of this option.

## Operation

- Press the encoder or the PCB's Mode button to cycle through time, date (MM:DD), alarm hour, alarm minute, alarm sound, brightness, alarm On/Off, and Wi-Fi/IP display. In the alarm On/Off mode, the top display reads `On` or `OFF`. Turn the encoder counterclockwise to disable the alarm, or clockwise to re-enable it without changing its time or sound.
- The alarm uses Houston local time and defaults to enabled at 07:00. Turning the alarm off stops any ringing and prevents future alarms until it is turned back on, even after a restart. While the alarm rings, a button press only silences it and does not change the mode; when it is silent, a press advances the mode. Ringing also stops automatically after one minute. The alarm is skipped if its local time does not exist on spring-forward day and does not repeat during the repeated fall-back hour.
- On the same trusted LAN, open the HTTP address printed in the serial monitor or shown in the Wi-Fi mode (first three octets, then the last octet). The page shows all three clocks and lets you change the alarm, sound, and brightness. Select **Off** or **On** under **Alarm** and click **Set** to disable or enable it. It is not authenticated; do not expose it to the internet.
- The ESP32 saves alarm time, alarm On/Off, alarm sound, and brightness in flash (NVS) and restores them on boot, including offline. The web page confirms a successful flash save. Encoder changes take effect immediately and are saved after one second without further changes; wait before resetting or powering off. A full flash erase clears the saved settings.
- SNTP synchronizes system UTC and writes it to the DS3232. The DS3232 is optional: the firmware probes it at startup and uses it only if it responds. On a subsequent boot with no Wi-Fi or internet, a valid battery-backed RTC seeds the system clock, and the alarm keeps working. While no SNTP sync has happened for an hour (for example during an internet outage), the firmware re-reads the RTC once an hour to correct drift in the ESP32's clock. The red fault LED pattern is shown only when an RTC is fitted but cannot be read or written; a board without an RTC does not show it. With neither a valid RTC nor SNTP, the clocks show dashes and the alarm does not run. The alarm is checked in software against Houston time; the DS3232's own alarm output is not used.

## Board bring-up

1. Check that the LED flashes green, then red, and that all three displays acknowledge in the serial log (look for any `TM1637 ... did not acknowledge` warnings).
2. With Wi-Fi configured, verify SNTP sync and compare all three times. Power cycle without Wi-Fi and check that all three times recover from the RTC.
3. Cycle the display modes, adjust brightness, and set an alarm a minute ahead in Houston. Verify sound on GPIO25 and silence it with a button press. Repeat the setting change from the web page.
4. Set an alarm a minute ahead and turn it off with the encoder. Verify it does not ring at the scheduled time. Turn it back on from the web page, check the time and sound were retained, then set it a minute ahead again. While it rings, turn it off from the web page and verify the sound stops.
5. From the web page, save a non-default alarm time, sound, and brightness with the alarm off. Power cycle the board and verify all four settings are retained. Change them with the encoder, wait at least one second after the last change, and repeat the power-cycle check.

The host-side [clock tests](tests/clock_time_test.c) cover DST transitions and date rollover without the board. From the project directory on a POSIX host:

```text
cc -std=c17 -Wall -Wextra -Werror tests/clock_time_test.c -o clock_time_test
./clock_time_test
```
