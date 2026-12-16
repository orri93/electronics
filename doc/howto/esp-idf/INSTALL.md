# ESP-IDF – Install and upgrade (Windows)

Current setup:

| Variable | Value |
|----------|-------|
| `IDF_PATH` | `C:\esp\v6.0.1\esp-idf` (git clone, tag `v6.0.1`) |
| `IDF_TOOLS_PATH` | `C:\Espressif\tools` |
| `IDF_PYTHON_ENV_PATH` | `C:\Espressif\tools\python\v6.0.1\venv` |
| Offline tool archives | `C:\Espressif\dist` |
| PowerShell profile | `C:\Espressif\tools\Microsoft.v6.0.1.PowerShell_profile.ps1` |
| VS Code extension | `espressif.esp-idf-extension` (2.3.0 installed) |

This layout is created by **EIM** (ESP-IDF Installation Manager, the official installer). Each ESP-IDF version gets its own `C:\esp\<version>\esp-idf`, its own Python venv (`...\python\<version>\venv`) and its own PowerShell profile. The tools in `C:\Espressif\tools` are shared between versions. Run every command in a standalone PowerShell, not in a VS Code terminal.

## 1. Prerequisites

* Windows 10/11 x64 with PowerShell 5.1 or 7.
* Git for Windows (`git --version`).
* Python 3 is only needed if you use the manual method (section 3); EIM installs its own.
* Long paths enabled (recommended):
  ```powershell
  # elevated PowerShell
  New-ItemProperty -Path HKLM:\SYSTEM\CurrentControlSet\Control\FileSystem -Name LongPathsEnabled -Value 1 -PropertyType DWORD -Force
  git config --system core.longpaths true
  ```
* Keep install paths short, without spaces or non-ASCII characters.
* Optional: add `C:\Espressif\tools` and `C:\esp` to the antivirus exclusions to speed up builds.
* USB driver for your board's USB-UART chip (CP210x or CH340) if the COM port does not appear.

## 2. Install with EIM (recommended)

Install EIM itself (GUI and/or CLI):

```powershell
winget install Espressif.EIM        # GUI (eim_gui)
winget install Espressif.EIM-CLI    # CLI (eim)
# if the ids differ: winget search eim
```

Alternatively download it from https://docs.espressif.com/projects/esp-idf-installation-manager/ (installer for Windows).

Install ESP-IDF with the GUI (start *EIM* from the Start menu and pick the version, target chips and install path) or with the CLI:

```powershell
eim list                                   # installed versions
eim install -i v6.0.1                      # install a version (interactive prompts for path/targets)
eim install --help                         # all options (targets, install path, mirrors, ...)
eim wizard                                 # text-mode guided installer
eim select v6.0.1                          # choose the active version (used by IDEs)
```

When it finishes, EIM writes the activation script, e.g. `C:\Espressif\tools\Microsoft.v6.0.1.PowerShell_profile.ps1`, and registers the installation in `%USERPROFILE%\.espressif\eim_idf.json`.

Load the environment and test:

```powershell
. C:\Espressif\tools\Microsoft.v6.0.1.PowerShell_profile.ps1
idf.py --version
```

(Details in [README.md](./README.md): create, configure, build.)

## 3. Manual install (without EIM)

Use this to reproduce the layout by hand or to track a branch.

```powershell
mkdir C:\esp\v6.0.1; cd C:\esp\v6.0.1
git clone -b v6.0.1 --recursive https://github.com/espressif/esp-idf.git
cd esp-idf

$env:IDF_TOOLS_PATH = 'C:\Espressif\tools'      # where compilers, cmake, ninja and the venv go
.\install.ps1 esp32,esp32s3                      # or: all
. .\export.ps1                                   # activate in the current shell
idf.py --version
```

`install.ps1` downloads the toolchains to `IDF_TOOLS_PATH` (archives are cached in `IDF_TOOLS_PATH\dist`) and creates the Python venv. `export.ps1` must be run in every new shell. For permanent activation use the EIM-generated profile instead. For an offline install, copy the archives from `C:\Espressif\dist` into `%IDF_TOOLS_PATH%\dist` before running `install.ps1`.

## 4. Upgrade ESP-IDF

Prefer a **side-by-side install** of the new version. The old one keeps working for existing projects, and you can switch back at any time.

### 4.1 With EIM

```powershell
eim list                                   # what is installed
eim install -i v6.0.2                      # new version in C:\esp\v6.0.2 with its own venv and profile
eim select v6.0.2                          # make it the active one (VS Code extension follows this)
. C:\Espressif\tools\Microsoft.v6.0.2.PowerShell_profile.ps1
idf.py --version
```

