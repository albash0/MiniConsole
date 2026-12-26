# Tested firmware images

Version **v4.9.3** includes the TFT, OLED, and TFT Breakout builds.
The Pages workflow packages these firmware images directly.
The web installer offers TFT and OLED. The TFT Breakout build is included for direct USB upload.
All three use the existing MiniConsole flash layout. Application-only updates preserve
NVS, user ROMs and native saves. Bootloader/partition images support blank boards.

The full matching source is included under `MiniConsole/`, including the
Crown/Caboose-derived room engine and retained emulator licenses. No ROMs or
Doom game assets are included. Use desktop Chrome or Edge at
https://albash0.github.io/MiniConsole/ to choose games and flash over USB.

Validation includes host tests for the revised Time Trials, Endless checkpoints,
multiplayer compatibility, and legacy wireless settings. All four cars completed
both routes on each revised circuit in simulation. The standard TFT build booted
on physical hardware. The installer verifies image sizes, SHA-256 digests, preset
customization, and partition compatibility.
