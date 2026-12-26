# Tested firmware images

Version: **v4.8.8**. These are the exact locally tested TFT and OLED builds.
The Pages workflow packages these files; it does not silently rebuild them.
The web installer offers TFT and OLED. The TFT Breakout build is included for direct USB upload.
All three use the existing MiniConsole flash layout. Application-only updates preserve
NVS, user ROMs and native saves. Bootloader/partition images support blank boards.

The full matching source is included under `MiniConsole/`, including the
Crown/Caboose-derived room engine and retained emulator licenses. No ROMs or
Doom game assets are included. Use desktop Chrome or Edge at
https://albash0.github.io/MiniConsole/ to choose games and flash over USB.

Checks: sanitized core and UI tests; simulated 2–5-player card matches with 33%
packet loss; Pocket Partners movement/pause/reconnect tests; firmware size,
SHA-256 and customization checks; unchanged partition-table/update addressing.
Host tests cover wireless settings persistence, simulated loss and legacy light settings. Live range testing remains to be done on updated consoles.
