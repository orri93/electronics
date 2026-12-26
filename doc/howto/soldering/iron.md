# Soldering with an iron

This guide is for the [YIHUA 926 III soldering station][iron]: a 60 W iron
with a 90&ndash;480 &deg;C (194&ndash;896 &deg;F) setting, a single control
knob, auto sleep, and temperature calibration. Use it for through-hole parts,
wires, connectors, touch-ups after reflow, and hand-soldering SMD parts. For
whole SMD boards, see the [hot plate](./hotplate.md) and
[hot air](./hotair.md) guides.

## Quick steps

### Through-hole joint

1. Set the iron to **330 &deg;C** for 60/40 solder, with a chisel tip.
2. Wipe the tip on the brass sponge and add a little fresh solder.
3. Touch the tip to **both** the pad and the lead for 1&ndash;2 s.
4. Feed solder into the joint (opposite the tip, not onto the tip) until it
   flows around the lead and fills the hole.
5. Remove the solder wire first, then the iron. Total time: about 2&ndash;4 s.
6. Don't move the part while the joint cools. Trim the lead.

### SMD resistor or capacitor (0805/0603)

1. Put a small amount of solder on **one** pad.
2. Hold the part with tweezers, melt that solder, and slide the part into
   place. Remove the iron and hold the part still until the solder sets.
3. Solder the other end normally.
4. Reflow the first end with a touch of fresh solder or flux.

### Remove solder (desoldering)

1. Add flux to the joint.
2. Lay the solder wick on the joint and press the tip on the wick.
3. When the solder wicks up, lift the wick and the iron together.
4. Cut off the used part of the wick. Clean the flux residue with isopropyl
   alcohol.

## Materials

| Item | Use | Notes |
|---|---|---|
| [YI LIN 60/40 rosin-core solder, 0.6 mm][solder-06] | SMD parts, fine pins | Tin-lead; melts at 183&ndash;190 &deg;C |
| [YI LIN 60/40 rosin-core solder, 0.8 mm][solder-08] | Through-hole parts, wires, connectors | Same alloy, more solder per second |
| Lead-free solder (included with the station) | Lead-free products and repairs | Melts at about 217&ndash;227 &deg;C; needs a hotter iron |
| [Rosin flux paste][flux-paste] | Drag soldering, rework, desoldering, tinning wires | Clean the residue with isopropyl alcohol |
| [Kester 186 liquid RMA flux][kester-186] | Wires and terminals | Residue is hard to clean off PCBs; prefer the paste flux on boards |
| No-clean solder wick ([1][wick-1], [2][wick-2]) | Removing solder, cleaning pads, fixing bridges | Pick a width close to the pad size |
| Solder sucker (included) | Clearing through-holes | Faster than wick for through-hole parts |
| [Weller brass tip cleaner][brass] | Cleaning the tip | Doesn't cool the tip like a wet sponge |

Kester says 186 residue is non-corrosive and can often be left on, but if you
remove it, use a flux remover rather than isopropyl alcohol alone.

Don't mix leaded and lead-free solder on the same board unless you have to
(for example, in a repair). Use separate tips for leaded and lead-free solder
if you use both.

## Set up the bench

- Work with [local fume extraction][fume-extraction] and safety glasses. Flux
  fumes irritate the airways, and wire ends can flick solder when trimmed.
- 60/40 solder contains lead. Don't eat or drink at the bench, and wash your
  hands with soap and water after soldering.
- Always return the iron to its stand. Never leave it on the bench or on the
  cable. Keep the cable away from the tip and the hot air nozzle.
- Hold the board in the helping hands or a PCB holder so you have both hands
  free.
- Use ESD precautions (wrist strap or mat) when handling ICs.
- Disconnect power and remove batteries from the board before soldering.

## Use the station

- **Temperature:** turn the knob to set the temperature. The display briefly
  shows the setting, then the actual tip temperature.
