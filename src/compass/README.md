Compass Firmware
================

Firmware for the STM32C031K6T6 (LQFP-32) on the [electronic compass](../../doc/projects/compass.md) boards. The project was generated with STM32CubeMX ([compass.ioc](compass.ioc), STM32Cube FW_C0 V1.4.1, toolchain *CMake*) and is built with the STM32Cube extension for VS Code. The general workflow is described in [doc/howto/stm32](../../doc/howto/stm32/README.md).

Current Status
--------------

The firmware is a hardware bring-up test for the v0 prototype:

1. `SystemClock_Config()` runs the core from the internal HSI oscillator divided by 4 (12 MHz).
2. `MX_GPIO_Init()` and `MX_I2C1_Init()` configure the LED outputs, the sensor and button inputs, and I2C1.
3. `LED_StartupTest()` in [main.c](Core/Src/main.c) lights D1 through D16 in order, one LED at a time for 150 ms (`LED_STARTUP_STEP_MS`). Only one LED is on at any moment, which keeps the output current low.
4. The main loop calls `LED_StartupTest()` again, so the LEDs chase continuously (about 2.4 s per lap).

The magnetometer is not read yet. Heading calculation, calibration (SW3) and display support on J2 are not implemented.

Pin Usage
---------

The pin labels come from [compass.ioc](compass.ioc) and are defined in [main.h](Core/Inc/main.h).

| Label | GPIO | Configuration | Connection |
| ----- | ---- | ------------- | ---------- |
| `LED1`-`LED11` | PA2-PA12 | Output, active high | D1-D11 |
| `LED12` | PA15 | Output, active high | D12 |
| `LED13`-`LED16` | PB0-PB3 | Output, active high | D13-D16 |
| `MAG_DRDY` | PA0 | Input | IIS2MDC INT/DRDY (U2 pin 7) |
| `CALIBRATE_BTN` | PA1 | Input, no pull | SW3 to GND |
| `I2C_SCL` / `I2C_SDA` | PB6 / PB7 | I2C1 | IIS2MDC (U2) and display header J2 |
| SWDIO / SWCLK | PA13 / PA14 | Serial Wire debug | J1 pins 2 and 4 |

Keep *System Core ▸ SYS ▸ Debug* set to *Serial Wire* in CubeMX. Do not reuse PA13/PA14, or the board can no longer be programmed over SWD.

Source Layout
-------------

| Path | Content |
| ---- | ------- |
| [compass.ioc](compass.ioc) | CubeMX configuration. Edit pins, clocks and peripherals here and regenerate. |
| [Core/Src/main.c](Core/Src/main.c) | Application code (`LED_StartupTest()` and the main loop). |
| [Core/Src/gpio.c](Core/Src/gpio.c), [Core/Src/i2c.c](Core/Src/i2c.c) | Generated GPIO and I2C1 initialization. |
| [CMakeLists.txt](CMakeLists.txt), [CMakePresets.json](CMakePresets.json) | Build configuration with the *Debug* and *Release* presets. |
| [.vscode/launch.json](.vscode/launch.json) | ST-LINK launch configurations for flashing and debugging. |
| `Drivers/`, `cmake/stm32cubemx/` | Generated HAL, CMSIS and build lists. Do not edit. |

Put your own code only between `USER CODE BEGIN` and `USER CODE END` comments. CubeMX overwrites everything else when it regenerates the project.

Programming the v0 Board with a NUCLEO-C031C6
---------------------------------------------

The ST-LINK/V2-1 on a NUCLEO-C031C6 can program an external board through its SWD header CN3 (see ST UM2953, section 6.4.4).

### NUCLEO Setup

1. Remove **both jumpers from CN2**. This disconnects the ST-LINK from the NUCLEO's own STM32 and routes it to CN3. Put them back to program the NUCLEO itself again.
2. Connect the NUCLEO to the PC with a USB data cable on **CN1 (USB_STLINK)**.

CN3 is the vertical 6-pin header labeled *SWD*, below the CN2 jumpers. The pins are not numbered on the board: **pin 1 is at the top** (next to the *SWD* text) and **pin 6 is at the bottom** (next to the *CN3* label). To confirm the orientation, check with a multimeter that the 3rd pin from the top is connected to GND.

### Wiring

The pin order differs between CN3 and J1, so use individual jumper wires rather than a straight cable. Keep the wires short (10-15 cm).

| NUCLEO CN3 pin (from top) | Signal | Compass v0 J1 pin |
| ------------------------- | ------ | ----------------- |
| 1 | VDD_TARGET (voltage sense) | 1 (3V3) |
| 2 | SWCLK | 4 (SWCLK) |
| 3 | GND | 3 (GND) |
| 4 | SWDIO | 2 (SWDIO) |
| 5 | NRST | 5 (RESTART), **not connected** |
| 6 | SWO | Not connected |

