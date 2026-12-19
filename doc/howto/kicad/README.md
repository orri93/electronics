# KiCad – Reminders: custom libraries, hierarchical schematics, board outline, zones and layers

Install and upgrade steps are in [INSTALL.md](./INSTALL.md). This page is a memory aid for the things that are easy to forget. Menu names are for KiCad 10; check them in your version.

## 1. Custom libraries (symbols, footprints, 3D models)

### 1.1 Where everything lives

All custom items are kept in this repo (`C:\home\orri\electronics`) so they are version controlled and survive a KiCad upgrade or a new PC.

| Item | Location | Library nickname | Notes |
|------|----------|------------------|-------|
| Symbols | [symbols/gos.kicad_sym](../../../symbols/gos.kicad_sym) | `GOS` | One file holds many symbols. The other `*.kicad_sym` files in that folder (dated files, `BME280`, `DB102-BP`, ...) are single-part imports and are **not** in the library table, so move their symbols into `gos.kicad_sym` with the Symbol Editor (right-click ▸ *Import/Copy symbol*). `*.bak` is git-ignored. |
| Footprints | [footprints/gos.pretty](../../../footprints/gos.pretty) | `GOS` | A `.pretty` **folder** with one `.kicad_mod` per footprint. |
| Footprints | [footprints/sparkfun.pretty](../../../footprints/sparkfun.pretty) | `Sparkfun` | Imported SparkFun footprints. |
| 3D models | [3d/gos](../../../3d/gos) | – | STEP files (`.step`) linked from the footprints (`BME280.step`, `DB102-BP.step`, `3352T-1-102LF.step`). |

The links are made in the **global library tables** of the installed version: `%APPDATA%\kicad\10.0\sym-lib-table` and `fp-lib-table`. Edit them from *Preferences ▸ Manage Symbol Libraries / Manage Footprint Libraries* (the tab *Global Libraries*). The *Project Specific Libraries* tab edits the tables stored in the project folder.

Current global entries:

| Table | Nickname | Type | Path |
|-------|----------|------|------|
| Symbol | `GOS` | KiCad | `C:/home/orri/electronics/symbols/gos.kicad_sym` |
| Footprint | `GOS` | KiCad | `C:/home/orri/electronics/footprints/gos.pretty` |
| Footprint | `Sparkfun` | KiCad | `C:/home/orri/electronics/footprints/sparkfun.pretty` |

### 1.2 Add a new custom part (the full chain)

1. **3D model** – put the STEP file in `3d\gos\<Part>.step` (from the manufacturer; STEP is preferred, WRL is optional for colors).
2. **Footprint** – *Footprint Editor* ▸ select the library `GOS` ▸ *File ▸ New Footprint* (or copy a similar one: right-click ▸ *Duplicate*). Then:
   * Place pads (*Place ▸ Pad*): number, type (SMD/THT), shape, size, drill, layers. Get the dimensions from the datasheet land pattern.
   * Silkscreen outline on `F.Silkscreen` (keep it away from the pads), the part outline on `F.Fab`, and the **courtyard** (a closed shape) on `F.Courtyard`.
   * Put the reference text on `F.Silkscreen` and `${REFERENCE}` on `F.Fab`; set the value text.
   * *Footprint Properties ▸ 3D Models ▸ Add*: select the `.step`, set offset/rotation/scale until the model sits on the pads (*Preview* ▸ *View ▸ 3D Viewer*, Alt+3).
   * Save with *Ctrl+S* into `GOS`.
3. **Symbol** – *Symbol Editor* ▸ library `GOS` ▸ *File ▸ New Symbol*. Add pins (*Place ▸ Pin*: name, number, electrical type) and a body rectangle. Fill in the fields:
   * `Reference` (U, R, C, ...), `Value`, `Footprint` = `GOS:<footprint name>` (pick it with the browse button), `Datasheet` URL, and optional MPN/Manufacturer fields.
   * Run *Inspect ▸ Symbol Checker* and save.
4. Use it in a schematic: *Place ▸ Add Symbol* (A) ▸ `GOS:<name>`. Annotate, then in the PCB run *Update PCB from Schematic* (F8).
5. **Commit** the changed files in git: `symbols/gos.kicad_sym`, `footprints/gos.pretty/<fp>.kicad_mod` and `3d/gos/<part>.step`.

