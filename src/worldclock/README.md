# World Clock (ESP-IDF)

Native ESP-IDF firmware for the [World Clock v1 PCB](../../circuits/worldclockv1/worldclockv1.kicad_pro), ported from the [Arduino sketch](https://github.com/orri93/world-clock). The top, middle, and bottom displays show Houston (US Central with DST), Bangkok (UTC+7), and Iceland (UTC), respectively.

## Configure and build

Open `src/worldclock` as the ESP-IDF project in VS Code, or open an ESP-IDF 6.0.1 terminal in that directory. For a fresh configuration:

```text
idf.py set-target esp32
idf.py menuconfig
idf.py build
```

In **World Clock**, enter the Wi-Fi SSID and password. Leave the SSID empty for RTC-only operation. The credentials are stored in the local, ignored `sdkconfig` and built into the firmware; do not share either with credentials configured. Project defaults select the 4 MB ESP32-WROOM-32UE-N4 flash size and two NTP servers. If you already have a generated `sdkconfig`, check **Serial flasher config → Flash size** and **Component config → LWIP → SNTP → Maximum number of SNTP servers**, since existing settings take precedence.

When the board is connected to its 3.3 V UART programming interface, replace `COMx` with its port:

```text
idf.py -p COMx flash monitor
```

If your adapter does not control BOOT and RESET, hold BOOT, pulse RESET, then release BOOT to enter the bootloader. Reset normally to start the application.

## Operation

- Press the encoder or the PCB's Mode button to cycle through time, date (MM:DD), alarm hour, alarm minute, alarm sound, brightness, and Wi-Fi/IP display. Rotate the encoder to adjust the selected setting.
- The alarm uses Houston local time and defaults to 07:00. A button press silences it (and advances the mode); it also stops automatically after one minute. The alarm is skipped if its local time does not exist on spring-forward day and does not repeat during the repeated fall-back hour.
- On the same trusted LAN, open the HTTP address printed in the serial monitor or shown in the Wi-Fi mode (first three octets, then the last octet). The page shows all three clocks and lets you change the alarm, sound, and brightness. It is not authenticated; do not expose it to the internet. Settings reset on reboot, as in the Arduino sketch.
- SNTP synchronizes system UTC and writes it to the DS3232. On a subsequent boot with no Wi-Fi, a valid battery-backed RTC seeds the system clock. With neither a valid RTC nor SNTP, the clocks show dashes and the alarm does not run. The firmware programs Alarm 1 in UTC and also checks Houston time in software.

## Board bring-up

1. Check that the LED flashes green, then red, and that all three displays acknowledge in the serial log (look for any `TM1637 ... did not acknowledge` warnings).
2. With Wi-Fi configured, verify SNTP sync and compare all three times. Power cycle without Wi-Fi and check that all three times recover from the RTC.
3. Cycle the display modes, adjust brightness, and set an alarm a minute ahead in Houston. Verify sound on GPIO25 and silence it with a button press. Repeat the setting change from the web page.

The host-side [clock tests](tests/clock_time_test.c) cover DST transitions, alarm scheduling, and date rollover without the board. From the project directory on a POSIX host:

```text
cc -std=c17 -Wall -Wextra -Werror tests/clock_time_test.c -o clock_time_test
./clock_time_test
```
