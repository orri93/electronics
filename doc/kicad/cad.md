# Getting vendor CAD models (DigiKey, Mouser, ...) into KiCad

How to download symbol, footprint and 3D model files for a part, store them in this repo and register them in KiCad. See also [doc/howto/kicad/README.md](../howto/kicad/README.md) (library layout, 3D path variable) and [doc/howto/kicad/INSTALL.md](../howto/kicad/INSTALL.md).

Repo layout used here:

| Item | Repo location | KiCad library |
|------|---------------|---------------|
| Symbols | `symbols\gos.kicad_sym` (one file, many symbols) | `GOS` |
| Footprints | `footprints\gos.pretty\<name>.kicad_mod` | `GOS` |
| 3D models | `3d\gos\<name>.step` | linked from the footprint via `${GOS_3D}\gos\<name>.step` (or the absolute path used today) |

## 1. Which format to download

The DigiKey product page has an **EDA/CAD Models** link. It leads to a provider (**Ultra Librarian**, **SnapMagic/SnapEDA**, sometimes the manufacturer) where you pick the CAD tool.

| Preference | Format | Notes |
|-----------|--------|-------|
| 1 | **KiCad v6+** | Native `.kicad_sym` + `.kicad_mod` + `.step`. No conversion. Best choice. |
| 2 | Any other format **plus a STEP model** | Import into KiCad (section 4). Quality varies; always check pins and pads against the datasheet. |
| – | Legacy KiCad (v5, `.lib`/`.dcm`/`.mod`) | Can be upgraded (section 4.1). |

Yes, other formats can be converted, but KiCad can import only some of them. Typical results:

| Source format | Symbol | Footprint | 3D |
|---------------|--------|-----------|----|
| KiCad v5 (`.lib`, `.mod`, `.kicad_mod`) | Symbol Editor import / `kicad-cli sym upgrade` | Footprint Editor import / `kicad-cli fp upgrade` | `.wrl`/`.step` |
| Eagle (`.lbr`) | Import in Symbol Editor (and Footprint Editor) | Import in Footprint Editor | Often none in the file |
| Altium (`.SchLib`, `.PcbLib`) | Import supported in newer KiCad (check the file filter in the import dialog) | Same | Embedded STEP is not extracted: download the STEP separately |
| OrCAD/Allegro, PADS, Zuken, others | Not directly | Not directly | Use the STEP |
| EasyEDA / LCSC | Via the `easyeda2kicad` tool (section 4.3) | same | same |
| STEP / WRL / IGES | – | – | Use as is, or convert (section 4.4) |

If only a non-importable format exists, use the STEP file (3D) and draw the symbol and footprint yourself from the datasheet (README section 1.2).

## 2. Download

1. Open the part on digikey.com, click **EDA/CAD Models** (below the product image), then choose the provider. Log in if required (Ultra Librarian and SnapMagic need a free account).
2. In the provider's page choose **KiCad** (v6 or later). Choose **3D model (STEP)** too if offered.
3. Download the ZIP (normally to `C:\Users\<you>\Downloads`).
4. Unzip it to a scratch folder **outside** the repo:

```powershell
$part = "BME280"                                   # use the manufacturer part number
$tmp  = "$env:TEMP\cad-$part"
Remove-Item $tmp -Recurse -Force -ErrorAction SilentlyContinue
Expand-Archive "$env:USERPROFILE\Downloads\<downloaded>.zip" $tmp
Get-ChildItem $tmp -Recurse | Select-Object FullName   # look for *.kicad_sym, *.kicad_mod, *.step, *.wrl, *.lbr, ...
```

Typical content of an Ultra Librarian KiCad ZIP: a `KiCad` folder with `<name>.kicad_sym`, `<name>.pretty\<name>.kicad_mod` and `<name>.step`, sometimes a `fp-lib-table`/`sym-lib-table` (ignore those). SnapMagic usually has `.kicad_sym`, `.kicad_mod`, `.step` in one folder.

Check the licence/terms shown by the provider before committing the files to a public repo. This repo is public on GitHub.

## 3. Add native KiCad v6+ files to the repo and KiCad

Always do this in the **editors**, not by pasting text into the library files, so the file format stays valid.

### 3.1 3D model

```powershell
Get-ChildItem $tmp -Recurse -Include *.step,*.stp | Copy-Item -Destination C:\home\orri\electronics\3d\gos\   # rename to the part name if needed
```

Prefer STEP. Keep one STEP per package and give it a clear name (`BME280.step`).

### 3.2 Footprint

