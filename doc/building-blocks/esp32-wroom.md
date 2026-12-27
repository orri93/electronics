ESP32-WROOM-32UE
================

This building block provides the ESP32 module, manual reset and boot controls,
programming and JTAG debug headers for Espressif's
[ESP-Prog-2](https://docs.espressif.com/projects/esp-dev-kits/en/latest/other/esp-prog-2/user_guide.html),
and pull-ups for a 3.3 V I2C bus. U1 is an
[ESP32-WROOM-32UE](https://www.espressif.com/sites/default/files/documentation/esp32-wroom-32e_esp32-wroom-32ue_datasheet_en.pdf),
the version with an external antenna connector rather than an onboard PCB
antenna. Fit a compatible 2.4 GHz antenna for wireless use.

Open the [Building Blocks KiCad project](../../circuits/building-blocks/building-blocks.kicad_pro)
and enter **ESP32-WROOM** from the
[root schematic](../../circuits/building-blocks/building-blocks.kicad_sch).
The reference designators below are from the
[ESP32-WROOM sheet](../../circuits/building-blocks/esp32-wroom.kicad_sch).

Using the Hierarchical Sheet
----------------------------

When [copying the sheet into another project](../howto/kicad/README.md#23-copy-a-sub-sheet-from-another-project),
provide `+3V3` and `GND` on the receiving schematic. These are global power
nets, not sheet pins. The template has no hierarchical pins: to connect a
signal to the parent sheet, add a hierarchical label at U1's signal net and
import the matching sheet pin on the parent.

* **Power:** `+3V3` goes directly to U1 pin 2. Use a regulated 3.3 V supply
  that can deliver at least 500 mA for the module, plus what the rest of
  the board needs. Keep the rail within the module's 3.0 to 3.6 V operating
  range during Wi-Fi activity. There is no regulator on this sheet.
* **Ground and decoupling:** U1 pins 1, 15, 38, and the exposed pad (39)
  all connect to `GND`. Place C3 (100 nF) close to the module's supply pin.
  C3 is the only supply capacitor on this sheet; provide local bulk
  decoupling as well, following the
  [Espressif hardware design guidelines](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32/).

Programming, Reset, and Boot
----------------------------

J2 is the ESP-Prog-2 **PROG** header: a 2x3, 1.27 mm header that matches
the 6-pin ribbon cable supplied with the adapter. It carries UART0 plus
`EN` and GPIO0, so the adapter resets the ESP32 into the ROM serial
bootloader and back into the application without pressing any buttons.
The pin names follow the ESP-Prog-2 user guide and name the target's
signals: connect the cable straight through, with no TX/RX crossover.

| J2 pin | ESP-Prog-2 signal | Target connection |
| --- | --- | --- |
| 1 | `ESP_EN` | `EN` (U1 pin 3) |
| 2 | `VDD` | `DBG_VDD`, through JP4 to `+3V3` |
| 3 | `ESP_TXD` | `TXD0` (GPIO1, U1 pin 35) |
| 4 | `GND` | `GND` |
| 5 | `ESP_RXD` | `RXD0` (GPIO3, U1 pin 34) |
| 6 | `ESP_IO0` | GPIO0 (U1 pin 25) |

* **Adapter power:** The ESP-Prog-2 drives `VDD` on both of its headers at
  3.3 V or 5 V, selected by its **PROG PWR SEL** and **JTAG PWR SEL**
  jumpers. The signal levels are always 3.3 V. On the board, both `VDD`
  pins share the `DBG_VDD` net, which reaches `+3V3` only through solder
  jumper JP4. Leave JP4 open on a board with its own supply. Bridge JP4
  only to power the board from the adapter, and set both PWR SEL jumpers
  to 3.3 V first: at 5 V the adapter drives 5 V into the `+3V3` rail.
* **Reset:** R15 (10 kOhm) pulls `EN` high. C2 (1 uF) delays `EN` rising at
  power-up. Pressing SW1 pulls `EN` low through R14 (10 ohms) and holds the
  module in reset until released. C1 (100 nF) is across SW1. TP4 exposes
  `EN`; TP3 is the nearby ground test point.
* **Boot:** SW2 pulls GPIO0 (U1 pin 25) to ground. J10 provides another way
  to do that: pin 1 is GPIO0 and pin 2 is `GND`. With SW2 released and J10
  open, GPIO0's internal pull-up lets the ESP32 boot from flash. After
  boot, firmware can read SW2 as a general-purpose button.

With the ESP-Prog-2 connected, flash normally: the flasher's default
reset sequence enters download mode through `ESP_EN` and `ESP_IO0`. SW2
and J10 remain for recovery without the adapter. To enter the ROM serial
bootloader by hand, hold SW2 (or bridge J10), press and release SW1, and
then release SW2 (or remove the bridge).

JTAG Debugging
--------------

J3 is the ESP-Prog-2 **JTAG** header: a 2x5, 1.27 mm header that matches
the 10-pin ribbon cable supplied with the adapter. The ESP32 has no SWD;
it debugs over JTAG on four fixed GPIOs.

| J3 pin | ESP-Prog-2 signal | Target connection |
| --- | --- | --- |
| 1 | `VDD` | `DBG_VDD`, through JP4 to `+3V3` |
| 2 | `ESP_TMS` | `TMS` (GPIO14, U1 pin 13) |
| 3, 5, 7, 9 | `GND` | `GND` |
| 4 | `ESP_TCK` | `TCK` (GPIO13, U1 pin 16) |
| 6 | `ESP_TDO` | `TDO` (GPIO15, U1 pin 23) |
| 8 | `ESP_TDI` | `TDI` (GPIO12, U1 pin 14) |
| 10 | NC | Not connected |

* **Reserve the pins:** Don't use GPIO12 to GPIO15 for anything else in a
  design that needs debugging, and don't reconfigure them in firmware.
  GPIO12 and GPIO15 are also boot straps: nothing on the board may pull
  GPIO12 high at reset.
* **Start OpenOCD** for the ESP-Prog-2 with
  `idf.py openocd --openocd-commands "-f board/esp32-bridge.cfg"`, then use
  `idf.py gdb` or the ESP-IDF VS Code extension. See the
  [ESP-IDF JTAG debugging guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/jtag-debugging/index.html).
* **Breakpoints:** The ESP32 has two hardware breakpoints and two
  watchpoints per core.

### Connector Parts

| Ref | Part | Footprint |
| --- | --- | --- |
| J2 | Samtec FTSH-103-01-L-DV, 2x3, 1.27 mm | `Connector_PinHeader_1.27mm:PinHeader_2x03_P1.27mm_Vertical_SMD` |
| J3 | Samtec FTSH-105-01-L-DV-K, 2x5, 1.27 mm, keyed shroud | `Connector_PinHeader_1.27mm:PinHeader_2x05_P1.27mm_Vertical_SMD` |
| JP4 | Solder jumper, normally open | `Jumper:SolderJumper-2_P1.3mm_Open_RoundedPad1.0x1.5mm` |

The keyed J3 header only accepts the cable one way round. J2 is not keyed,
so mark pin 1 clearly on the silkscreen. The KiCad pin header footprints
don't include the FTSH-105-K keying shroud; check the shroud outline in
Samtec's drawing before placing parts close to J3.

I2C and GPIO
------------

| Signal | GPIO | U1 pin | Pull-up to `+3V3` | Test point |
| --- | --- | --- | --- | --- |
| SDA | GPIO21 | 33 | R17 (10 kOhm) | TP6 (`RTC SDA`) |
| SCL | GPIO22 | 36 | R16 (10 kOhm) | TP5 (`RTC SCL`) |

The `RTC` labels describe the original use, not a restriction to a
real-time clock. Configure the GPIO assignments in firmware. Account for
pull-ups on attached modules when choosing the effective bus resistance
for the bus speed and capacitance.

* **Boot straps:** Peripherals must not force the wrong levels on GPIO0,
  GPIO2, GPIO5, GPIO12, or GPIO15 at reset. In particular, leave GPIO2
  floating or low for serial download mode, and don't pull GPIO12 high
  at reset: it can select 1.8 V instead of 3.3 V for the flash supply.
  See Espressif's [boot mode guide](https://docs.espressif.com/projects/esptool/en/latest/esp32/advanced-topics/boot-mode-selection.html).
* **Input-only pins:** GPIO34, GPIO35, GPIO36 (`SENSOR_VP`), and GPIO39
  (`SENSOR_VN`) cannot drive outputs and have no internal pull resistors.

World Clock v1
--------------

The [World Clock v1 schematic](../../circuits/worldclockv1/worldclockv1.kicad_sch)
uses the same module and manual boot/reset circuit, but predates the
ESP-Prog-2 headers. It has a 4-pin 2.54 mm UART header (`+3V3`, `TXD0`,
`RXD0`, `GND`) for a USB-to-UART adapter, with manual BOOT/EN download,
and no JTAG header. Its display and rotary encoder use GPIO13, GPIO14,
and GPIO15, so JTAG debugging isn't available without moving them.
It wires GPIO21 and GPIO22 to the DS3232 RTC and uses GPIO25's DAC output
for the [LM386 alarm amplifier](lm386.md). See the
[project pin assignments](../projects/esp32tm1637.md#mcu-pin-connection)
and [firmware flashing instructions](../../src/worldclock/README.md#flash-and-monitor)
for the project-specific setup.

Before Reusing the Circuit
--------------------------

The bare template reports undriven power nets and unconnected GPIOs in
ERC. In the receiving project, wire the supply and the signals you need,
mark intentionally unused pins, and rerun ERC. Use a `PWR_FLAG` only on a
verified power net that KiCad cannot identify as driven.

For bring-up, leave JP4 open, power the board from its own supply, and
check `+3V3` at U1. Check that `EN` is high at idle and goes low when SW1
is pressed. With the ESP-Prog-2 on J2, look for the boot log at 115200
baud after reset, then check that the flasher enters download mode and
restarts the application without pressing SW1 or SW2. Finally, connect
J3 and check that OpenOCD detects both ESP32 cores.