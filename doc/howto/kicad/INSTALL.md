# KiCad – Install and upgrade (Windows)

Current setup (detected on this machine):

| Item | Value |
|------|-------|
| KiCad | **10.0.1** in `C:\Program Files\KiCad\10.0` (`bin\kicad.exe`, `bin\kicad-cli.exe`, bundled Python `bin\pythonw.exe`) |
| User settings | `%APPDATA%\kicad\10.0` (older ones also exist for `7.0`, `8.0`, `9.0`) |
| Global library tables | `%APPDATA%\kicad\10.0\sym-lib-table`, `fp-lib-table`, `design-block-lib-table` |
| Plugin/Content Manager state | `%APPDATA%\kicad\10.0\installed_packages.json` |
| Private libraries (this repo) | `C:\home\orri\electronics\symbols\gos.kicad_sym`, `footprints\gos.pretty`, `footprints\sparkfun.pretty`, `3d\` |

KiCad major versions (7.0, 8.0, 9.0, 10.0) install **side by side** and each has its own settings folder. Patch releases (10.0.1 → 10.0.2) install over the existing one. Files saved by a newer major version generally cannot be opened by an older one, so upgrade the whole team and tools together.

## 1. Install

### 1.1 Installer (recommended)

1. Download the Windows installer (`kicad-<version>-x86_64.exe`) from https://www.kicad.org/download/windows/ (stable release; the *nightly* builds are for testing only).
2. Run it. Defaults are fine: `C:\Program Files\KiCad\<major.minor>`. Keep the components **KiCad**, **Symbol libraries**, **Footprint libraries**, **3D models** and **Demos/templates**. The 3D models are large (~several GB); skip them only if you really do not use the 3D viewer.
3. Start **KiCad** from the Start menu. On the first start with no previous settings the *First-time setup* dialog lets you accept the default global library tables (`KiCad` entries for symbols and footprints) and, if offered, import settings from an earlier version.

Verify:

```powershell
& "C:\Program Files\KiCad\10.0\bin\kicad-cli.exe" --version        # 10.0.1
```

### 1.2 winget

```powershell
winget search KiCad
winget install KiCad.KiCad            # official package; add --version <ver> to pin a version
```

### 1.3 Add the command-line tools to PATH (optional)

The installer does not put KiCad on `PATH`. For the current PowerShell session:

```powershell
$env:PATH = "C:\Program Files\KiCad\10.0\bin;$env:PATH"
kicad-cli --version
```

Or use *KiCad Command Prompt* from the Start menu (`kicad-cmd.bat`), which also sets the library environment variables and the bundled Python. Prefer a per-session `PATH` change so that two KiCad versions never mix.

## 2. Configure after installation

* **Preferences ▸ Configure Paths** (in any KiCad editor) shows the environment variables used in library tables. Defaults are `KICAD10_SYMBOL_DIR`, `KICAD10_FOOTPRINT_DIR`, `KICAD10_3DMODEL_DIR`, `KICAD10_3RD_PARTY` and `KICAD_USER_TEMPLATE_DIR`. They are version-specific, so library tables from an older version are rewritten when migrated. In this setup the `vars` list is empty, so everything uses the built-in defaults.
* **Preferences ▸ Manage Symbol Libraries** and **Manage Footprint Libraries**: the *Global Libraries* tab holds the entries below. Use absolute paths or a path variable, and prefer per-project tables (`sym-lib-table` / `fp-lib-table` in the project folder) with `${KIPRJMOD}` so a project works on another machine.

  | Table | Name | URI |
  |-------|------|-----|
  | Symbols | `KiCad` | `C:/Program Files/KiCad/10.0/share/kicad/template/sym-lib-table` (table of the stock libraries) |
  | Symbols | `GOS` | `C:/home/orri/electronics/symbols/gos.kicad_sym` |
  | Footprints | `KiCad` | `C:/Program Files/KiCad/10.0/share/kicad/template/fp-lib-table` |
  | Footprints | `GOS` | `C:/home/orri/electronics/footprints/gos.pretty` |
  | Footprints | `Sparkfun` | `C:/home/orri/electronics/footprints/sparkfun.pretty` |

  If these private entries are missing (new PC or new version), add them with *Add existing library to table* (folder icon) or copy the previous version's table (section 3.3).
* **Preferences ▸ Plugin and Content Manager** (PCM): install third-party libraries, plugins and themes. Installed items are recorded in `installed_packages.json`.
* Recommended: *Preferences ▸ Common ▸ Backup* – enable automatic project backups and set the *Autosave* interval; in *PCB Editor ▸ Editing options* keep *Auto-save* on.
* Recommended: `.gitignore` for projects (`*-backups/`, `fp-info-cache`, `*.kicad_prl`, `*.lck`, `~*.lck`, `_autosave-*`). A `.gitignore` already exists in the `symbols` folder of this repo.
* Default text and design rules, page templates and BOM scripts live under `%APPDATA%\kicad\10.0\` and `C:\Program Files\KiCad\10.0\share\kicad\template`.

### 2.1 Plugins I install (Plugin and Content Manager)

Keep this list up to date. Reinstall everything in it after a **major** upgrade, because packages are installed per KiCad version (section 3.2, step 4).

| Plugin | Type | Installed version (KiCad 10.0) | Purpose |
|--------|------|-------------------------------|---------|
| **PCBWay Plug-in for KiCad** (`com.github.pcbway.PCBWay-Plug-in-for-Kicad`) | Fabrication | 1.0.5 (KiCad official repository) | One-click export of Gerbers, IPC netlist, BOM and pick-and-place files from the PCB editor, then upload to PCBWay for a quote or an order. Source: https://github.com/pcbway/PCBWay-Plug-in-for-Kicad |

Install (or reinstall) a plugin:

1. Open the **KiCad project manager** (the main window) ▸ **Plugin and Content Manager** (toolbar icon, or *Tools ▸ Plugin and Content Manager*).
2. Select the *Plugins* / *Fabrication Plugins* tab, pick the plugin from the list, then **Install** and **Apply Pending Changes**. For updates, the same list shows *Update* when a newer version exists.
3. Restart the PCB editor. Offline alternative: download the release ZIP from the plugin's GitHub page and use **Install from File…** in the PCM.

Using the PCBWay plug-in:

1. Open the PCB editor, run *Tools ▸ Update PCB from Schematic* (F8) first, so the BOM has the part numbers (the plugin needs *designator, quantity, MPN/part number and footprint* per part for assembly orders).
2. Click the **PCBWay** toolbar button (or *Tools ▸ External Plugins ▸ PCBWay Plug-in*). It exports the files to the project and lets you **Save to Cart** on the PCBWay site after login.
3. Check the generated Gerbers in the *Gerber Viewer* before ordering. The layer selection is described in [README.md](./README.md), section 5.

Check what is installed in a version, and where the plugin files are:

```powershell
(Get-Content "$env:APPDATA\kicad\10.0\installed_packages.json" -Raw | ConvertFrom-Json).packages |
  ForEach-Object { "{0}  {1}  ({2})" -f $_.package.name, $_.current_version, $_.package.identifier }
