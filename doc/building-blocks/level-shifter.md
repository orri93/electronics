Level Shifter
=============

Six bidirectional channels that translate open-drain style signals between a
3.3 V logic side (LV) and a 5 V logic side (HV). Each channel is one N-channel
MOSFET with a pull-up resistor on each side. It lets a 3.3 V MCU such as the
ESP32 drive 5 V logic that does not reliably accept 3.3 V as a high level, and
still read signals that the 5 V side pulls low.

Open the [Building Blocks KiCad project](../../circuits/building-blocks/building-blocks.kicad_pro)
and enter **Level Shifter** from the
[root schematic](../../circuits/building-blocks/building-blocks.kicad_sch).
The reusable circuit and the reference designators used below are in the
[hierarchical sheet `level-shifter.kicad_sch`](../../circuits/building-blocks/level-shifter.kicad_sch).

Using the Hierarchical Sheet
----------------------------

The Building Blocks project leaves all twelve sheet pins unwired. When
[copying the sheet into another project](../howto/kicad/README.md#23-copy-a-sub-sheet-from-another-project),
connect it as follows:

| Connection | Wire to |
| --- | --- |
| `LV1` to `LV6` (sheet pins) | 3.3 V MCU pins. |
| `HV1` to `HV6` (sheet pins) | 5 V device pins. |
| `+3V3` (global power symbol) | The MCU's 3.3 V supply. It drives all six gates and the LV pull-ups. |
| `+5V #1`, `+5V #2`, `+5V #3` (global labels) | The 5 V supply of the device on each channel pair (see the table below). |

The HV pull-ups use three separate global labels, so each pair of channels can
follow its own 5 V rail. Global labels connect to any same-named label in the
receiving project without sheet pins. If the project has only one 5 V rail,
connect all three labels to it; a label with no matching supply leaves those
HV pull-ups unpowered. The sheet has no ground connection; the LV and HV
devices must share ground elsewhere.

| Channel | LV pin | HV pin | MOSFET | LV pull-up | HV pull-up | HV rail |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | `LV1` | `HV1` | Q1 | R1 | R5 | `+5V #1` |
| 2 | `LV2` | `HV2` | Q2 | R2 | R6 | `+5V #1` |
| 3 | `LV3` | `HV3` | Q3 | R3 | R7 | `+5V #2` |
| 4 | `LV4` | `HV4` | Q4 | R4 | R8 | `+5V #2` |
| 5 | `LV5` | `HV5` | Q5 | R9 | R11 | `+5V #3` |
| 6 | `LV6` | `HV6` | Q6 | R10 | R12 | `+5V #3` |

The MOSFETs are [onsemi BSS138](https://www.onsemi.com/pdf/datasheet/bss138-d.pdf)
in SOT-23. All pull-ups are 10 kOhm 1206 resistors.

Channel Circuit
---------------

```text
            +3V3                 +3V3              +5V #n
              |                    |                  |
         R (10 kOhm)             G(1)            R (10 kOhm)
              |                    |                  |
LVx ----------+------------ S(2)   Q   D(3) ----------+---------- HVx
```

The gate is tied to `+3V3`, the source (pin 2) to the LV side, and the drain
(pin 3) to the HV side. The body diode has its anode at the source and its
cathode at the drain.

How It Works
------------

* **Both sides idle (high):** The LV line rests at 3.3 V, so `VGS` is about
  0 V and the MOSFET is off. The HV pull-up holds the HV line at 5 V.
* **LV side pulls low:** The source falls to near 0 V, so `VGS` rises to about
  3.3 V and the MOSFET turns on. The channel pulls the HV line low. When the
  LV line is released, the MOSFET turns off and the HV pull-up raises the HV
  line to 5 V.
* **HV side pulls low:** The body diode conducts and pulls the source down to
  about one diode drop. This raises `VGS` enough to turn the MOSFET on, and
  the channel pulls the LV line the rest of the way low. When the HV line is
  released, both pull-ups return their sides high.

The circuit passes a low in both directions and takes each high level from
that side's own rail. On the HV side, the high level always comes from the
10 kOhm pull-up, never from an active driver.

Limitations
-----------

* **Gate drive:** The BSS138 gate threshold is up to 1.5 V, and the datasheet
  specifies `RDS(on)` only at `VGS` of 4.5 V and above. A 3.3 V gate is enough
  for logic currents, but with limited margin. Do not use this sheet with a
  1.8 V LV rail without choosing a MOSFET specified for that gate voltage.
* **Speed:** Rising edges are RC curves set by the 10 kOhm pull-ups and the
  line capacitance. At 50 pF, the time constant is 0.5 us and the 10 to 90 %
  rise time is about 1.1 us. Cables, connectors, and capacitors on connected
  modules make it slower. The circuit suits slow buses such as 100 kHz I2C
  and TM1637, but not SPI at MHz rates or timing-critical single-wire
  protocols such as WS2812 LEDs.
* **Low-level current:** A low line draws current through both pull-ups:
  0.5 mA from the 5 V side and 0.33 mA from the 3.3 V side. Pull-ups on
  connected modules and the MCU's internal pull-ups add to this. Whichever
  device holds the line low must sink the total.
* **Push-pull drive:** Configure the LV pin as open-drain for bidirectional
  signals. If the LV pin actively drives high while the HV side pulls low,
  current flows from the MCU pin through the body diode into the HV device.
  Push-pull drive is acceptable only on signals that the HV side never drives.
* **Orientation:** The gate rail must be the lower voltage, and the LV side
  must connect to the MOSFET source. Swapping LV and HV breaks the circuit.
* **No protection:** The sheet has no series resistors, ESD protection, or
  filtering. Add them when the HV lines leave the board through cables.

World Clock v1
--------------

The [ESP32 World Clock](../projects/esp32tm1637.md) uses a
[copy of this sheet](../../circuits/worldclockv1/level-shifter.kicad_sch) to
drive three TM1637 display modules from the ESP32. The circuit is the same;
only the reference designators differ from the Building Blocks copy. It has
been confirmed to work on World Clock v1 hardware.

| Channel | ESP32 GPIO | HV signal | HV rail |
| --- | --- | --- | --- |
| 1 | GPIO13 | TZ1 CLK | `+5V #1` |
| 2 | GPIO14 | TZ1 DIO | `+5V #1` |
| 3 | GPIO16 | TZ2 CLK | `+5V #2` |
| 4 | GPIO17 | TZ2 DIO | `+5V #2` |
| 5 | GPIO18 | TZ3 CLK | `+5V #3` |
| 6 | GPIO19 | TZ3 DIO | `+5V #3` |

Each `+5V #n` rail comes from its own L7805 regulator on the
[power sheet](../../circuits/worldclockv1/power.kicad_sch) and also supplies
the display on that channel pair. The TM1637 needs at least `0.7 VDD`
(3.5 V at 5 V) for a high input, which a 3.3 V ESP32 output does not reach.
The TM1637 also pulls DIO low to acknowledge each byte, so DIO needs the
bidirectional path.

The [firmware](../../src/worldclock/main/board.c) configures all six display
pins as open-drain (`GPIO_MODE_INPUT_OUTPUT_OD`) with the internal pull-up
enabled. It waits 75 us after each edge, far longer than the pull-up rise time.

Before Reusing the Circuit
--------------------------

ERC on the unwired Building Blocks template reports the twelve unconnected
sheet pins and an undriven `+3V3` power input. Run ERC again in the receiving
project after wiring the sheet pins, `+3V3`, and all three `+5V #n` labels.
If a rail comes through a passive part such as a connector or jumper, use
`PWR_FLAG` on the verified rail as needed to tell ERC that it is driven.

Use *Highlight Net* to check that each `+5V #n` label reaches the intended
5 V supply and that `+3V3` is the MCU's supply. With the board powered, use an
oscilloscope to check that each HV line idles at 5 V, reaches a clean low when
either side pulls low, and rises fast enough for the bus timing.

References
----------

* [Philips AN97055, *Bi-directional level shifter for I²C-bus and other systems*](../papers/an97055.pdf):
  The likely origin of this circuit. It describes the same single-MOSFET
  channel, with the gate on the lower supply, the source on the low-voltage
  side, and a pull-up on each side. It also covers using the shifter on buses
  other than I²C and isolating a powered-down bus section.
* [Microchip DS41285A, *3V Tips 'n Tricks*](../papers/3_3vto5vAnalogTipsnTricksBrchr.pdf):
  TIP #6 (*3.3V → 5V Using a MOSFET Translator*) shows the one-way form of
  this circuit, with a pull-up only on the 5 V side, and gives the rise-time
  estimate `TSW = 3 x R1 x (CIN + CS)`. Table 4-1 lists the 3.3 V and 5 V input
  and output thresholds, including the `0.7 VCC` high-input level of 5 V CMOS.
  TIPS #5, #7, #8, and #13 cover other 3.3 V to 5 V interfacing methods.