CN3 pin 5 is left unconnected. Using it would require removing solder bridge SB23 on the NUCLEO. Without it, the ST-LINK cannot reset the board, so you reset it by hand with the Reset button (SW2) during upload, as described below.

### Power

CN3 pin 1 only senses the target voltage; it does not power the compass board. Power the board itself:

* from the barrel jack J3 through the 3.3 V regulator with JP8 closed (remove the coin cell first), or
* from the coin cell in BT1, or
* with a wire from the NUCLEO's 3V3 pin (CN6 pin 4) to J1 pin 1. Remove the coin cell and unplug J3 first. This is enough for the LED test because only one LED is on at a time.

Never use the coin cell and the regulator at the same time (see [Power and Display](../../doc/projects/compass.md#power-and-display)).

### Compile

**VS Code:** open this folder (`src\compass`), select the **Debug** CMake preset when asked, and press **F7** (*CMake: Build*). The output ends with the memory usage, for example:

```
[26/26] Linking C executable compass.elf
Memory region         Used Size  Region Size  %age Used
             RAM:        1664 B        12 KB     13.54%
           FLASH:        6192 B        32 KB     18.90%
```

**Terminal:** the tools are provided by the STM32Cube extension through its `cube` launcher. The version folder changes when the extension is updated.

```powershell
Set-Alias cube "$env:USERPROFILE\.vscode\extensions\stmicroelectronics.stm32cube-ide-core-1.6.0-win32-x64\resources\binaries\win32\x86_64\cube.exe"
cd C:\home\orri\electronics\src\compass
cube cmake --preset Debug            # configure
cube cmake --build --preset Debug    # build
```

The firmware image is `build\Debug\compass.elf`.

### Upload (Hold the Reset Button)

On the v0 board a normal SWD connection fails with `Unable to get core ID` / `No device found on target`. Connecting while the MCU is held in reset works. Because the NRST wire is not connected, **you have to hold the Reset button (SW2) on the compass board while the programmer connects**:

1. Power the compass board and plug in the NUCLEO.
2. **Press and hold SW2 (Reset).**
3. Start the upload (command below).
4. **Release SW2 about half a second after starting**, while the programmer is connecting.
5. Wait for `File download complete` and `Download verified successfully`.
6. Press SW2 once to start the new firmware. D1 to D16 should chase.

Upload command (from `src\compass`):

```powershell
cube programmer -c port=SWD freq=100 mode=UR -w build\Debug\compass.elf -v
```

A successful connection prints the target details:

```
Voltage     : 3.23V
SWD freq    : 100 KHz
Connect mode: Under Reset
Device ID   : 0x453
Device name : STM32C03x
NVM size    : 32 KBytes
Device CPU  : Cortex-M0+
```

To check the connection without writing anything, follow the same steps with `cube programmer -c port=SWD freq=100 mode=UR`.

### Upload from VS Code

[.vscode/launch.json](.vscode/launch.json) has two configurations. Select one under **Run and Debug** (Ctrl+Shift+D):

| Configuration | Reset mode | SWD speed | Use |
| ------------- | ---------- | --------- | --- |
| STM32Cube: Launch ST-Link GDB Server (hold Reset button) | Connect under reset | 140 kHz | **v0 board.** Hold SW2, press Ctrl+F5, release SW2 about half a second later. |
| STM32Cube: Launch ST-Link GDB Server | Software system reset | 1 MHz | Normal connection without the button. Failed on the v0 board before the first upload. |

Ctrl+F5 builds, flashes and runs. F5 does the same but halts at `main` for debugging; press F5 again to continue. Stop the session with Shift+F5; the firmware keeps running.

### Troubleshooting

| Symptom | Check |
| ------- | ----- |
| `No ST-Link detected` | The USB cable carries data, and no other program is using the ST-LINK. |
| `Voltage : 0.00V` or close to 0 V | The compass board is not powered, or the wire to J1 pin 1 is missing. |
| `Unable to get core ID` while holding SW2 | Release SW2 a little earlier or later. Check that SWCLK and SWDIO are not swapped (CN3 pin 2 to J1 pin 4, CN3 pin 4 to J1 pin 2), and check the GND wire. |
| Upload succeeded but the LEDs do not chase | Press SW2 once to start the firmware. |
| D8 steady and D9 dim, no chase | Seen on the new board before the first upload; the firmware is probably not programmed. Upload it. |
| The NUCLEO's own STM32 is not found | Put the CN2 jumpers back. |