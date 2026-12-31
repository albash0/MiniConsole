# MiniConsole P7 R10 assembly

This guide covers the R10 carrier with solder-down ESP32-S3 SuperMini, 1.14-inch ST7789 TFT breakout, and direct-mount HRO TF-01A microSD socket.

**Reflow the SuperMini first. Hand-solder the TFT last.** Solder the rear battery jack and any IR optics from the front while those joints are still accessible.

## Choose a build configuration

All builds get the common parts below. Choose an expansion connector based on the shell opening and your cable.

| Build | Add to common parts | Leave empty |
| --- | --- | --- |
| Full | IR, vibration driver, and J5 ZH. Fit J7 SH if your shell has the opening and you want both ports. | J7 if using ZH only. Leave the J8 lead pads bare on a driver-only build. |
| Partial | Vibration driver and either J5 ZH or J7 SH. | All IR parts and the unused port. Leave R11 off if J5 is absent, and leave J8 bare on a driver-only build. |
| Basic | Common parts only. | Both expansion ports and R4, R5, and R11. Leave the full IR and vibration groups empty. |

## Common parts on all boards

| Side | References and parts |
|------|---------------------|
| **Rear stencil** | **U1** SuperMini. **J6** TF-01A microSD socket. **R6** 220 Ω 1206. **C5** 100 nF 1206. **C8** 100 nF 0805. **R17–R20** four 10 kΩ 0805 resistors |
| **Rear hand solder** | **J3** 2-pin right-angle JST-PH battery jack. **SW8/SW9** TS-A002 shoulders. If your switch supplier specifies a compatible reflow profile these two footprints also have stencil apertures |
| **Front hand solder** | **SW7** MK-11C04-G013 power switch. **R12** 10 kΩ 1206. **R13** 270 kΩ 1206. **R14** 100 kΩ 1206. **C4** 10 µF 1206. **BZ1** passive 9018 piezo. **SW1–SW6** six face switches. **J2** 1.14-inch TFT breakout |

## Optional parts by group

| Group | Fit all of these when using the group |
|-------|----------------------------------------|
| **Expansion** | **R4/R5** two 4.7 kΩ 0805 pull-ups on the front if either port is installed. For **J5**, use the rear 10-pin **S10B-ZR-SM4A-TF** SMT connector and front **R11** 10 kΩ 1206. For **J7**, use the front 4-pin **SM04B-SRSS-TB**. Fit the shared pull-ups once |
| **IR** | Rear **D1** TSAL6200 emitter and **U2** TSOP38238 receiver. Front **Q1** AO3400A, **R7** 47 Ω 1206, **R8** 150 Ω 1206, **R9** 47 kΩ 0805, **R10** 100 Ω 1206 and **C3** 4.7 µF 1206 |
| **Vibration driver** | Rear **R15** 100 Ω 0805. Front **U3** ME6211C28M5G-N 2.8 V regulator, **Q2** AO3400A, **D2** 1N5819WS, **R16** 100 kΩ 0603, and **C6/C7** two 1 µF X7R 0805 capacitors LCSC **C215803** (verified substitute). **J8** is a pair of bare pads for future motor leads. Driver-only builds end there |

## Build sequence

### 1. Dry-fit and reflow the rear

![R10 rear placement map with SuperMini and microSD socket](assembly-rear.svg)

