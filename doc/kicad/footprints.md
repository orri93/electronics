KiCad Footprints
================

This guide highlights footprints reused across the KiCad boards in `circuits/`.
Counts are placements / board files, scanned from current `.kicad_pcb` files;
history, backup folders, and the pre-placement compass snapshot are excluded.
Footprints are included when they appear on at least three boards or have at
least five placements. Less-common diode and IC footprints already in this
guide are retained for reference.

Resistors
---------

| Type                  | Footprint                                                      | Placements / boards |
| --------------------- | -------------------------------------------------------------- | ------------------- |
| 1/4 W through-hole    | Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal | 40 / 2              |
| 1206 SMT              | Resistor_SMD:R_1206_3216Metric_Pad1.30x1.75mm_HandSolder       | 123 / 15            |
| 0805 SMT              | Resistor_SMD:R_0805_2012Metric_Pad1.20x1.40mm_HandSolder      | 32 / 1              |

Capacitors
----------

### Through-hole

| Type  | Footprint                                              | Placements / boards |
| ----- | ------------------------------------------------------ | ------------------- |
| 5/2.5 | Capacitor_THT:CP_Radial_D5.0mm_P2.50mm                 | 9 / 1               |
| 8/3.5 | Capacitor_THT:CP_Radial_D8.0mm_P3.50mm                 | 2 / 1               |

### Surface-mount technology (SMT)

| Type         | Footprint                                                 | Placements / boards |
| ------------ | --------------------------------------------------------- | ------------------- |
| 1206         | Capacitor_SMD:C_1206_3216Metric_Pad1.33x1.80mm_HandSolder | 43 / 8              |
| 0805         | Capacitor_SMD:C_0805_2012Metric_Pad1.18x1.45mm_HandSolder | 14 / 6              |
| 4 x 5.4 mm   | Capacitor_SMD:CP_Elec_4x5.4                               | 21 / 8              |
| 6.3 x 7.7 mm | Capacitor_SMD:CP_Elec_6.3x7.7                             | 3 / 3               |

Diodes
------

### Through-hole

| Type   | Footprint                                  | Placements / boards |
| ------ | ------------------------------------------ | ------------------- |
| 1N4148 | Diode_THT:D_DO-35_SOD27_P7.62mm_Horizontal | 4 / 2               |
| 1N4005 | Diode_THT:D_DO-41_SOD81_P10.16mm_Horizontal | 2 / 1              |

LEDs
----

### Through-hole

| Type | Footprint | Placements / boards |
| --- | --- | --- |
| 5 mm round | `LED_THT:LED_D5.0mm` | 97 / 2 |

### Surface-mount technology (SMT)

| Type | Footprint | Placements / boards |
| --- | --- | --- |
| 1206 (3216 metric), hand-solder pads | `LED_SMD:LED_1206_3216Metric_Pad1.42x1.75mm_HandSolder` | 45 / 5 |

The 1206 hand-solder footprint is the only SMT LED footprint found on the
current boards. It appears on [compassv0](../../circuits/compassv0/compassv0.kicad_pcb)
(16), [compassv1](../../circuits/compassv1/compassv1.kicad_pcb) (16),
[cmos4017with555v2](../../circuits/cmos4017with555v2/cmos4017with555v2.kicad_pcb)
(10), [signalforamtransv1](../../circuits/signalforamtransv1/signalforamtransv1.kicad_pcb)
(2), and [lm386audampv2](../../circuits/lm386audampv2/lm386audampv2.kicad_pcb)
(1). The [soundeffectr0 schematic](../../circuits/soundeffectr0/soundeffectr0.kicad_sch)
also assigns it to D6, which is not included in the board placement count.

Test points
-----------

| Type       | Footprint                                      | Placements / boards |
| ---------- | ---------------------------------------------- | ------------------- |
| Loop point | TestPoint:TestPoint_Loop_D2.50mm_Drill1.0mm   | 83 / 11             |

