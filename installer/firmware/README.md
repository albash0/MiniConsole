# Tested firmware images

Version **v5.0.0** includes the TFT, OLED, and TFT Breakout builds.
The Pages workflow packages these firmware images directly.
The web installer offers TFT and OLED. The TFT Breakout build is included for direct USB upload with the P3 mapping.
The TFT editions are Arcade (native games), Standard (adds GB/GBC), and Complete (adds SNES, stored as tft-full).
All five use the existing MiniConsole flash layout. Application-only updates preserve
NVS, user ROMs and native saves. Bootloader/partition images support blank boards.

The full matching source is included under `MiniConsole/`, including the
Crown/Caboose-derived room engine and retained emulator licenses. No ROMs or
Doom game assets are included. Use desktop Chrome or Edge at
https://albash0.github.io/MiniConsole/ to choose games and flash over USB.

Host tests cover the inactivity timer, wake button handling, and checkpoint resume.
The installer verifies image sizes, SHA-256 digests, preset customization, and
partition compatibility. The v4.9.4 and earlier images remain in the version dropdown.
