# MiniConsole build and installation

The [USB web installer](https://albash0.github.io/MiniConsole/) has OLED and original headered TFT firmware. P7 R10 has a ZIP in the [v5.3.0 GitHub release](https://github.com/albash0/MiniConsole/releases/tag/v5.3.0) and a source build below.

## Prerequisites

Install Python 3 and Arduino CLI. From the repository root, install ESP32 Arduino core 3.3.8 and the display libraries.

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.3.8 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install "Adafruit SSD1306" "Adafruit ST7735 and ST7789 Library"
```

The build script finds the Arduino IDE's bundled CLI on macOS. Use `ARDUINO_CLI` to set an alternate executable path. The board target is ESP32-S3 Dev Module with 4 MB DIO flash, USB hardware CDC, and QSPI PSRAM.

## Choose your target

Run the command for your board from the repository root.

| Hardware | Build command |
| --- | --- |
| OLED carrier with 0.96″ SSD1306 | `python3 MiniConsole/tools/build_doom.py --display oled --without-doom --without-game-boy` |
| Original headered TFT carrier with 1.14″ ST7789 | `python3 MiniConsole/tools/build_doom.py --display tft --without-doom --edition standard` |
| P7 R10 solder-down TFT carrier | [Use the breakout build](#p7-r10-breakout-build) |

On TFT, Arcade includes native games, Standard adds Game Boy and Game Boy Color, and Complete adds SNES. Fuse Yard and Redline Relay are available in Arcade and Standard. See the [game catalog](GAMES.md) for the current edition matrix.

### P7 R10 breakout build

```sh
python3 MiniConsole/tools/build_doom.py --display tft --without-doom --edition standard --breakout-p3 --p7-interfaces
```

The script calls this wiring profile `--breakout-p3`. It selects piezo GPIO41 and battery-sense GPIO4. The `--p7-interfaces` flag compiles the microSD and IR interface declarations. See [P7 validation](../VALIDATION.md#p7-r10-validation) for runtime support and [R10 assembly](../hardware/pcb/p7-r10/ASSEMBLY.md) for bring-up.

## Flash a device

Connect the console with a USB data cable. Append `--port PORT` to your build command and replace `PORT` with the device's serial port. For example, a P7 R10 on macOS uses a port such as `/dev/cu.usbmodem1101`.

For OLED and original headered TFT, the web installer's **First-time install** writes the MiniConsole layout to a blank device. **Update console** installs an app on the supported MiniConsole layout while preserving saves. [Web installer guide](../installer/README.md#flash-a-console)

## Legacy Doom port

Current builds exclude Doom. The repository retains the adapted DIABLITO library and the separately licensed game-data instructions in the source. See [release history](../CHANGELOG.md) and [third-party notices](../THIRD_PARTY.md).

## Host tests

```sh
sh MiniConsole/tests/run_tests.sh
DISPLAY_PROFILE=tft sh MiniConsole/tests/run_tests.sh
```

[Back to project overview](../README.md)
