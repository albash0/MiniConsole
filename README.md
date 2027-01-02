# MiniConsole

[**Project history — prototypes, games, firmware, and PCB revisions**](docs/PROJECT-HISTORY.md)

MiniConsole is an ESP32-S3 handheld with an OLED or color TFT display, custom carrier boards, printable cases, and local wireless games. **Latest firmware · [v5.3.0](CHANGELOG.md#v530)**

| Start here | Where to go |
| --- | --- |
| **Play** | [Open the USB web installer](https://albash0.github.io/MiniConsole/) for OLED or the original headered TFT. See [games and player counts](docs/GAMES.md) and [controls](docs/USER_GUIDE.md). |
| **Build** | Identify your board [below](#hardware), then follow its assembly and firmware instructions. |
| **Develop** | [Build from source and run tests](docs/BUILD.md), browse the [firmware](MiniConsole/), or read the [engineering notes](docs/ENGINEERING.md). |

[![Host tests](https://github.com/albash0/MiniConsole/actions/workflows/host-tests.yml/badge.svg)](https://github.com/albash0/MiniConsole/actions/workflows/host-tests.yml)

<img src="docs/media/photos/finished-oled-and-tft-top.jpg" alt="Assembled MiniConsole generations with the OLED handheld above the color TFT handheld" width="720">

*The assembled OLED and original TFT consoles. Photograph by [albash0](https://github.com/albash0).*

## Hardware

| Board | PCB and assembly | Case | Firmware |
| --- | --- | --- | --- |
| **OLED · 0.96″ SSD1306** | [OLED V1.7 project and BOM](MiniConsole/PCB/) | See [OLED build photos](docs/PROJECT-HISTORY.md#from-prototype-to-finished-handheld) | [OLED web installer](https://albash0.github.io/MiniConsole/) or [source build](docs/BUILD.md#choose-your-target) |
| **Headered TFT · 1.14″ ST7789** | [TFT project](MiniConsole/PCB-TFT114/), [V1.4 archive](hardware/pcb/#oled-and-headered-tft-carriers), and [battery wiring](MiniConsole/PCB-TFT114/wiring/README.md) | [Keyed TFT case](hardware/case/) | [TFT web installer](https://albash0.github.io/MiniConsole/) or [source build](docs/BUILD.md#choose-your-target) |
| **P7 R10 · solder-down 1.14″ TFT** | [KiCad and Gerbers](hardware/pcb/p7-r10/) · [Soldering and parts guide](hardware/pcb/p7-r10/ASSEMBLY.md) | [R10 case with flush microSD slot](hardware/case/p7-r10/) | [TFT breakout source build](docs/BUILD.md#p7-r10-breakout-build) |

Identify a P7 R10 by its solder-down SuperMini, rear shoulder switches, and direct microSD socket. The breakout build uses GPIO41 for the piezo and GPIO4 for battery sense. Check [R10 validation and firmware status](VALIDATION.md#p7-r10-validation) before choosing optional hardware.

[Browse all PCB revisions](hardware/pcb/) · [Prototype timeline and build photos](docs/PROJECT-HISTORY.md)

## Games

| Snake | Micro Motorways | Pocket Partners |
| --- | --- | --- |
| ![TFT Snake gameplay](docs/media/snake.png) | ![Micro Motorways traffic simulation](docs/media/motorways.png) | ![Pocket Partners co-op room](docs/media/partners.png) |

*Host-rendered TFT frames.* See the [game catalog](docs/GAMES.md) for firmware editions, multiplayer modes, and emulator availability. [Release notes](CHANGELOG.md) · [GitHub releases](https://github.com/albash0/MiniConsole/releases)

## License and credits

Original software, documentation, and hardware design files are **GPL-2.0-or-later** except where third-party notices apply. See [LICENSE](LICENSE) and [THIRD_PARTY.md](THIRD_PARTY.md). The DIABLITO-based Doom port has separate upstream credits and game-data terms.
