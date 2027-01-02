# MiniConsole project history

MiniConsole began as an ESP32-S3 SuperMini, a 0.96-inch OLED, and six pushbuttons on protoboard. It grew into a color handheld with custom PCBs and cases, ESP-NOW multiplayer, emulators, and a browser installer. The latest release is v5.3.0, and the latest carrier design is P7 R10.

A project by [albash0](https://github.com/albash0), combining embedded firmware, game design, electronics, and enclosure development. This page follows the development decisions and the files they produced.

[Project overview](../README.md) · [Current games](GAMES.md) · [Firmware releases](../CHANGELOG.md) · [PCB archive](../hardware/pcb/) · [R10 build guide](../hardware/pcb/p7-r10/ASSEMBLY.md)

The early dates below come from retained development records. Later sections follow firmware versions and PCB revision numbers where an exact date is unavailable. The public repository contains a prepared source history, so its commit dates alone do not establish when every feature was first developed.

## From prototype to finished handheld

| Electronics iteration | Enclosure fit test | Assembled generations |
| --- | --- | --- |
| <img src="media/photos/oled-protoboard-to-tft-pcb.jpg" alt="Earlier OLED protoboard assembly above a custom color TFT carrier PCB" width="250"> | <img src="media/photos/tft-enclosure-fit-test.jpg" alt="White TFT enclosure held in one hand during a screen and button fit test" width="250"> | <img src="media/photos/finished-oled-and-tft-angle.jpg" alt="Angled view of the assembled color TFT handheld in front of the earlier OLED handheld" width="250"> |
| OLED protoboard prototype at the top; custom TFT PCB below. | A printed front shell brings together the display opening, button guides, fasteners, and handheld form. | Color TFT version in front; earlier OLED version behind. |

These build photographs show the progression from electronics integration to enclosure fitting and assembled devices. [Photo provenance and metadata handling](media/photos/README.md).

## The first OLED console

The first build used four separate D-pad switches and A/B buttons around a monochrome SSD1306 screen. Snake established the input and game loop. Tetris added a portrait orientation with the D-pad below the screen, shape textures that remained readable in monochrome, scoring, and line-clear animations.

Breakout, Invaders, and Sokoban expanded the launcher into a small library. Pause checkpoints made it possible to leave a run and restore it after switching the console off. The OLED build also gained the DIABLITO-based Doom port, bringing a substantially larger external game engine into the ESP32-S3 environment. The retained port credits its upstream projects and keeps game data separately licensed. [Original carrier](../MiniConsole/PCB/) · [Checkpoint implementation](../MiniConsole/SuspendSave.h) · [Upstream credits](../THIRD_PARTY.md)

### Dated early milestones

| Date | Milestone |
| --- | --- |
| 2026-10-12 | Earliest retained Snake and Tetris game sources. |
| 2026-10-13 | Breakout, Invaders and ten-level Sokoban; pause/resume checkpoints; DIABLITO-based Doom integration on the OLED console. |
| 2026-10-14 | Custom OLED and 1.14-inch TFT carrier-board design records. |
| 2026-10-16 | Going Out mode: persistent drink counter, configurable goal, and three party games. |
| 2026-10-29 | Color TFT firmware validated on the assembled console, including Doom. |
| 2026-10-30 | Native TFT game presentation and appearance work. |
| 2026-11-05 | Shorter case top selected after a physical test print. |
| 2026-11-09 | Piezo sound, Tetris music, themes, independent music/background controls, and keyed case refinements. |
| 2026-11-10–11 | Micro Motorways: traffic simulation, roads, bridges, express links, endless growth, diagonal roads and junction balancing. |
| 2026-11-12 | Wireless Tetris Block Battle and ten-room Pocket Partners co-op, tested on two TFT consoles. |
| 2026-11-17 | Public source preparation, portable build instructions and privacy review. |

## Moving to a color TFT and a printed case

The original TFT build kept the SuperMini and six-button layout, with a 1.14-inch ST7789 display providing a 240 × 135 landscape canvas. Its first bring-up needed the correct SPI mode and display rotation, followed by an A/B mapping check. That work is recorded in the display section of the user guide. [TFT wiring and display](USER_GUIDE.md#tft-wiring-and-display)

Color introduced a larger rendering budget. One RGB565 frame occupies 64,800 bytes, compared with 1,024 bytes for the OLED framebuffer. The TFT backend uses PSRAM where available, while native menus and selected game renderers take advantage of the higher resolution. Snake gained interpolated movement, Tetris gained larger textured pieces and line effects, and Sokoban gained a native tile presentation. Themes and pastel palettes changed the menus and optional game backgrounds while preserving the colors of gameplay objects. [Rendering decisions](ENGINEERING.md#one-game-library-across-two-displays) · [Appearance controls](USER_GUIDE.md#appearance-tft)

The case evolved alongside the electronics. Physical top-shell test prints led to a top 1 mm shorter than the earlier design. A/B caps were brought to the D-pad size, and keyed V2.1 caps gained hidden flats to hold their orientation. The public keyed case has front variants with and without the expansion opening, thin and 2 mm plain rear choices, and 2 mm outer fillets. USB access, the side switch, battery clearance, and screw length became part of the fit checks. [Keyed V2.1 case and dimensions](../hardware/case/)

Piezo sound effects reached the menus and games, with independent settings for music and effects. Automatic sleep later reduced idle battery drain. The decorative-light app reused the onboard RGB LED and ESP-NOW so a host could send settings and start or stop patterns across several consoles. Followers cache the pattern and reduce activity between updates. [Audio and theme development notes](../MiniConsole/README.md#independent-music-and-game-background-controls-2026-11-09) · [Decorative lighting implementation](../MiniConsole/DecorativeLights.h)

## A larger game library

Micro Motorways added a continuing traffic-management simulation. Its development covered road placement, diagonal links and intersections, weekly resources, congestion, and changing destinations. The controls evolved into a paused building view and a compact tool picker. [Traffic simulation](../MiniConsole/MotorwaysGame.h) · [Playing Micro Motorways](USER_GUIDE.md#micro-motorways)

The library also added a push-your-luck card game displayed as Flip 7 and a trail-survival game displayed as Oregon Trail. The retained card implementation uses its own rules variant and card effects, with local pass-and-play and ESP-NOW modes. The trail game tracks travelers, supplies, health, travel choices, river crossings, and hunting. Both became part of the shared launcher and save/settings system. [Card game rules](../MiniConsole/README.md#flip-7) · [Trail game description](../MiniConsole/README.md#oregon-trail)

Game Boy and Game Boy Color support introduced user-supplied ROM uploads through a local Wi-Fi page. SNES followed as a more demanding emulator option. Firmware editions let a console select native games alone, add Game Boy, or include SNES with the compatible library. SNES performance remains a hardware measurement task, including after the later pixel-scaling optimization. [Current edition matrix](GAMES.md) · [Firmware build options](BUILD.md) · [Emulator source](../MiniConsole/src/emulation/)

## From two consoles to shared wireless rooms

Tetris Block Battle was an early two-console ESP-NOW mode. It exchanged attacks, results, and rematch state while keeping battle progress apart from solo saves. Pocket Partners followed with cooperative platform puzzles, shared keys, crates, switches, and a host that owns the simulation. Early records describe nearby testing with two physical TFT consoles. [Block Battle controls](USER_GUIDE.md#two-console-block-battle) · [Pocket Partners networking](../MiniConsole/PartnersLink.h)

Pocket Crown and Caboose Clash were intermediate multiplayer games. Their connection work fed into the shared room engine used by later games, including named player seats, readiness, countdowns, repeated inputs, and recovery from brief packet loss. The two earlier titles were retired from the menu as the library changed. Console names also moved from flash-time defaults into an on-device editor. [Shared-room development record](../MiniConsole/README.md#shared-wireless-rooms-v47) · [Room engine](../MiniConsole/ConsoleRoom.h) · [Console name editor](../MiniConsole/ConsoleName.h)

Pocket Partners expanded to 32 rooms and 2–4 consoles in v4.8, with grabbing, additional puzzle mechanics, and named participants. Later fixes addressed shared world state, platforms, and exits. Flip 7 also uses the shared room approach for 2–5 consoles. Protocol changes make matching firmware across participants important. [Current multiplayer controls](USER_GUIDE.md#pocket-partners-24-consoles) · [Game catalog](GAMES.md)

Wireless reliability work added stale-input handling, repeated command counters, link tests, configurable radio settings, and reconnect windows. Automated network tests exercise packet loss and state consistency. Physical range and interference performance remain measurements for assembled consoles. [Wireless tests](../MiniConsole/tests/partners_network_test.cpp) · [Engineering notes](ENGINEERING.md#keep-two-consoles-in-a-consistent-world)

## Switchback Sprint

Switchback Sprint began as a racing prototype with a slightly angled road view. The prototype retained solo time trials while adding two-lap races for 2–5 consoles, drafting for boost, and a rematch action. Development then focused on speed, steering, drifting, and the way road markings and objects move through the view. [Racing implementation](../MiniConsole/SwitchbackSprint.h) · [Multiplayer session](../MiniConsole/SwitchbackLink.h)

Later revisions added the Classic, Vector, Rocket, and Rally cars, each with different handling, plus a dirt shoulder that slows the car progressively. Rail Yard, Cliff Road, and Floodway developed into distinct routes. Endless added generated roads, time gates, and environment changes. Shareable challenges allow runs to be compared from a common setup. [Racing modes and cars](../MiniConsole/README.md#switchback-sprint-tft) · [Challenge implementation](../MiniConsole/SwitchbackChallenges.h)

By v4.9.3, the retained release notes describe distinct time-trial tracks, four cars, and harder Endless play. v5.1.0 added more varied scenery, narrower roads, sharper bends, and shorter timers in Endless. Records and challenge codes need to be compared within the appropriate firmware version. [Release notes](../CHANGELOG.md#v493)

## Making firmware easier to install

The browser installer made it possible to choose games and saved presets, set options, and flash over USB. Custom presets can be exported and imported as JSON, and earlier published versions remain selectable. The installer chooses Arcade, Standard, or Complete to fit the requested TFT features. Game selections control the available library entries. [Installer and preset guide](../installer/README.md) · [Open the installer](https://albash0.github.io/MiniConsole/)

The published firmware archive retains v4.7, v4.7.1, v4.7.2, v4.8, v4.8.2, v4.8.8, v4.9.3, v4.9.4, v5.0.0, v5.1.0, v5.2.0, and v5.3.0. Among the documented smaller updates, v4.7.1 added the Evergreen menu palette, v4.7.2 repaired card-game button responsiveness, and v4.9.4 added configurable deep sleep. [Archived builds](../installer/firmware/) · [Evergreen and input-fix notes](../MiniConsole/README.md#evergreen-menu-theme-v471)

### v5.0.0 and v5.1.0

v5.0.0 brought Play Together to the original TFT, allowing a host and guests to remain in a group while choosing supported games. Per-game saved runs, pause-screen settings, playtime statistics, named-player comparisons, and milestones made the console easier to use between sessions. [v5.0.0 release](../CHANGELOG.md#v500) · [Play Together and statistics](../MiniConsole/README.md#v500--original-114-inch-tft)

v5.1.0 reorganized the TFT home around Recently played, Favorites, and Arcade, with the full library accessible through System. Settings brought together wireless and lighting controls. This release also revised Pocket Partners platform and exit behavior, optimized SNES pixel scaling, and added declarations for future P7 storage and IR interfaces. [v5.1.0 release](../CHANGELOG.md#v510)

### v5.2.0

The v5.2.0 publication on December 27 added two original TFT games. Fuse Yard is a five-round arena game with breakable crates, chain reactions, upgrades, and freight crossings. It supports solo play against two CPUs and matches for 2–5 consoles. Redline Relay is an 18-stage solo platformer with jumping, sliding, grappling, checkpoints, and saved time medals.

Both appear in TFT Arcade and Standard. Automated tests clear Redline Relay’s stages and simulate Fuse Yard wireless seats. Handheld playtesting and physical multiplayer testing for these additions remain pending. [v5.2.0 release](../CHANGELOG.md#v520) · [Fuse Yard](FUSE-YARD.md) · [Redline Relay](REDLINE-RELAY.md)

### v5.3.0

The TFT library keeps the v5.2 home layout and adds Pong in Arcade and Multiplayer. Tetris has a shortcut in System. Tools combines the built-in lighting controls with the ESP Lights remote, and the OLED display sends only the changed region. [v5.3.0 release notes](../CHANGELOG.md#v530) · [Pong controls](USER_GUIDE.md#two-console-pong)

## Hardware development through P7 R10

The hardware followed two early headered carrier families, then a sequence of solder-down designs. The public archive preserves OLED V1.2–V1.7 and headered TFT V1.0–V1.4. Those versions retain the module approach of the original builds. The later prototypes explored a lower screen stack, access to the SuperMini’s underside GPIOs, and fewer header connections. [Complete board history and downloads](../hardware/pcb/)

| Design | Main step |
| --- | --- |
| Bare-flex TFT study | Explored an ESP32-S3 module and a display ribbon connector with the supporting circuitry on the carrier. |
| P1 | Kept the SuperMini as a solder-down module, with underside GPIO lands and clearance cutouts, alongside a bare-TFT flex connector. |
| P2–P5 | Moved toward a TFT breakout carrier, expansion interfaces, a battery monitor, and successive case-fit layouts. |
| P6 | Added the low-profile SMD power switch, front piezo, and rear battery connector. |
| P7 R2 | Established the rounded four-layer P7 carrier with shoulder switches. |
| P7 R3–R4 | Tried shoulders on the front beside the display, then moved them to the rear. |
| P7 R5 | Added front lands for direct TFT soldering and a rear SMD JST-ZH expansion connector facing the top edge. |
| P7 R6 | Recessed the microSD breakout and added an optional vibration driver. |
| P7 R7 | Added the smaller four-pin JST-SH option and a front for exposed face-switch actuators. A separate SMD study explored factory assembly. |
| P7 R8 | Added alternate four-terminal 6 × 6 mm switch pads alongside the original silent-switch option. |
| P7 R9 | Replaced the microSD breakout with a direct HRO TF-01A socket. |
| P7 R10 | Moved the socket inward for a nominally flush card and revised clearance around the case screw boss. |

The R10 carrier is 70.10 × 30.10 × 1.60 mm. The SuperMini solders to its rear lands, while the TFT breakout solders through its empty plated holes onto front lands. The underside cutouts accommodate the module’s protruding parts and the TFT’s rear components. The front bezel masks the inactive display area, and the matching rear variants provide a card-only opening and a locally relieved screw boss. [R10 design and pin map](../hardware/pcb/p7-r10/) · [Matching printable case](../hardware/case/p7-r10/)

R10 retains optional IR, expansion, and vibration hardware and allows different feature populations. Its assembly guide gives the common parts, the optional groups, and the order of work. Reflowing the rear SuperMini before fitting the front display leaves the hidden joints accessible for inspection and testing. The battery jack and IR joints are also completed before the TFT covers them. [Illustrated R10 soldering guide](../hardware/pcb/p7-r10/ASSEMBLY.md)

On December 30, the public repository gained the PCB revision archive and R10 source. The December 31 documentation update added the public soldering guide, clearer hardware and firmware selection, a game catalog, and validation notes. These dates describe the public documentation commits.

## What has been verified

The retained records cover physical OLED and original TFT assemblies, earlier nearby two-console tests, automated game and networking tests, firmware builds, and CAD checks. The photos on this page show the earlier assembled generations.

For R10, the recorded checks report zero unwaived DRC errors, opens, schematic mismatches, or ERC violations. One documented mechanical exclusion covers the rear socket locating hole beneath the front DOWN switch courtyard. The model checks the nominal card and screw-boss clearance, and the TFT breakout Standard firmware compiles with the P7 declarations. Physical R10 bring-up still needs to verify the first assembled carrier.

microSD and IR have interface declarations awaiting runtime integration. The shoulder GPIOs and optional vibration driver also need application support. Battery runtime, reproducible wireless range, and measured SNES speed remain useful next hardware measurements. [Current validation and limits](../VALIDATION.md#p7-r10-validation) · [P7 firmware interfaces](P7-FIRMWARE-INTERFACES.md)

## My project work

| Area | Work in this project | Source and evidence |
| --- | --- | --- |
| Firmware and interaction | Game launcher, six-button navigation, display profiles, themes, sound, and persistent checkpoints | [Main firmware](../MiniConsole/MiniConsole.ino), [checkpoint implementation](../MiniConsole/SuspendSave.h), [user guide](USER_GUIDE.md) |
| Games and networking | Micro Motorways traffic simulation, Pocket Partners shared physics, and Block Battle Tetris | [Traffic model](../MiniConsole/MotorwaysGame.h), [co-op implementation](../MiniConsole/PartnersLink.h), [protocol tests](../MiniConsole/tests/partners_test.cpp) |
| Hardware integration | OLED and TFT carrier-board designs, component/pin mapping, and fabrication outputs | [OLED carrier](../MiniConsole/PCB/), [TFT carrier](../MiniConsole/PCB-TFT114/) |
| Mechanical design | Screen/PCB fit, keyed button guides, and printable plain rear-shell choices | [STEP/STL parts and assembly constraints](../hardware/case/) |
| Validation and tooling | Automated game/controller/rendering tests, firmware builds, and documented hardware bring-up | [Test runner](../MiniConsole/tests/run_tests.sh), [validation report](../VALIDATION.md) |

**Upstream work.** Doom support adapts DIABLITO, descended from RP2040 Doom and Chocolate Doom. The original game engine and assets have their own authors and licenses. My project integrates that engine with the S3, displays, controls, launcher, and saves. The complete adapted source is included under [DiablitoOLED](../libraries/DiablitoOLED/); see [credits and licenses](../THIRD_PARTY.md).


[Return to MiniConsole](../README.md)