- **&deg;C / &deg;F:** the station can display either. This guide uses &deg;C.
- **Sleep mode:** press and hold the knob, then turn it to choose 5, 10, or
  30 minutes (or off). The iron cools to a standby temperature after that time
  without use, which extends tip life. Pick it up and it heats again.
- **Calibration:** the station can be calibrated with a tip thermometer. Only
  calibrate with a proper tip thermometer; don't use calibration to make the
  iron "hotter".
- **Switching off:** clean the tip, coat it with fresh solder, then switch off.
  The solder protects the tip from oxidizing.

## Temperature and tips

Follow the YIHUA rule of thumb: **liquidus + about 150 &deg;C**. That is
about 50 &deg;C above melting for good flow, plus about 100 &deg;C of reserve
so the tip doesn't cool too much when it touches the joint.

| Solder | Melts at | Iron temperature (start) | Range |
|---|---:|---:|---:|
| **60/40 (your solder)** | 183&ndash;190 &deg;C | **330 &deg;C** | 300&ndash;350 &deg;C |
| Sn63/Pb37 | 183 &deg;C | **320 &deg;C** | 300&ndash;350 &deg;C |
| Lead-free (SAC305 or included solder) | 217&ndash;227 &deg;C | **360 &deg;C** | 340&ndash;380 &deg;C |
| Sn42/Bi low-temp | 138 &deg;C | **280 &deg;C** | 250&ndash;300 &deg;C |

- **Big joints** (ground planes, large connectors, thick wires): use a larger
  tip first, then raise the temperature by 20&ndash;30 &deg;C. A larger tip
  carries more heat than a hotter small tip.
- **Small SMD parts:** use the lowest temperature that lets the joint form in
  about 2&ndash;3 s.
- Avoid going above about 400 &deg;C. It burns the flux before it can work,
  oxidizes the tip quickly, and can lift pads.

Tip choice:

| Tip | Use |
|---|---|
| Chisel (screwdriver), 1.6&ndash;3.2 mm | Most work: through-hole parts, wires, larger SMD parts, drag soldering |
| Bevel (hoof, C type) | Drag soldering IC pins, bridges; holds a small pool of solder |
| Conical (pointed) | Very small pads, tight spaces. Transfers less heat than it looks. |
| Knife | Long rows of pins, cutting bridges |

### Tip care

- Keep the tip **tinned** (coated with a thin layer of shiny solder) at all
  times. A black, dry tip won't wet and won't transfer heat.
- Wipe the tip in the brass cleaner before each joint, then add a little
  solder.
- If the tip turns black: lower the temperature, wipe it in the brass cleaner,
  and apply fresh rosin-core solder or flux until it wets again. A tip tinner
  helps for badly oxidized tips.
- Never file or sand the tip. That removes the plating and ruins it.
- Don't use the tip to pry, scrape, or press hard.

## Solder through-hole parts

1. Insert the part, check its orientation, and bend the leads slightly
   outward on the underside to hold it.
2. Heat the pad and lead together. The heat must go into both.
3. Feed solder onto the pad and lead, not onto the tip. Solder flows toward
   the heat. A good joint is shiny (60/40), concave like a small volcano, and
   wets both the pad and the lead.
4. Remove the solder first, then the iron. Don't move the part while it cools.
5. Trim the leads just above the joint with flush cutters, pointing the leads
   away from you.

## Solder SMD parts by hand

### Two-terminal parts (resistors, capacitors, diodes)

Tack one end as in the quick steps, then solder the other end, then go back
to the first end. Use the 0.6 mm solder and a small chisel tip. 0805 and 0603
are comfortable by hand; 0402 is possible with practice and magnification.

### ICs with pins (SOIC, TSSOP, QFP)

1. Align the IC on its pads. Check pin 1.
2. Tack two **opposite corner** pins. Recheck alignment under magnification.
   If it's off, remelt one tack and adjust.
3. **Drag soldering:** add flux paste along all pins. Load a little solder on
   a chisel or bevel tip and slowly drag it along the pins. The flux and the
   solder mask spread the solder onto each pin.