Update EIM itself with `winget upgrade Espressif.EIM Espressif.EIM-CLI` (or the GUI's update prompt).

Check which versions exist: https://github.com/espressif/esp-idf/releases (release notes list breaking changes) and the support policy at https://github.com/espressif/esp-idf/blob/master/SUPPORT_POLICY.md.

### 4.2 Manually (in-place within the same major/minor release line)

```powershell
. C:\Espressif\tools\Microsoft.v6.0.1.PowerShell_profile.ps1
cd $env:IDF_PATH
git fetch --tags
git checkout v6.0.2
git submodule update --init --recursive
.\install.ps1 esp32,esp32s3                # fetch any new/changed tools, rebuild the venv if needed
. .\export.ps1
idf.py --version
```

A new minor/major version should rather be installed side-by-side (4.1 or section 3 with a new folder) because its Python venv and tool versions differ.

### 4.3 Migrating an existing project

```powershell
cd C:\path\to\my_project
idf.py fullclean
Remove-Item -Recurse -Force .\managed_components, .\dependencies.lock -ErrorAction SilentlyContinue
idf.py set-target esp32s3                  # regenerates sdkconfig for the new IDF
idf.py menuconfig                          # review new/renamed options (compare with git diff of sdkconfig.defaults)
idf.py build
```

Read the *Migration guide* for the version in the ESP-IDF docs; the major releases rename APIs and Kconfig options.

### 4.4 Remove or repair

```powershell
eim list
eim remove v6.0.1          # remove one installation (see: eim remove --help)
eim fix v6.0.1             # repair a broken installation
eim purge                  # remove everything EIM installed (use with care)
```

Manual removal: delete `C:\esp\<version>`, `C:\Espressif\tools\python\<version>` and the matching `Microsoft.<version>.PowerShell_profile.ps1`. Old compilers under `C:\Espressif\tools\<tool>\<ver>` can be deleted when no installed version uses them. The profile's `PATH` lists the ones in use.

## 5. VS Code extension (Espressif IDF)

Install:

```powershell
code --install-extension espressif.esp-idf-extension
code --list-extensions --show-versions | Select-String espressif
```

or *Extensions* (Ctrl+Shift+X) → search **ESP-IDF** by Espressif Systems → *Install*.

Configure to use the existing installation:

1. Install ESP-IDF with EIM first (section 2). The extension reads the EIM registry (`%USERPROFILE%\.espressif\eim_idf.json`) and uses the version selected with `eim select`.
2. In VS Code: Ctrl+Shift+P → **ESP-IDF: Select Current ESP-IDF Version** (or **ESP-IDF: Open ESP-IDF Installation Manager**). Pick `v6.0.1`.
3. If it does not find the installation, run **ESP-IDF: Configure ESP-IDF Extension** → *Use existing setup*, and enter:
   * ESP-IDF path: `C:\esp\v6.0.1\esp-idf`
   * Tools path: `C:\Espressif\tools`
   * Python: `C:\Espressif\tools\python\v6.0.1\venv\Scripts\python.exe`

   This is stored in user settings (`idf.espIdfPathWin`, `idf.toolsPathWin`, `idf.pythonInstallPath` in the Settings UI, search "idf").
4. Per project, set the chip and port in the status bar (**ESP-IDF: Set Espressif Device Target**, **Select Port to Use**) and use the status-bar buttons or commands **ESP-IDF: Build Your Project**, **Flash Your Project**, **Monitor Your Device**, **SDK Configuration Editor (menuconfig)**.
5. Optional: install the C/C++ extension (`ms-vscode.cpptools`) or clangd. Run **ESP-IDF: Generate clangd configuration** or point `C_Cpp.default.compileCommands` to `build\compile_commands.json`.

Upgrading:

* The extension auto-updates through VS Code; force it with `code --install-extension espressif.esp-idf-extension --force`.
* After installing a new ESP-IDF version (section 4), switch with **ESP-IDF: Select Current ESP-IDF Version** (or `eim select <version>`), then reload the window (**Developer: Reload Window**) and run **ESP-IDF: Full Clean** in each project before rebuilding.
* A VS Code terminal is only activated for ESP-IDF through the extension (**ESP-IDF: Open ESP-IDF Terminal**); the plain PowerShell workflow in this folder is independent of VS Code.

## 6. Verify the whole setup

```powershell
. C:\Espressif\tools\Microsoft.v6.0.1.PowerShell_profile.ps1
$env:IDF_PATH; $env:IDF_TOOLS_PATH; $env:IDF_PYTHON_ENV_PATH
idf.py --version
idf.py --list-targets
cd $env:TEMP
Copy-Item -Recurse $env:IDF_PATH\examples\get-started\hello_world .\hello_world
cd .\hello_world
idf.py set-target esp32; idf.py build
```

A successful build ends with *Project build complete* and produces `build\hello_world.bin`.

## 7. Troubleshooting

* **`eim` not recognized** – reopen PowerShell after installing, or use the full path from `Get-Command eim`. The profile reads it at load time only if it is on `PATH`.
* **Download failures / slow mirror** – see `eim install --help` for mirror options, or use the cached archives in `C:\Espressif\dist`.
* **Python or pip errors after upgrading Windows Python** – the venv is built for one Python; run `eim fix <version>` (EIM) or delete `C:\Espressif\tools\python\<version>` and rerun `install.ps1`.
* **Stale `PATH` (wrong compiler/idf.py)** – open a fresh PowerShell and load only one profile per session.
* **`git submodule` errors** – `git submodule update --init --recursive --force` in `$env:IDF_PATH`.
* **Docs** – https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/windows-setup.html and https://github.com/espressif/vscode-esp-idf-extension
