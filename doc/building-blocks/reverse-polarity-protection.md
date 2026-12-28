Reverse-Polarity Protection (RPP)
=================================

This high-side circuit protects a board from a reversed 5 V DC input without
the continuous forward voltage drop of a series diode. It switches the positive
supply with a P-channel MOSFET and leaves ground connected.

Open the [Building Blocks KiCad project](../../circuits/building-blocks/building-blocks.kicad_pro)
and enter **Reverse Polarity Protection** from the
[root schematic](../../circuits/building-blocks/building-blocks.kicad_sch).
The reusable circuit and the reference designators used below are in the
[hierarchical sheet `rpp.kicad_sch`](../../circuits/building-blocks/rpp.kicad_sch).

Using the Hierarchical Sheet
----------------------------

The Building Blocks project leaves the two sheet pins unwired. When
[copying the sheet into another project](../howto/kicad/README.md#23-copy-a-sub-sheet-from-another-project),
connect it as follows:

| Connection | Wire to |
| --- | --- |
| `Vin` (input pin) | Positive terminal of the nominal 5 V DC supply. |
| `Vout` (output pin) | Load or regulator input. This is a protected supply, not a regulated output. |
| `GND` (global net, not a sheet pin) | Supply return and load ground. |

Keep `Vin` and `Vout` on different nets. Using the same global `+5V` symbol
on both sides shorts across the protection.

Connections and Jumpers
-----------------------

```text
                          +------ JP1 (open) ------+
                          |                        |
Vin (+5 V) --- F1 --------+--- D(3) Q7 S(2) -------+---o--- JP2 ---o--- Vout
                                    G(1)              TP1         TP2
                                     |
                                R13 (100 kOhm)
                                     |
                                    GND
```

F1 has an 1812 footprint for a resettable fuse (PPTC); the sheet does not
specify a part or current rating. Q7 is an
[Infineon IRLML6402 P-channel MOSFET](https://www.infineon.com/assets/row/public/documents/non-assigned/49/irlml6402pbf-1.pdf).
Its **drain (pin 3) faces the fused input** and its **source (pin 2) faces
the protected rail**. R13 holds the gate (pin 1) at ground.

* **Normal use:** Both solder jumpers are open as drawn. Leave JP1 open and
  bridge JP2 to power `Vout`. Closing JP1 shorts across Q7, defeating
  reverse-polarity protection; F1 remains in series.
* **Current measurement:** Power off and open JP2. Connect an ammeter
  between TP1 (positive lead, supply side) and TP2 (negative lead, board
  side), then apply power. The meter completes the series path from Q7's
  source to `Vout`; without the meter or the JP2 bridge, `Vin` cannot power
  the load. Power off again before removing the meter and re-bridging JP2.

How It Works
------------

* **Correct polarity:** Q7's body diode points from drain to source
  (anode at the input, cathode at the protected side). It conducts briefly at
  startup, raising the source above ground. With the gate held at ground,
  the gate-to-source voltage (`VGS = VG - VS`) becomes negative and turns
  Q7 on. The channel then carries the load current with a drop of about
  `I * RDS(on)` rather than a diode drop. With JP2 bridged, `Vout` is close
  to `Vin`, minus the drops across F1 and Q7.
* **Reversed polarity:** `Vin` and Q7's drain are negative relative to
  `GND`. If the load is unpowered and discharged, the source stays near
  ground, `VGS` stays near zero, and Q7 remains off. The body diode is
  reverse-biased, so it blocks the reversed input apart from leakage.

Limitations
-----------

* **Voltage and transients:** With Q7 on, `VGS` is roughly the negative of the
  input voltage. R13 does not clamp it. The IRLML6402 has absolute maximum
  ratings of +/-12 V gate-to-source and 20 V drain-to-source in the blocking
  direction. These are stress limits, not operating targets. Do not use this
  circuit as-is on a nominal 12 V supply. It does not regulate the voltage or
  protect against overvoltage, hot-plug spikes, or other surges.
* **Low input voltage:** The gate needs enough drive to turn Q7 on at the
  intended load, including when startup current initially flows through the
  body diode. At a junction temperature of 25 C, the datasheet specifies
  `RDS(on)` of at most 65 mOhm at `VGS = -4.5 V`, versus 135 mOhm at
  `VGS = -2.5 V`. The gate threshold only marks the start of conduction;
  it is not a guarantee of low resistance.
* **Current and heating:** Q7 dissipates about `I^2 * RDS(on)`. For example,
  at 1 A and 65 mOhm, Q7 alone drops about 65 mV and dissipates 65 mW.
  Check temperature rise on the actual PCB: Q7's resistance increases with
  temperature, and the fuse adds its own voltage drop. F1 heats up and
  increases its resistance during sustained overcurrent; it does not open
  instantly or control inrush.
  Select F1 for the supply voltage, available fault current, and required
  hold current and trip time at the intended operating temperature.
* **No reverse-current blocking:** The on-state channel conducts in both
  directions. A charged output capacitor or another supply that holds the
  MOSFET's source high can keep Q7 on and backfeed the input when it falls or
  is reversed. Use a reverse-current-blocking circuit if the board can also
  be powered from elsewhere.

Before Reusing the Circuit
--------------------------

The Building Blocks netlist confirms Q7's orientation and the jumper
connections shown above. ERC on the unwired template flags `Vin` as
connected to only one pin and `GND` as undriven. Run ERC again in the
receiving project after wiring the supply and load. If the supply comes
through a passive connector, use `PWR_FLAG` on the verified supply nets as
needed to tell ERC which nets are driven.

KiCad 10.0.9 also reports that the embedded JP1 and JP2 symbols differ from
the installed `Jumper:SolderJumper_2_Open` symbol. Review the library update
before layout and recheck that JP1 bridges Q7 and that JP2 is in series with
`Vout`.

Verify the MOSFET pinout and body diode direction in both the schematic and
PCB. The checked-in [Compass v0](../../circuits/compassv0/compassv0.kicad_pcb),
[Compass v1](../../circuits/compassv1/compassv1.kicad_pcb), and
[World Clock v1](../../circuits/worldclockv1/worldclockv1.kicad_pcb) boards
connect their MOSFET's **source** to the fused input, unlike this sheet.
With drain and source swapped, the body diode can conduct into a reversed
supply even when the MOSFET is off. Do not rely on those layouts for
reverse-polarity protection.

For a bench check, leave JP1 open and JP2 bridged. Disconnect other power and
signal connections that could backfeed the board. With a current-limited 5 V
supply, check that `Vout` at TP2 is close to `Vin` under the intended load.
Power off and discharge the board before testing reversed polarity. With the
reversed supply applied, TP2 should not track the negative input voltage and
there should be no sustained load current.

References
----------

* [TI SLVA139, *Reverse Current/Battery Protection Circuits*](../papers/slva139.pdf):
  A possible origin of this circuit; the repository history does not record
  its source. Figure 3 shows the same high-side P-channel MOSFET, with the
  body diode in the direction of normal current flow and the gate taken low.
  The note compares the MOSFET's `rDS(on) x ILOAD` drop with a series diode and
  lists the IRLML6401, a close relative of the IRLML6402 used here. It does
  not cover the gate resistor value, the fuse, or the current-measurement
  jumpers.