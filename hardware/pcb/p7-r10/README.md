# P7 R10 · flush microSD

[Soldering guide and parts matrix](ASSEMBLY.md) · [Matching case](../../case/p7-r10/) · [Validation and runtime status](../../../VALIDATION.md#p7-r10-validation)

Open [the project](MiniConsoleTFT114-Breakout.kicad_pro) in KiCad 10. The [KiCad ZIP](../archive/P7-R10-KiCad.zip) keeps the local footprint and symbol libraries with the board and schematic. The [fabrication ZIP](../archive/P7-R10-Gerbers.zip) contains four copper layers, the board cutouts, separate plated and non-plated drills, and the rear paste layer for a bottom stencil.

The carrier measures **70.10 × 30.10 × 1.60 mm**. The board uses a solder-down ESP32-S3 SuperMini and ST7789 TFT breakout. For the TFT, verify the plated holes and compare the connector order to the carrier before soldering through the empty barrels. Dry-fit the module against the milled pockets before soldering. Fit one switch per face-button position. The 6 × 6 × 5 mm silent two-terminal switches are the case reference. The alternate 6 × 6 × 3.1 mm four-terminal switches are 1.9 mm lower, and alternate A sits 1.12 mm farther toward the top. Alternate DOWN sits 0.70 mm closer to the card edge and rotates 90 degrees. Check actuator reach and opening alignment before committing to the alternate switches.

The [matching case](../../case/p7-r10/) has an 11.65 × 1.60 mm card slot. The direct HRO TF-01A socket leaves the card nominally flush when latched. The relieved screw boss leaves 0.30 mm nominal socket clearance. Check the card's insertion and ejection travel and the closed case with the actual parts.

KiCad reports zero unwaived DRC errors, opens, schematic-parity mismatches and ERC violations. One documented mechanical exclusion permits the rear socket locating hole beneath the front DOWN switch courtyard. The 0.60 mm peg leaves 1.00 mm to the front surface. [DRC](checks/DRC.json) · [ERC](checks/ERC.json) · [Documented exclusion](checks/Mechanical-DRC-Exception.json)

The breakout firmware profile uses the P7 piezo and battery-sense mapping. The P7 interface declarations reserve pins for the expansion hardware. Runtime support for the add-ons requires firmware integration. [Build guide](../../../docs/BUILD.md) · [P7 firmware interfaces](../../../docs/P7-FIRMWARE-INTERFACES.md)

## Wiring references

| Circuit | Signals |
| --- | --- |
| Face buttons | A GPIO2, B GPIO7, Up GPIO10, Right GPIO11, Left GPIO12, Down GPIO13 |
| Shoulders | SL GPIO47, SR GPIO42 |
| TFT | SCK GPIO8, MOSI GPIO9, RESET GPIO1, D/C GPIO6, backlight GPIO43, CS tied to ground |
| Piezo and battery sense | GPIO41 through R6 (220 Ω) and GPIO4 through R13/R14 |
| microSD | SCK GPIO14, MOSI GPIO15, MISO GPIO16, CS GPIO38 |
| IR | Transmit GPIO39, receive GPIO40 |
| Vibration | GPIO34 controls the optional driver on the separate 2.8 V rail |
| I²C | SDA GPIO5, SCL GPIO44. J7 pins 1–4 are GND, 3.3 V, SDA, SCL. |
| 10-pin expansion | J5 pins 1–10 are GND, 3.3 V, SCL, SDA, SCK, MOSI, MISO, radio CS (GPIO17), GDO0 (GPIO18), GDO2 (GPIO21). |
| Battery | J3 pin 1 is positive and passes through SW7 to SuperMini B+. Pin 2 is ground. Verify the received battery plug and the actual SuperMini's underside pad polarity before connecting power. |
