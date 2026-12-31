# MiniConsole PCB history

MiniConsole started on protoboard with a 0.96-inch OLED. The custom carriers moved from headered OLED and TFT modules to a lower-profile, solder-down SuperMini and 1.14-inch TFT breakout. Early firmware and the older cases have their own pin maps and mounting geometry.

## Latest design · P7 R10

R10 has two footprint options for the six face switches, rear shoulder switches, a direct microSD socket recessed for a nominally flush card, and optional expansion, IR and vibration circuits. The public PCB retains the assembly labels.

- [Editable KiCad project and validation notes](p7-r10/)
- [Download KiCad project with local libraries](archive/P7-R10-KiCad.zip)
- [Download Gerbers and both drill files](archive/P7-R10-Gerbers.zip)
- [Matching plain R10 case parts](../case/p7-r10/)

## OLED and headered TFT carriers

Use the [headered TFT battery wiring notes](../../MiniConsole/PCB-TFT114/wiring/README.md) with the matching board version. Verify the polarity on the actual module and pack before connecting it.

| Board | Editable KiCad | Fabrication |
| --- | --- | --- |
| OLED V1.2 | [KiCad](archive/OLED-V1.2-KiCad.zip) | [Gerbers](archive/OLED-V1.2-Gerbers.zip) |
| OLED V1.3 | [KiCad](archive/OLED-V1.3-KiCad.zip) | [Gerbers](archive/OLED-V1.3-Gerbers.zip) |
| OLED V1.4 | [KiCad](archive/OLED-V1.4-KiCad.zip) | [Gerbers](archive/OLED-V1.4-Gerbers.zip) |
| OLED V1.5 | [KiCad](archive/OLED-V1.5-KiCad.zip) | [Gerbers](archive/OLED-V1.5-Gerbers.zip) |
| OLED V1.6 | [KiCad](archive/OLED-V1.6-KiCad.zip) | [Gerbers](archive/OLED-V1.6-Gerbers.zip) |
| OLED V1.7 | [KiCad](archive/OLED-V1.7-KiCad.zip) | [Gerbers](archive/OLED-V1.7-Gerbers.zip) |
| TFT V1.0 | [KiCad](archive/TFT-V1.0-KiCad.zip) | [Gerbers](archive/TFT-V1.0-Gerbers.zip) |
| TFT V1.1 | [KiCad](archive/TFT-V1.1-KiCad.zip) | [Gerbers](archive/TFT-V1.1-Gerbers.zip) |
| TFT V1.2 | [KiCad](archive/TFT-V1.2-KiCad.zip) | [Gerbers](archive/TFT-V1.2-Gerbers.zip) |
| TFT V1.3 | [KiCad](archive/TFT-V1.3-KiCad.zip) | [Gerbers](archive/TFT-V1.3-Gerbers.zip) |
| TFT V1.4 | [KiCad](archive/TFT-V1.4-KiCad.zip) | [Gerbers](archive/TFT-V1.4-Gerbers.zip) · [PCBWay export](archive/TFT-V1.4-PCBWay-Gerbers.zip) |

## Solder-down TFT carriers and prototypes

Historical fabrication files are provided for comparison. The prototype archives record design studies. Use the R10 files and matching case for a new P7 build.

| Board | Design milestone | Editable KiCad | Fabrication |
| --- | --- | --- | --- |
| Bare-flex TFT prototype | Soldered ESP32-S3 module and display ribbon connector | [KiCad](archive/TFT-Bare-Flex-Prototype-KiCad.zip) | [Gerbers](archive/TFT-Bare-Flex-Prototype-Gerbers.zip) |
| P1 | Solder-down SuperMini with underside GPIO lands and a bare TFT flex connector | [KiCad](archive/TFT-P1-SuperMini-KiCad.zip) | Design study |
| P2 | Start of the TFT breakout carrier | Editable snapshot unavailable | [Gerbers](archive/TFT-P2-Gerbers.zip) |
| P3 | Early expansion and battery-monitor layout | [KiCad snapshot](archive/TFT-P3-KiCad.zip) | [Gerbers](archive/TFT-P3-Gerbers.zip) |
| P4 | Expansion and case-fit iteration | [KiCad snapshot](archive/TFT-P4-KiCad.zip) | [Gerbers](archive/TFT-P4-Gerbers.zip) |
| P5 | Expansion and case-fit iteration | [KiCad snapshot](archive/TFT-P5-KiCad.zip) | [Gerbers](archive/TFT-P5-Gerbers.zip) |
| P6 | SMD power switch, front piezo and rear battery connector | [KiCad](archive/TFT-P6-KiCad.zip) | [Gerbers](archive/TFT-P6-Gerbers.zip) |
| P7 R2 | Rounded four-layer carrier and shoulder switches | [KiCad](archive/P7-R2-KiCad.zip) | [Gerbers](archive/P7-R2-Gerbers.zip) |
| P7 R3 | Shoulder switches move to the front, on either side of the TFT | [KiCad](archive/P7-R3-KiCad.zip) | [Gerbers](archive/P7-R3-Gerbers.zip) |
| P7 R4 | Shoulder switches move to the rear | [KiCad](archive/P7-R4-KiCad.zip) | [Gerbers](archive/P7-R4-Gerbers.zip) |
| P7 R5 | Direct-solder TFT lands and rear SMD JST-ZH facing the top edge | [KiCad](archive/P7-R5-KiCad.zip) | [Gerbers](archive/P7-R5-Gerbers.zip) |
| P7 R6 | Recessed microSD breakout and optional vibration driver | [KiCad](archive/P7-R6-KiCad.zip) | [Gerbers](archive/P7-R6-Gerbers.zip) |
| P7 R7 | Smaller four-pin JST-SH and capless face-switch layout | [KiCad](archive/P7-R7-KiCad.zip) | [Gerbers](archive/P7-R7-Gerbers.zip) |
| P7 R7 SMD study | Factory-assembly design study | [KiCad](archive/P7-R7-SMD-Study-KiCad.zip) | [Prototype Gerbers](archive/P7-R7-SMD-Study-Gerbers.zip) |
| P7 R8 | Alternate four-terminal 6 × 6 mm face-switch pads | [KiCad](archive/P7-R8-KiCad.zip) | [Gerbers](archive/P7-R8-Gerbers.zip) |
| P7 R9 | Direct HRO TF-01A microSD socket replaces the breakout | [KiCad](archive/P7-R9-KiCad.zip) | [Gerbers](archive/P7-R9-Gerbers.zip) |
| P7 R10 | Socket moves inward for a flush card and case-boss clearance | [KiCad](archive/P7-R10-KiCad.zip) | [Gerbers](archive/P7-R10-Gerbers.zip) |