Good habits: one symbol/footprint per orderable part or family; keep the footprint name equal to the package or manufacturer land-pattern name; never edit a symbol only inside a schematic (changes are lost on the next library update). Edit it in the library, then *Tools ▸ Update Symbols from Library*. In the PCB use *Tools ▸ Update Footprints from Library*.

Schematics and PCBs embed copies of the symbols and footprints they use, so old projects still open without the libraries. A missing library is only a problem when you update from the library or place a new part.

### 1.3 3D model paths – the weak spot

The model path is stored **inside each `.kicad_mod`**. Currently these are absolute:

```
(model "C:/home/orri/electronics/3d/gos/DB102-BP.step" ...)      # also BME280.step, 3352T-1-102LF.step in gos.pretty
(model "${KICAD8_3DMODEL_DIR}/Display_7Segment.3dshapes/...")    # in sparkfun.pretty
```

Problems: the absolute path breaks on another PC or a different repo location, and `${KICAD8_3DMODEL_DIR}` is a **version-specific** variable. After the upgrade to KiCad 10 the equivalent is `KICAD10_3DMODEL_DIR`, so check that the model still shows in the 3D viewer.

Recommended: define your own variable once and use it in every model path.

1. *Preferences ▸ Configure Paths ▸ Add*: name `GOS_3D`, path `C:/home/orri/electronics/3d`.
2. Reference models as `${GOS_3D}/gos/<Part>.step` in *Footprint Properties ▸ 3D Models*.
3. Convert the existing footprints (commit first, close KiCad):
   ```powershell
   cd C:\home\orri\electronics\footprints
   Get-ChildItem gos.pretty\*.kicad_mod | ForEach-Object {
     (Get-Content $_ -Raw) -replace 'C:/home/orri/electronics/3d', '${GOS_3D}' | Set-Content $_ -NoNewline
   }
   Get-ChildItem sparkfun.pretty\*.kicad_mod | ForEach-Object {
     (Get-Content $_ -Raw) -replace 'KICAD8_3DMODEL_DIR', 'KICAD10_3DMODEL_DIR' | Set-Content $_ -NoNewline
   }
   git diff --stat
   ```
4. User-defined path variables live in `%APPDATA%\kicad\<version>\kicad_common.json`, so redo step 1 after each major upgrade (or when the migration did not copy it).

The same idea works for the library tables: define `GOS_LIB` = `C:/home/orri/electronics` and use `${GOS_LIB}/symbols/gos.kicad_sym` and `${GOS_LIB}/footprints/gos.pretty` as the library paths. Then a new PC or a moved clone only needs the variable.

### 1.4 Recreate the libraries after a major upgrade

The KiCad import-settings dialog normally copies the library tables. If the `GOS`/`Sparkfun` entries are missing or show a red `!`, do this (about 2 minutes):

1. Pull the latest repo (`git pull` in `C:\home\orri\electronics`).
2. *Preferences ▸ Configure Paths*: add `GOS_3D` (section 1.3) – and `GOS_LIB` if used.
3. *Preferences ▸ Manage Symbol Libraries ▸ Global Libraries ▸ Add existing library to table* (folder icon):
   * select `C:\home\orri\electronics\symbols\gos.kicad_sym`, nickname `GOS`, type *KiCad*.
4. *Preferences ▸ Manage Footprint Libraries ▸ Global Libraries ▸ Add existing library to table*:
   * select the folder `C:\home\orri\electronics\footprints\gos.pretty`, nickname `GOS`.
   * select the folder `C:\home\orri\electronics\footprints\sparkfun.pretty`, nickname `Sparkfun`.
5. Check the 3D models: open one custom footprint ▸ *View ▸ 3D Viewer*. If the model is missing, fix the path (section 1.3).
6. Open a project, run *Tools ▸ Update Symbols from Library* and *Update Footprints from Library*, and check that nothing is reported as missing.
7. If KiCad offers to **upgrade the library format** when saving, do it in a separate commit. The older KiCad can no longer read the files afterward.

