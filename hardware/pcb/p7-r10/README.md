# P7 R10 · flush microSD

Open [the project](MiniConsoleTFT114-Breakout.kicad_pro) in KiCad 10. The [KiCad ZIP](../archive/P7-R10-KiCad.zip) keeps the local footprint and symbol libraries with the board and schematic. The [fabrication ZIP](../archive/P7-R10-Gerbers.zip) contains four copper layers, the board cutouts, separate plated and non-plated drills, and the rear paste layer for a bottom stencil.

The carrier measures **70.10 × 30.10 × 1.60 mm**. The solder-down ESP32-S3 SuperMini and ST7789 TFT breakout use the existing playback and display connections. For the TFT, verify the plated holes and compare the connector order to the carrier before soldering through the empty barrels. Dry-fit the module against the milled pockets before soldering. Each face-button position supports either the two-terminal silent switch or the alternate four-terminal 6 × 6 mm switch. The alternate DOWN switch sits 0.70 mm closer to the card edge and rotates 90 degrees.

The [matching case](../../case/p7-r10/) has an 11.65 × 1.60 mm card slot. The direct HRO TF-01A socket leaves the card nominally flush when latched. The relieved screw boss leaves 0.30 mm nominal socket clearance. Check the card's insertion and ejection travel and the closed case with the actual parts.

KiCad reports zero unwaived DRC errors, opens, schematic-parity mismatches and ERC violations. One documented mechanical exclusion permits the rear socket locating hole beneath the front DOWN switch courtyard. The 0.60 mm peg leaves 1.00 mm to the front surface. [DRC](checks/DRC.json) · [ERC](checks/ERC.json) · [Documented exclusion](checks/Mechanical-DRC-Exception.json)

The breakout firmware profile uses the P7 piezo and battery-sense mapping. The P7 interface declarations reserve pins for the expansion hardware. Runtime support for the add-ons requires firmware integration. [Build guide](../../../docs/BUILD.md) · [P7 firmware interfaces](../../../docs/P7-FIRMWARE-INTERFACES.md)