1. Open **Footprint Editor** (from the PCB editor, schematic or project manager).
2. *File ▸ Import ▸ Footprint…* and select the `.kicad_mod` from the scratch folder. It opens in the editor.
3. Check against the datasheet: pad numbers, pad size/position, drill, courtyard (`F.Courtyard`), silkscreen not over pads, pin 1 marker.
4. *File ▸ Save As…*, choose library **GOS**. The file `footprints\gos.pretty\<name>.kicad_mod` is created.
   (Alternative: copy the `.kicad_mod` file into `footprints\gos.pretty\` and open it from the library tree; the library is read from the folder.)
5. Attach or fix the 3D model: *Footprint Properties ▸ 3D Models*; remove vendor paths such as `C:\Users\...` or `${KICAD6_3DMODEL_DIR}`, and add `${GOS_3D}/gos/<name>.step` (or the absolute `C:/home/orri/electronics/3d/gos/<name>.step` until `GOS_3D` is defined). Use the 3D viewer (Alt+3) and adjust offset/rotation/scale until the model sits on the pads.
6. Save.

### 3.3 Symbol

1. Open **Symbol Editor**.
2. Right-click library **GOS** in the tree ▸ **Import Symbol…** (or *File ▸ Import ▸ Symbol…*), select the vendor `.kicad_sym`, and keep the name. The symbol is added to `symbols\gos.kicad_sym`.
3. Edit the symbol: set **Footprint** to `GOS:<footprint name>`, set **Reference** (U, R, J, …), **Value**, **Datasheet**, and add `MPN`, `Manufacturer` and `DigiKey Part Number` fields. Check pin numbers and electrical types. Run *Inspect ▸ Symbol Checker*.
4. Save the library (Ctrl+S).

If several symbols come from one vendor file, import each one separately.

### 3.4 Library tables (only the first time)

The libraries `GOS` (symbols, footprints) are already in the global tables, so new parts appear automatically. If they are missing see README section 1.4.

### 3.5 Test and commit

1. Place the symbol in a schematic, assign/verify the footprint, run *Update PCB from Schematic* (F8), then view the part in the PCB editor and the 3D viewer.
2. Commit:

```powershell
cd C:\home\orri\electronics
git add symbols\gos.kicad_sym footprints\gos.pretty 3d\gos
git commit -m "Add <part> symbol, footprint and 3D model"
```

## 4. Convert other formats

### 4.1 Older KiCad formats (v5 and earlier)

Open the files in the editors; KiCad converts them on import. For a whole library:

```powershell
$k = "C:\Program Files\KiCad\10.0\bin\kicad-cli.exe"
& $k sym upgrade  <path>\old.lib            # or a .kicad_sym of an older version
& $k fp  upgrade  <path>\old.pretty         # rewrites the footprints in the current format
```

(`kicad-cli sym upgrade --help` shows the options; the upgrade can modify the library in place, so work on a copy.) The old `.lib` symbol libraries are best opened with *Symbol Editor ▸ File ▸ Import Library*.

### 4.2 Eagle, Altium and others (editor import)

1. **Symbol Editor** ▸ *File ▸ Import ▸ Symbol/Library…* and **Footprint Editor** ▸ *File ▸ Import ▸ Footprint…* – open the file-type drop-down in the dialog to see which formats your KiCad version supports. Choose the vendor file.
2. Save the imported items into `GOS` as in section 3. Eagle `.lbr` files contain symbols and packages (footprints) in one file: import both, then link them by setting the symbol's Footprint field.
3. Altium `.SchLib`/`.PcbLib` and Eagle/OrCAD files often carry their own layer and unit conventions. Check the pad sizes, the silkscreen/courtyard layers, and the position of pin 1.
4. For a whole board or schematic from another tool: *File ▸ Import Non-KiCad Project* in the project manager. That is for projects, not for single parts.

### 4.3 LCSC / EasyEDA parts

```powershell
pip install easyeda2kicad
easyeda2kicad --full --lcsc_id=C2040 --output C:\home\orri\electronics\tmp\lcsc\LCSC   # example part id
```

This creates a symbol (`.kicad_sym`), a footprint (`.pretty`) and a 3D model (`.wrl`/`.step`). Import the pieces with section 3 and review them. Community tool, not part of KiCad; verify the output carefully.

### 4.4 3D models

* KiCad's 3D viewer reads **STEP** (`.step`, `.stp`) and **VRML** (`.wrl`). Use STEP for dimensions and WRL when you also want colors.
* Other CAD formats (IGES, SolidWorks parts, Fusion `.f3d`, STL): open in **FreeCAD** (*File ▸ Open*, then *File ▸ Export… ▸ STEP*), or export STEP from the CAD program directly. STL has no colors, but works for simple shapes via FreeCAD.
* Check the scale (mm), the orientation (Z up, part centered on the footprint origin) and the model position in the 3D viewer. Adjust with the offset and rotation fields, not by editing the model.
* Large vendor STEP files slow the 3D viewer; prefer simplified models and keep the files small enough to commit.

### 4.5 When no suitable file exists

Create the footprint from the datasheet land pattern and the symbol manually (README section 1.2). Other sources: the manufacturer's website, **SnapMagic Search** (SnapEDA), **Ultra Librarian**, **Component Search Engine**, **KiCad's official libraries** (already installed) and the KiCad Plugin and Content Manager.

## 5. Checklist

- [ ] Downloaded the KiCad v6+ ZIP (or the best convertible format) and the STEP model
- [ ] 3D model copied to `3d\gos\<name>.step`
- [ ] Footprint saved in `GOS`, checked against the datasheet land pattern, 3D model attached with a portable path
- [ ] Symbol imported to `GOS`, footprint field is `GOS:<name>`, MPN/Manufacturer/DigiKey fields filled in
- [ ] Tested in a schematic and PCB (F8, 3D viewer, DRC)
- [ ] Committed `symbols\`, `footprints\` and `3d\`
