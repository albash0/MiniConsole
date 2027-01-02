# Games and firmware editions

This table applies to [v5.3.0](../CHANGELOG.md#v530). OLED has one library build. TFT has Arcade for native games, Standard for native games plus Game Boy and Game Boy Color, and Complete for Game Boy and SNES alongside the compatible native games. The web installer picks an edition from your game selections.

The player counts describe the modes available in the firmware. For ESP-NOW, use matching firmware on all consoles. See the [user guide](USER_GUIDE.md) for detailed controls.

| Game | Display and edition | Players on one console | Players over ESP-NOW | Main controls |
| --- | --- | --- | --- | --- |
| Snake | OLED and all TFT editions | 1 | — | D-pad steers. A or B pauses. |
| Tetris / Block Battle | OLED and all TFT editions | 1 | 2 in Block Battle | Rotate the console clockwise. Up rotates, B drops, and A pauses. |
| Breakout | OLED and all TFT editions | 1 | — | Left/Right moves the paddle. A serves and B pauses. |
| Invaders | OLED and all TFT editions | 1 | — | Left/Right moves the ship. Hold A to fire. B pauses. |
| Sokoban | OLED and all TFT editions | 1 | — | D-pad moves and pushes. A undoes and B pauses. |
| Micro Motorways | OLED and all TFT editions | 1 | — | D-pad moves the cursor, A builds, tap B for tools, and hold B to pause. |
| [Pocket Partners](USER_GUIDE.md#pocket-partners-24-consoles) | OLED and all TFT editions | — | 2–4 | Left/Right walks, A jumps, hold B to push or grab, and Up pauses. |
| Flip 7 | OLED and all TFT editions | 2–5 pass-and-play | 2–5 | A draws and a B tap banks. Hold B to leave. |
| Oregon Trail | OLED and all TFT editions | 1 | — | D-pad moves the selection and A confirms. |
| [Pong](USER_GUIDE.md#two-console-pong) | All TFT editions | — | 2 | Up/Down moves your paddle. Hold B to leave the match. |
| Switchback Sprint | All TFT editions | 1 | 2–5 | Left/Right steers, A accelerates, Up boosts, B drifts, and Down pauses. |
| [Fuse Yard](FUSE-YARD.md) | TFT Arcade or Standard | 1 vs. 2 CPUs | 2–5 | D-pad moves, A places a charge, and B rolls one with a rail token. |
| [Redline Relay](REDLINE-RELAY.md) | TFT Arcade or Standard | 1 | — | Left/Right runs, A jumps, Down slides, B grapples, and Up pauses. |
| Game Boy / Color | TFT Standard or Complete | 1 | — | D-pad and A/B act as handheld controls. Hold A+B for the emulator menu. |
| SNES | TFT Complete | 1 | — | D-pad and a configurable A/B mapping. Hold A+B for the emulator menu. |

Pocket Partners has 32 rooms. Switchback Sprint offers solo Time Trial and Endless, plus two-lap multiplayer races. Fuse Yard runs five rounds per match. Redline Relay has 18 stages across three districts.

Game Boy and SNES use ROMs you provide through the console's local upload page. Doom belongs to earlier builds and the retained legacy port. The current installer does not include it. [Firmware releases](../CHANGELOG.md) · [Third-party credits](../THIRD_PARTY.md)

The [Going Out mode](USER_GUIDE.md#hidden-going-out-mode) adds three local party games from the same firmware.