Integrated circuits
-------------------

### Through-hole

| Type           | Footprint                                            | Placements / boards |
| -------------- | ---------------------------------------------------- | ------------------- |
| DIP-8          | Package_DIP:DIP-8_W7.62mm                            | 9 / 1               |
| DIP-16 socket  | Package_DIP:DIP-16_W7.62mm_Socket_LongPads           | 9 / 1               |
| TO-92          | Package_TO_SOT_THT:TO-92_Inline                      | 6 / 3               |

### Surface-mount technology (SMT)

| Type            | Footprint                                      | Placements / boards |
| --------------- | ---------------------------------------------- | ------------------- |
| SOIC-8          | Package_SO:SOIC-8_3.9x4.9mm_P1.27mm           | 7 / 6               |
| SOIC-16         | Package_SO:SOIC-16_3.9x9.9mm_P1.27mm          | 2 / 2               |
| SO-16           | Package_SO:SO-16_3.9x9.9mm_P1.27mm            | 4 / 1               |
| SOIC-14         | Package_SO:SOIC-14_3.9x8.7mm_P1.27mm          | 1 / 1               |
| SOT-23          | Package_TO_SOT_SMD:SOT-23                       | 10 / 4              |
| SOT-23-3        | Package_TO_SOT_SMD:SOT-23-3                     | 5 / 1               |
| SOT-223-3       | Package_TO_SOT_SMD:SOT-223-3_TabPin2            | 5 / 5               |

Modules
-------

| Type        | Footprint                  | Placements / boards |
| ----------- | -------------------------- | ------------------- |
| ESP32-WROOM | RF_Module:ESP32-WROOM-32UE | 3 / 3               |

Connectors
----------

| Type                    | Footprint                                                            | Placements / boards |
| ----------------------- | -------------------------------------------------------------------- | ------------------- |
| Single pin              | Connector_Pin:Pin_D1.1mm_L8.5mm_W2.5mm_FlatFork                       | 31 / 4              |
| 1 x 2, 2.54 mm header   | Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical            | 18 / 6              |
| 1 x 3, 2.54 mm header   | Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical            | 3 / 3               |
| 1 x 4, 2.54 mm header   | Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical            | 11 / 5              |
| 1 x 5, 2.54 mm header   | Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical            | 4 / 4               |
| 1 x 2, 2.54 mm socket   | Connector_PinSocket_2.54mm:PinSocket_1x02_P2.54mm_Vertical            | 6 / 2               |
| Barrel jack             | Connector_BarrelJack:BarrelJack_Horizontal                             | 3 / 3               |
| Coax, 4-ground custom   | gos:COAX4GND_132203RP_AMP                                             | 3 / 3               |

Controls and configuration
--------------------------

| Type                    | Footprint                                                               | Placements / boards |
| ----------------------- | ----------------------------------------------------------------------- | ------------------- |
| 6 mm push button        | Button_Switch_THT:SW_PUSH_6mm                                           | 9 / 3               |
| Alps RK163 potentiometer | Potentiometer_THT:Potentiometer_Alps_RK163_Single_Horizontal            | 8 / 5               |
| Solder jumper           | Jumper:SolderJumper-2_P1.3mm_Open_RoundedPad1.0x1.5mm                    | 24 / 6              |

Mechanical and power
--------------------

| Type                    | Footprint                                                       | Placements / boards |
| ----------------------- | --------------------------------------------------------------- | ------------------- |
| M3 mounting hole        | MountingHole:MountingHole_3.2mm_M3_ISO7380                      | 24 / 6              |
| M2.5 mounting hole      | MountingHole:MountingHole_2.7mm_M2.5                            | 8 / 2               |
| Keystone 3000 battery   | Battery:BatteryHolder_Keystone_3000_1x12mm                     | 3 / 3               |
| 1812 fuse               | Fuse:Fuse_1812_4532Metric_Pad1.30x3.40mm_HandSolder             | 3 / 3               |
