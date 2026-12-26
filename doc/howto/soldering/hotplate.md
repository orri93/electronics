# SMD PCB soldering with a hot plate

This guide is for the [Soiiw 110 V, 850 W hot plate][hot-plate] with a 200 x 200 mm
heating surface. Use it for small PCBs with reflow-rated components on top and a
flat, unpopulated underside. Disconnect all power and remove batteries before
heating. Do not use this procedure on assembled devices.

**Measure temperature at the PCB.** The controller controls the heater, not the
solder joints. Its display and the temperatures in the product photos are not a
reflow recipe.

## Quick steps

Example for the Sn62.8/Pb36.8/Ag0.4 paste (183 &deg;C). Other pastes use the
values in the [setpoint table](#rough-starting-setpoints-first-trial-only).
These assume you have already run a [profile trial](#run-a-profile-trial).

1. Let the paste warm up sealed (about 4 h from the fridge, 12 h from the freezer).
2. Clean the pads, apply paste, and place the parts. Check orientation.
3. Turn on fume extraction. Attach the thermocouple to a pad.
4. With the plate **cool** (below about 50 &deg;C), center the board on it and
   set SV to **155 &deg;C**.
5. When the PCB reaches about 140 &deg;C, hold for about 45 s.
6. Set SV to **230 &deg;C**. Start the timer when the joint passes 183 &deg;C.
7. Lift the board level with tongs about **40 s** after it passes 183 &deg;C
   (peak about 210&ndash;220 &deg;C). Let it cool undisturbed.
8. Set SV back down or switch the plate off. Inspect for bridges and shorts
   before powering the board.

### Cool plate or preheated plate?

Put the board on a **cool** plate and heat them together. This gives a gentle,
predictable ramp (about 1 &deg;C/s) that suits paste datasheets. Starting every
run from the same plate temperature makes the timings repeatable.

You can instead preheat the plate to the **soak** setpoint (for example,
155 &deg;C) and then place the board. It's faster, but a small board then heats
much faster than 1&ndash;2 &deg;C/s, which can make the paste spatter or
move parts. Measure the ramp with a thermocouple before relying on it. **Never**
place a board on a plate that is already at the reflow setpoint.

For several boards in a row, let the plate cool to the same start temperature
each time, or profile the preheated-plate start separately.

### Why not heat as fast as possible?

It's tempting to heat quickly to protect sensitive parts, but the recommended
practice is a **controlled ramp plus a short time at peak**:

- Components are rated for a **peak temperature, time near peak, and maximum
  ramp**, not for "as fast as possible". The [J-STD-020 profile limits][jstd020]
  used by part makers allow up to **3 &deg;C/s** heating and **6 min** (tin-lead)
  or **8 min** (lead-free) from 25 &deg;C to peak. A cool-plate start of about
  5 min is within that.
- Sudden heating creates large temperature differences inside parts. [Murata
  says to preheat ceramic capacitors][murata-mlcc] to avoid cracks; it also
  reduces tombstoning and misplaced chips.
- Paste makers recommend about **1&ndash;1.5 &deg;C/s** (the
  [Indium profile guide][indium-profile]) or 0.8&ndash;1.2 &deg;C/s for
  ALPHA OM-5100. Faster ramps make the flux solvents boil, which spatters
  solder balls. Much slower ramps exhaust the flux and oxidize the powder.

So to protect heat-sensitive parts, limit the **peak** and the **time above
the melting point** (lift on time, don't hold), rather than rushing the
preheat. If the cool-plate start takes longer than the limit for your alloy to
reach peak (6 min for tin-lead such as your paste, 8 min for lead-free), start
the plate at about 100 &deg;C instead of room temperature and recheck the ramp.
Also check the paste data sheet, which may set a shorter total time. Parts that
can't tolerate the paste's reflow peak at all (some connectors, LEDs, or
batteries) should be hand-soldered afterward.

## Components to avoid or protect

Before heating, check each part's data sheet for a **soldering** or
**reflow** section. Look for the maximum peak temperature, the number of
reflow cycles allowed (often 3), the moisture sensitivity level (MSL), and
notes such as "hand soldering only" or "not suitable for reflow".

**Never heat these with the hot plate or hot air:**

- **Batteries and coin cells**, including cells in holders. They can vent,
  catch fire, or explode. Fit them after soldering.
- **Parts the data sheet doesn't allow to be reflowed**, such as many
  displays, LCD/OLED modules with flex cables, and camera modules.

**Solder these by hand with an iron after reflow,** unless the data sheet
gives a reflow profile that your profile stays within:

- **Through-hole parts**, which are made for wave or hand soldering.
- **Plastic-bodied parts**: many connectors, pin headers, tactile switches,
  slide switches, coin-cell holders, SD card sockets, and FFC/FPC connectors.
  Their plastic can melt, warp, or blister. "High-temperature" parts made of
  LCP or nylon 4T/9T are usually reflow-rated.
- **Electrolytic capacitors and supercapacitors.** SMD aluminum electrolytics
  are often reflow-rated, but with a lower peak and fewer cycles. Too much heat
  makes them bulge or leak.
- **Buzzers, speakers, relays, and trimmer potentiometers.**
- **Some crystals and oscillators**; check the peak limit.

**Handle these with extra care:**

- **Moisture-sensitive ICs (MSL 2 and higher).** Moisture absorbed from the air
  can turn to steam during reflow and crack the package ("popcorning"). If a
  part has been out of its sealed bag longer than its MSL floor life, bake it
  as described in its data sheet before soldering.
- **Sensors with an opening**, such as MEMS microphones and humidity or pressure
  sensors (for example, BME280). Keep flux and paste out of the opening and
  don't wash them afterward. Some humidity sensors need reconditioning after
  soldering; see the data sheet.
- **LEDs and optical parts** (photodiodes, IR receivers, light sensors). Their
  clear or silicone lenses discolor or crack when overheated. Use the lowest
  peak and the shortest time that solders the joints.
- **BGAs and large QFNs.** They need an even, measured profile and can't be
  inspected visually. Use the hot plate profile rather than hot air alone.
- **Parts that have already been reflowed.** Count every reflow and rework
  cycle against the part's limit.
- **Parts on the underside of the board.** These sit directly on the plate.
  Solder one side at a time and fit underside parts by hand or with hot air
  and a board holder.

## Set up the bench

- Put the plate on a stable, noncombustible surface. Leave the vents clear, keep
  cables and flammables away from the heater, and set a flat, heat-safe cooling
  surface within reach.
- Check the unit's nameplate against the outlet voltage and use a grounded wall
  outlet. Do not use the plate if the cord or plug is damaged, and never defeat
  the ground. Keep the power switch accessible and stay with the plate while it
  heats.
- Wear safety glasses and use [local fume extraction][fume-extraction] to capture
  flux fumes at the board without blowing air across it. Keep food and drink off
  the bench and wash your hands with soap and water after handling solder paste,
  especially leaded paste.
- Have solder paste and a stencil or dispensing syringe, placement tweezers,
  heat-resistant PCB tongs, a fine-bead K-type thermocouple and readout
  rated for reflow temperatures, a timer, magnification, and a multimeter.

## Read the controller

| Label | Meaning |
|---|---|
| **PV** (upper display) | Temperature reported by the plate's internal sensor. |
| **SV** (lower display) | Heater setpoint in degrees Celsius. |
| **SET**, **Left**, **Down**, **Up** | Set/confirm, select a digit, and adjust the value while editing. |
| **I / O** rocker | Power on / off. The plate stays hot after power-off. |

Use the setpoint procedure in the manual supplied with your unit. On power-up,
check both PV and SV with the plate empty; don't assume the previous setting was
cleared. Confirm the new SV before loading a board. Don't change calibration or
other controller parameters to set a reflow temperature.

## Choose and verify a reflow profile

Find the technical data sheet for the **exact solder paste**. Note its heating
rate, soak (if specified), peak, time above liquidus (TAL), and cooling limits.
TAL is measured from when the joint crosses the paste's specified threshold on
the way up until it drops back below it on the way down. Also check the reflow
limits for the PCB and the hottest or most heat-sensitive parts; the profile
must meet both the paste requirements and the assembly limits.

### Reference temperatures and times

The peak and TAL columns describe the **solder joint**, not the hot plate.
They are excerpts from specific paste profiles, not substitutes for the full
heating and cooling curves.

| Paste or alloy | TAL threshold | Joint peak | Time above threshold |
|---|---:|---:|---:|
| [Your Amazon paste][purchased-paste], Sn62.8/Pb36.8/Ag0.4 (leaded) | 183 &deg;C (listed melting point) | Not verified | Not verified |
| [ALPHA OM-5100][om5100], same Sn62.8/Pb36.8/Ag0.4 alloy | 183 &deg;C | 210&ndash;220 &deg;C | 30&ndash;90 s |
| [ALPHA OM-5100][om5100], Sn63/Pb37 (common tin-lead) | 183 &deg;C | 210&ndash;220 &deg;C | 30&ndash;90 s |
| [AIM NC512][sac305], SAC305 (common lead-free), short profile | 217 &deg;C | 230&ndash;245 &deg;C | 45&ndash;60 s |
| [ALPHA CVP-520][cvp520], Sn42/Bi57.6/Ag0.4 (low-temperature lead-free) | 138 &deg;C | 155&ndash;180 &deg;C | 30&ndash;90 s |

The Amazon listing gives an alloy and melting point, but I couldn't verify a
technical data sheet with a reflow profile for that exact product. The OM-5100
row shows what a documented paste with the same alloy uses. The flux can differ,
so ask the seller for the exact paste profile before using it on a project board.
Don't mix low-temperature bismuth paste with leaded solder or lead-bearing
finishes unless the materials are specified to be compatible.

### Rough starting setpoints (first trial only)

These are rough estimates for the first thermocouple trial, not a tested recipe.
Use a two-stage heating sequence: preheat/soak, then reflow. They are based on
these assumptions:

- **Board:** a small bare FR4 board, about 1.6 mm thick and no larger than about
  100 x 100 mm, with small SMD parts, placed on a cool plate.
- **Plate-to-joint offset (`dT`):** about **15 &deg;C** (somewhere in the
  10&ndash;25 &deg;C range) between the SV and a top-side pad at steady state.
  Thick boards, large copper planes, or poor plate contact increase it.
- **Plate heating rate (`r`):** about **1 &deg;C/s**. Measure your own plate's
  heating rate once with no board: change SV from 150 &deg;C to 220 &deg;C and
  time how long PV takes to reach the new setpoint. `r = 70 / seconds`.

Calculation:

- `soak SV = soak target + dT`
- `reflow SV = target joint peak + dT`. This is the main estimate; refine it
  after the first trial using the formula below.
- `time from reflow-SV change to peak ~= (reflow SV - soak SV) / r + board lag`,
  with a board lag of roughly 20&ndash;40 s
- `lift time after the joint crosses the TAL threshold ~= target TAL - tail`,
  where the tail is the time the joint stays above the TAL threshold after
  lifting (start with 10&ndash;15 s).
- `total time on plate ~= heat to soak + soak + time from reflow-SV change to
  peak`. It's typically about 4&ndash;7 min when `r` = 1 &deg;C/s.

| Paste | Soak SV / hold | Reflow SV (first try) | Don't exceed SV | Lift the board |
|---|---|---:|---:|---|
| **Your paste** Sn62.8/Pb36.8/Ag0.4 (183 &deg;C) | 155 &deg;C; hold 30&ndash;60 s after the PCB reaches ~140 &deg;C | **230 &deg;C** | 235 &deg;C | ~35&ndash;45 s after the joint passes 183 &deg;C (aim for ~50 s TAL) |
| Sn63/Pb37 (183 &deg;C) | 155 &deg;C; hold 30&ndash;60 s | **230 &deg;C** | 235 &deg;C | Same as above |
| SAC305 lead-free (217 &deg;C) | 175 &deg;C; hold 45&ndash;75 s after the PCB reaches ~150 &deg;C | **255 &deg;C** | 260 &deg;C | ~35&ndash;45 s after the joint passes 217 &deg;C (aim for 45&ndash;60 s TAL) |
| Sn42/Bi57.6/Ag0.4 low-temp (138 &deg;C) | 125 &deg;C; hold 45&ndash;60 s after the PCB reaches ~110 &deg;C | **180 &deg;C** | 195 &deg;C | ~30&ndash;40 s after the joint passes 138 &deg;C (aim for ~45 s TAL) |

Example for your paste with the default assumptions: put the board on the cool
plate and set SV to **155 &deg;C**. The PCB reaches ~140 &deg;C after about
2&ndash;3 min. Hold for ~45 s, then set SV to **230 &deg;C**. The plate needs
about 75 s to climb, plus 20&ndash;40 s of board lag, so expect the joint to
pass 183 &deg;C after roughly 1&ndash;1.5 min and peak near 215 &deg;C. Lift the
board about 40 s after it passes 183 &deg;C. The whole cycle takes about
5 min. If the thermocouple shows a different peak or TAL, correct SV and lift
time with the next section instead of extending the hold.

The "Don't exceed SV" column is a cap for the first trials, based on the
paste's maximum peak plus `dT`. Also respect the lowest component limit.

### Refine the plate setting and lift time

Use the trial below to measure the difference between the **reflow-stage SV**
and the **peak joint temperature**, including any rise after lifting. For the
next trial on the same setup:

`next SV estimate = previous SV + (target joint peak - measured joint peak)`

For example, if an SV of 215 &deg;C gives a measured peak of 205 &deg;C, a target
of 215 &deg;C suggests trying an SV of about **225 &deg;C**. Use this only to
estimate a nearby setting on a trial board, not as a preset. Verify the next run;
the temperature difference changes with the board and heating sequence.

For timing, start counting when the joint crosses the threshold on the way up,
not when you put the board on the plate. If a repeatable trial stays above the
threshold for **15 s after lifting** and the target TAL is **50 s**, plan to
lift about **35 s after the upward crossing**, provided that also meets the peak
and other profile limits. Measure through cooling to confirm. TAL is not a hold
at peak, and neither time is the total time on the plate.

### Run a profile trial

1. Practice transferring a scrap PCB before working with heat. For the actual
   [profile trial][profiling], use a sacrificial board representative of the PCB
   and parts you plan to solder. A bare scrap board is useful for practice but
   won't reproduce the temperatures of a populated assembly.
2. Secure the thermocouple bead in firm contact with a top-side solder pad on
   the trial board, using reflow-rated attachment. Route its lead away from the
   heating surface. Measure both a likely cooler joint (for example, on a large
   copper plane) and a likely hotter joint or sensitive package, using multiple
   probes or repeat trials from the same starting conditions.
3. Center the trial board, component side up, on the cool plate for the first
   trial. Start with an SV near the paste profile's preheat or soak temperature,
   below liquidus. Raise SV for reflow based on the measured PCB temperature and
   elapsed time, not when PV reaches SV. Log PCB temperature against time, along
   with starting PV, board position, setpoints, and when you changed them. The
   board may continue to heat even after you lower SV or switch the heater off.
4. Transfer the board level with the PCB tongs to the cooling surface
   at the planned point. Continue measuring through cooldown; the transfer
   timing affects both peak temperature and TAL. If a probe loses contact or
   the temperature rises unexpectedly, switch off and move the board only if
   safe. Discard that trial.
5. Repeat on the trial assembly until the monitored locations meet the profile.
   Record the starting conditions, settings, and transfer point. If you can't
   hit the required profile without exceeding an assembly limit, use a
   controllable reflow oven instead of raising the setpoint or holding longer.

## Paste, place, reflow, and inspect

1. **Apply paste.** Start with clean, dry pads. Follow the paste maker's storage
   and handling instructions. Let cold paste warm up **sealed** at room
   temperature before opening: about 4 h from a refrigerator, or about 12 h
   from a freezer (roughly -18 &deg;C), per the [AIM NC257MD data
   sheet][nc257md]. Opening it cold condenses moisture into the paste, which
   causes solder balls and spatter. Don't warm it with heat. Many pastes are
   meant to be stored in a refrigerator at about 0&ndash;10 &deg;C, not frozen.
   Align the stencil over the pads, spread an even pass, and lift it
   straight up. For a syringe, dispense small, consistent deposits without
   joining adjacent pads. Clean and redo smears or bridged deposits before placing
   parts. In KiCad, use the [F.Paste layer][kicad-paste] for a top-side stencil.
2. **Place parts.** Seat each part lightly in the paste without squeezing it
   out. Check values, IC pin 1, diode orientation, and capacitor polarity.
   Leave batteries and any parts not rated for the profile off the board.
3. **Reflow.** Repeat the validated setup and heating sequence, monitoring PCB
   temperature, not just PV. Paste should coalesce and wet the pads and
   terminals. Don't poke parts or use joint shininess to decide when to stop.
   Lift the board level at the validated transfer point; let it cool undisturbed
   on the cooling surface. Don't quench it or blast it with a fan.
4. **Shut down and inspect.** Switch the heater off when done and keep the area
   clear until it is cool. Under magnification, look for bridges, solder balls,
   lifted ends, misalignment, and visible unwetted pads. Follow the paste
   maker's residue-cleaning instructions. With the PCB still unpowered, check
   for unexpected shorts between power rails and ground before first power-up.
   Visual checks cannot verify joints hidden under packages.

## Combine the hot plate with a hot air gun

Yes, you can use both at the same time. Use the hot plate as a **bottom
preheater** and the hot air gun to reflow one part or area from the top. This
helps with rework, a single added part, or pads on large copper planes that the
air alone can't heat. Prefer a rework station with adjustable airflow and
nozzles; a paint-stripping heat gun usually moves too much air for small parts.

1. Prepare the joint as usual: fresh paste, or flux plus the existing solder.
   Shield nearby plastic parts, connectors, and electrolytic capacitors with
   heat-resistant tape or foil.
2. Preheat the PCB **below the paste's melting point** so the rest of the
   board doesn't reflow. Measure it at the board, and keep it about 25&ndash;55
   &deg;C below the melting point. As a first try, use the soak SV from the
   table above: 155 &deg;C for your Sn62.8/Pb36.8/Ag0.4 paste. Wait until the
   PCB stops rising.
3. Start with low airflow and a gun temperature of about 300&ndash;330 &deg;C
   for tin-lead paste, 330&ndash;370 &deg;C for SAC305, or 250&ndash;280 &deg;C
   for Sn42/Bi. The display shows the air temperature at the gun, not the joint.
   Hold the nozzle a few centimeters above the part and keep it moving.
4. Stop as soon as all joints have reflowed and the part has settled. Keep the
   time short; you don't need the full TAL from a plate profile on a joint
   that already has preheat. Then switch off the air and let the board cool
   on the cooling surface.

Watch for these problems:

- **Parts blown away.** Small 0402/0603 parts and paste move easily. Reduce
  airflow and preheat longer instead of increasing airflow.
- **Hidden overheating.** Together, the plate and air can exceed component or
  PCB limits faster than either alone. Watch the thermocouple, and don't keep
  the gun on one spot.
- **Reflowing parts you didn't mean to.** If the preheat reaches the melting
  point, components elsewhere on the board can shift. Keep it below the paste's
  melting point and don't knock the board.
- **Underside parts.** Parts on the underside still sit on the plate, so use a
  raised preheater or a board holder instead of placing the board directly on
  the plate.

[hot-plate]: https://www.amazon.com/dp/B082H12PPT
[fume-extraction]: https://www.hse.gov.uk/pubns/indg249.htm
[purchased-paste]: https://www.amazon.com/dp/B0D4YRVBMG
[om5100]: https://www.macdermidalpha.com/sites/default/files/2025-05/ALPHA-OM-5100-SDP-TDS-GL-EN-03Aug2021.pdf
[sac305]: https://www.aimsolder.com/wp-content/uploads/legacy-files/nc512_sac305_solder_paste_tds.pdf
[nc257md]: https://www.aimsolder.com/wp-content/uploads/legacy-files/nc257md_sac305_solder_paste_rev_8_0.pdf
[cvp520]: https://www.macdermidalpha.com/sites/default/files/2025-11/ALPHA-CVP-520-SDP-TDS-GL-EN-21Oct2025.pdf
[profiling]: https://www.aimsolder.com/white-paper/reflow-profiling-in-soldering-and-pcb-assembly/
[jstd020]: https://www.nxp.com/docs/en/supporting-information/Reflow_Soldering_Profile.pdf
[murata-mlcc]: https://www.murata.com/support/faqs/capacitor/ceramiccapacitor/mnt/0004
[indium-profile]: https://www.indium.com/wp-content/uploads/2025/03/Best-Practices-Reflow-Profiling-for-Lead-Free-SMT-Assembly-TPT-98675-R1.pdf
[kicad-paste]: ../kicad/README.md#technical-layers-front--f-back--b