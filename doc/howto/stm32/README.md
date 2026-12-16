# STM32 – Create, configure, build and flash a project with STM32CubeMX

Install and upgrade steps are in [INSTALL.md](./INSTALL.md). This page covers the daily workflow: **CubeMX** to configure and generate a CMake project, **VS Code** (STM32Cube extension) or a terminal to build, flash and debug.

Reference project in this repo that was created with exactly this flow: [src/stm32c031-experiment02](../../../src/stm32c031-experiment02) (NUCLEO-C031C6, `STM32C031C6Tx`, toolchain *CMake*).

## 1. Create a project in CubeMX

1. Start **STM32CubeMX** (Start menu, or `C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeMX\STM32CubeMX.exe`).
2. **File ▸ New Project…** and choose one of:
   * **Board Selector** – for a Nucleo/Discovery board (e.g. `NUCLEO-C031C6`). Answer *Yes* to *Initialize all peripherals with their default mode* so that the LED, user button and the ST-LINK virtual COM port are set up.
   * **MCU Selector** – for a custom board. Search the part number (e.g. `STM32C031C6T6`) and double-click it.
3. If prompted, let CubeMX download the firmware package (*STM32Cube_FW_xx*). It is stored in `%USERPROFILE%\STM32Cube\Repository`.

## 2. Configure in CubeMX

**Pinout & Configuration** tab:

| Where | What |
|-------|------|
| *System Core ▸ SYS* | **Debug: Serial Wire**. Never leave this on *No Debug*, or the chip can no longer be debugged/flashed over SWD without using BOOT0/connect-under-reset. Timebase source: `SysTick` (or a spare timer when using an RTOS). |
| *System Core ▸ RCC* | Choose HSE/LSE (crystal, bypass clock source) or leave on the internal oscillators. |
| *System Core ▸ GPIO* | Set pin labels (*User Label*, e.g. `LED_GREEN`). They become `LED_GREEN_Pin` and `LED_GREEN_GPIO_Port` in `main.h`. |
| *Connectivity* (USART, I2C, SPI, ...) | Enable the peripherals and parameters. Add DMA/NVIC interrupts under the peripheral's tabs. |
| *Middleware and Software Packs* | FreeRTOS, FatFs, USB, etc. when needed. |
| Pins in the chip view | Click a pin to assign a function. Right-click ▸ *Enter User Label*. |

**Clock Configuration** tab: set the source and PLL values, enter the target frequency in the HCLK box and press Enter to let the solver resolve it. Fix any red values (flash latency, peripheral limits).

**Project Manager** tab:

| Section | Setting |
|---------|---------|
| *Project* | **Project Name** (e.g. `my-project`), **Project Location** (short path without spaces, e.g. `C:\home\orri\electronics\src`), **Toolchain / IDE = CMake**. Optionally pick the *Firmware package* version and tick **Use Default Firmware Location**. |
| *Project* | Minimum **Heap Size** and **Stack Size** (e.g. `0x200` / `0x400`; raise them for `printf` or RTOS use). |
| *Code Generator* | **Copy only the necessary library files** (small project), **Generate peripheral initialization as a pair of '.c/.h' files per peripheral** (clean structure), and **Keep User Code when re-generating**. |
| *Advanced Settings* | Choose *LL* instead of *HAL* per peripheral when you want it. Optionally enable *Register Callback* where used. |

Optional: **Tools** tab ▸ *Power Consumption Calculator*, *DDR*… (family specific).

Save the configuration with **File ▸ Save Project** (writes `<name>.ioc`), then press **GENERATE CODE**. Choose *Open Folder* to see the result.

## 3. What is generated

```
my-project/
  my-project.ioc              # CubeMX configuration (commit this)
  CMakeLists.txt              # top-level; add your own sources here
  CMakePresets.json           # presets: Debug, Release (Ninja, build\<preset>)
  cmake/gcc-arm-none-eabi.cmake  # toolchain files
  cmake/stm32cubemx/CMakeLists.txt  # generated lists of drivers and startup/sources
  Core/Inc  Core/Src          # main.c, stm32xxxx_it.c, stm32xxxx_hal_msp.c, system_*.c ...
  Drivers/                    # CMSIS + HAL/LL
  startup_stm32xxxx.s         # startup code
  STM32xxxx_FLASH.ld          # linker script
  build/                      # created by the build (ignored by git)
```

Rules for editing generated code:

* Put your own code **only** between `/* USER CODE BEGIN … */` and `/* USER CODE END … */`. Everything else is overwritten on regeneration.
* Put larger application code in your own files and add them to the top-level `CMakeLists.txt` (`target_sources(${CMAKE_PROJECT_NAME} PRIVATE app/app.c)`), not in `cmake/stm32cubemx/CMakeLists.txt`.
* Commit `.ioc`, `Core/`, `cmake/`, `CMakeLists.txt`, `CMakePresets.json`, `.vscode/`. Do not commit `build/`.

To change the configuration later, open the `.ioc` in CubeMX, edit, and press **GENERATE CODE** again. Commit first and review `git diff` afterwards.

## 4. Open and build in VS Code

1. Open the folder: `code C:\home\orri\electronics\src\my-project` (or **File ▸ Open Folder**). Accept *Trust* and select the CMake preset (**Debug** or **Release**) when asked. The extension's settings use the bundle tools (`cube-cmake`, Ninja, `starm-clangd`), so nothing else needs to be installed.
2. Build: **CMake: Build** (F7 / *Build* in the status bar), or **STM32Cube: Build** from the *STM32Cube* view or palette. After editing the `.ioc` or CMake files use **CMake: Delete Cache and Reconfigure**.
3. The result is `build\Debug\<project>.elf` (+ `.map`). Memory usage (Flash/RAM) is printed at the end of the link step. Use the **STM32Cube Build Analyzer** view for a graphical overview.

