# STM32 – Install and upgrade (Windows)

Current setup (detected on this machine):

| Component | Location / version |
|-----------|--------------------|
| STM32CubeMX | `C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeMX` (6.19.0-RC3) |
| CubeMX user data and log | `%USERPROFILE%\.stm32cubemx` (`STM32CubeMX.log`, favorites) |
| MCU firmware packages | `%USERPROFILE%\STM32Cube\Repository` (e.g. `STM32Cube_FW_C0_V1.4.1`) |
| VS Code extension pack | `stmicroelectronics.stm32-vscode-extension` 3.12.0 (*STM32Cube for VS Code*) |
| Extension components | `stm32cube-ide-core`, `-build-cmake`, `-bundles-manager`, `-clangd`, `-debug-*gdbserver`, `-project-manager`, `-registers`, `-rtos`, `-build-analyzer` |
| Bundles (toolchain etc.) | `%LOCALAPPDATA%\stm32cube\bundles` (Arm GNU toolchain 15.3.1+st.1, CMake 4.3.1+st.1, STM32CubeProgrammer, ST-LINK gdbserver, OpenOCD, Ninja, clangd, SVD files) |

The workflow is: **CubeMX** configures pins, clocks and middleware and generates a CMake project. **VS Code** with the STM32Cube extension builds, flashes and debugs it. The toolchain comes from the extension's bundles, so no separate STM32CubeIDE or CubeCLT install is needed. Install in this order: CubeMX, the VS Code extension, then the board drivers.

## 1. Prerequisites

* Windows 10/11 x64, administrator rights for the CubeMX installer.
* A free **myST account** (needed to download CubeMX and firmware packages): https://www.st.com
* Java is **not** needed; CubeMX ships its own JRE.
* VS Code (stable) and Git.
* Short project paths without spaces or non-ASCII characters (CMake and the toolchain are sensitive to this).
* An ST-LINK debugger (on-board on Nucleo/Discovery boards). Its USB driver is installed with the **ST-LINK server** bundle or **STM32CubeProgrammer**. Update the ST-LINK firmware when asked.

## 2. Install STM32CubeMX

1. Download *STM32CubeMX* for Windows from https://www.st.com/en/development-tools/stm32cubemx.html (login required). Unzip and run `SetupSTM32CubeMX-<version>-Win.exe` as administrator.
2. Install to the default folder `C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeMX`.
3. Start CubeMX and open **Help ▸ Manage embedded software packages** (Alt+U). Install the firmware package for your MCU family, e.g. *STM32CubeC0* or *STM32CubeF4*. Packages are stored in `%USERPROFILE%\STM32Cube\Repository` (see **Help ▸ Updater Settings** for the repository folder).
4. In **Help ▸ Updater Settings** enable automatic update checks, and set a proxy if needed.
5. Check which version you have under **Help ▸ About**.

Packages can also be installed from a downloaded zip, e.g. the files `stm32cube_fw_c0_v141.zip` in the repository folder: **Help ▸ Manage embedded software packages ▸ From Local…**.

## 3. Install the STM32Cube for VS Code extension

```powershell
code --install-extension stmicroelectronics.stm32-vscode-extension
code --list-extensions --show-versions | Select-String stmicroelectronics
```

or open Extensions (Ctrl+Shift+X) and search for **STM32Cube for Visual Studio Code** (publisher *STMicroelectronics*). It is an extension pack, so the `stm32cube-ide-*` components listed above are installed with it. The extension also needs these Microsoft extensions, which are already installed here:

* `ms-vscode.cmake-tools` (CMake Tools)
* `ms-vscode.cpptools` (C/C++, or use the bundled `stm32cube-ide-clangd` instead)
* `ms-vscode.vscode-serial-monitor` (optional, for UART output)

On the first start the extension's **Bundles Manager** downloads the toolchain and tools into `%LOCALAPPDATA%\stm32cube\bundles`. Let it finish, then check **STM32Cube ▸ Manage bundles** (or the *STM32Cube* view in the Activity Bar) that these are installed: *GNU tools for STM32*, *CMake*, *Ninja*, *STM32CubeProgrammer*, *ST-LINK gdbserver*, *OpenOCD* (optional) and *clangd*.

Tell the extension where CubeMX is (needed for *Open in CubeMX* / project configuration), in Settings (search "stm32cube") or in the *STM32Cube* view setup page: `C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeMX\STM32CubeMX.exe`.

## 4. Create and build the first project

1. In CubeMX: **File ▸ New Project**, pick the MCU or board (an ST-LINK board gets a ready-made pin setup), configure pins/clocks/middleware.
2. **Project Manager** tab: set the project name and a short location, set **Toolchain / IDE** to **CMake** (the STM32CubeIDE for VS Code flow). Optionally choose *Copy only the necessary library files*. Click **GENERATE CODE**.
3. In VS Code: **File ▸ Open Folder…** on the generated project, or **STM32Cube: Import a CMake project** from the *STM32Cube* view.
4. Select the CMake preset (Debug/Release) when asked, then run **CMake: Build** (or the *Build* button in the status bar):
   ```powershell
   # same thing from a standalone PowerShell, using the bundle tools
   $b = "$env:LOCALAPPDATA\stm32cube\bundles"
   & "$b\cmake\4.3.1+st.1\bin\cmake.exe" --preset Debug
   & "$b\cmake\4.3.1+st.1\bin\cmake.exe" --build --preset Debug
   ```
   (adjust the bundle versions to what is installed; the preset names come from `CMakePresets.json`).
5. Flash/debug: press **F5** with the generated *STM32Cube: STLINK-GDB Server* launch configuration, or flash with CubeProgrammer:
   ```powershell
   & "$env:LOCALAPPDATA\stm32cube\bundles\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe" -c port=SWD -w build\Debug\<project>.elf -rst
   ```