1. **Start with one bare carrier and a known-good, headerless SuperMini.** Boot the SuperMini over USB first. Disconnect USB and keep the LiPo off the workbench during soldering. Set out magnification, good light, tweezers, a meter, flux and wick, and the paste and heat source. Use local fume extraction and a heat-resistant work surface.
2. **Dry-fit the SuperMini and TFT without paste.** The SuperMini sits on the rear with the USB-C port pointing out the bottom and the antenna toward the top. Its solder tabs and underside components must drop into the cutouts so the module lies flat without rocking. Dry-fit J6 on the rear with its card opening toward the case bottom. Dry-fit the TFT on the front separately and set it aside for hand soldering.
3. **Print the rear paste.** Keep the rear facing up. Support the carrier flat with scrap PCB of the same thickness and align the 100 × 100 mm stencil. Use the SuperMini perimeter pads and the J6 row to confirm alignment. Cover the unused apertures on the stencil before spreading paste. Cover J5 and R15 on builds that omit them. Cover SW8/SW9 when hand soldering them. If paste smears or bridges two lands, clean it off and reprint. [Stencil-printing reference](https://jlcpcb.com/blog/how-to-use-solder-paste-step-by-step-guide)
4. **Place the SuperMini first, then the other rear SMD parts.** Lower U1 straight onto the paste so its two castellated rows and hidden pads stay aligned. Place R6, C5, C8, R17–R20 and J6. Fit J6’s locating pegs and line up its contact row and shell tabs with their pads. Add J5 on the ZH builds and R15 on the vibration builds. J5’s cable opening points toward the top edge. Leave the memory card out during heating.
5. **Reflow this side once.** Heat the carrier from below with the populated rear facing up. Use the paste maker’s profile and measure at the carrier near U1 using a thermocouple. A hot-plate setpoint alone does not establish joint temperature. Confirm the components you include in the pass can handle the profile. The SuperMini supplier did not provide a verified reflow limit for this batch. Run the first module as a pilot. Let the board cool flat and undisturbed. [Reflow profiling reference](https://www.analog.com/en/resources/design-notes/2022/07/16/12/14/smt-assembly-and-pcb-design-guidelines-for-leaded-packages.html)
6. **Inspect and test U1 while the board is accessible.** Inspect both castellation rows, J6’s contacts and shell tabs, and J5 if fitted. Check for a persistent short between 3V3 and GND before powering. With the battery unplugged, verify USB enumeration and about 3.3 V at TP2 relative to TP1. USB enumeration verifies the module still boots. The later display, button and battery tests exercise the carrier joints.

### 2. Hand-solder the front parts and TFT

![R10 front placement map with TFT and controls](assembly-front.svg)

1. **Unplug USB and fit the small front parts.** Use flux and a fine tip. Fit C4 and R12–R14 on all boards. Add R4/R5 and R11 as needed for the expansion ports. On the full build, fit Q1, R7–R10 and C3. On vibration builds, fit C6/C7, U3, Q2, D2 and R16. Use the footprint’s pin-1 marker and the part datasheet. D2’s stripe goes to pad 1 on the regulated 2.8 V rail. [AO3400A pinout](https://www.aosmd.com/sites/default/files/res/datasheets/AO3400A.pdf) · [U3 regulator](https://www.lcsc.com/product-detail/C53099.html)
2. **Fit the connectors, slide switch and shoulders.** Install J3 from the rear and solder its two pins from the front. Clip any protruding tails and keep the fillets low enough for the TFT to sit flat. Fit J7 if selected, and solder its two side anchors. Fit SW7 on the front with its slider facing the side opening, then solder its terminals and anchors. If SW8/SW9 were skipped during reflow, seat their pegs with their plungers pointing toward the top edge, tack a metal anchor to hold alignment, and solder their contacts and remaining anchors. Check both shoulder plungers against the case before final assembly.
3. **Full build only: fit the IR optics before the TFT.** Dry-fit the shell so both lenses point through their top windows. Support each lead with pliers while bending a short distance away from the body. D1’s cathode goes to pad 1. U2 pins 1–3 are OUT, GND and filtered 3.3 V. Install both from the rear, solder from the front, then trim tails close enough for display clearance. [TSAL6200 datasheet](https://www.vishay.com/docs/81010/tsal6200.pdf) · [TSOP38238 datasheet](https://www.vishay.com/docs/82491/tsop382.pdf)
4. **Fit the piezo and the six face switches.** Match the 9018’s two terminals to BZ1 and keep the sound opening free. An unmarked passive piezo can go either way for this single-ended circuit. Use one switch per position. The standard silent 6 × 6 × 5 mm part uses the two large lands. The alternate 6 × 6 × 3.1 mm part uses the four smaller lands and needs an actuator-fit check. Its A position is offset toward the top, and its DOWN orientation rotates 90° on R10. Use continuity to verify the active pair closes only when pressed. Tack one contact, square the actuator to the case opening, then finish the contacts.
5. **Install the TFT last, by hand.** Remove any header and clear all eight plated holes. Set the module face-up on the carrier so its rear components and flex clear the pockets and its pin row lines up with J2. Hold it flat in position. Flux the holes and tack one end by feeding a small amount of solder through the plated barrel until it wets the carrier land. Check the fit, tack the opposite end, then finish the other six joints. Use short tip contact and reapply flux if needed. The breakout sits directly on the carrier with its original-height fit and uses no header pins or wires. Check continuity and bridges before plugging in USB. [J2 assembly notes](https://github.com/albash0/MiniConsole/tree/main/hardware/pcb/p7-r10)

### J2 solder order across the display

Viewed from the front with the row at the top, pin 1 is on the left. The TFT module uses I²C-style labels for its SPI clock and data.

| J2 pin | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|--------|---|---|---|---|---|---|---|---|
| Display label | GND | VCC | SCL | SDA | RES | DC | CS | BLK |
| Carrier | GND | 3.3 V | GPIO8 | GPIO9 | GPIO1 | GPIO6 | GND | GPIO43 |

### 3. Test the first board

1. **Check the rails with all power disconnected.** TP1 is ground, TP2 is 3.3 V and TP3 is switched battery positive. Inspect for bridges between adjacent TFT contacts. J2 pins 1 and 7 are both intentionally ground. With SW7 on and the battery unplugged, J3 pin 1 should connect to TP3. With SW7 off it should open. J3 pin 2 should connect to TP1.
2. **Boot from USB with the battery disconnected.** Use the TFT breakout firmware profile so it uses GPIO41 for the piezo and GPIO4 for the battery meter. Confirm the menu appears, all six face buttons register, and the piezo sounds. For a shoulder check, verify that its signal connects to ground when pressed using TP47 for SL and TP42 for SR with power disconnected, or use firmware that reads those inputs. [Firmware build guide](https://github.com/albash0/MiniConsole/blob/main/docs/BUILD.md)
3. **Check the expansion hardware you fitted.** With the board unpowered, check the connector pin order against the table below. With USB power, verify 3.3 V on the power pin before connecting a peripheral. If J6 is fitted, check that the card latches and ejects with the rear shell in place. The current firmware’s P7 interface declarations reserve microSD and IR pins. A runtime driver or a test sketch is needed to exercise those functions. [Firmware interface status](https://github.com/albash0/MiniConsole/blob/main/docs/P7-FIRMWARE-INTERFACES.md)
4. **Connect the battery after the USB tests pass.** Unplug USB. Meter the actual protected 1S pack’s plug and match its positive terminal to J3 pin 1 and negative to pin 2. JST-PH packs can use opposite wiring. Turn SW7 off to plug in the pack. Then switch on and confirm the console runs on battery power. On driver-only units, J8 should show about 2.8 V from its **+** pad to TP1 when the regulator is supplied by the switched battery. The **−** motor pad is the switched output. [JST-PH polarity and battery care](https://learn.sparkfun.com/tutorials/single-cell-lipo-battery-care/jst-ph-connectors)
5. **Dry-fit the shell before tightening screws.** Check the USB cable seats fully, the microSD card latches flush and can be ejected, the switch and shoulders move freely, and the front bezel clears the TFT glass. Check for clearance and insulation around the battery, card socket shell and solder joints. A tight rear shell can pinch wiring or press on the pouch. Resolve any interference before closing the case. [Matching R10 case and fit notes](../../case/p7-r10/README.md)

## Connector and probe reference

Use the **pin numbers** as the reference when viewing the back of the PCB.

| Reference | Connections |
|-----------|-------------|
| **J3 · battery** | 1 battery positive to SW7, 2 ground. TP3 is the switched side of SW7 |
| **J5 · 10-pin ZH** | 1 GND, 2 3.3 V, 3 I²C SCL, 4 I²C SDA, 5 SPI SCK, 6 SPI MOSI, 7 SPI MISO, 8 radio CS, 9 GDO0, 10 GDO2 |
| **J7 · 4-pin SH** | 1 GND, 2 3.3 V, 3 SDA, 4 SCL |
| **J8 · motor pads** | 1 +2.8 V, 2 MOSFET-switched return. Driver-only builds leave both pads bare |

## If the first board fails

- **USB appears but the screen is blank:** Check TFT VCC and ground, confirm the J2 pin order, and probe BLK, RES, and the data joints. Remember that CS is grounded. A lit backlight alone only confirms the backlight path
- **USB works but battery power fails:** With power removed, trace J3 pin 1 through SW7 to TP3 and check that the rear SuperMini battery lands soldered. Check polarity against the pack and the module markings
- **USB disappears or a part heats quickly:** Unplug immediately. Inspect for bridges and repeated misalignment around U1 before plugging it in again. Keep the battery disconnected while diagnosing

## Source links

- [R10 KiCad project](MiniConsoleTFT114-Breakout.kicad_pro)
- [Stencil printing reference](https://jlcpcb.com/blog/how-to-use-solder-paste-step-by-step-guide)
- [Reflow profiling reference](https://www.analog.com/en/resources/design-notes/2022/07/16/12/14/smt-assembly-and-pcb-design-guidelines-for-leaded-packages.html)
- [AO3400A pinout](https://www.aosmd.com/sites/default/files/res/datasheets/AO3400A.pdf)
- [U3 regulator](https://www.lcsc.com/product-detail/C53099.html)
- [TSAL6200 datasheet](https://www.vishay.com/docs/81010/tsal6200.pdf)
- [TSOP38238 datasheet](https://www.vishay.com/docs/82491/tsop382.pdf)
- [JST-PH polarity and battery care](https://learn.sparkfun.com/tutorials/single-cell-lipo-battery-care/jst-ph-connectors)
- [Matching R10 case and fit notes](../../case/p7-r10/README.md)
- [Firmware build guide](../../../docs/BUILD.md)
- [P7 firmware interfaces](../../../docs/P7-FIRMWARE-INTERFACES.md)
