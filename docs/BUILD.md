# MiniConsole build and installation

Requires Python 3, Arduino CLI, ESP32 Arduino core **3.3.8**, and the display dependencies. From this repository's root:

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.3.8 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install "Adafruit SSD1306" "Adafruit ST7735 and ST7789 Library"
python3 -m pip install esptool
python3 MiniConsole/tools/build_doom.py --display oled --without-doom --without-game-boy
python3 MiniConsole/tools/build_doom.py --display tft --without-doom --edition standard
```

The repository vendors Adafruit GFX/BusIO for the host tests and the **full adapted DIABLITO library** under `libraries/DiablitoOLED`; the builder explicitly uses these local libraries. `ARDUINO_CLI` and `ESPTOOL` can override executable locations. The Arduino IDE's bundled CLI is detected on macOS when a CLI is not on PATH.

Choose `--edition arcade` for native games, `standard` for Game Boy / Color, or `complete` for both Game Boy and SNES on TFT. Add `--breakout-p3` to Standard only for the P3 pin mapping. The web installer supports both first-time installation and application
updates while preserving the existing MiniConsole partition layout.

```sh
python3 MiniConsole/tools/build_doom.py --display tft --without-doom --edition standard --port PORT
python3 MiniConsole/tools/build_doom.py --display oled --without-doom --without-game-boy --port PORT
```

Board settings: ESP32-S3 Dev Module, 4 MB DIO flash, USB hardware CDC, QSPI PSRAM
enabled. Game ROMs are supplied by the user through the console's local upload
page. See [current firmware features](../MiniConsole/README.md).


[Back to project overview](../README.md).
