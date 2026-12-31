# MiniConsole validation

## P7 R10 validation

| Check | Status |
| --- | --- |
| KiCad | Zero unwaived DRC errors, opens, schematic-parity mismatches, or ERC violations. The one documented exclusion covers the rear TF-01A locating hole under the front DOWN switch courtyard. |
| CAD fit | The case model clears the direct microSD socket and the relieved screw boss. The card is nominally flush when seated. |
| Firmware build | TFT breakout Standard compiled with `--breakout-p3 --p7-interfaces`. That build checks the source and configured pins. |
| Physical bring-up | One assembled R10 still needs fit, USB boot, display and button tests, followed by battery and optional peripheral checks. |

[DRC and ERC reports](hardware/pcb/p7-r10/checks/) · [Matching case](hardware/case/p7-r10/) · [Assembly and test sequence](hardware/pcb/p7-r10/ASSEMBLY.md)

### Optional hardware and firmware

| Feature | R10 hardware | Firmware status |
| --- | --- | --- |
| microSD | Direct TF-01A on GPIO14, 15, 16, and 38 | SPI pin declarations and a catalog interface are present. Card access and loading programs from SD require firmware work. |
| IR | TSAL6200 emitter on GPIO39 and TSOP38238 receiver on GPIO40 | Pins and a pulse interface are present. A runtime transmitter and receiver still need integration. |
| Shoulders | TS-A002 switches on GPIO47 and GPIO42 | Available as digital inputs. The current UI and games still need to read and map them. |
| Vibration | Optional 2.8 V motor driver controlled by GPIO34 | The driver can be assembled and checked on the bench. Firmware control is pending. |

See the [P7 interface notes](docs/P7-FIRMWARE-INTERFACES.md) for the declared interfaces.

## Historical public source validation · 2026-11-17

Validated against the clean source export using Arduino ESP32 core 3.3.8 and a C++17 host compiler.

- Full host test runner passed for OLED and TFT profiles under AddressSanitizer/UndefinedBehaviorSanitizer. Undefined behavior now stops the runner immediately.
- Both MiniConsole firmware profiles compile, including the bundled DIABLITO adaptation. Host tests stub Doom; no new physical flash or gameplay test was performed for this publication.
- Fixed an OLED library-icon color-table overread when selecting Pocket Partners. A compile-time check now ties the table size to the cartridge count.
- Host scripts now create preview directories automatically on a fresh checkout.
- Plain rear STL exports each have one closed, watertight boundary shell. Only individual front/rear/button exports are included.
- Fabrication outputs are byte-identical to the working project's retained outputs. No new ERC/DRC run or hardware fabrication was performed for this export.
- Text and binary-header scans found no known private destination, private contact/path, device-MAC, credential, or personalized-case patterns in the exported files. Device flash dumps, saved-state records, logs, native CAD archives and local history were excluded. PNG descriptive metadata and STEP provenance headers were removed.
- The public repository starts with a fresh history and uses the maintainer's GitHub noreply commit address.

These are source-export checks. They do not replace physical fit, battery wiring, runtime audio/gameplay or radio-range verification.
