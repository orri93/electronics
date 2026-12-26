# SMD soldering and rework with a hot air station

This guide is for the [LRT 8858 hot air rework station][hot-air]: a brushless
hot air gun with a 100&ndash;480 &deg;C setting, adjustable airflow, and
automatic cooldown when the handle is in its cradle. Use it to solder a few
parts on a new PCB and to remove or replace parts during repair. For whole
boards, the [hot plate](./hotplate.md) gives more even heating; the two can
be [combined](./hotplate.md#combine-the-hot-plate-with-a-hot-air-gun).

**The display shows the air temperature at the heater, not at the joint.** The
air cools quickly with distance, and the setting needed depends on the nozzle,
airflow, board, and part. Treat every number below as a starting point and
watch the solder.

## Quick steps

### New PCB (solder paste)

Example for the Sn62.8/Pb36.8/Ag0.4 paste (183 &deg;C) from the
[hot plate guide](./hotplate.md#reference-temperatures-and-times).

1. Let the paste warm up sealed (about 4 h from the fridge, 12 h from the freezer).
2. Clean the pads, apply a small amount of paste, and place the parts.
   Check orientation.
3. Set **320 &deg;C** and **low airflow**, with a nozzle a little larger than
   the part.
4. Preheat the area: circle the nozzle 5&ndash;8 cm above the board for
   about 30&ndash;60 s, until the flux stops bubbling.
5. Move to 1&ndash;2 cm above the part and keep circling until every joint
   melts, turns shiny, and the part settles. Then continue for 2&ndash;5 s.
6. Lift the nozzle away. Let the joint cool without touching it.
7. Inspect for bridges and shorts before powering the board.

### Repair (remove and replace a part)

1. Disconnect power and remove batteries. Shield nearby plastic parts with
   Kapton tape or aluminum foil.
2. Add flux around the part's joints.
3. Preheat the area as above, then heat the part evenly at about
   **330&ndash;350 &deg;C** for leaded boards or **350&ndash;380 &deg;C** for
   lead-free boards.
4. When all the solder has melted, lift the part straight up with tweezers.
   **Don't pry**; if it resists, keep heating.
5. Clean the pads with flux and solder wick, then with isopropyl alcohol.
6. Apply fresh paste, place the new part, and solder it as for a new PCB.
7. Inspect for bridges and shorts before powering the board.

## Components to avoid or protect

The full list is in the [hot plate guide](./hotplate.md#components-to-avoid-or-protect).
In short: **never heat batteries or coin cells**. Fit through-hole and
plastic-bodied parts (connectors, switches, headers, buzzers) and parts that
aren't reflow-rated with an iron afterward, and bake moisture-sensitive ICs
that have been out of their bag too long.

Hot air adds these risks:

- **Nearby parts get heated too.** The airflow spreads beyond the nozzle and
  can melt plastic connectors, bulge electrolytic capacitors, or discolor LED
  lenses next to the part you're working on. Shield them with Kapton tape or
  aluminum foil.
- **Don't blow into openings.** Never point the nozzle at the port of a MEMS
  microphone or the opening of a humidity or pressure sensor. Heat the board
  around the part instead, or use the hot plate.
- **Small parts move.** Wet paste and 0402 parts blow away easily, and nearby
  small parts can move when their joints remelt.
- **Repair cycles add up.** Each removal and refit is another heat cycle for
  the board and nearby parts. Replace a removed part with a new one instead of
  reusing it.

## Set up the bench

- Follow the [bench setup](./hotplate.md#set-up-the-bench) from the hot plate
  guide: a stable surface, grounded outlet, safety glasses, and fume
  extraction.
- Keep the handle in its cradle when you're not using it. Never point the
  nozzle at people, cables, or the station's own hose, and keep flammables
  out of the airflow.
- Change nozzles only when cold, or use pliers. Nozzles stay hot after the
  air turns off.
- Hold the board in a PCB holder or with heat-resistant tape so the airflow
  can't move it.
- Have tweezers, flux (paste or gel), solder wick, Kapton tape or aluminum
  foil, isopropyl alcohol, magnification, and a multimeter. A soldering iron
  helps with cleaning pads and fixing bridges.
- Use ESD precautions (wrist strap or mat) when handling ICs.

## Use the station

- **Temperature:** set it with the temperature buttons. Allow a few seconds for
  the air temperature to settle after a change.
- **Airflow:** start low. Small parts and wet paste are easily blown away. Raise
  airflow only when heating a larger area, such as a big IC or a part on a
  large copper plane.
- **Nozzle:** pick one slightly larger than the part. The same setting gives a
  different joint temperature with each nozzle.
- **Cooldown:** put the handle in the cradle when done. The station stops
  heating and the fan runs until the heater has cooled. Don't unplug it or
  switch off the mains while it is still cooling.
- **Calibration:** pressing both temperature buttons together enters
  calibration mode. Don't change calibration to make the gun "hotter"; raise
  the setting or preheat instead.

## Starting settings

These are rough first-try settings for small SMD parts with a 5&ndash;10 mm
nozzle held 1&ndash;2 cm above the part. Larger parts, large copper planes,
and thick boards need more heat or bottom preheat from the hot plate.

| Solder | Melts at | Air temperature (first try) | Typical range | Airflow |
|---|---:|---:|---:|---|
| **Your paste** Sn62.8/Pb36.8/Ag0.4 | 183 &deg;C | **320 &deg;C** | 300&ndash;350 &deg;C | Low |
| Sn63/Pb37 | 183 &deg;C | **320 &deg;C** | 300&ndash;350 &deg;C | Low |
| SAC305 lead-free | 217 &deg;C | **360 &deg;C** | 340&ndash;400 &deg;C | Low to medium |
| Sn42/Bi57.6/Ag0.4 low-temp | 138 &deg;C | **260 &deg;C** | 240&ndash;290 &deg;C | Low |

Adjust in this order:

1. **The solder doesn't melt within about 30&ndash;60 s:** move the nozzle
   closer, use a larger nozzle, or preheat from below with the hot plate.
   Then raise the temperature by 10&ndash;20 &deg;C.
2. **Parts move or blow away:** lower the airflow first, then hold the nozzle
   farther away while preheating.
3. **The board browns, the solder mask blisters, or plastic deforms:** stop.
   Lower the temperature and add bottom preheat instead of more air.

Don't use the station's maximum (480 &deg;C) for normal SMD work. Very hot air
damages parts and the PCB before the joint heats evenly.

## Solder a new PCB

1. **Apply paste.** Use less than for a stencil: a small dot covering about
   half of each pad, or a thin line across fine-pitch pins. Too much paste
   causes bridges and solder balls. For stencils and paste handling, see the
   [hot plate guide](./hotplate.md#paste-place-reflow-and-inspect).
2. **Place parts.** Press each one lightly into the paste. Check pin 1 and
   polarity.
3. **Preheat.** Circle the nozzle 5&ndash;8 cm above the area for about
   30&ndash;60 s. This evaporates the solvents and activates the flux. Heating
   wet paste directly makes it spatter and can blow parts away.
4. **Reflow.** Move to 1&ndash;2 cm and keep the nozzle moving evenly over the
   part. The paste turns from dull gray to shiny, and the part pulls itself
   into place. Continue for 2&ndash;5 s after all joints have melted, then stop.
5. **Work one area at a time.** Hot air remelts nearby joints, so finish an
   area and avoid returning to it. Solder ICs and larger parts before the
   small passives around them, which are easier to fix if they move.
6. **Large or thermal-pad parts.** QFNs, power parts, and parts on large copper
   planes need more heat than air alone can provide. Preheat the board with
   the [hot plate](./hotplate.md#combine-the-hot-plate-with-a-hot-air-gun), or
   use the hot plate for the whole board.

## Repair work

### Remove a part

1. Disconnect power, remove batteries, and photograph the area so you know
   the part orientation.
2. Shield nearby plastic connectors, electrolytic capacitors, and other
   heat-sensitive parts with Kapton tape or foil.
3. Add flux to the joints. Fresh flux helps old or oxidized solder melt evenly.
4. Preheat the area from 5&ndash;8 cm, then heat the part evenly from 1&ndash;2
   cm. Use the repair settings from the quick steps.
5. When all joints have melted, lift the part straight up with tweezers. Touch
   it gently first; if it doesn't move freely, keep heating. **Never pry or
   pull**; that tears the pads off.
6. Let the board cool before cleaning.

Factory boards often use lead-free solder (217 &deg;C or higher), which needs
more heat than your leaded paste. Adding leaded solder to the old joints first
lowers their melting point and makes removal easier.

### Clean the pads

1. Add flux, then use solder wick with the soldering iron to remove the old
   solder. Don't scrub; let the wick do the work.
2. Clean the flux residue with isopropyl alcohol.
3. Check the pads for damage before fitting the new part.

### Fit the replacement

Apply fresh paste (or tin the pads lightly and add flux), place the new part,
and reflow it as for a new PCB. For fine-pitch ICs, check alignment under
magnification before heating. Molten solder pulls a nearly aligned part into
place, but it can't fix a part that is a whole pin off.

Mixing leaded paste with lead-free joints is common in hobby repair and
usually works, but the joint becomes a mixed alloy. For products that must be
lead-free, use lead-free solder for the repair.

## Inspect and troubleshoot

After soldering, inspect under magnification and check for shorts between
power and ground with the PCB unpowered.

| Problem | Likely cause | Fix |
|---|---|---|
| Part blown away or shifted | Too much airflow, no preheat | Lower airflow; preheat from farther away |
| Tombstoning (part stands up) | One pad heated first, uneven paste | Heat both ends evenly; use equal paste on each pad |
| Solder balls | Too much paste, no preheat | Use less paste; preheat until the flux stops bubbling |
| Bridges between pins | Too much paste | Add flux and drag with the soldering iron, or use wick |
| Dull, grainy joint | Not hot enough or not long enough, flux used up | Add flux and reflow briefly |
| Brown board or lifted pads | Too hot, too long, or prying | Lower the temperature, add bottom preheat, never pry |
| QFN or thermal pad won't solder | Too little heat | Preheat with the hot plate |

[hot-air]: https://www.amazon.com/dp/B09VZ9HB37
