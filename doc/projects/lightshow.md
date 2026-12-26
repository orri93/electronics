Light Show
==========

A modern, programmable home light show built around an STM32C031C6T6 (LQFP48).
It reproduces most of the classic Jostykit light-show and lighting kits in one
unit. These include the sound-to-light, three- and four-channel bass/mid/treble,
chaser, strobe and flasher kits listed in the
[Jostykit catalog AT series](../jostykit/README.md#at--control-timers-and-lighting).
The firmware switches between predefined programs, and a program can be a
sequence of modes.

Hardware Versions
-----------------

| Version | KiCad Project                                       | Purpose                                                                                                                     |
| ------- | --------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------- |
| v0      | [circuits/lightshowv0](../../circuits/lightshowv0/) | Prototype circuit and PCB with test points. Low-power indicator LEDs driven directly from the MCU for firmware development. |
| v1      | circuits/lightshowv1 (planned)                      | Closer to the final version: high-power LED COBs on heatsinks, constant-current LED drivers, and a dedicated power supply.   |

Functional Diagram
------------------

```mermaid
graph LR
M(Electret Mic) --> P[Mic Preamp] -->|ADC| B[MCU]
K[[Pots: Sensitivity, Speed]] -->|ADC| B
U[[Encoder + MODE Button]] --> B
B -->|PWM x9| C[[Color LEDs]]
B -->|PWM x2| S[[Strobe LEDs]]
B -->|GPIO x8| H[[Chase LED Bar]]
B -->|GPIO x11| F[[Flash LEDs]]
B -->|I2C| D[[OLED Display]]
G[ST-LINK STDC14] <-->|SWD + VCP| B
R[3.3 V: v0 LDO, v1 buck from 24 V] --> B
```

Jostykit Models to Emulate
--------------------------

| Jostykit Model     | Original Function                       | Light Show Mode                                                                                             |
| ------------------ | --------------------------------------- | ----------------------------------------------------------------------------------------------------------- |
| AE4, AT15          | Flasher, automatic flasher              | Flasher: fixed rate on/off on one or more channels                                                          |
| AT60, AT460        | Single-channel light show (Monolite)    | Sound to light: one channel follows the audio level                                                         |
| AT65, AT365, AT465 | Three-channel light show (Superlite)    | Bass / mid / treble, each band drives its own colour channel                                                |
| AT464              | Four-channel sound-activated light show | Four frequency bands to four channels                                                                       |
| AT468              | Quadrolite four-channel chaser          | Running light on the 8-LED chase bar or the colour channels, fixed speed (Speed pot) or stepped by the beat |
| AT366, AT466       | Miniature strobe, Strobolite            | Strobe: short white flashes on one or both strobes, fixed rate, alternating, or triggered by bass peaks     |
| AT470              | Multi-lite six-channel lighting mixer   | Six channels with individual brightness and fades                                                           |
| AT474              | Colorlite digital light show            | Programmed colour patterns and sequences                                                                    |

Firmware Concept
----------------

* **Modes** are the basic effects in the table above, such as sound to light,
  three bands, chaser, strobe and flasher.
* **Programs** are predefined, sequential lists of steps. Each step selects a
  mode, its parameters and a duration, then moves to the next step. A program
  can therefore switch between modes, such as chaser, then bass/mid/treble,
  then strobe bursts.
* The **MODE button** steps through the predefined programs. It switches PB2
  to ground and has no external pull-up, so the firmware must configure PB2 as
  an input with the internal pull-up enabled (`GPIO_PULLUP`), active low, and
  debounce it. The **encoder** navigates the display menu and adjusts
  parameters. The encoder push switch selects and confirms.
* **Audio analysis**: the ADC samples the preamp output on a timer trigger at
  approximately 16 kHz. Fixed-point IIR band-pass filters split the signal into
  bass (< 250 Hz), mid (250 Hz to 2 kHz) and treble (> 2 kHz) envelopes.
  The Cortex-M0+ has no FPU. An automatic gain control and the Sensitivity pot
  scale the envelopes. Peak detection on the bass band provides the beat used
  for strobe and chaser stepping.
* **Lights**: the nine colour channels and two strobes use hardware PWM.
  The two strobes can flash together, alternate, or follow the bass and treble
  peaks. The eight chase LEDs on PB8 to PB15 occupy one byte of GPIOB, so
  one BSRR write updates the whole running-light pattern. The eleven flash
  LEDs are switched on and off, or dimmed coarsely by software PWM from a
  timer interrupt.
* **Settings** such as the last program and parameters are stored in the last
  flash page because the STM32C031 has no EEPROM.
* **Resources**: 32 KB flash and 12 KB RAM. The SSD1306 frame buffer uses 1 KB.

Components
----------

| Function          | Component                                   | Digi Key                                                                           | Datasheet                                                                                                                                                                              |
| ----------------- | ------------------------------------------- | ---------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Regulator (v0)    | LD1117S33TR                                 | [Search](https://www.digikey.com/en/products/result?keywords=LD1117S33TR)          | [LD1117](https://www.st.com/content/ccc/resource/technical/document/datasheet/a5/c3/3f/c9/2b/15/40/49/CD00002116.pdf/files/CD00002116.pdf/jcr:content/translations/en.CD00002116.pdf) |
| MCU               | STM32C031C6T6 (LQFP48)                      | [Search](https://www.digikey.com/en/products/result?keywords=STM32C031C6T6)        | [STM32C031x4/x6](https://www.st.com/resource/en/datasheet/stm32c031c6.pdf)                                                                                                             |
| Microphone        | CMA-4544PF-W                                | [Search](https://www.digikey.com/en/products/result?keywords=CMA-4544PF-W)         | [CMA-4544PF-W](https://www.sameskydevices.com/product/audio/microphones/electret-condenser/cma-4544pf-w)                                                                                |
| Mic Preamp        | MCP6001T-I/OT                               | [Search](https://www.digikey.com/en/products/result?keywords=MCP6001T-I%2FOT)      | [MCP6001](https://www.microchip.com/en-us/product/MCP6001)                                                                                                                             |
| Display           | 0.96" SSD1306 OLED 128×64, I2C module       |                                                                                    |                                                                                                                                                                                        |
| Encoder           | Rotary encoder module, Alps EC11E + switch  | [Search](https://www.digikey.com/en/products/result?keywords=EC11E)                |                                                                                                                                                                                        |
| Debug Connector   | Conn_ST_STDC14, Samtec FTSH-107-01-L-DV-K   | [Search](https://www.digikey.com/en/products/result?keywords=FTSH-107-01-L-DV-K)   | [UM2448 STLINK-V3SET](https://www.st.com/resource/en/user_manual/um2448-stlinkv3set-debuggerprogrammer-for-stm8-and-stm32-stmicroelectronics.pdf)                                       |
| Potentiometers    | 2 × 10 kΩ linear (Sensitivity, Speed)       |                                                                                    |                                                                                                                                                                                        |
| LEDs (v0)         | 9 × coloured, 2 × white, 20 × low current   |                                                                                    |                                                                                                                                                                                        |
| LED COBs (v1)     | 30 × 10 W COB, 9–12 V, driven at 700 mA     |                                                                                    |                                                                                                                                                                                        |
| COB Driver (v1)   | 30 × TPS92515HV, one per show output        | [Search](https://www.digikey.com/en/products/result?keywords=TPS92515HV)           | [TPS92515x](https://www.ti.com/lit/ds/symlink/tps92515hv.pdf)                                                                                                                          |
| Power Supply (v1) | Mean Well UHP-350-24, 24 V 14.6 A, fanless  | [Search](https://www.digikey.com/en/products/result?keywords=UHP-350-24)           |                                                                                                                                                                                        |
| Logic Buck (v1)   | LMR51606, 1.1 MHz FPWM version (SOT-23-6)   | [Search](https://www.digikey.com/en/products/result?keywords=LMR51606)             | [LMR516xx](https://www.ti.com/lit/ds/symlink/lmr51606.pdf)                                                                                                                             |

MCU Pin Connection
------------------

The STM32C031 has no TIM2. All 11 independent hardware PWM outputs are used:
TIM1 (4), TIM3 (4), TIM14, TIM16 and TIM17. TIM3 also triggers the ADC
(TIM3_TRGO), so its four colour channels run at the audio sample rate. At
16 kHz and a 48 MHz timer clock the duty cycle still has about 3000 steps. The
two strobes have a timer each (TIM16 and TIM17), so each can make its own
precise one-pulse flash. Every remaining GPIO drives an on/off LED: an eight
LED chase bar and eleven flash LEDs.

| Function       | GPIO | MCU Pin | AF / Peripheral | Device   | Device Signal | Device Pin | Notes                                                     |
| -------------- | ---- | ------- | --------------- | -------- | ------------- | ---------- | --------------------------------------------------------- |
| VREF+          |      |  5      |                 | Supply   | 3V3           |            | From 3V3 through 10 Ω, with 1 µF + 100 nF to GND           |
| VDD            |      |  6      |                 | Supply   | 3V3           |            | 4.7 µF + 100 nF close to the pin                          |
| VSS            |      |  7      |                 | Supply   | GND           |            |                                                           |
| RESET          | PF2  | 10      | NRST            | Prog     | ~RST          | 12         | 100 nF to GND and a reset push button                     |
| SWDIO          | PA13 | 35      | AF0 SWDIO       | Prog     | JTMS/SWDIO    | 4          | SWD programming and debugging                             |
| SWCLK          | PA14 | 36      | AF0 SWCLK       | Prog     | JCLK/SWCLK    | 6          | Shared with BOOT0                                         |
| VCP TX         | PA2  | 13      | AF1 USART2_TX   | Prog     | VCP_TX        | 14         | Debug console through the ST-LINK virtual COM port        |
| VCP RX         | PA3  | 14      | AF1 USART2_RX   | Prog     | VCP_RX        | 13         |                                                           |
| Target VCC     |      |         |                 | Prog     | VCC           | 3          | 3V3 sense for the ST-LINK; pins 5, 7 and 11 to GND        |
| Audio In       | PA0  | 11      | ADC_IN0         | MCP6001T | VOUT          | 1          | Preamp output biased at half of 3V3_AUDIO, RC low-pass    |
| Sensitivity    | PA1  | 12      | ADC_IN1         | Pot      | Wiper         |            | Audio sensitivity                                         |
| Speed          | PA5  | 16      | ADC_IN5         | Pot      | Wiper         |            | Chaser, flasher and strobe speed                          |
| LED Colour 1   | PA8  | 28      | AF2 TIM1_CH1    | LED      |               |            | Bass, for example red                                     |
| LED Colour 2   | PA9  | 29      | AF2 TIM1_CH2    | LED      |               |            | Mid, for example green                                    |
| LED Colour 3   | PA10 | 32      | AF2 TIM1_CH3    | LED      |               |            | Treble, for example blue                                  |
| LED Colour 4   | PA11 | 33      | AF2 TIM1_CH4    | LED      |               |            | Channel 4, for example yellow                             |
| LED Colour 5   | PA6  | 17      | AF1 TIM3_CH1    | LED      |               |            | PWM period shared with the ADC trigger                    |
| LED Colour 6   | PA7  | 18      | AF4 TIM14_CH1   | LED      |               |            |                                                           |
| LED Colour 7   | PB0  | 19      | AF1 TIM3_CH3    | LED      |               |            | PWM period shared with the ADC trigger                    |
| LED Colour 8   | PB1  | 20      | AF1 TIM3_CH4    | LED      |               |            | PWM period shared with the ADC trigger                    |
| LED Colour 9   | PC7  | 31      | AF1 TIM3_CH2    | LED      |               |            | PWM period shared with the ADC trigger                    |
| LED Strobe 1   | PD1  | 39      | AF2 TIM17_CH1   | LED      |               |            | White, one-pulse mode for short and precise flashes       |
| LED Strobe 2   | PD0  | 38      | AF2 TIM16_CH1   | LED      |               |            | White, one-pulse mode for short and precise flashes       |
| LED Chase 1    | PB8  | 47      | GPIO            | LED      |               |            | Running light bar, GPIOB bit 8                            |
| LED Chase 2    | PB9  | 48      | GPIO            | LED      |               |            | GPIOB bit 9                                               |
| LED Chase 3    | PB10 | 22      | GPIO            | LED      |               |            | GPIOB bit 10                                              |
| LED Chase 4    | PB11 | 23      | GPIO            | LED      |               |            | GPIOB bit 11                                              |
| LED Chase 5    | PB12 | 24      | GPIO            | LED      |               |            | GPIOB bit 12                                              |
| LED Chase 6    | PB13 | 25      | GPIO            | LED      |               |            | GPIOB bit 13                                              |
| LED Chase 7    | PB14 | 26      | GPIO            | LED      |               |            | GPIOB bit 14                                              |
| LED Chase 8    | PB15 | 27      | GPIO            | LED      |               |            | GPIOB bit 15                                              |
| LED Flash 1    | PC13 |  1      | GPIO            | LED      |               |            |                                                           |
| LED Flash 2    | PC14 |  2      | GPIO            | LED      |               |            | No LSE crystal                                            |
| LED Flash 3    | PC15 |  3      | GPIO            | LED      |               |            | No LSE crystal                                            |
| LED Flash 4    | PF3  |  4      | GPIO            | LED      |               |            |                                                           |
| LED Flash 5    | PF0  |  8      | GPIO            | LED      |               |            | No HSE crystal, the MCU runs on HSI48                     |
| LED Flash 6    | PF1  |  9      | GPIO            | LED      |               |            | No HSE crystal, the MCU runs on HSI48                     |
| LED Flash 7    | PA4  | 15      | GPIO            | LED      |               |            |                                                           |
| LED Flash 8    | PA12 | 34      | GPIO            | LED      |               |            | Default mapping, PA10 is not remapped to this pin         |
| LED Flash 9    | PA15 | 37      | GPIO            | LED      |               |            |                                                           |
| LED Flash 10   | PD2  | 40      | GPIO            | LED      |               |            |                                                           |
| LED Flash 11   | PD3  | 41      | GPIO            | LED      |               |            |                                                           |
| I2C SCL        | PB6  | 45      | AF6 I2C1_SCL    | OLED     | SCL           |            | 4.7 kΩ pull-up                                            |
| I2C SDA        | PB7  | 46      | AF6 I2C1_SDA    | OLED     | SDA           |            | 4.7 kΩ pull-up                                            |
| Encoder A      | PB4  | 43      | GPIO EXTI4      | Encoder  | CLK (A)       | 1          | 10 kΩ pull-up on the module, debounced in firmware        |
| Encoder B      | PB5  | 44      | GPIO EXTI5      | Encoder  | DT (B)        | 2          | 10 kΩ pull-up on the module, debounced in firmware        |
| Encoder Switch | PB3  | 42      | GPIO EXTI3      | Encoder  | SW            | 3          | Select and confirm, 10 kΩ pull-up on the module           |
| Encoder VCC    |      |         |                 | Encoder  | +3V3          | 4          | Module powered from 3V3                                   |
| Encoder GND    |      |         |                 | Encoder  | GND           | 5          |                                                           |
| MODE           | PB2  | 21      | GPIO EXTI2      | Button   |               |            | Next program, to GND, internal pull-up required           |
| Status LED     | PC6  | 30      | GPIO            | LED      |               |            | Heartbeat and error indication                            |

All 48 pins are used and there are no spare pins. The v0 PCB provides test
points instead. The MCU runs on the internal HSI48 oscillator because PF0, PF1,
PC14 and PC15 drive LEDs and are not available for crystals.

Circuit Notes
-------------

### Microphone Preamp

The [v0 Audio sheet](../../circuits/lightshowv0/audio.kicad_sch) uses the following
starting values, to be verified on the prototype:

* `3V3_AUDIO` is filtered through 47 Ω with 47 µF to ground. The electret is
  biased through 2.2 kΩ and AC coupled through a 1 µF film capacitor to U3.
* Two 10 kΩ resistors and 10 µF set `VMID` to half of `3V3_AUDIO`. A 47 kΩ
  resistor biases U3's non-inverting input from `VMID`.
* The feedback leg uses 10 kΩ in series with a 100 kΩ trimmer. The inverting
  input returns to ground through 2.2 kΩ and 22 µF in series, giving unity DC
  gain and an adjustable midband gain of about 5.5–51. Set the trimmer for
  loud-signal headroom; the PA1 sensitivity pot scales the envelopes in firmware.
* U3's output reaches PA0 via `AUDIO_ADC` through 1 kΩ, with 47 nF to ground
  at PA0 (about 3.4 kHz cutoff). VREF+ has its own 10 Ω, 1 µF, and 100 nF
  supply filter. Keep those capacitors close to the MCU.
* Capacitor types are chosen so they do not pick up sound. X7R and other
  high-k MLCCs are piezoelectric and microphonic, so keep them out of the
  signal path:

  | Ref | Value  | Type                                  | Footprint                      |
  | --- | ------ | ------------------------------------- | ------------------------------ |
  | C4  | 47 µF  | Aluminium electrolytic, 6.3 V or more | `CP_Elec_5x5.4`                |
  | C5  | 100 nF | X7R MLCC, supply decoupling           | 1206                           |
  | C6  | 1 µF   | PET or PP film, 5 mm pitch            | `C_Rect_L7.2mm_W3.5mm_P5.00mm` |
  | C7  | 22 µF  | Aluminium electrolytic, + toward R5   | `CP_Elec_4x5.4`                |
  | C8  | 47 nF  | C0G/NP0 MLCC                          | 1206                           |
  | C9  | 10 µF  | Aluminium electrolytic, + on `VMID`   | `CP_Elec_4x5.4`                |

  Avoid tantalum capacitors here. A surge or reverse-bias failure can short
  them, and they offer no audio advantage over electrolytics at these values.
* With no sound, TP6 (`VMID`), TP7 (`PREAMP OUT`), and TP8 (`AUDIO ADC`)
  should all settle near half of `3V3_AUDIO`. Check for clipping at TP7
  and TP8 with loud audio and the LED PWM running.

### Sensitivity and Speed Potentiometers

Use one **10 kΩ linear-taper potentiometer** for each control. Linear taper
gives roughly equal ADC steps for equal turns of the knob; any nonlinear
sensitivity or speed response can be set in firmware.

* Wire each pot as a voltage divider between `3V3` and GND. Connect the
  clockwise end to `3V3` so turning clockwise raises the ADC reading. Connect
  the Sensitivity wiper to PA1 (`ADC_IN1`) and the Speed wiper to PA5
  (`ADC_IN5`). Do not power the pots from the filtered `VREF+` node.
* Each pot draws about 0.33 mA from `3V3` and has a maximum nominal wiper
  source impedance of 2.5 kΩ at mid-travel. For 12-bit reads, use at least
  12.5 ADC clock cycles of acquisition time on these inputs. The
  [STM32C031 datasheet](https://www.st.com/resource/en/datasheet/stm32c031c6.pdf)
  allows up to 4.7 kΩ at that setting with a 35 MHz ADC clock.

### Rotary Encoder Module

The [Rotary Encoder Module sheet](../../circuits/lightshowv0/rotary-encoder.kicad_sch)
is reused from an earlier project. It runs from 3V3 and connects through a
5-pin header (J2):

| J2 Pin | Signal  | Encoder Pin | MCU  |
| ------ | ------- | ----------- | ---- |
| 1      | CLK     | A           | PB4  |
| 2      | DT      | B           | PB5  |
| 3      | SW      | S1          | PB3  |
| 4      | +3V3    |             |      |
| 5      | GND     | C, S2       |      |

* CLK, DT and SW each have a 10 kΩ pull-up to 3V3 on the module (R12 to R14),
  so the MCU's internal pull-ups are not needed. The encoder common (C) and
  the switch return (S2) go to ground, so all three signals are active low.
* The module has no RC filters. The firmware decodes CLK and DT with a
  quadrature state machine, which ignores contact bounce, and debounces SW.
* The module's Alt push button (SW3) is wired in parallel with the encoder
  switch and drives the same SW line. It is not a separate input.

### LED Drive

* **v0**: low-power indicator LEDs are driven directly from the GPIOs (active
  high), each through its own 680 Ω series resistor (R15 to R45). They stand
  in for the v1 COB drivers during firmware development, so brightness is not
  important. There are 30 show LEDs (9 colour, 2 strobe, 8 chase and 11 flash)
  plus the status LED. The MCU's absolute maximum ratings are 20 mA per pin
  and 80 mA for the sum of all sourced current.
* With 680 Ω, the highest current is about 2.3 mA per LED, for a red LED
  (V<sub>f</sub> ≈ 1.8 V) at the regulator's 3.37 V maximum output. Higher-V<sub>f</sub>
  LEDs draw less: about 0.5 mA for white or blue (V<sub>f</sub> ≈ 3.0 V).
  All 31 LEDs on at once draw at most about 71 mA, under the 80 mA limit.
  Do not lower any resistor without redoing this budget.
* **v1**: every show output drives its own constant-current COB driver. See
  [LED COBs (v1)](#led-cobs-v1) and [COB Driver (v1)](#cob-driver-v1).

### LED COBs (v1)

v1 uses individual **10 W LED COBs**, not COB strips, one COB per show output.

* A 10 W white COB gives about 900–1100 lm, similar to a 75 W incandescent
  bulb. In a dimmed living room that is bright for a flash and more than
  enough for colour washes. Coloured COBs give fewer lumens per watt but are
  still clearly visible.
* A 10 W COB at the planned drive current makes about 5–6 W of heat. A passive
  heatsink of about 5 K/W or better, with thermal paste, keeps it cool. A
  30 W COB needs a large finned heatsink, and 50–100 W COBs need a fan, which
  is audible in a living room. Fan noise would also reach the microphone.
* 50–100 W COBs (5000–10000 lm) are flood or stage lights. In a living room
  they cause glare.
* Typical cheap 10 W COBs are rated 9–12 V at 900 mA (three chips in series,
  three in parallel). Drive them at **700 mA** (about 78 %) for a longer life
  and less heat. Datasheet ratings of cheap COBs are often optimistic.
* There are 30 show outputs, so the supply and heat budget, not brightness,
  sets the limit. Worst case with every channel fully on:

  | Item                                          | Value                                      |
  | --------------------------------------------- | ------------------------------------------ |
  | LED power per COB, 700 mA × 9–12 V            | 6.3–8.4 W                                  |
  | LED power, 30 COBs                            | 189–252 W                                  |
  | Input power with drivers about 90 % efficient | 210–280 W                                  |
  | 24 V supply current                           | 8.8–11.7 A                                 |
  | Recommended 24 V supply                       | **350 W (14.6 A)**, rated for pulsed loads |

  Use the measured forward voltage of the chosen COBs at 700 mA and the
  driver efficiency at that operating point to finalise the figure. Three RGB
  COBs on the colour channels instead of nine single-colour COBs lower the
  worst case by about 50 W. A firmware limit on how many channels run at full
  brightness at once allows a smaller supply, but the supply must still
  survive a firmware fault, so keep its over-current protection.
* Colour channels can use either single-colour 10 W COBs or **10 W RGB COBs**
  with about 300 mA per colour. Three RGB COBs use exactly the nine colour PWM
  channels. Red runs at about 6–7 V and green and blue at about 9–11 V. Set
  each driver for the rated current of its colour, with the same 70–80 % margin.
* All COBs must have a forward voltage of 18 V or less so they can share one
  24 V supply. Avoid 30–36 V COBs, which are common at 20 W and above.

### COB Driver (v1)

Each of the 30 show outputs (9 colour, 2 strobe, 8 chase and 11 flash) drives
one identical channel: a **TPS92515HV** hysteretic buck LED driver from the
24 V rail. Its PWM pin switches the LED current on and off. The MCU pin
connects directly to that PWM pin; no MOSFET or level shifter is needed.

```text
                          +24 V (bulk electrolytic + local X7R per channel)
                                │
                     ┌──────────┴─────────────┐
MCU pin ──100 Ω──┬───┤ PWM                    ├── LED+ ──┐
                 │   │ TPS92515HV buck stage  │       10 W COB
              100 kΩ │ (datasheet typical     │       on heatsink
                 │   │ application: L, diode/ ├── LED− ──┘
                 │   │ R_SENSE, R_OFF, VCC)   │
GND ─────────────┴───┤ GND                    │
                     └────────────────────────┘
```

Why this driver suits a light show:

* **Fast and silent PWM.** The TPS92515 takes PWM directly, with no soft start.
  Its PWM-to-switch delay is about 200 ns, so at the 16 kHz TIM3 rate (62.5 µs
  period) the shortest useful pulse is about 0.3 % duty. A 16 kHz PWM rate is
  at the edge of hearing and far above visible flicker, and it avoids banding
  on phone cameras. Low PWM rates such as 0.5–2 kHz make inductors and MLCCs
  buzz audibly at the PWM frequency. The microphone would hear that buzz and
  the sound-to-light modes would follow it.
* **Sharp flashes and strobes.** The current rises and falls within a few
  microseconds, so 1–5 ms one-pulse strobe flashes from TIM16 and TIM17 and
  beat-synchronised flashes keep their timing. Use no output capacitor, or only
  a small one (≤ 1 µF). A large output capacitor delays turn-on, leaves an
  afterglow, and causes a current spike if a COB is plugged in while powered.
* **3.3 V logic input.** The PWM threshold is about 1 V, so a 3.3 V GPIO
  drives it directly. The 100 Ω series resistor softens the edges, and the
  100 kΩ pull-down keeps every lamp **off** while the MCU is in reset, being
  programmed, or booting, because the STM32 pins are then high impedance.
  Do not use drivers whose dimming input turns the LED on when it floats.
* **Headroom.** The TPS92515HV accepts 5.5–65 V and up to 2 A. That leaves
  margin for hot-plug ringing on the 24 V input, and the same channel design
  could later drive 30–36 V COBs from a 48 V rail.
* **One design for all outputs.** The chase and flash GPIOs use the same
  channel and only switch it on and off. Only R_SENSE changes per channel:
  700 mA for 10 W COBs, or the colour's rated current for RGB COBs. Calculate
  R_SENSE, R_OFF and L from the TPS92515 datasheet design procedure or TI
  WEBENCH.

Alternatives considered:

| Option                                                 | Why not                                                                                                               |
| ------------------------------------------------------ | --------------------------------------------------------------------------------------------------------------------- |
| MOSFET switch and series resistor from a fixed voltage | COB forward voltage falls as it heats, so the current is not controlled and can run away                              |
| Linear current sink (MOSFET and op amp)                | Fast and silent, but from 24 V it wastes about (24 V − 10 V) × 0.7 A ≈ 10 W per channel, more than the COB's own heat |
| AL8860 and similar drivers such as PT4115              | AL8860: 0.1 ms soft start, PWM recommended below 500 Hz, and the CTRL pin turns the LED on when it floats             |
| Ready-made constant-current modules                    | Usable only if PWM works at 16 kHz and the module stays off when its dim input floats; many accept only about 1 kHz   |

Layout and system notes:

* **Grounding.** Keep the 24 V power ground, which carries up to about 12 A,
  separate from the MCU and audio ground. Join them at one star point. Route
  the LED currents away from the microphone, the preamp and PA0.
* **Load steps.** A beat-synchronised flash on many channels changes the
  24 V load by up to about 280 W in microseconds. Place bulk electrolytic
  capacitance on each group of drivers, and choose a supply rated for
  pulsed loads.
* **Acoustic noise.** Use shielded inductors. Mount the microphone away from
  the driver board and the supply so mechanical buzz does not trigger the
  sound-to-light modes.
* **Logic supply.** v1 drops the LD1117 and makes 3.3 V with a small buck
  converter from the 24 V rail. See [Logic Supply (v1)](#logic-supply-v1).
* **Heat.** Each driver dissipates about 0.5–0.9 W at 700 mA, up to about
  25 W for the whole board with every channel on, so the driver board
  needs airflow or copper area. Size each COB heatsink for continuous full
  brightness, because a mode can hold a lamp fully on.
* **Firmware.** Map brightness through a gamma table because the eye's
  response is non-linear. Software PWM on the chase and flash GPIOs is too
  slow to be inaudible, so use them on and off only. Limit the strobe rate to
  3 Hz or less by default, because faster white flashes can trigger
  photosensitive epilepsy. Firmware can also limit how many channels run at
  full brightness at once so a smaller supply is enough.

### Power Supply (v1)

v1 runs from one enclosed, **fanless 24 V switching supply** from a known
brand, sized for the worst case in [LED COBs (v1)](#led-cobs-v1): about 280 W
input with every channel fully on.

| Option                               | Rating                  | Notes                                                                            |
| ------------------------------------ | ----------------------- | -------------------------------------------------------------------------------- |
| **Mean Well UHP-350-24** (preferred) | 24 V, 14.6 A, 350 W     | Fanless, active PFC, about 94 % efficient, 90–264 VAC input, slim 31 mm case     |
| 2 × Mean Well LRS-200-24             | 24 V, 8.8 A, 211 W each | Fanless. Each supply feeds its own half of the channels (about 15 COBs)          |
| 1 × Mean Well LRS-200-24             | 24 V, 8.8 A, 211 W      | Only with a firmware limit of about half the channels at full brightness at once |

* **Fanless.** A fan is audible in a living room, and the microphone would
  pick it up and trigger the sound-to-light modes. The common LRS-350-24 has
  the same 24 V, 14.6 A rating but a built-in fan, so it is not used.
* **Two supplies.** Never connect the 24 V outputs of two supplies together.
  Split the drivers into two groups, one per supply, and join only the
  grounds at the star point.
* **Constant voltage only.** The TPS92515HV channels already regulate the LED
  current, so the supply must be a constant-voltage type. Do not use
  constant-current LED drivers, such as Mean Well HLG or LPC parts in
  constant-current mode.
* **Avoid** cheap unbranded "LED power supplies", which are often over-rated
  and poorly protected, and open-frame supplies outside a closed, earthed
  enclosure. A 12 V supply is too low for 9–12 V COBs.
* **Overload.** Mean Well supplies shut down and retry on overload (hiccup
  mode). A firmware fault that turns every lamp on makes the supply retry
  instead of failing.
* **Pulsed loads.** Beat flashes step the load from near 0 to about 280 W in
  microseconds. Keep the bulk capacitance on the driver board within the
  supply's start-up limits. The UHP-350 takes 2–3 s to start at full load.
  Because `3V3` is made from the 24 V rail, the show simply starts that much
  later after power-on.
* **Output adjustment.** The UHP-350 output adjusts from 22.8 V to 25.2 V.
  Leave it at 24 V.

Wiring:

* **Mains side.** Use a panel IEC inlet with a fuse and switch, connect the
  protective earth to the supply's earth terminal, and strain-relieve the
  mains cable. Keep mains wiring away from the low-voltage wiring, or keep the
  supply in its own enclosure and run only 24 V to the light show.
* **24 V side.** Use at least 14 AWG (2.5 mm²) wire for up to about 15 A.
  Use a keyed, polarised 24 V connector, because the drivers have no reverse
  polarity protection. Fuse each group of drivers, for example 5 A per group
  of about eight channels. Place a TVS diode such as SMBJ33A across the 24 V
  input. Its 33 V standoff is above the 25.2 V maximum supply setting, and its
  clamp of about 53 V is below the 65 V rating of the TPS92515HV and the
  logic buck. Every capacitor on the 24 V rail must be rated above that
  clamp: use 63 V or higher electrolytics and 100 V X7R ceramics, including
  the bulk and per-channel driver capacitors. A 100 V X7R ceramic also keeps
  more of its capacitance at 24 V than a 50 V part. Return all grounds to the
  star point.

### Logic Supply (v1)

v1 drops the LD1117 and makes `3V3` directly from the 24 V rail with a
**TI LMR51606** synchronous buck converter. The 3.3 V load is small: the MCU,
the OLED (about 20 mA), the preamp, the pots, the encoder pull-ups, the status
LED, and the 30 driver pull-downs (about 1 mA in total). It stays under
about 60 mA. The LMR51606 supplies up to 0.6 A.

* **Why a buck.** Dropping 24 V to 3.3 V linearly at 60 mA wastes about
  1.2 W, too much for an SOT-223 LDO. The buck takes about 10 mA from 24 V.
* **Why the LMR51606.** It accepts 4–65 V, so it survives 24 V transients
  that pass the TVS. It comes in a hand-solderable SOT-23-6 package with
  internal compensation and soft start. It needs only a few external parts.
* **Use the FPWM version at 1.1 MHz.** It switches at a fixed frequency even
  at light load. The PFM version skips pulses at light load, and its burst
  rate can fall into the audio band and reach the microphone preamp. Check
  the orderable code in the datasheet's Device Comparison table.
* **The MCU stays up during flashes.** The buck regulates down to about 4.5 V
  input, so `3V3` does not sag when beat flashes pull the 24 V rail down.

```text
         D1          R1                   U1 LMR51606 (FPWM)
+24 V ──►|──────────/\/\/──┬─────┬─────┬── VIN            SW ──┬── L1 ──┬──────┬── 3V3
                           │     │     │                      │        │      │
                          C1    C2    C3   EN ── VIN       C4 │      C5,C6    R3
                           │     │     │                      │        │      │
                           │     │     │                 CB ──┘        │      ├── FB
                           │     │     │                               │      │
                           │     │     │                               │      R4
                           │     │     │                               │      │
GND ───────────────────────┴─────┴─────┴── GND ────────────────────────┴──────┴── GND
```

EN can also go to a resistor divider from VIN to set an under-voltage start
threshold. Without one, EN connects straight to VIN.

| Ref    | Value           | Notes                                                                                    |
| ------ | --------------- | ---------------------------------------------------------------------------------------- |
| U1     | LMR51606, FPWM  | 1.1 MHz, SOT-23-6                                                                        |
| D1     | B160 or SS16    | 60 V 1 A Schottky. Reverse-polarity protection for the logic supply only                 |
| R1     | 10 Ω            | With C1, filters 24 V load-step noise from the drivers. About 0.1 V drop at 10 mA        |
| C1     | 47 µF, 63 V     | Aluminium electrolytic. Damps the input filter and briefly holds up `3V3`                |
| C2, C3 | 4.7 µF, 100 nF  | 100 V X7R (4.7 µF in 1210), right at VIN and GND. At least 4.7 µF ceramic on VIN         |
| C4     | 100 nF          | Bootstrap capacitor, CB to SW                                                            |
| L1     | 10 µH           | Shielded, saturation current 1 A or more. Ripple about 0.26 A peak to peak at 24 V input |
| C5, C6 | 2 × 22 µF, 10 V | X7R output capacitors                                                                    |
| R3, R4 | 100 kΩ, 31.6 kΩ | 1 %. With V<sub>FB</sub> = 0.8 V, `3V3` = 0.8 V × (1 + 100 / 31.6) ≈ 3.33 V              |

* Check every value against the
  [LMR516xx datasheet](https://www.ti.com/lit/ds/symlink/lmr51606.pdf) or TI
  WEBENCH before building, especially V<sub>FB</sub>, the EN threshold, and
  the output capacitance needed for loop stability.
* **Layout.** Keep the VIN capacitors, SW node and L1 loop small, and keep
  the converter on the logic side of the star point, away from the mic, the
  preamp and PA0. The existing `3V3_AUDIO` filter (47 Ω and 47 µF) and the
  VREF+ filter (10 Ω, 1 µF and 100 nF) still filter the analog supplies. The
  1.1 MHz ripple is far above the 16 kHz ADC rate and the 3.4 kHz PA0 filter.
  The X7R capacitors here are away from the audio path, so their
  microphonics do not matter.
* **Start-up.** `3V3` comes up only after the 24 V supply has started, and
  the MCU boots then. The 100 kΩ pull-downs keep every lamp off until the
  firmware drives the PWM pins.

### Test Points (v0)

Add test points for 3V3, GND, the mic preamp output (PA0), and the I2C SCL and
SDA lines.

Open Questions
--------------

* The exact colour assignment for the nine channels.
* The physical layout of the chase bar and the flash LEDs.
* v1 COB part numbers, and single-colour or RGB COBs for the colour channels.
* v1 power supply: one UHP-350-24, two LRS-200-24, or a smaller supply with
  a firmware power limit.

Decisions
---------

* Audio input is the electret microphone only. There is no line-level audio
  input in v0 or v1.
* v1 uses individual 10 W LED COBs (not strips) on passive heatsinks, driven
  at about 70–80 % of rated current from a shared 24 V rail.
* Each v1 show output drives its own TPS92515HV constant-current buck driver
  through its PWM pin, with a pull-down so the lamps stay off during reset.
* v1 runs from a fanless, enclosed, constant-voltage 24 V supply from a known
  brand, about 350 W for the full 30-channel worst case.
* v1 drops the LD1117. An LMR51606 buck (FPWM, 1.1 MHz) makes `3V3` directly
  from the 24 V rail.

References
----------

* [STM32C031x4/x6 datasheet (DS13867)](https://www.st.com/resource/en/datasheet/stm32c031c6.pdf)
* [RM0490 STM32C0 reference manual](https://www.st.com/resource/en/reference_manual/rm0490-stm32c0x1-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)
* [Jostykit catalog](../jostykit/README.md)
* [Electronic Compass](compass.md), a related STM32C031 project