6. To change pins or peripherals later, open the `.ioc` file in CubeMX (right-click ▸ *Open in STM32CubeMX*, or double-click it) and regenerate. Only code between the `USER CODE BEGIN` and `USER CODE END` markers is preserved.

## 5. Upgrade

Upgrade each part independently; the project-level `.ioc` file records which firmware package and CubeMX version it was generated with.

### 5.1 STM32CubeMX

* **Help ▸ Check for Updates** (Alt+U ▸ *Updater settings*) shows new CubeMX versions and installs them in place.
* Or download the new installer from the ST website and run it over the old install (admin rights). It keeps `%USERPROFILE%\.stm32cubemx` and the firmware repository.
* Release-candidate builds (like the current 6.19.0-RC3) are shown only if allowed in the updater settings. Switch to a stable build when available.

### 5.2 MCU firmware packages (STM32Cube_FW_*)

* CubeMX: **Help ▸ Manage embedded software packages**, press *Refresh*, tick the new version of your family, *Install Now*. Old versions stay in `%USERPROFILE%\STM32Cube\Repository`. Delete unused ones with *Remove* in the same dialog.
* Update an existing project to the new package: open its `.ioc` in CubeMX, a dialog offers *Migrate*. Alternatively set the version under **Project Manager ▸ Project ▸ Firmware package**, then **GENERATE CODE**. Commit before regenerating, and review `git diff` (user code in the `USER CODE` sections is kept, other files are overwritten).

### 5.3 VS Code extension and bundles

* The extension updates through VS Code (Extensions view ▸ *Update*, or enable auto-update). Command line:
  ```powershell
  code --install-extension stmicroelectronics.stm32-vscode-extension --force
  ```
* Bundles (compiler, CMake, CubeProgrammer, ST-LINK gdbserver, ...) are updated in the *Bundles Manager*. Open it from the *STM32Cube* view (**Manage bundles**) or the command palette (**STM32Cube: Manage bundles**), choose the new version, then reload the window. Several versions can coexist under `%LOCALAPPDATA%\stm32cube\bundles\<name>\<version>`, so you can roll back by selecting the older one. Remove old bundles there when disk space matters.
* After a toolchain upgrade, reconfigure CMake once: **CMake: Delete Cache and Reconfigure**, then rebuild with **CMake: Clean Rebuild**.
* Update the **ST-LINK firmware** of the board when the extension/CubeProgrammer asks, or with *STM32CubeProgrammer ▸ Firmware upgrade* (the `stlink-upgrader` bundle).

### 5.4 Uninstall / reset

* CubeMX: *Settings ▸ Apps ▸ STM32CubeMX ▸ Uninstall*, or `C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeMX\Uninstaller`. Remove `%USERPROFILE%\.stm32cubemx` to reset settings, and `%USERPROFILE%\STM32Cube\Repository` to remove the firmware packages.
* Extension: `code --uninstall-extension stmicroelectronics.stm32-vscode-extension`, and then delete the related `stmicroelectronics.stm32cube-ide-*` extensions and `%LOCALAPPDATA%\stm32cube` if you want a clean state.

## 6. Verify the setup

```powershell
$b = "$env:LOCALAPPDATA\stm32cube\bundles"
Get-ChildItem $b                                  # installed bundles
Get-ChildItem $b\gnu-tools-for-stm32\*\bin -Filter arm-none-eabi-gcc.exe | ForEach-Object { & $_.FullName --version }
Get-ChildItem $b\cmake\*\bin -Filter cmake.exe | ForEach-Object { & $_.FullName --version }
Get-ChildItem $b\programmer\*\bin -Filter STM32_Programmer_CLI.exe | ForEach-Object { & $_.FullName --version }   # prints the version
& "$b\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe" -l st-link         # lists connected ST-LINK probes
```

Then create a project for your board in CubeMX (CMake toolchain), open it in VS Code, build, and flash with F5. A blinking LED example (`HAL_GPIO_TogglePin` in the main loop) is a quick end-to-end test.

## 7. Troubleshooting

* **CubeMX cannot download packages** – check the login (myST) and the proxy in *Updater Settings*; or install the package from a local zip.
* **CubeMX log** – `%USERPROFILE%\.stm32cubemx\STM32CubeMX.log`.
* **`arm-none-eabi-gcc` / `cmake` not found in VS Code** – the bundles are not installed or were not selected; open the *Bundles Manager*, install them, then reload the window. The extension adds the bundle paths to the VS Code terminal and CMake kits automatically; a standalone PowerShell does not have them on `PATH`, so use the full bundle paths as in section 6.
* **ST-LINK not detected** – replug, try another cable/port, update the ST-LINK firmware, close other tools using the probe (CubeProgrammer, another debug session), and check with `STM32_Programmer_CLI.exe -l st-link`.
* **Debug session fails to start** – verify that the *ST-LINK gdbserver* and *ST-LINK server* bundles are installed, and that the `.elf` path in `launch.json` exists after a build.
* **IntelliSense errors** – use the *CMake Tools* provider or the `stm32cube-ide-clangd` extension, and do not run two C/C++ language servers on the same project.
* **Docs** – CubeMX: https://www.st.com/en/development-tools/stm32cubemx.html, VS Code extension: https://marketplace.visualstudio.com/items?itemName=stmicroelectronics.stm32-vscode-extension, ST wiki *STM32CubeIDE for Visual Studio Code*: https://wiki.st.com/stm32mcu/wiki/STM32StepByStep:Getting_started_with_STM32_:_STM32_step_by_step
