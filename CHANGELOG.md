# MiniConsole firmware releases

## v5.3.0

- TFT Home keeps the library layout from v5.2 with Recently played, Favorites, and Arcade. Tetris has a shortcut in System and appears in All games and Multiplayer.
- Pong joins Arcade and Multiplayer in every TFT edition. Host or join a two-console match over ESP-NOW, move with Up/Down, and play first to seven. Hold B to leave a match.
- Open System → Tools for the console's built-in lights and the ESP Lights remote. Send settings to receiver A, L, or both on channel 1. The remote supports zone, effect, brightness, and RGB controls.
- OLED sends the changed region at 400 kHz I²C and skips identical frames. An I²C error schedules a full refresh on the next frame.
- Firmware updates keep the existing flash layout. TFT Complete uses a compact font set to fit SNES. v5.2.0 remains available from the installer's version menu.
- The TFT beta ran on the original handheld. Automated tests cover Pong's score and room flow, ESP Lights packets, save compatibility, and installer updates. Two-console Pong and physical ESP Lights receiver testing are pending.

## v5.2.0

- Fuse Yard adds five-round arena matches with breakable crates, upgrade pickups, rolling charges, and freight crossings. Face two CPUs in solo play or host 2–5 consoles over ESP-NOW. The host can start a rematch from the results screen.
- Redline Relay adds an 18-stage solo momentum platformer. Jump, slide, and grapple through three districts, with quick checkpoint retries, saved progression, and time medals.
- On TFT, look under Arcade for both games. Fuse Yard also appears in the Multiplayer catalog. Both keep playtime statistics.
- The installer includes the new games in Arcade and Standard for TFT. Select Complete for SNES. Earlier releases remain in the version menu.
- Automated tests clear all 18 Redline stages and simulate 2–5 Fuse Yard wireless seats. Physical wireless and handheld playtesting are pending.

## v5.1.0

- The TFT home lists Recently played, Favorites, and Arcade. All games is available from the System menu. Wireless and Lights are grouped under Settings.
- Switchback Sprint adds scenery, structures and roadside details across its environments. Endless has narrower roads, sharper bends and shorter timers. Generate new share codes on v5.1.0 and compare Endless records within the same version.
- Pocket Partners platforms now reverse smoothly and groups can gather around an exit. Use v5.1.0 on all participating consoles.
- The SNES build caches its pixel scaling map. This speeds up conversion in host tests and keeps the same output. Overall emulator speed on the handheld still needs direct measurement.
- P7 firmware declares microSD catalog and infrared hardware interfaces for future extensions.
- The installer site adds a hardware gallery and firmware release navigation.

## v5.0.0

- Play Together joins the original TFT firmware alongside per-game saves, quick settings, and player statistics.
- The installer chooses the smallest TFT edition for the selected features. Arcade includes native games, Standard adds Game Boy, and Complete adds SNES.
- The archived firmware selector remains available in the installer.

## v4.9.4

- Set an inactivity timer for deep sleep and press A to wake the console.

## v4.9.3

- Switchback Sprint adds distinct Cliff Road and Floodway time trials, four cars, and a harder Endless mode.
