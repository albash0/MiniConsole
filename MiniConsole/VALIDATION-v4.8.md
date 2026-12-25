# Pocket Partners repair, v4.8

Fixed namespace/forward-declaration errors, an undefined door color, mismatched
radio capacity, and a packet-sized clear into a payload-sized snapshot buffer.
Restored the validated Crown/Caboose room join implementation after a temporary
stub had replaced it. Retained the local expanded 32-room game.

Fixed four-player count/velocity encoding, lost crate/mover/fan state, removed
map tile synchronization, guest input routing, jump/pause/retry/quit event
counters, host movement being treated as stale, and player count across retries.
The host waits for all selected seats. Updated the lobby and scaled the wider
world to the TFT. PP04 distinguishes the corrected snapshot format.

Checks: sanitized load and snapshot round trips across all 32 rooms and 2–4
players, guard bytes around the snapshot payload, invalid snapshot rejection,
2/3/4-console simulations, duplicate input packets, pause/retry/advance/quit,
freeze/reconnect, card-game room tests and focused TFT/OLED UI/save regressions.
TFT and OLED application builds complete within the existing factory partition.
These checks do not establish that every expanded level is solvable or replace
a physical multi-console play test. No device was flashed during this repair.
