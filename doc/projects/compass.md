Electronic Compass
==================

This project keeps the LED compass rose of Elektor's [Digital compass](https://www.elektormagazine.com/magazine/elektor-199609/33660) (September 1996) but replaces its hardware decoder with a microcontroller. In the [inspiration schematic](../../circuits/compassv1/electronic-compass-direction-indicator.jpg), the 6945 Hall-effect sensor supplies four logic signals to a 74HC154. The decoder pulls one of its 16 outputs low; eight outputs are wired to LEDs for directions 45 degrees apart. The [Dutch edition's parts list](https://www.elektormagazine.nl/magazine/elektor-199609/38811) identifies the 6945 as a Pewatron part.

The redesign avoids relying on the hard-to-source 6945. The 74HC154 is not universally obsolete: [some packages are discontinued](https://www.digikey.ca/en/products/detail/nexperia-usa-inc/74HC154D-653/1230100), but [the TSSOP variant is still listed](https://www.digikey.com/en/products/detail/nexperia-usa-inc/74HC154PW-118/1230102). Using an IIS2MDC magnetometer and an STM32 makes both heading calculation and LED selection programmable. The 16 LEDs allow for 22.5-degree sectors; that spacing is not a claim about heading accuracy.

Hardware Revisions
------------------

| Revision | KiCad files | Status |
| -------- | ----------- | ------ |
| v0 | [Project](../../circuits/compassv0/compassv0.kicad_pro), [schematic](../../circuits/compassv0/compassv0.kicad_sch), [PCB](../../circuits/compassv0/compassv0.kicad_pcb) | Routed prototype with a 5-pin SWD header (J1). Use it to test the sensor, LED indication, and power supply. |
| v1 | [Project](../../circuits/compassv1/compassv1.kicad_pro), [schematic](../../circuits/compassv1/compassv1.kicad_sch), [PCB](../../circuits/compassv1/compassv1.kicad_pcb) | Unrouted layout with the LEDs evenly spaced around a circle and a 14-pin STDC14 debug header (J4). The sensor and LED pin assignments are unchanged. Further changes depend on prototype results. |

Functional Diagram
------------------

```mermaid
graph LR
  B[STM32C031] <-->|I2C1| A[IIS2MDC magnetometer]
  B -->|GPIO| D[16 direction LEDs]
  B -->|Shared I2C1 bus| E[Optional display on J2]
```

The IIS2MDC measures the magnetic field along three axes; it does not output a compass heading. The intended firmware will correct the sensor readings for magnetic offsets, map the axes to the board's forward direction, and use `atan2` on the two horizontal components to calculate a heading while the board is level. It will then light the LED nearest that heading. The heading is relative to magnetic north unless corrected for local magnetic declination. Neither revision includes an accelerometer for tilt compensation.

The current [STM32CubeMX firmware project](../../src/compass/compass.ioc) initializes GPIO and I2C1, then [lights D1 through D16 in order](../../src/compass/Core/Src/main.c), one LED at a time for 150 ms each, and repeats the sequence continuously. Sensor reads, heading calculation, calibration, and display support are not implemented yet. The [firmware README](../../src/compass/README.md) describes how to build it and upload it to the v0 board with a NUCLEO-C031C6.

Components
----------

| Function | Reference | Component | DigiKey | Datasheet |
| -------- | --------- | --------- | ------- | --------- |
| 3.3 V linear regulator | U4 | LD1117AS33TR (SOT-223) | [497-1228-1-ND](https://www.digikey.com/en/products/detail/stmicroelectronics/LD1117AS33TR/585752) | [LD1117A](https://www.st.com/resource/en/datasheet/ld1117a.pdf) |
| Microcontroller | U1 | STM32C031K6T6 (LQFP-32) | [497-STM32C031K6T6-ND](https://www.digikey.com/en/products/detail/stmicroelectronics/STM32C031K6T6/17073488) | [STM32C031x4/x6](https://www.st.com/resource/en/datasheet/stm32c031k6.pdf) |
| 3-axis magnetometer | U2 | IIS2MDCTR (LGA-12) | [497-17728-2-ND](https://www.digikey.com/en/products/detail/stmicroelectronics/IIS2MDCTR/7927708) | [IIS2MDC](https://www.st.com/resource/en/datasheet/iis2mdc.pdf) |
| Direction indicators | D1-D16 | 1206 LEDs, each with a 1 kOhm series resistor | | |
| Optional display | J2 | 3.3 V I2C module; part not selected | | |

U4 uses the `LD1117S33TR_SOT223` library symbol on both schematics. Confirm the exact regulator part number before ordering from the KiCad BOM.

Power and Display
-----------------

The [v0 power sheet](../../circuits/compassv0/power.kicad_sch) and [v1 power sheet](../../circuits/compassv1/power.kicad_sch) show the same circuit: barrel jack J3 feeds the 3.3 V regulator through a resettable fuse and a MOSFET (Q7) intended for reverse-polarity protection. With JP7 open, an ammeter can bridge the gap at TP15/TP16. Closing JP8 connects the regulator output to the board rail. The cell holder BT1 is wired directly to that rail, with no charging or automatic source isolation. Remove the cell before powering the board from the regulator.

J2 is wired as pin 1 GND, pin 2 switched 3.3 V, pin 3 SCL, and pin 4 SDA. The momentary switch SW1 applies power to pin 2 while held; it does not switch the I2C lines. Before selecting a display, verify its connector order, 3.3 V logic levels, I2C address, and behavior with its supply off but the bus still pulled up.

MCU Pin Connections
-------------------

| Function | GPIO | LQFP-32 Pin | Connection |
| -------- | ---- | ----------- | ---------- |
| Reset | PF2/NRST | 6 | SW2, v0 J1 pin 5, v1 J4 pin 12 |
| SWDIO | PA13 | 24 | v0 J1 pin 2, v1 J4 pin 4 |
| SWCLK | PA14 | 25 | v0 J1 pin 4, v1 J4 pin 6 |
| I2C1 SCL | PB6 | 30 | U2 pin 1, J2 pin 3, TP2 |
| I2C1 SDA | PB7 | 31 | U2 pin 4, J2 pin 4, TP1 |
| INT/DRDY | PA0 | 7 | U2 pin 7, TP4; available for data-ready signaling |
| Calibrate | PA1 | 8 | SW3 pulls PA1 to ground when pressed |

The SWD target voltage reference is v0 J1 pin 1 or v1 J4 pin 3. Ground is v0 J1 pin 3 or v1 J4 pins 5, 7, and 11. Only SWD and reset are wired for debug on J4; SWO and virtual COM are not connected. On the I2C bus, R1 and R2 pull SCL and SDA up to 3.3 V through 4.7 kOhm each. TP3 is a ground test point.

The direction LED outputs are active high on both revisions:

| LED | GPIO | LQFP-32 Pin | LED | GPIO | LQFP-32 Pin |
| --- | ---- | ----------- | --- | ---- | ----------- |
| D1  | PA2  | 9           | D9  | PA10 | 21          |
| D2  | PA3  | 10          | D10 | PA11 | 22          |
| D3  | PA4  | 11          | D11 | PA12 | 23          |
| D4  | PA5  | 12          | D12 | PA15 | 26          |
| D5  | PA6  | 13          | D13 | PB0  | 15          |
| D6  | PA7  | 14          | D14 | PB1  | 16          |
| D7  | PA8  | 18          | D15 | PB2  | 17          |
| D8  | PA9  | 19          | D16 | PB3  | 27          |

Prototype Tests Before Revising v1
---------------------------------

1. **Power and LEDs:** Check the jumper settings and verify Q7's body diode orientation before relying on reverse-polarity protection. Check the supply rail and measure current with the display disconnected. Program v0 over SWD and confirm that all 16 LEDs light in order on reset. Record brightness and current before committing to the LED and battery choices for v1.
2. **Sensor communication:** With a test routine, check that the IIS2MDC responds at 7-bit I2C address `0x1E` and that `WHO_AM_I` (register `0x4F`) returns `0x40`. Log X, Y, and Z readings while rotating the level board to establish axis signs and the mapping from heading to LED.
3. **Calibration and heading:** Compare a full turn against a reference magnetic compass, away from steel and magnets. Repeat with the board in its intended enclosure and check for heading shifts when LEDs or the display draw current. Before using SW3 to trigger calibration, give PA1 a defined idle level and debounce the switch; the schematic has no pull-up on PA1 and the [current GPIO configuration](../../src/compass/Core/Src/gpio.c) specifies none.
4. **v1 decisions:** Use the results to decide whether the sensor should move, whether the LED current or display power circuit needs to change, and whether tilted operation warrants adding an accelerometer.

References
----------

* [Nexperia 74HC154/74HCT154 datasheet](https://assets.nexperia.com/documents/data-sheet/74HC_HCT154.pdf): active-low 4-to-16 decoder used in the original circuit.
* [ST AN5080: IIS2MDC application note](https://www.st.com/resource/en/application_note/dm00434449-iis2mdc-high-accuracy-ultra-low-power-3-axis-digital-output-magnetometer-stmicroelectronics.pdf): operating modes, data-ready signaling, and hard-iron offset compensation.
* [ST IIS2MDC C driver](https://github.com/STMicroelectronics/iis2mdc-pid): register definitions and sensor access functions for future firmware work.
* [ST AN3192: Tilt-compensated electronic compass](https://www.st.com/resource/en/application_note/CD00269797.pdf): heading math and tilt compensation using a magnetometer and accelerometer.
* [STLINK-V3SET user manual](https://www.st.com/resource/en/user_manual/DM00526767%2epdf): STDC14 pinout and target voltage reference.