Get-ChildItem "$env:USERPROFILE\Documents\KiCad\10.0\3rdparty" -ErrorAction SilentlyContinue   # unpacked packages
```

To add another plugin to this list, add a row with its name, identifier (from `installed_packages.json`), version and purpose.

## 3. Upgrade

### 3.1 Patch release (10.0.x → 10.0.y)

1. Close KiCad (all windows, including *Gerber Viewer* and `kicad-cli` jobs).
2. Download and run the new installer over the existing version (same folder), or `winget upgrade KiCad.KiCad`.
3. Start KiCad. Settings and library tables are kept as they are.
4. Check with `kicad-cli --version`.

### 3.2 Major release (e.g. 10.0 → 11.0)

1. **Before upgrading** commit all projects and back up the settings:
   ```powershell
   Copy-Item "$env:APPDATA\kicad\10.0" "$env:USERPROFILE\kicad-backup-10.0-$(Get-Date -Format yyyyMMdd)" -Recurse
   ```
2. Install the new version with the installer (section 1.1). It goes to `C:\Program Files\KiCad\11.0` and **does not remove 10.0**, which you keep as a fallback until the migration is checked.
3. On first launch KiCad detects the old settings and offers to **import settings from the previous version**. Accept it. This copies preferences, hotkeys, colors, toolbars and the global library tables to `%APPDATA%\kicad\11.0`. It rewrites the version in path variables (`KICAD10_*` → `KICAD11_*`). Check **Preferences ▸ Configure Paths** and **Manage Symbol/Footprint Libraries** afterward. The `GOS` and `Sparkfun` entries must point to the repo libraries (no red *!* icons).
4. Reinstall the plugins from the list in section 2.1 in **Plugin and Content Manager**, because third-party packages (plugins, libraries, 3D models, themes) are installed per version. The list in `installed_packages.json` shows what you had.
5. Open each project with the new version, run:
   * **Schematic**: *Tools ▸ Update Symbols from Library*, *Inspect ▸ Electrical Rules Checker*.
   * **PCB**: *File ▸ Update PCB from Schematic* (F8), *Inspect ▸ Design Rules Checker*, *Edit ▸ Fill all Zones* (B), and check the 3D viewer.
   Saving converts the files to the new format, so make sure the work is committed first and commit the conversion separately (`git diff --stat` is expected to be large).
6. Re-generate fabrication outputs (Gerber, drill, BOM, position files) and compare them with the previous ones before sending to a manufacturer.
7. Update the scripts that call `kicad-cli` or the Python API (`pcbnew`, `eeschema` modules): the Python in `C:\Program Files\KiCad\<version>\bin` is replaced and the API changes between major versions. Use the new `bin` folder in `PATH`.
8. After a while, uninstall the old version (*Settings ▸ Apps ▸ KiCad 10.0* or `C:\Program Files\KiCad\10.0\uninstall.exe`) and delete its settings `%APPDATA%\kicad\10.0` if no longer needed.

Check the release notes before upgrading: https://www.kicad.org/blog/ (look for *What's new in version X* and the *Release notes*).

### 3.3 Re-using libraries and settings manually (if the import dialog was skipped)

```powershell
$old = "$env:APPDATA\kicad\10.0"; $new = "$env:APPDATA\kicad\11.0"
# close KiCad first
Copy-Item "$old\sym-lib-table","$old\fp-lib-table","$old\design-block-lib-table" $new -Force
(Get-Content "$new\sym-lib-table") -replace 'KiCad/10\.0','KiCad/11.0' | Set-Content "$new\sym-lib-table"
(Get-Content "$new\fp-lib-table")  -replace 'KiCad/10\.0','KiCad/11.0' | Set-Content "$new\fp-lib-table"
```

The replacement fixes the stock-library template path, so the `KiCad` table entry resolves; private paths stay unchanged. The hotkeys (`*.hotkeys`), colors (`colors\`) and toolbars (`toolbars\`) can be copied in the same way. Do not copy `kicad_common.json` or the editor `.json` files between major versions. They can change layout; let the migration or the defaults create them.

### 3.4 Updating only the stock libraries

The symbol, footprint and 3D libraries are updated with each KiCad release. To get newer libraries without upgrading, use the PCM or clone them (GitLab): https://gitlab.com/kicad/libraries/kicad-symbols, `kicad-footprints`, `kicad-packages3D`, and point `KICAD10_SYMBOL_DIR`, `KICAD10_FOOTPRINT_DIR` and `KICAD10_3DMODEL_DIR` at the clones in *Configure Paths*. Libraries from git masters can contain symbols/footprints that are newer than your KiCad version supports. Using the matching version tag is safer.

## 4. Uninstall / reset

* Uninstall: *Settings ▸ Apps ▸ KiCad* or `C:\Program Files\KiCad\<version>\uninstall.exe`. Project files and `%APPDATA%\kicad\<version>` are not removed.
* Reset to factory settings: close KiCad, rename `%APPDATA%\kicad\<version>` (e.g. to `10.0.bak`) and start KiCad again. Then redo section 2.

## 5. Verify the whole setup

```powershell
$k = "C:\Program Files\KiCad\10.0\bin"
& "$k\kicad-cli.exe" --version
& "$k\kicad-cli.exe" sch --help                         # sch erc | export pdf | export netlist | export bom ...
& "$k\kicad-cli.exe" pcb --help                         # pcb drc | export gerbers | export drill | export step ...
& "$k\python.exe" -c "import pcbnew; print(pcbnew.Version())"   # bundled Python / pcbnew API
Test-Path "C:\home\orri\electronics\symbols\gos.kicad_sym", "C:\home\orri\electronics\footprints\gos.pretty"
```

Then open one existing project from the repo, run ERC/DRC and compare the results with the last version.

## 6. MCP server for LLMs / GitHub Copilot (optional)

An **MCP** (Model Context Protocol) server lets an LLM client – GitHub Copilot in VS Code, Copilot CLI, Claude Desktop, ... – call KiCad tools: list projects, read schematics/PCBs, run ERC/DRC, export a BOM or netlist, and with some servers also edit the design. KiCad itself has no built-in MCP support. The servers below are community projects that wrap `kicad-cli` or KiCad's Python API. They are not from the KiCad team, so read their code before running them and pin a commit or tag.

| Server | Language | What it does | Needs |
|--------|----------|--------------|-------|
| [lamaalrajih/kicad-mcp](https://github.com/lamaalrajih/kicad-mcp) | Python (uv) | **Read-only analysis**: project discovery, netlist, BOM, DRC (via `kicad-cli`), board thumbnails, circuit pattern recognition | Python 3.10+, `uv`, KiCad 9+ |
| [mixelpixx/KiCAD-MCP-Server](https://github.com/mixelpixx/KiCAD-MCP-Server) | TypeScript (npm) | **Authoring**: schematic capture, placement, routing, copper pours, autorouting, Gerber/3D/position export. It drives KiCad's own Python (`pcbnew`) and **modifies files**. | Node.js 18+, KiCad 9+/10 with its bundled Python, `setup-windows.ps1` in the repo |

Start with the read-only one. Check each repo's README for the current requirements. Both are evolving quickly, and I have not tested them with KiCad 10.0.1 on this machine.

### 6.1 Prerequisites

```powershell
git --version
python --version                         # 3.10 or newer (3.13 is installed)
node --version                           # only for the authoring server (v22 is installed)
winget install --id=astral-sh.uv -e      # uv, the Python package/venv manager used by lamaalrajih/kicad-mcp (alternative: pipx install uv)
uv --version                             # open a new PowerShell if it is not found
```

KiCad 10 must be installed (section 1) and `C:\Program Files\KiCad\10.0\bin\kicad-cli.exe` must work. Install the MCP servers **outside** the electronics repo, e.g. in `C:\home\orri\tools`, so they are not committed with the projects.

### 6.2 Install lamaalrajih/kicad-mcp (analysis)

```powershell
cd C:\home\orri\tools
git clone https://github.com/lamaalrajih/kicad-mcp.git
cd kicad-mcp
# git checkout <tag or commit>           # pin a reviewed version
uv sync                                  # creates .venv (the repo's `make install` does the same with uv; Windows has no make by default)
Copy-Item .env.example .env
```

Edit `.env` (absolute paths, comma-separated):

```
KICAD_SEARCH_PATHS=C:\home\orri\electronics\circuits,C:\home\orri\electronics\pcb,C:\home\orri\electronics\projects
KICAD_APP_PATH=C:\Program Files\KiCad\10.0
```

(`KICAD_USER_DIR` can override the KiCad user directory. The server's `docs\configuration.md` lists all variables.) Test that it starts; it waits for an MCP client on stdin, so stop it with Ctrl+C:

```powershell
.\.venv\Scripts\python.exe main.py
```

### 6.3 Register the server in VS Code (GitHub Copilot Chat)

Workspace-level config in `C:\home\orri\electronics\.vscode\mcp.json` (or **MCP: Add Server…** from the Command Palette, or **MCP: Open User Configuration** for all workspaces):

```json
{
  "servers": {
    "kicad": {
      "type": "stdio",
      "command": "C:\\home\\orri\\tools\\kicad-mcp\\.venv\\Scripts\\python.exe",
      "args": ["C:\\home\\orri\\tools\\kicad-mcp\\main.py"],
      "env": {
        "KICAD_SEARCH_PATHS": "C:\\home\\orri\\electronics\\circuits",
        "KICAD_APP_PATH": "C:\\Program Files\\KiCad\\10.0"
      }
    }
  }
}
```

Then:

1. Use the **Start** CodeLens above the server in `mcp.json`, or **MCP: List Servers ▸ kicad ▸ Start Server**. *Show Output* displays the server log.
2. Open Copilot Chat in **Agent** mode and select the tools icon (*Configure Tools*) to see and enable the `kicad` tools.
3. Ask, for example: *"List my KiCad projects"*, *"Run DRC on circuits/compassv1"*, *"Generate a BOM for esp32htv0"*. Approve each tool call when asked.

Use absolute paths and `\\` in JSON. A relative or undefined working directory is a common reason for a server that does not start. If you commit `.vscode\mcp.json`, keep machine-specific paths out of it, or put the server in the *user* configuration instead.

### 6.4 Register the server in Copilot CLI or Claude Desktop

* **Copilot CLI**: run `/mcp add` in an interactive session, or edit the MCP config file in the Copilot config folder (`%USERPROFILE%\.copilot\mcp-config.json`), using the same `command`/`args`/`env` as above under the key `mcpServers`:
  ```json
  { "mcpServers": { "kicad": { "type": "local", "command": "C:\\home\\orri\\tools\\kicad-mcp\\.venv\\Scripts\\python.exe", "args": ["C:\\home\\orri\\tools\\kicad-mcp\\main.py"], "tools": ["*"] } } }
  ```
  Check the current format with `/mcp` or the Copilot CLI documentation.
* **Claude Desktop**: *Settings ▸ Developer ▸ Edit Config* (`%APPDATA%\Claude\claude_desktop_config.json`), add the same `command`/`args` under `mcpServers`, and restart Claude Desktop.

### 6.5 Optional: authoring server (mixelpixx/KiCAD-MCP-Server)

```powershell
cd C:\home\orri\tools
git clone https://github.com/mixelpixx/KiCAD-MCP-Server.git
cd KiCAD-MCP-Server
.\setup-windows.ps1                      # checks KiCad/Node/Python, installs dependencies, builds dist\index.js
```

If the script does not find KiCad 10 (it may look in `%LOCALAPPDATA%\Programs\KiCad` instead of `C:\Program Files\KiCad`), run the steps by hand: `npm install`, `npm run build`, and install the Python requirements with **KiCad's bundled** Python, not the system one:

```powershell
& "C:\Program Files\KiCad\10.0\bin\python.exe" -m pip install -r requirements.txt
```

Register it (VS Code `mcp.json`) with the Node entry point and KiCad's Python path (verify the variable names in the repo README):

```json
{
  "servers": {
    "kicad-author": {
      "type": "stdio",
      "command": "node",
      "args": ["C:\\home\\orri\\tools\\KiCAD-MCP-Server\\dist\\index.js"],
      "env": {
        "NODE_ENV": "production",
        "PYTHONPATH": "C:\\Program Files\\KiCad\\10.0\\bin\\Lib\\site-packages",
        "LOG_LEVEL": "info"
      }
    }
  }
}
```

Safety rules for an authoring server:

* **Commit first** (`git status` clean), let the LLM edit a branch, and review the result with `git diff`. KiCad files are text, so diffs work.
* **Close the project in KiCad** while the LLM writes to the files (or use the experimental live IPC mode, if the server supports it), and reopen it afterward. Otherwise KiCad can overwrite the changes.
* Run ERC/DRC and look at the schematic/PCB yourself; LLM-generated nets, footprints and pin assignments must be checked against the datasheets before ordering boards.
* Keep the custom libraries (`GOS`, `Sparkfun`) in the library tables (see [README.md](./README.md)), so generated parts can be found.

### 6.6 Update or remove an MCP server

```powershell
cd C:\home\orri\tools\kicad-mcp
git pull                                 # or: git fetch --tags; git checkout <tag>
uv sync                                  # update dependencies; for the Node server: npm install; npm run build
```

Restart the server from VS Code (**MCP: List Servers ▸ kicad ▸ Restart Server**). After a **KiCad major upgrade** (e.g. 10.0 → 11.0) update `KICAD_APP_PATH`, the bundled Python path and `PYTHONPATH` in the configuration. To remove: delete the server entry from `mcp.json`, and delete the cloned folder.

### 6.7 MCP troubleshooting

* **Server does not start** – run the same `command` and `args` in PowerShell and read the error. Use absolute paths. Check `uv sync` finished and `.venv\Scripts\python.exe` exists.
* **Server starts but finds no projects** – `KICAD_SEARCH_PATHS` must be absolute and point to folders containing `.kicad_pro` files. Check `KICAD_APP_PATH` and that `kicad-cli.exe` exists under `bin`.
* **Tools not visible in Copilot Chat** – use Agent mode, enable the tools in *Configure Tools*, and make sure MCP is allowed by your organization's Copilot policy (*MCP servers in Copilot*).
* **`uv` / `node` not found in the server process** – VS Code needs a restart after installing them so that the new `PATH` is picked up.
* **KiCad 10 incompatibility** – these projects target KiCad 9; if a tool fails with an API or file-format error, check the repo's issues for KiCad 10 support, or use the newest release.

## 7. Troubleshooting

* **Red `!` in the library table** – wrong path or the variable is not defined: *Preferences ▸ Configure Paths*, or edit the table entry's *Library Path*.
* **Symbols/footprints "not found" after upgrading** – the project uses the old library nickname. Add the library with the same nickname (`GOS`, `Sparkfun`) in the new version's tables (section 2) or in the project tables.
* **Project saved with a newer version cannot be opened in the old one** – restore from git (`git checkout -- <file>`) and open it with the old version, or upgrade.
* **Python plugins missing** – re-install them from PCM or copy them to `%USERPROFILE%\Documents\KiCad\10.0\scripting\plugins` (the scripting folder is also version-specific); check *PCB Editor ▸ Preferences ▸ Action Plugins*.
* **3D models not displayed** – the 3D library was not installed (rerun the installer and add the component), or `KICAD10_3DMODEL_DIR` points to a wrong folder.
* **Slow start/lag** – update the graphics driver. Switch between the OpenGL and Cairo canvas in *Preferences ▸ Common ▸ Graphics*, and disable *hardware acceleration* if the canvas flickers.
* **Docs** – https://docs.kicad.org/ (manuals per version) and https://forum.kicad.info/ (support).