4. Remove bridges with flux and a clean tip or with solder wick.
5. Clean the flux residue with isopropyl alcohol and inspect under
   magnification.

QFN, BGA, and parts with a thermal pad under the body can't be soldered
reliably with an iron. Use the [hot plate](./hotplate.md) or
[hot air](./hotair.md).

## Wires and connectors

1. Strip the insulation to the length of the solder cup or pad.
2. **Tin the wire:** twist the strands, add flux, heat the wire, and let
   solder flow into the strands. Don't let it wick far under the insulation.
3. Tin the pad or solder cup.
4. Hold the wire in place, heat both together, and let the solder merge.
5. Slide heat-shrink tubing on **before** soldering, and shrink it after the
   joint has cooled.

## Desoldering

- **Solder wick:** add flux, press the wick flat onto the joint with the tip,
  and wait for the solder to flow into it. Lift the wick and iron together;
  never pull wick that is stuck to the pad.
- **Solder sucker:** cock it, melt the joint, place the nozzle on the joint,
  remove the iron, and press the button. Repeat if needed, then clean up with
  wick.
- **Removing through-hole parts:** clear each hole, then wiggle the lead free.
  If the solder doesn't come out, add fresh solder first; it helps the old
  solder melt and flow.
- **Removing SMD parts:** small two-terminal parts can be removed by heating
  both ends with a large tip or two irons. For ICs, use the [hot air
  station](./hotair.md#remove-a-part).
- **Lead-free joints:** add some 60/40 solder to the old joint first. The mix
  melts at a lower temperature and removes more easily.

## Components to avoid or protect

See the [list in the hot plate guide](./hotplate.md#components-to-avoid-or-protect)
for what the datasheets say about heat. For the iron:

- **Never solder directly to a battery cell.** Use cells with solder tabs or
  holders, and solder the holder before fitting the cell.
- **Heat-sensitive parts** (LEDs, plastic connectors, switches, electrolytic
  capacitors, sensors): use the lowest working temperature and short contact
  (about 3 s). If a joint needs more time, let it cool and come back.
- **Plastic connectors and switches:** solder one pin, check the part is
  seated, then solder the rest. Don't heat the same pin repeatedly; plastic
  softens and pins shift.
- **Small pads and SMD parts:** too much heat or pressure lifts the pads. Use
  flux and the right tip instead of more heat.

## Inspect and troubleshoot

Clean flux residue with isopropyl alcohol and a brush. Inspect under
magnification and check for shorts between power and ground with the PCB
unpowered.

| Problem | Likely cause | Fix |
|---|---|---|
| Solder balls up and doesn't stick | Pad or lead not heated, oxidized surface | Heat both pad and lead; add flux |
| Dull, grainy joint (60/40) | Moved while cooling, or overheated | Add flux and reflow; hold still while it cools |
| Cold joint (lumpy, cracked around the lead) | Too little heat | Larger tip or higher temperature; reflow with flux |
| Too much solder (bulging joint) | Fed too long | Remove excess with wick |
| Bridge between pins | Too much solder | Add flux and drag the tip away, or use wick |
| Lifted pad or trace | Too much heat, pressure, or prying | Lower the temperature; repair with a wire |
| Tip won't wet | Oxidized tip | Clean and retin; lower the temperature |
| Brown, burnt flux | Too hot or too slow | Lower the temperature; work faster |

[iron]: https://www.amazon.com/dp/B082F1WKP9
[solder-06]: https://www.amazon.com/dp/B08RHMPJW3
[solder-08]: https://www.amazon.com/dp/B08RHWJVDP
[flux-paste]: https://www.amazon.com/dp/B08MVXW4RY
[kester-186]: https://www.amazon.com/dp/B01MR49JY1
[wick-1]: https://www.amazon.com/dp/B094GZ6CPZ
[wick-2]: https://www.amazon.com/dp/B0962XQ4HH
[brass]: https://www.amazon.com/dp/B08FQBS97L
[fume-extraction]: https://www.hse.gov.uk/pubns/indg249.htm