### Build from a terminal (without the VS Code extension UI)

The tools are bundles, not on `PATH`. The extension ships a `cube` launcher that exposes them:

```powershell
$cube = "$env:USERPROFILE\.vscode\extensions\stmicroelectronics.stm32cube-ide-core-1.6.0-win32-x64\resources\binaries\win32\x86_64\cube.exe"   # version folder changes with extension updates
& $cube --list                       # bundles and the commands they provide
cd C:\home\orri\electronics\src\my-project
& $cube cmake --preset Debug         # configure
& $cube cmake --build --preset Debug # build (add --clean-first for a rebuild, -v for verbose)
```

Release build: use `--preset Release`. A convenient alias for the session: `Set-Alias cube $cube`.

## 5. Flash

### 5.1 From VS Code (recommended)

Press **F5** with the launch configuration **STM32Cube: Launch ST-Link GDB Server** (created by the extension in `.vscode\launch.json`). It builds first (`preBuild`), flashes the `.elf`, runs to `main` and halts at the first line there. Press F5 again (continue) to run. Use **Run ▸ Start Without Debugging** (Ctrl+F5) in order to flash and run.

### 5.2 With STM32CubeProgrammer CLI

```powershell
& $cube programmer -l st-link                                    # list connected ST-LINK probes
& $cube programmer -c port=SWD -w build\Debug\my-project.elf -v -rst   # connect, write, verify, reset
& $cube programmer -c port=SWD mode=UR -w build\Debug\my-project.elf -rst   # connect under reset (chip locked up / SWD pins reused)
& $cube programmer -c port=SWD -e all                            # mass erase
& $cube programmer -c port=SWD -r32 0x08000000 0x100             # read 256 bytes of flash
```

The equivalent GUI is **STM32CubeProgrammer** (installed as a bundle; the extension can also open it from the *STM32Cube* view).

### 5.3 GDB server and GDB manually

```powershell
# terminal 1: ST-LINK gdbserver bundle (path from `& $cube --list`)
& "$env:LOCALAPPDATA\stm32cube\bundles\stlink-gdbserver\7.14.0+st.2\bin\ST-LINK_gdbserver.exe" -p 61234 -d -cp "$env:LOCALAPPDATA\stm32cube\bundles\programmer\2.24.0+st.1\bin"
# terminal 2
& $cube arm-none-eabi-gdb build\Debug\my-project.elf
(gdb) target remote :61234
(gdb) load
(gdb) monitor reset
(gdb) continue
```

## 6. Useful extras

| Task | How |
|------|-----|
| Serial output | Nucleo/Discovery boards expose a virtual COM port on the ST-LINK (check Device Manager). Open it with the *Serial Monitor* extension (115200 8N1 by default). Enable the USART in CubeMX (Asynchronous) on the pins wired to the ST-LINK VCP. |
| `printf` support | Add `-u _printf_float` for floats only if needed. Redirect with `_write()`/`__io_putchar()` to a UART. Increase heap/stack. |
| Peripheral registers | *STM32Cube registers* view in the debug session (uses the SVD files from the `cortex-svd` bundle). |
| RTOS awareness | *STM32Cube RTOS* view when FreeRTOS is enabled. |
| Add a file/library | Edit `target_sources`, `target_include_directories` and `target_link_libraries` in the top-level `CMakeLists.txt`. |
| Optimization level | Debug: `-Og -g3`, Release: `-O2` (see the presets and `cmake\gcc-arm-none-eabi.cmake`). |
| Reproducible CubeMX run from the command line | `STM32CubeMX.exe -q script.txt` with a script containing `config load <path>\my-project.ioc`, `project generate`, `exit` (scripted regeneration, see the CubeMX user manual UM1718). |
| Format / lint | `.clangd` is created by the extension; keep one language server (clangd or cpptools) active. |

## 7. Troubleshooting

* **`No ST-Link detected`** – check the cable (it must carry data), replug, close other programs/debug sessions that use the probe, update the ST-LINK firmware (`& $cube --list` shows the `stlink-upgrader` bundle; or use STM32CubeProgrammer ▸ *Firmware upgrade*).
* **`Error: Unable to get core ID` / cannot connect** – SWD pins disabled by the firmware or the MCU is asleep: hold the board's reset button and connect under reset (`mode=UR`), or use BOOT0 to boot the system bootloader and mass erase.
* **Build error: toolchain not found / `cube-cmake` not found** – the bundles are not installed; open *Bundles Manager* in the *STM32Cube* view (see [INSTALL.md](./INSTALL.md)).
* **Stale build after upgrading toolchain or regenerating the CMake files** – delete `build\<preset>` and reconfigure.
* **`region 'FLASH' overflowed`** – use the Release preset, enable size optimization (`-Os`), drop `printf` float support and unused middleware, then check with the Build Analyzer.
* **Code disappeared after regeneration** – it was outside `USER CODE` sections. Recover it from git (`git diff`, `git checkout -p`) and move it into those sections or into your own source files.
* **Missing firmware package when opening an old `.ioc`** – CubeMX offers to download the exact version or to migrate to the installed one. See *Help ▸ Manage embedded software packages*.
