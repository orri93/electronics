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
R[Regulator 3.3 V] --> B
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
| Voltage Regulator | LD1117S33TR                                 | [Search](https://www.digikey.com/en/products/result?keywords=LD1117S33TR)          | [LD1117](https://www.st.com/content/ccc/resource/technical/document/datasheet/a5/c3/3f/c9/2b/15/40/49/CD00002116.pdf/files/CD00002116.pdf/jcr:content/translations/en.CD00002116.pdf) |
| MCU               | STM32C031C6T6 (LQFP48)                      | [Search](https://www.digikey.com/en/products/result?keywords=STM32C031C6T6)        | [STM32C031x4/x6](https://www.st.com/resource/en/datasheet/stm32c031c6.pdf)                                                                                                             |
| Microphone        | CMA-4544PF-W                                | [Search](https://www.digikey.com/en/products/result?keywords=CMA-4544PF-W)         | [CMA-4544PF-W](https://www.sameskydevices.com/product/audio/microphones/electret-condenser/cma-4544pf-w)                                                                                |
| Mic Preamp        | MCP6001T-I/OT                               | [Search](https://www.digikey.com/en/products/result?keywords=MCP6001T-I%2FOT)      | [MCP6001](https://www.microchip.com/en-us/product/MCP6001)                                                                                                                             |
| Display           | 0.96" SSD1306 OLED 128×64, I2C module       |                                                                                    |                                                                                                                                                                                        |
| Encoder           | Rotary encoder module, Alps EC11E + switch  | [Search](https://www.digikey.com/en/products/result?keywords=EC11E)                |                                                                                                                                                                                        |
| Debug Connector   | Conn_ST_STDC14, Samtec FTSH-107-01-L-DV-K   | [Search](https://www.digikey.com/en/products/result?keywords=FTSH-107-01-L-DV-K)   | [UM2448 STLINK-V3SET](https://www.st.com/resource/en/user_manual/um2448-stlinkv3set-debuggerprogrammer-for-stm8-and-stm32-stmicroelectronics.pdf)                                       |
| Potentiometers    | 2 × 10 kΩ linear (Sensitivity, Speed)       |                                                                                    |                                                                                                                                                                                        |
| LEDs (v0)         | 9 × coloured, 2 × white, 20 × low current   |                                                                                    |                                                                                                                                                                                        |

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
* **v1**: the PWM outputs drive constant-current drivers or MOSFET switches for
  high-power LED COBs on heatsinks. The chase and flash outputs can switch
  MOSFETs for additional lamps. The power supply will be designed separately.

### Test Points (v0)

Add test points for 3V3, GND, the mic preamp output (PA0), and the I2C SCL and
SDA lines.

Open Questions
--------------

* The exact colour assignment for the nine channels.
* The physical layout of the chase bar and the flash LEDs.
* v1 power supply and LED driver topology for the COBs.

Decisions
---------

* Audio input is the electret microphone only. There is no line-level audio
  input in v0 or v1.

References
----------

* [STM32C031x4/x6 datasheet (DS13867)](https://www.st.com/resource/en/datasheet/stm32c031c6.pdf)
* [RM0490 STM32C0 reference manual](https://www.st.com/resource/en/reference_manual/rm0490-stm32c0x1-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)
* [Jostykit catalog](../jostykit/README.md)
* [Electronic Compass](compass.md), a related STM32C031 project
