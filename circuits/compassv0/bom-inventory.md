# Compass v0 BOM and Inventory

InvenTree snapshot for **one prototype board**, checked on **2026-12-26** against the local `compassv0.csv` export from the [KiCad project](compassv0.kicad_pro). See the [project documentation](../../doc/projects/compass.md) for circuit and bring-up details.

Of 60 physical parts on the BOM, **43 are covered by recorded stock, 2 have stocked candidates to verify, and 15 are missing**. Available quantities are unallocated stock recorded in InvenTree, not a physical count.

## Stock to Pull

All locations are under **Electronics Lab** in InvenTree:

| Location | Path under Electronics Lab |
| --- | --- |
| `DK-0004-04-04-1` | DigiKey shipping boxes / DK-0004-04-04-1 |
| `DK-0005-05-05-1` | DigiKey shipping boxes / DK-0005-05-05-1 |
| `DK-0006-06-06-1` | DigiKey shipping boxes / DK-0006-06-06-1 |
| Capacitor kit | Assortment Kit / SMD Aluminum Electrolytic Capacitors Kit |

| Ref. | InvenTree part | Part ID | Needed | Available | Location |
| --- | --- | ---: | ---: | ---: | --- |
| C3, C4 | 100 nF, 100 V X7R, 1206 | 16 | 2 | 30 | `DK-0004-04-04-1` |
| R1, R2 | 4.7 kOhm, 1206 | 18 | 2 | 100 | `DK-0004-04-04-1` |
| R3 | 10 kOhm, 1206 | 21 | 1 | 100 | `DK-0004-04-04-1` |
| R4-R19 | 1 kOhm, 1206 | 20 | 16 | 100 | `DK-0004-04-04-1` |
| R20 | 100 kOhm, 1206 | 23 | 1 | 100 | `DK-0004-04-04-1` |
| U4 | LD1117AS33TR, 3.3 V SOT-223 | 13 | 1 | 10 | `DK-0004-04-04-1` |
| BT1 | Keystone 3000TR, 12 mm coin-cell retainer | 74 | 1 | 6 | `DK-0005-05-05-1` |
| D1-D16 | CMD15-21VRD/TR8 red diffused LED, 1206 | 84 | 16 | 40 | `DK-0006-06-06-1` |
| U1 | STM32C031K6T6, LQFP-32 | 82 | 1 | 6 | `DK-0006-06-06-1` |
| C6 | 1 uF, 50 V, 4 x 5.4 mm SMD electrolytic | 44 | 1 | 20 | Capacitor kit |
| C8 | 22 uF, 16 V, 4 x 5.4 mm SMD electrolytic | 48 | 1 | 20 | Capacitor kit |

U4 is matched to the `LD1117AS33TR` specified in the project documentation. The BOM export uses the KiCad symbol name `LD1117S33TR_SOT223`.

## Stocked Candidates to Verify

| Ref. | InvenTree part | Part ID | Needed | Available | Location | Check before fitting |
| --- | --- | ---: | ---: | ---: | --- | --- |
| F1 | Littelfuse 1812L200/12DR resettable fuse | 76 | 1 | 5 | `DK-0005-05-05-1` | Footprint matches. Check that the 12 V maximum and 2 A hold current suit the input supply. |
| Q7 | UMWIRLML6402 P-channel MOSFET, SOT-23 | 78 | 1 | 20 | `DK-0005-05-05-1` | Check pinout and ratings against the specified Infineon IRLML6402. |

## Missing

| Ref. | Needed | Part | InvenTree status |
| --- | ---: | --- | --- |
| U2 | 1 | IIS2MDCTR magnetometer, LGA-12 | Part ID 83: 0 available, 0 on order, and no in-stock location. |
| C1 | 1 | 100 nF capacitor, 0603 | No matching entry. The stocked 100 nF part is 1206. |
| C2 | 1 | 220 nF capacitor, 0603 | No matching entry. |
| J1 | 1 | 1 x 5 vertical pin header, 2.54 mm pitch | No matching entry. |
| J2 | 1 | 1 x 4 vertical pin header, 2.54 mm pitch | No matching entry. |
| J3 | 1 | Horizontal PCB-mount DC barrel jack | No matching entry. |
| SW1-SW3 | 3 | 6 mm through-hole momentary pushbutton | No matching entry. |
| TP1-TP4, TP15-TP16 | 6 | Through-hole loop test point, 1.0 mm drill | No matching entry. |

JP7, JP8, and JP10 are PCB solder pads and are not counted as physical parts. J2 is the display header; the optional display module and the coin cell itself are not in the BOM.
