# ESP32 Experiment 02

An ESP-IDF project for an ESP32 development board. It fades one of two
external LEDs in a sine-wave pattern, uses a push button to switch between
them, and reads a potentiometer to adjust the fade speed.

## Circuit and wiring

Use an ESP32 board exposing the GPIO pins listed below. Connect the grounds of
all components to the board's GND.

| Component | ESP32 connection | Notes |
|---|---|---|
| LED 1 anode (+) | GPIO25 through a 220-1,000 ohm series resistor | Connect the LED cathode (-) to GND. |
| LED 2 anode (+) | GPIO26 through a 220-1,000 ohm series resistor | Connect the LED cathode (-) to GND. |
| Push button | GPIO27 to GND when pressed | The firmware enables the ESP32's internal pull-up; no external pull-up resistor is needed. |
| Potentiometer | Wiper (middle terminal) to GPIO34 | Connect the two outer terminals to 3.3 V and GND. A 10 kOhm potentiometer is suitable. |

Keep the potentiometer voltage within 0-3.3 V. Do not connect 5 V to GPIO34.
GPIO34 is an input-only pin, which is appropriate for reading the potentiometer.

## Behavior

- LED 1 (GPIO25) is selected and starts at full brightness.
- The selected LED fades down and back up using a sine-wave brightness curve.
  The potentiometer controls the full fade cycle, from approximately 200 ms to
  2 seconds.
- Pressing the button switches the selected LED between GPIO25 and GPIO26.
  The input is debounced in software. Each accepted press turns off the
  current LED and starts the other LED at full brightness.
- The project does not print application messages during normal operation.

## Build and flash

Install ESP-IDF and open an ESP-IDF Terminal with the environment activated.
From this project directory, build with:

```powershell
idf.py build
```

To flash over the board's USB-serial connection and immediately open the
serial monitor at the configured baud rate (115200):

```powershell
idf.py -p COM5 flash monitor
```

Replace `COM5` with the serial port assigned to your board if it differs. To
open the monitor without flashing:

```powershell
idf.py -p COM5 monitor
```

Press **Ctrl+]** to exit the monitor. The monitor displays boot and diagnostic
messages; the firmware is otherwise quiet during normal operation.

If flashing cannot connect, check that the selected port is correct and not in
use by another program. If needed, hold the board's BOOT button while starting
the flash.
