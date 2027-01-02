# Portable games for MiniConsole

## First playable release

Install Pong on the original TFT console over USB. Launch it from Arcade, play a full wireless match between two consoles, then replace only the Pong package. Keep its favorites, recent entry, and any per-game data. The P7 version should later load that exact package from a microSD card.

## Package format

Use an uncompressed ZIP with a `.mcgame` extension for the prototype. A desktop packaging command writes the archive and validates its contents.

| Entry | Purpose |
| --- | --- |
| `manifest.json` | Stable game ID, title, package version, required API version, category, resolution requirements, capability list, and protocol version for multiplayer |
| `main.lua` | Entry point and game logic for the initial Lua candidate |
| `assets/` | Optional bounded-size sprites, tile maps, and other game data |

The first prototype supports TFT and a single foreground package at a time. Keep installed and bundled entries in the same library. When the same ID is present on flash and SD, select the highest compatible version and show its storage source. Provide an option in library management to choose the other installed copy. Keep favorites and saves keyed to the game ID instead of its path or package version.

## Runtime and game API

- Start with a measured Lua prototype and a small allowed set of standard functions. Measure the linked binary, internal RAM, PSRAM, frame time, and input latency on an original TFT console before choosing the runtime. Budget from actual measurements. The current TFT Complete image leaves only 1,728 bytes in the factory slot, so prove the runtime in a separate prototype build before deciding how to make it available in Complete.
- Give each app one runtime instance and lifecycle functions for starting, updating, drawing, and stopping. Run game logic on a fixed tick and let the console continue polling buttons and servicing wireless between ticks. Version this API independently of the firmware.
- Bind drawing, button input, sound effects, clocks, game-scoped storage, and room multiplayer to existing console services. Keep the physical pin map, renderer, ESP-NOW setup, pairing, timing, and packet validation in firmware. Games use bounded draw commands and room messages.
- Load source scripts and their declared assets through the package service. Expose only the permitted APIs. Give each game memory, execution, save-size, and message-size limits. Close its files and radio session when it exits or fails, and bring the user back to the launcher.
- Give Pong separate protocol compatibility metadata so clients can reject incompatible versions with a clear message. Keep the host authoritative and preserve the existing room logic for ready, countdown, reconnect, and results.
- Keep Switchback Sprint and the emulators native while benchmarking. Native engines can still load compatible tracks, levels, and other data from packages. Port additional logic to scripts when it meets the same usability and performance checks.

## Storage and installation

1. **Original TFT and internal flash.** Start with a firmware prototype that can discover and verify an installed package over USB. Reserve a store inside the existing 2 MiB legacy Doom region only after checking whether it contains data. Require an explicit backup or migration step if it does. Keep the current NVS, save, and ROM regions at their existing offsets. During an update, validate a staged copy before making it active. Preserve the previous working copy if space and the storage backend allow.
2. **P7 microSD.** Implement the SPI card driver and plug it into the same catalog. Use a folder such as `/games` on a FAT-formatted card. Coordinate chip-select and bus ownership with the external radio expansion. Test no-card boot, removal during browsing and play, remounts, and cards with broken packages. Use internal flash for the package catalog preferences and saves. Keep gameplay hot data in memory when practical.
3. **Local Wi-Fi installer.** Once the USB installer is reliable, add a separate upload page or route based on the existing local ROM-upload flow. Validate packages before activation and expose storage used, version, update, and removal actions. An interrupted upload leaves the active copy available. Keep uninstalling a package separate from deleting its saves.

## Acceptance checks

| Milestone | Pass condition |
| --- | --- |
| Package and host prototype | The same Pong package loads in a desktop harness and on the console. Unit tests cover game logic and malformed package rejection. |
| On-device budget | Prototype fits the selected firmware layout. Measure actual display rate, input response, peak heap use, and twenty minutes of play alongside the built-in version. |
| Wireless play | Two real consoles play, disconnect and reconnect, rematch, and reject incompatible package protocol versions. |
| Independent updates | Replace Pong over USB, reboot, keep its existing stats and saves, and launch the updated copy. A power interruption or invalid replacement leaves the prior copy launchable. |
| microSD | The same package launches when copied to an R10 card. Card removal returns cleanly to the menu. Removing the card and switching to the flash copy retains per-game data. |
| Optional tools | Move a simple app only after Pong passes. Keep access to ESP Lights peer credentials and privileged hardware inside firmware, with narrowly defined app APIs. |

## Implementation references

- [Pong rules and state](../MiniConsole/PongGame.h)
- [P7 expansion interface](P7-FIRMWARE-INTERFACES.md)
- [Current flash partition table](../MiniConsole/partitions.csv)
- [Lua embedding reference](https://www.lua.org/manual/5.4/manual.html)
- [ESP32-S3 FAT storage reference](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/storage/fatfs.html)