Alternative: copy `sym-lib-table` and `fp-lib-table` from `%APPDATA%\kicad\<old>` to `%APPDATA%\kicad\<new>` (see INSTALL.md, section 3.3). Never keep two library tables that point to the same files with different nicknames, because the schematic stores `Nickname:Name` as the symbol/footprint id.

## 2. Hierarchical schematics (main sheet and sub sheets)

Concept: the **root sheet** is the overview. Each **sub-sheet** is its own `.kicad_sch` file inside the same project folder (see `circuits\amtesttransv1`, `circuits\ardampdacv1`, `circuits\compassv0`). Signals pass between sheets only through the connections below.

### 2.1 Create a sub-sheet and connect it

1. In the root sheet: *Place ▸ Add Hierarchical Sheet* (S). Drag a rectangle.
2. In the dialog set **Sheet name** (shown on the sheet, e.g. `Power`) and **File name** (e.g. `power.kicad_sch`; a new file is created). Keep all sheet files in the project folder; the path is relative.
3. Open the sub-sheet (double-click the sheet, or *Navigator*/*Hierarchy navigator* from the toolbar, or right-click ▸ *Enter Sheet*) and draw the circuit. For each signal that leaves the sheet place a **hierarchical label** (*Place ▸ Add Hierarchical Label*, Ctrl+H) with the signal name and a direction (input/output/bidirectional/passive).
4. Go back to the parent sheet and use *Place ▸ Place Pins from Sheet* in KiCad 10. Place each matching pin on the sheet border, then wire it to a component, a net label, or another sheet pin on the parent.
5. If you add, remove, or rename a hierarchical label later, right-click the sheet rectangle and use *Sync Selected Sheet Pins* to update the matching pins. Check the wiring and run ERC after the change.

### 2.2 Which kind of label to use

| Item | Scope | Use for |
|------|-------|---------|
| **Local label** (L) | The same sheet only | Nets inside one sheet |
| **Hierarchical label** (Ctrl+H) + **sheet pin** | One level: sub-sheet ↔ its parent | Signals that cross a sheet boundary. Best for clean block diagrams. |
| **Global label** (Ctrl+L) | The whole project | A few shared control or bus lines. It hides the connections, so use it sparingly. |
| **Global power symbols** (P: `GND`, `+5V`, `+3V3`) | The whole project | Shared power and ground. Global power symbols with the same value connect across sheets. |
| **Local power symbols** (KiCad 10) | The same sheet only | A sheet-local rail drawn with a power symbol instead of a text label. |

Tips:

* Buses between sheets: use a bus hierarchical label such as `DATA[0..7]` and a bus entry/bus on each side.
* **Reusing one sheet file** several times (e.g. 2 identical channels): add another sheet that points to the **same file name** with a different sheet name. Annotate with *Tools ▸ Annotate Schematic* afterwards. Each instance gets its own reference designators (`R1`, `R11`, …). Do not copy and paste the file.
* Annotate the **whole project at once** (scope *Entire schematic*) so references are unique across sheets, then *Tools ▸ Update PCB from Schematic* in the PCB editor.
* Always run *Inspect ▸ Electrical Rules Checker*. The usual findings: unconnected sheet pin, label connected to only one place, power input not driven (add a `PWR_FLAG` on supply nets that come from a connector).
* *Sheet properties* (double-click the sheet) let you exclude a sheet from the board (*Exclude from board*) or the BOM, for example a simulation-only sheet.
* Navigation: *View ▸ Hierarchy navigator* (the tree) shows all sheets. The page numbers in *File ▸ Page Settings* appear in the title block.

Recommended structure for the projects here: root sheet with only sheets and connectors (block diagram), one sheet per function (power, MCU, analog, ...), power through power symbols, signals through hierarchical labels, and global labels only for something like reset or a clock.

### 2.3 Copy a sub-sheet from another project

1. **Copy the file.** Copy the source `.kicad_sch` next to the receiving project's root schematic. If the copied sheet contains its own sub-sheets, copy those files too and preserve their relative paths. If the destination already has a file with that name, rename the copy rather than overwriting it.
2. **Add it to the hierarchy.** Open the receiving project's root schematic in the Schematic Editor, then go to the sheet that should be its parent. Use *Place ▸ Add Hierarchical Sheet* (S) and draw a rectangle. In *Sheet Properties*, give it a **Sheet name** and set **File name** to the existing copy (e.g. `power.kicad_sch`), not to the file in the source project. Confirm the dialog, then check that the new entry appears in the *Schematic Hierarchy* pane and opens the copied circuit. Seeing the file in KiCad's *Project Files* list does not add it to the hierarchy.
3. **Connect it to the receiving circuit.** The copy keeps the wiring inside the sub-sheet, not any wires or sheet pins on its old parent.
   * **Explicit connections:** Reuse the hierarchical labels already inside the copied sheet, or add labels to the nets you need to bring out. On the new parent, place the matching sheet pins as in section 2.1 and wire them to the intended nets. A local label inside the child does not connect to a same-named local label on the parent.
   * **Global connections:** Same-named global labels and global power symbols connect across the receiving schematic without any sheet pins. Check the exact names before relying on them, and make sure the copied circuit does not unintentionally join separate rails or add a second supply to a net.
4. **Verify before updating the PCB.** Save, annotate the entire schematic while keeping existing reference designators, and run *Inspect ▸ Electrical Rules Checker*. Use *Highlight Net* to check that each shared signal or rail reaches the intended pins. Copying a schematic sheet does not copy the source PCB placement or routing.

**Example:** Copy `circuits\compassv0\power.kicad_sch` into `circuits\lightshowv0`, then add a sheet named `Power` to the `lightshowv0` root with **File name** set to `power.kicad_sch`. This sheet has no hierarchical labels to import. It uses global `+3.3V` and `GND` power symbols, so for a shared supply, wire those same symbols to the intended supply and ground pins on the receiving schematic. Use `+3.3V` exactly: `+3V3` is a different net. The `Power` rectangle needs no wires for those two rails.

### 2.4 Create and reuse a local named power rail

1. **Name the output net.** Wire the source rail to the input of the filter, regulator, or other circuit that feeds the new rail. Press **L** and attach a **local label** with a distinct name to the output wire. A label names a net; it does not supply power or split a continuous wire into two nets. Do not put the original global power symbol on the output, or KiCad will connect it back to the source net.
2. **Connect the loads.** Draw a short wire from each load's supply pin and attach the exact same local label. All of those points connect on that sheet without a long wire. To send the rail to another sheet without making it global, use hierarchical labels and matching sheet pins (section 2.1). Repeating the local label on another sheet does not connect it.
3. **Check the rail.** Use *Highlight Net* to confirm that the output and all intended loads highlight together, but the upstream rail does not. Run *Inspect ▸ Electrical Rules Checker*. If a passive part such as a resistor or ferrite bead feeds the output and ERC reports that a power input is not driven, verify the feed first, then place a `PWR_FLAG` on the **output** net. It tells ERC that the net is powered; it does not supply power or fix an open circuit.

**Optional: use a power arrow instead of a text label.** In KiCad 10, make a copy of an existing power symbol in a writable library (section 1), then set the copy to **Local Power Symbol** in the **Symbol Editor** and save it. Place the copy on the output and at the loads, using the same rail name in each symbol's **Value** field. Renaming a standard global power symbol alone does not make it local.

**Example:** For an audio rail fed from `+3.3V` through a series resistor, label the junction **after** the resistor (where the capacitor connects to the rail) `AUDIO_3V3`. Connect the other side of the capacitor to `GND`, and use `AUDIO_3V3` at the audio supply pins. The resistor drops voltage as load current increases, so the name does not guarantee a regulated 3.3 V.

## 3. PCB board outline (Edge.Cuts)

The board shape is a **closed** shape drawn on the `Edge.Cuts` layer. Everything outside of it is not part of the board.

1. Set the grid to something sensible (*View ▸ Grid properties*, e.g. 1 mm or 0.5 mm) and select the **Edge.Cuts** layer in the Appearance panel (right) so it is the active layer.
2. Draw:
   * Rectangle: *Place ▸ Add Rectangle* (or the toolbar), click the opposite corners.
   * Any other shape: *Place ▸ Add Line*, click each corner, double-click to end. The last point must land exactly on the first one. For circles and arcs use *Add Circle* / *Add Arc*, for complex shapes *Add Polygon* with a **No fill** setting.
   * Draw a rectangle first, then set the exact size in the *Properties* panel (select the shape, or press `E`) by entering the start/end coordinates or the width/height (e.g. `100 mm x 80 mm`).
3. **Rounded corners**: select the lines that meet at the corner ▸ right-click ▸ *Fillet Lines* (or *Edit ▸ Fillet Tool*) and enter a radius (e.g. 2 mm). Chamfer works the same way.
4. **Cutouts and slots** inside the board: draw closed shapes (circle, rectangle, slot) on `Edge.Cuts` inside the outline. A **mounting hole** is better as a footprint (`MountingHole:MountingHole_3.2mm_M3` for M3, added with *Place ▸ Add Footprint* (A)). It creates the plated/non-plated hole and copper-keepout automatically.
5. **Import an outline** from a mechanical drawing: *File ▸ Import ▸ Graphics…* (DXF or SVG), choose the layer `Edge.Cuts`, set the units/scale and the placement point. A STEP enclosure can be used as a reference in the 3D viewer.
6. Set the clearance from copper to the board edge in *File ▸ Board Setup ▸ Design Rules ▸ Constraints ▸ Copper to edge clearance* (e.g. 0.3 mm). Keep components and tracks inside the outline plus this margin.
7. Check: *Inspect ▸ Design Rules Checker*. Errors like *Board has malformed outline* mean the shape has a gap, an overlap or an open end (zoom into the corners and drag the end points onto each other, or use *Tools ▸ Cleanup Graphics*). Showing only the `Edge.Cuts` layer (Appearance panel) makes the problem easier to see. The 3D viewer shows the board only for a closed outline.
8. Optional: draw a **Margin** layer line inside the outline to mark the keep-in zone for components, and use `F.Courtyard`/`B.Courtyard` in the footprints for placement spacing.

Panelization (several boards on one panel) is normally done by the manufacturer, or by a tool such as KiKit; leave 2 mm between boards in your own design.

## 4. Copper zones (ground plane and other pours / "flood fill")

1. Make sure the **board outline exists** (section 3) and the nets (e.g. `GND`) are defined from the schematic.
2. Select the copper layer (e.g. `B.Cu`) and choose *Place ▸ Add Filled Zone* (Ctrl+Shift+Z). To fill the area inside the board, click near each outline corner. The simplest route: click in the corners of the board, or click in empty space and **double-click** to close the polygon. The zone can be larger than the board; it is always clipped by `Edge.Cuts` (clearance applies).
3. In the *Copper Zone Properties* dialog:
   * **Layers**: the layer(s) to fill (select both `F.Cu` and `B.Cu` for a ground plane on both sides).
   * **Net**: `GND` (or the needed net).
   * **Clearance** (to other nets, typically 0.2–0.3 mm), **Minimum width** (0.2 mm).
   * **Pad connections**: *Thermal reliefs* for hand-soldered through-hole pads (easy to solder), *Solid* for SMD pads in power planes or for low inductance, *None* for no connection. Set the thermal gap and spoke width (e.g. 0.3/0.5 mm).
   * **Remove islands**: *Always* (removes copper areas that connect to nothing).
   * **Fill type**: *Solid*, or *Hatched* to save copper.
   * **Zone priority** if zones overlap (higher numbers win), and *Corner smoothing* if wanted.
4. Click OK, then **fill**: *Edit ▸ Fill All Zones* (**B**). Unfill with Ctrl+B. Press B again after every routing or placement change. Zones that are not refilled give the DRC warning *zone fills are out of date*.
5. Connect the plane: place **stitching vias** (*Place ▸ Add Via* or *Route ▸ Via*, with the zone's net) to tie the top and bottom planes together and to bring the ground to the other layer. The plane connects to every pad of the same net automatically (the pad connection type from step 3).
6. **Keepout** area (no copper, tracks or vias): *Place ▸ Add Keepout Area* (*Add Rule Area*); in the dialog pick which items are forbidden. Use it, for example, under an antenna (ESP32 module) or on a high-voltage gap.
7. Check unconnected nets with the *Unconnected* count in the status bar and with the DRC. A plane that is split in parts by tracks needs vias or bridges.

Tips: draw the ground zone on the bottom layer for a 2-layer board with most signals on top. Keep the plane continuous below high-speed and analog signals. Do not run signal tracks that cut the plane into slots. Check the result in the 3D viewer and with *View ▸ Show only the copper layer*.

## 5. PCB layers – what they are for

The layer list is in the **Appearance** panel (right side) and in the *Board Setup ▸ Board Stackup ▸ Physical Stackup*.

### Copper layers

| Layer | Purpose |
|-------|---------|
| `F.Cu` | Top copper (tracks, pads, zones). Components are usually placed on top. |
| `In1.Cu … InN.Cu` | Inner copper layers for 4+ layer boards. Often GND and power planes. Set the number in *Board Setup ▸ Board Editor Layers*. |
| `B.Cu` | Bottom copper. |

### Technical layers (front = `F.`, back = `B.`)

| Layer | Purpose | Goes to the manufacturer? |
|-------|---------|---------------------------|
| `F.Silkscreen` / `B.Silkscreen` (formerly SilkS) | White print: reference designators, outlines, pin-1 marks, logos, text | Yes (legend) |
| `F.Mask` / `B.Mask` | Solder-mask **openings**. Whatever is drawn here is *not* covered by the green lacquer. Pads create openings automatically. Draw a shape here to expose a copper area (e.g. a test or heat-sink area). | Yes |
| `F.Paste` / `B.Paste` | Solder-paste stencil openings for SMD reflow. Created by SMD pads automatically. Not needed for hand soldering. | Only for a stencil |
| `F.Adhesive` / `B.Adhesive` | Glue dots for SMD parts on the bottom side during wave soldering | Rarely |
| `F.Courtyard` / `B.Courtyard` (CrtYd) | The area a part needs. The DRC reports overlapping courtyards, which gives correct component spacing. Closed shape, ≈0.25 mm around the part and pads. | No |
| `F.Fabrication` / `B.Fab` | Assembly drawing: the part body outline and the reference/value text. Used for assembly docs, not manufacturing the bare board. | Optional (assembly drawing) |
| `Edge.Cuts` | **Board outline and cutouts** (closed shapes). The router/milling follows this line. | Yes |
| `Margin` | Optional keep-out margin inside the outline (a design guideline) | No |

### User layers

| Layer | Purpose |
|-------|---------|
| `User.Drawings` (old `Dwgs.User`) | Mechanical drawings, dimensions, fabrication notes |
| `User.Comments` (old `Cmts.User`) | Comments for yourself |
| `User.Eco1` / `User.Eco2` (old `Eco1.User`/`Eco2.User`) | Engineering change notes |
| `User.1 … User.9` | Free layers (e.g. for panel markings, assembly, mechanical keep-outs or documentation) |

`Dimension` tools (*Place ▸ Add Dimension*) normally draw on `User.Drawings`. The *Courtyard* and *Fab* layers are mainly created by the footprint editor. Do not use them to draw the board outline.

### What to export for a fabricator (Gerbers)

*File ▸ Fabrication Outputs ▸ Gerbers*: `F.Cu`, `B.Cu` (and all `InN.Cu`), `F.Mask`, `B.Mask`, `F.Silkscreen`, `B.Silkscreen`, `Edge.Cuts`, plus `F.Paste`/`B.Paste` when you order a stencil; then *Generate Drill Files* (Excellon, with the map file if required). For assembly: *Fabrication Outputs ▸ Component Placement (.pos)* and a BOM. Zip the Gerbers and check them in the *Gerber viewer* before sending.

## 6. Quick keys

| Key | Action |
|-----|--------|
| `A` | Add symbol (schematic) / footprint (PCB) |
| `P` | Add power symbol (schematic) |
| `L`, Ctrl+L, Ctrl+H | Local, global, hierarchical label |
| `S` | Add hierarchical sheet |
| `E` | Edit properties |
| `M`, `R` | Move, rotate |
| `X`, `Y` | Mirror (schematic). In the PCB editor `X` starts routing a track |
| `B` / Ctrl+B | Fill / unfill all zones (PCB) |
| `F8` | Update PCB from schematic |
| `V` | Place a via while routing |
| `/` | Switch the route posture (45°/90° start) while routing |
| `Alt+3` | 3D viewer |
| Ctrl+Shift+Z | Add filled zone |
| `?` | Show the full hotkey list (also *Preferences ▸ Hotkeys*) |
