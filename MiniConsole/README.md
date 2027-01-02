# MiniConsole

## TFT home in v5.1.0

Use Up and Down to choose Recently played, Favorites, or Arcade. Press A to open the row. On a game card, Down toggles its favorite and Up returns to the home list. The System menu still has All games for access to the complete installed library. Open System → Settings for display, audio, sleep, wireless, and lights.

Use v5.1.0 on every console in a Pocket Partners room. For Switchback Sprint Endless, generate a fresh challenge code and compare scores within the same firmware version.

## v5.0.0 · Original 1.14-inch TFT

Press **B** at Home to open System. **Up** opens the library, where **Right** is a shortcut to Play Together. The firmware uses the original six-button mapping. It needs no new PCB features.

### Play Together

Use the same radio channel and range profile on each v5 console. In **System → Play Together** choose Host on one, Join on the rest. Join finds the first available nearby group. The host uses Left/Right to select a game and Up/Down for its options. Guests can vote with Left/Right and toggle ready with A. Changing games or options clears readiness. Votes are advisory. The host presses A when everyone is ready. A game must be visible on every console.

| Game | Consoles | Host setting |
|---|---|---|
| Switchback Sprint | 2–5 | Course |
| Flip 7 | 2–5 | Standard rules |
| Pocket Partners | 2–4 | Unlocked room |
| Block Battle | 2 | Speed |

The normal game exit returns the party to the lobby. In Switchback pause with Down and press B, or press B on results. In Pocket Partners pause with Up and press B. In Flip 7 hold B. In Block Battle use B on results. Press B in the group lobby to leave or close it. Brief outages use the existing reconnect window. If the host goes away permanently, create a new group. Direct game lobbies are still available.

### Saved games and quick settings

**System → Saved games** lists one run each for Snake, Tetris, Breakout, Invaders, Sokoban, Micro Motorways and Oregon Trail. Pause to save, then leave with B. Select a saved run with Up/Down and A. Starting a fresh run or finishing it clears only that title's slot. The old v4 checkpoint remains readable. Boot resume still only appears after powering off or sleeping in a game with a checkpoint.

From a solo pause screen, press **Right** to change brightness, sound, music, auto sleep or sleep immediately. Use the Resume row where Right normally changes a gameplay option. In portrait Tetris use the console's normal landscape Right button. B returns to pause. Sleep ends a Switchback run. Game Boy uses cartridge saves.

### Statistics

Use Left/Right to page through total time, per-game playtime, wireless results, eight milestones, the five most recent named players, and high scores. Up/Down scrolls longer lists. Playtime excludes menus and paused games. Statistics start on v5 and save on play transitions, at sleep and every two minutes during long sessions. Switching power off abruptly can lose the last interval. Co-op room clears count separately from competitive results.

Play Together exchanges console names and personal bests for Snake, Tetris, Breakout, Invaders and Micro Motorways locally. The statistics page compares the highest visiting score with your own for each title. The lobby's win counts last for the current group.

### Firmware editions

Run `python3 tools/build_doom.py --display tft --without-doom --edition standard` here. Use `--edition arcade` for native games only. Standard includes Game Boy and Game Boy Color. Complete includes SNES as well. These builds use the same flash offsets. Switching editions does not require erasing NVS or cartridge partitions. The script checks the image against the actual 1,351,680-byte partition before upload. Avoid flashing a padded 4 MiB merged image over existing data.

To edit the local ROM upload page, change `tools/cartridge.html`, then run `python3 tools/pack_upload.py` before building. The console serves the compressed page directly.

## Hardware and earlier releases

ESP32-S3 SuperMini with a 128×64 SSD1306 I²C OLED and six buttons.
Short piezo sound effects use **GPIO4 through the existing 220-ohm R1**.
Open **System → Settings → Mute** to turn all effects off or on. Mute is the
last settings row; scroll down to reach it. A or Left/Right toggles it. It
persists between power cycles, applies immediately and is loaded before any
sound can play. Sound defaults to on when no preference has been saved.

**System → Settings → Auto sleep** sets the inactivity timer to Off or 1, 2, 5,
10, 15, 30, or 60 minutes. The default is 5 minutes. The console turns off the
screen and lights and enters deep sleep. Press A to wake it. A solo game with
checkpoint support offers Resume after wake. Other games boot to the library,
and Game Boy cartridges keep their normal in-game saves.

Wireless sessions, decorative lighting, ROM uploads, and open USB serial
sessions keep the console awake. Wake the console before starting a USB
firmware update if it has already gone to sleep.

**System → Settings → Wireless** opens the channel and radio controls on TFT. On OLED, use **System → Wireless**.
The default is channel 6 in Standard mode. Use the same settings on each console.
Open **Link Test** on two consoles to compare received signal and recent packet loss.
Long Range uses a slower radio rate and needs updated ESP32 firmware on both consoles.

Open **System → Lights** to control the SuperMini’s onboard addressable LED
on GPIO 48. Use Up/Down to select a row, Left/Right to change color or
brightness, and A to toggle power. Press B to save and return. Lights default
to off. The library uses the saved console name and shows the firmware version
in the bottom-right corner.

**Lights → Decorative** synchronizes the case LEDs over ESP-NOW on channel 6.
Choose **Host** on one console and **Join** on the others. On the host, use
Up/Down to select **Pattern** or **Brightness**, and Left/Right to change it.
Brightness ranges from 0 to 100% in 10-point steps and is saved on the host. Press **A** to send.
Followers cache the settings and stay dark until the host sends the start signal.
The host screen stays on. Followers turn off their displays and sleep between
light updates on battery. **Christmas Twinkle** gives each follower independent
red, green, or white pulses with a smooth fade-in, randomized holds and a
brightness-dependent fade-out. Fade updates run every 20 ms. Press **B** on the host to stop playback at the next check-in, within
about 13 seconds. Press B on a follower to return to Lights. Use v4.4 on both
ends of the decorative link.

The GPIO4 circuit passed an audible hardware test on 2026-11-09: clear 2, 3
and 4 kHz tones. Those test records are in `piezo-test-validation/`. The new
sound-effects update was prepared and compiled without a connected console;
its final loudness and timing still need a listening check. Uploaded to the TFT
console on 2026-11-09: application hash verified, normal display startup and
heartbeats confirmed, sound enabled.

The **1.14-inch TFT profile** supports the PCB-TFT114 carrier and MSP1141/ST7789
135×240 display. Build it with `python3 MiniConsole/tools/build_doom.py --display tft`.
The OLED profile remains the default. Both share the original games, settings,
Going Out features and checkpoint formats. The Game Boy and SNES emulators are available
on the TFT profile.

### Game Boy and Game Boy Color

1. Open **Game Boy → Upload ROM**.
2. Join the `PocketArcade-…` Wi-Fi network shown on the TFT using the displayed
   password. Keep the connection if your device reports that it has no internet.
3. Open **http://192.168.4.1** and choose an uncompressed `.gb` or `.gbc`
   file up to **512 KiB**. The console holds one cartridge. A successful upload
   replaces it.
4. After the page confirms the upload, press **B** on the console to close the
   uploader, then choose **Play**.

The D-pad and A/B map directly to the handheld controls. Hold **A+B** to open
the pause menu with **Start**, **Select**, and **Save & exit**. In-game save data
for cartridges with up to 8 KiB of save RAM is written periodically and on
**Save & exit**. Emulator audio, save states and real-time clock persistence
are unavailable. Compatibility varies by cartridge.

The TFT build uses the [Walnut-CGB](https://github.com/Mr-PauI/Walnut-CGB)
core at commit `a42c186917516cc9c80515ceae1121600a071628`. Its MIT license is
included under `src/emulation/Walnut-LICENSE.txt`.

### SNES

Open **SNES → Upload ROM**, join the Wi-Fi network shown on the TFT, and open
**http://192.168.4.1**. Choose an uncompressed **.sfc** or **.smc** file up to
**2 MiB**. Press **B** on the console after upload and choose **Play**.
The transferred ROM uses the old Doom asset partition and is stored separately
from the Game Boy cartridge.

The D-pad and A/B map to SNES controls. Hold **A+B** for **Start**, **Select**,
and alternate button mappings. This build supports standard LoROM/HiROM
cartridges. Enhancement chips, audio output, and persistent SNES saves are
unavailable. Performance and compatibility vary by game.

The SNES core comes from [Retro-Go](https://github.com/ducalex/retro-go), commit
`4ced120669750ca7228fd0414211430c1d923166`. The upstream notices are in
`src/snes/LICENSE`. The original standalone test can still be built using
`python3 MiniConsole/tools/SNESProbe/build.py /path/to/retro-go /tmp/snes-probe`.

### Oregon Trail

Guide a wagon to Alder Basin before snow closes the pass. The party has four
travelers with individual health and illnesses. Travel, push the pace, rest,
forage, repair, hunt, inspect the crew, or change food rations. Thin rations
save food at a health cost. Medicine treats one traveler.

Supply stops sell provisions, repair kits, ammunition, and medicine using a
limited purse. At rivers, choose a risky crossing, hire a boat, or spend a repair
kit to rig a float. Hunting is a timed aiming activity. Press A when the moving
marker reaches the target. Each shot uses ammunition, and a hunt allows three
shots. B ends a hunt or returns from the crew screen.

The D-pad selects a route or action and A confirms. B pauses and saves during
travel, supply stops, route choices, and river encounters. Saved journeys retain
party conditions, supplies, money and the random state. Existing journeys load
with starting crew health and basic additional supplies. The console's Speed
setting sets the difficulty and winter deadline.

### Switchback Sprint (TFT)

Use Left/Right on **Time Trial** to choose **Rail Yard**, **Cliff Road**, or
**Floodway**. Cliff Road climbs through narrow switchbacks, then descends
through hairpins. Floodway winds around the marsh and offers a boost-gated
shortcut along a wet causeway. Each car has separate lap records. The revised
Cliff Road and Floodway circuits start new best times.

Choose **Endless** to race through five environments on a route that changes
each run. Checkpoints restore time and award a boost charge. Gaps between
checkpoints grow from 64 m to about 86 m as the run progresses.

Choose a car in the **Garage**. Classic is balanced, Vector turns in quickly,
Rocket is fastest on straights, and Rally carries more speed on dirt. The dirt
shoulder slows the car gradually and leaves room to steer back onto the road.

For a two-lap wireless race, choose **Host Race** on one console and
**Join Race** on the other one to four. The host chooses the multiplayer
circuit. Guests press A to ready up. The host presses A to start, and presses
A again at the results to rematch. Follow another moving car to draft and
earn a boost charge. The wider dirt shoulder applies in wireless races when
every console supports it.

Left/Right steer, A accelerates, Up boosts, and B brakes or drifts while
steering. Down pauses. In the solo pause menu, Up restarts and B returns to
the game's menu.

### Pocket Partners (two to four consoles, v4.8)

The expanded version contains 32 rooms, four player slots, grabbing, colored keys,
and the new level mechanics. In setup, Up/Down selects Role, Room or Players;
Left/Right changes the selection. The host chooses 2, 3 or 4 players. Open the
room on every console, ready the guests, then press A on the host to start when
all selected seats are filled and ready. Names identify each seat.

Left/Right moves, A jumps, and holding B while moving pushes/grabs. Up pauses both
(or all) consoles; A resumes, Down retries while paused, and B leaves while paused.
The host owns physics and all guests receive the same world. Brief disconnects
freeze play and preserve seats. Every participating console must use this build:
Partners now uses PP04 and the shared radio packet size is 240 bytes, so the card
game also requires matching updated peers.

### Flip 7

Choose **Local** to pass one console among two to five players, or **ESP-NOW**
to play with two to five consoles. In wireless play choose **Host** on one and
**Join** on the others. Guests press A to ready up; the host presses A to start.
The lobby shows saved console names and readiness. Only the player whose turn
is shown can draw, bank, release a card, or advance to the next turn. All screens
show the current player's hand and score. No router is required.

A draws and a tap of B banks the pot. A duplicate number loses the current pot.
Seven unique numbers automatically bank the pot with an 18-point bonus. The
match continues until someone reaches 200; everyone completes that round and
the highest total wins. Local play includes a handoff screen for each turn.

This remains an original rules variant with original card artwork. The deck has
43 cards: numbers 1–10 appear with increasing frequency, plus two of each of four
original special cards. The deck persists across turns and rounds; only discarded
cards are reshuffled, preserving cards in the active hand.

- **Sonar Ping** previews the next card.
- **Cut Cable** lets you choose a number to release while keeping its points.
  Use the D-pad and A to select it, or B to keep all numbers.
- **Hot Coil** doubles the next number if it is odd.
- **Cargo Link** awards three points per adjacent pair of held numbers.

The hand displays drawn cards, round points, total points and active special-card
effects, with larger paper-style numbered cards on TFT. Bust odds, deck counters,
CPU opponents and the bonus-target setup row have been removed. Hold B during
a wireless match to leave; the room closes for everyone. At the results screen
the host can press A to open a new lobby for the same group.

### Shared wireless rooms (v4.7)

The card game and Pocket Partners use the same `ConsoleRoom.h` connection engine,
adapted from the original Pocket Crown session and Caboose Clash's later
hardening. It retains host-authoritative snapshots, MAC-bound named seats,
sequence checks, ready/countdown handling, staggered guest heartbeats and CRC
checks. Hosts broadcast every 80 ms during play (130 ms in the lobby); guests
send every 79–101 ms, with their timing varied by identity. A failed radio send
is retried without advancing the send deadline. Existing channel 6, 18 dBm
transmit power and 1 Mbps long-range-friendly radio settings are retained.

A stale link freezes play after 1.1 seconds; the same seats and state resume
when packets return. After 15 seconds without recovery the room ends. Card
inputs add acknowledged command counters and a state revision, so retransmitting
Hit cannot draw twice or affect the next turn. Partners retains its repeated jump,
pause, retry and quit counters, fixed-step host physics and interpolated display.
Neither game needs to save a checkpoint during a brief radio interruption.

All consoles in a match need v4.7: the new card protocol is `SD01` and Partners
is `PP02`; older Partners firmware is intentionally not accepted. The Tetris
battle protocol and decorative-light protocol are unchanged.

### Console name

Change the name shown in the library under **System → Settings → Console name**.
Use the D-pad and A to type, choose **Save** to keep the name, or hold B to cancel.
Tap B to erase the last character. **Clear** starts the name over and **Aa** changes case.
Names can contain up to 10 letters, digits, spaces, dashes or underscores.
The saved name survives power cycles and takes precedence over the firmware default.

Use `--name` to set the initial name on a new console. Without it, the default is
**Console**.

```sh
python3 MiniConsole/tools/build_doom.py --display tft --name "Alex" --port /dev/cu.usbmodem101
```

Use that console's USB port and choose `--display oled` for an OLED console.
The `--bench` build enables USB diagnostics for the arcade and ROM features.

### Two-console Block Battle

On the Tetris title screen, press **A** to open Block Battle (Up still starts solo).
Choose Host on one console and Join on the other, then A to open the room.
Check that both show the same room number and press A on each to Ready.
The match starts after a three-second countdown. Both receive the same piece bag.
Doubles send one garbage row, triples two, Tetrises four; clears cancel queued
incoming rows before attacking. Garbage arrives between pieces and has one hole
per row. The side bars show queued incoming rows and the opponent's stack height.
A pauses/resumes both games; B while paused forfeits. After results, Up/A opens
the rematch lobby and B returns to the library. Battle runs do not replace solo
checkpoints or high scores. Wireless runs only in the battle lobby/match and is
stopped on exit and before Doom. No router or internet is needed (ESP-NOW ch6). The multiplayer radio requests an 18 dBm transmit limit and
uses 1 Mbps frames when supported. Block Battle waits up to 15 seconds for
a lost link before ending the match.

### TFT wiring and display

| TFT label | GPIO / connection |
| --- | --- |
| GND / VCC | GND / 3.3V |
| SCL / SDA | SPI clock 8 / MOSI 9 |
| RES / DC | 1 / 6 |
| CS | GND; driver CS=-1 |
| BLK | 43, active high |
| Separate IIC expansion SDA / SCL | 5 / 44 |

The physical panel is initialized as **135×240, SPI mode 3**, with landscape base
rotation 3. Mode 0 produced a lit but blank panel on the user's module; mode 3
was confirmed working. The TFT alone uses its SPI bus. The existing Flip screen
setting adds 180° to the rendered image; Tetris keeps its D-pad-at-bottom turn.

Menus, settings, instructions, pause screens and party games use the full
**240×135** resolution, with proportional fonts, rounded cards and vector icons.
Tetris menus use a native 135×240 portrait canvas. Snake and Tetris have
native-resolution playfields and HUDs. Snake interpolates
its rounded body between grid moves, with animated fruit and seamless edge
wrapping. Tetris uses 10-pixel textured tiles, a tinted landing outline, a
native next-piece preview, and native flash/wipe/collapse effects. Sokoban also uses a native 15-pixel tile board with themed walls, boxes,
targets and player graphics. The remaining arcade playfields retain their pixel art, scaled to 240×120 with native HUDs.
Color distinguishes pieces, sprites, bricks, puzzle elements and confetti.
Doom composes a native **240×135 RGB565** frame with its original palette and
native-resolution HUD/pause overlay. Its display task yields one FreeRTOS tick
after each frame so the CPU 0 idle task can run and service its watchdog.
Display transfers use 40MHz SPI;
framebuffers are allocated without large global SRAM arrays, with the full-panel
and Doom color buffers in PSRAM. No battery-charger controls are changed.

For first installation on a new TFT board, including Doom's shareware assets:

```sh
python3 MiniConsole/tools/build_doom.py --display tft --port /dev/cu.usbmodem1101 --assets
```

Use the actual serial port; omit `--assets` for later application updates.
`DISPLAY_PROFILE=tft sh MiniConsole/tests/run_tests.sh` runs controller/UI/save
tests through the TFT backend as well as the dedicated RGB565/rotation tests.

| Connection | OLED GPIO | TFT GPIO |
| --- | --- | --- |
| A | 7 | 2 |
| B | 2 | 7 |
| Up | 10 | 10 |
| Right | 11 | 11 |
| Left | 12 | 12 |
| Down | 13 | 13 |
| OLED SDA | 9 | — |
| OLED SCL | 8 | — |

The TFT A/B assignments were swapped after checking the assembled console.
This is a firmware mapping; the existing PCB copper and manufacturing files
are unchanged.

Buttons connect their GPIO to GND and use internal pull-ups. OLED power is
3V3 and GND. The firmware checks both 0x3C and 0x3D display addresses.

## Controls

- Library: Left/Right (or Up/Down) selects a cartridge; A opens; B opens System.
- System: Up/Down selects Settings, How to Play or Button Test; A opens; B returns to the library.
- Snake: D-pad steers. A or B pauses.
- Tetris: turn the console 90° clockwise, placing the D-pad below the
  screen. The game uses a 64×128 portrait layout. Up (regular Left, GPIO12)
  rotates clockwise, B drops instantly, Left/Right moves (with hold repeat),
  Down drops faster, A pauses/resumes.
- Tetris start/game over: Up (regular Left, GPIO12) starts or retries; B returns home.
- Paused: A resumes; B returns home.
- Snake game over: A retries; B returns home.
- Breakout: Left/Right moves the paddle, A serves, B pauses. Three lives, successive
  brick racks and a bonus for clearing each rack. Bricks award 10–40 points by row;
  a completed rack awards 100 × its level. The ball gets faster as levels advance.
- Invaders: Left/Right moves the ship, hold A to fire, B pauses. Three lives,
  destructible shields, enemy shots and faster successive waves. Aliens award
  10/20/30 points by row; clearing a wave awards 100 × its wave number.
- Sokoban: D-pad walks/pushes; A undoes up to the last 128 moves; B pauses.
  Push every box onto a dot. Filled targets have a check mark. Ten original
  levels unlock in order, with completed progress saved. Left/Right on its start
  screen selects an unlocked level. After a clear, A advances; B returns home.
- Breakout/Invaders/Sokoban paused: A resumes, Left restarts, B returns home.
- Breakout/Invaders game over: A retries; B returns home.
- Doom: Up/Down walks; Left/Right turns; A fires and confirms menus; B uses
  doors/switches and goes back in menus, including when turning. To change
  weapon, hold B for at least 0.4 seconds, then tap Left/Right. Pressing B while
  already turning keeps the normal Use action and does not change weapons.
  Hold A+B for 0.3 seconds to pause/save; paused A resumes, B returns to the
  library, and Up opens Doom's original menu. Hold A+B for two seconds to return
  home from any Doom screen. Choose New Game, episode 1 and a skill with A to start.
- Micro Motorways: keep the console horizontal. D-pad moves the cursor. A begins
  a road, D-pad draws, A confirms. Tap B to open the frozen tool picker (discarding an unfinished preview); hold B for 0.6 seconds to pause and save.
  The three tool icons appear vertically on the left; Up/Down highlights a tool,
  A confirms and closes, and B closes. Traffic stays frozen while the picker is open.
  In the full pause menu, Up/Down selects; Left/Right on Tool switches Roads/Erase/Express;
  A resumes, cycles the tool, changes the palette, restarts or returns home. B returns home.
- Settings: Up/Down selects; Left/Right or A changes; B returns to System.
- Button test: all six buttons highlight; hold B for 0.8 seconds to return to System.
- How to Play: Left/Right switches between the games and the Tetris scoring page.

Only Tetris rotates; the library, system screens and other games stay horizontal.
Portrait D-pad mapping after the physical turn is Up=GPIO12, Right=GPIO10,
Down=GPIO11, Left=GPIO13. A/B keep their profile's GPIOs. The flip-screen setting adds
180° to either layout for an OLED mounted upside down.

## Micro Motorways

An original traffic-planning game on a 20×10 map. Connect the small colored homes
to the entrances of matching 2×2 destinations. Colors also have distinct symbols:
red circles, blue triangles and yellow squares. The entrance is the lower-left
cell of each destination; selecting any part of it snaps to that entrance.
Each run begins with two randomly placed home/destination pairs and two random
colors. Their queues and request timers are staggered. Normal/Fast starts require
a river crossing. The generator checks complete routes sharing one bridge and
leaves at least four spare roads after an affordable opening; no roads are
pre-built. New layouts take effect when starting a new run.

Cars choose shortest routes, return home after each trip and queue at busy
junctions. Each completed delivery earns one point. Destination dots show waiting
demand. At six waiting trips, a warning timer surrounds the building; clear the
backlog before it fills. Difficulty follows the system Speed setting.

Each new road edge uses one supply, including a diagonal edge. Hold two adjacent D-pad directions together to move/draw diagonally. A one-cell vertical step followed by a one-cell horizontal step (or the reverse) automatically becomes one diagonal, costing one road. Existing junctions are retained. Crossing diagonals form a center intersection where cars can turn and yield to crossing traffic. Building corners still block diagonal cuts. Bridges can be straight or diagonal; each crossing water tile still uses one bridge token. Traffic freezes during a road preview. Draw back
over the previous tile to shorten a preview, or cancel without spending anything.
Erase refunds roads and bridge tokens; occupied road cells cannot be erased.
Express links connect two existing, non-building road cells directly, using one
express token. Their crossings do not create intersections. Select that tool,
press A at the first road, move to another road and press A again.

Homes and destinations arrive faster on the higher Speed settings, up to the
active population limits. The city then continues through destination replacement.
Every 60 seconds, choose roads, a bridge plus some roads, or an express link plus
some roads. Up/Down chooses; A claims once. At the three-link cap, the express
choice gives the normal road supply instead.

| Speed | Starting roads | Road reward | Bridge + roads | Express + roads | Home / destination growth | New-site grace | Overload timer |
| --- | ---: | ---: | ---: | ---: | --- | ---: | ---: |
| Easy | 36 | 16 | 1 + 8 | 1 + 6 | 20 / 45 seconds | 15 seconds | 9 seconds |
| Normal | 28 | 16 | 1 + 6 | 1 + 4 | 18 / 35 seconds | 10 seconds | 6 seconds |
| Fast | 24 | 16 | 1 + 4 | 1 + 3 | 15 / 30 seconds | 8 seconds | 4.5 seconds |

Roads cannot pass through a building to make a shortcut.

There is no final week or forced completion. Every three weeks, the oldest
remaining destination closes and its replacement is outlined in advance. The
lot is reserved, so you can build to its lower-left entrance before it opens.
Existing cars get at least ten seconds to return; after thirty seconds any
stranded cars belonging to that destination are recalled. Other traffic and roads
stay in place. If the board has no free plot, the old plot is reused, with a new
color where the existing neighborhoods support it. Reopened destinations get the
connection grace period listed above before new demand accumulates. Closures,
reserved lots and grace timers survive pause/power-off. This cycle continues
with fixed memory use instead of filling the map and ending growth permanently.

Requests start more frequently, ramp up over the first few weeks, and sometimes
arrive two at a time. After 30 seconds a RUSH marker shows the busy color, rotating
every 20 seconds. Capacity estimates combine each home's contribution to each
matching destination instead of letting the farthest house slow the whole color.
The sustainable demand bound still depends on the fleet and geographic distances,
independent of road quality; it does not slow down to rescue a poor road network.
Three/four-way junctions pass at most one car every 0.4/0.6/0.7 seconds on
Easy/Normal/Fast, so merging traffic can cause real bottlenecks. Warnings recede at
the same rate they fill, rather than clearing twice as fast. Good
networks can survive indefinitely; disconnected or congested networks still lose.
Dispatch prioritizes unmet demand and rotates home priority to avoid starving
later destinations. Time uses a saved 64-bit counter; score saturates instead of
wrapping. Weekly supplies and high-score tracking continue throughout the run.

The TFT renderer uses the full 240×135 panel with rounded roads, interpolated cars,
queue indicators and warning animations. Micro Motorways defaults to its own
Classic palette: warm cream land, blue-green water, gray roads, and red/blue/yellow
buildings and cars. The visual reference is the [official Mini Motorways artwork](https://dinopoloclub.com/press/mini-motorways/).
In its pause menu, Palette can switch to System, which honors Match system theme.
The palette choice is saved separately in flash and applies to new runs and resumed games. Classic is the initial default. Buildings and cars retain their identifying colors in either palette. The OLED profile has a compact
monochrome version. Sound effects respect Mute. High scores are stored separately.
Pausing saves the committed map, active traffic, supplies, city-growth random
state and any pending weekly choice. Weekly choices also save automatically;
preview roads are never saved. Existing game checkpoints remain compatible, including both earlier Micro
Motorways formats. Older congestion warnings retain their completion fraction
when migrated to the shorter timers. Existing runs retain their map and progress;
the revised balance applies immediately, while randomized openings require a new run.

## Sound effects

Menu navigation, confirmation, back, start, pause and resume have short cues.
Snake chirps when eating and plays win/loss effects. Tetris has movement,
rotation, drop, lock and distinct one-, two-, three- and four-line clear sounds.
Breakout adds serve, bounce, brick, life-loss and rack-clear effects. Invaders
adds firing, hits, marching, life-loss and wave clears. Sokoban has steps,
pushes, targets, undo, blocked moves and puzzle completion. The party games
have GO/result, card reveal, accelerating fuse ticks and explosion effects.

Doom translates its menu, weapon, pickup, player damage/death and door events
into short piezo sounds. These are synthesized cues rather than its sampled
soundtrack. The engine posts to a bounded atomic event slot; the main loop
owns the piezo, avoiding concurrent PWM access or an audio task/queue backlog.
Its pause overlay suppresses world sounds and uses pause/resume cues.

`ConsoleSound.h` schedules a single PWM voice without blocking delays or heap
allocation. Important outcomes override movement clicks; frequent actions are
rate-limited. Missed notes after a slow frame are skipped rather than queued.
Effects do not change game rules, timers, random state or checkpoint formats,
and never write flash while playing. The GPIO remains low between effects.
A PWM initialization failure leaves gameplay usable and logs one error.

Mute uses the separate `muted` NVS key, preserving themes, scores, game saves,
and hidden-mode settings. A failed write shows **SAVE FAILED**; the requested
runtime mute still takes effect. Press A on Mute to retry that value. A successful
unmute plays a confirmation. Muting cancels any current effect immediately.
The saved state is read on startup, so a muted console starts silently.

**Settings → Music** independently enables/disables Tetris music and remembers
the choice between power cycles. Turning Music Off keeps all sound effects on.
**Mute** still silences both music and sound effects. Music defaults to On.

Tetris also loops a one-voice piezo arrangement of the traditional Korobeiniki
melody during gameplay. It stops on game over or leaving the game, freezes at
its current musical position while paused, and respects both the Music toggle and the global Mute setting.
Sound effects briefly take the single piezo voice; the tune keeps its beat and
returns at the current note afterward. Starting a new game restarts the tune.
Musical position is not written to game saves; power-on starts the tune fresh.
The scheduler does not block input or allocate a separate audio task or buffer.

## Appearance (TFT)

Open **System → Settings → Appearance**. Settings scrolls when its last item
is selected, including while the hidden mode's goal setting is available.
The OLED profile keeps its existing monochrome settings.

- **Preset:** Left/Right or A cycles Cyan, Amber, Violet, Mint, Mono, Light,
  Rose, Lavender, Sage, Sky and Peach. The last five pair pastel backgrounds
  and pale panels with muted accents and dark text.
- **Background, Panels, Accent, Text:** A opens the RGB editor. Up/Down selects
  R, G or B; Left/Right adjusts, with hold repeat. A keeps that color edit;
  B undoes it. Changes update the sample card immediately.
- **Default:** stages the original cyan colors.
- **Apply:** saves the staged colors and returns to Settings. B from Appearance
  cancels all unapplied changes. Scroll down to reach Default and Apply.

The editor keeps its controls readable even if a custom palette has poor
contrast. Background, panels, accent and text are customizable; borders and
secondary text are derived. Menus and pause screens use the chosen palette.
**Match system theme** in Settings controls the backgrounds of Snake, Tetris
and Sokoban. On uses the system background/panel colors and readable themed HUDs;
Off restores classic game backgrounds. It defaults to On and persists across
power cycles. The snake and apples, seven Tetris pieces, and Sokoban's player,
boxes, filled targets, goal dots and walls retain their own gameplay colors in
every theme, including Mono. All seven Tetris piece textures are retained. Invaders uses a true black gameplay background, including its HUD and
letterbox margins. Breakout and Doom's world palette retain their colors.

Themes persist in one versioned, checksummed 16-byte NVS record. Version 2 uses
a permanent Custom ID; version-1 presets and custom colors load unchanged when
upgrading. Previewing
and drawing frames never writes flash. Apply verifies the saved record before
activating it; a failed save keeps the previous active theme and offers retry.
Missing or invalid theme data falls back to Cyan without removing other settings
or saved games. No additional framebuffer is allocated.

## Native Snake and Tetris (TFT)

Snake keeps the existing 30×12 rules grid and collision/turn timing. Its TFT
renderer uses 7-pixel cells with sub-cell body movement, rounded outlines,
directional eyes, a tapered tail, and pulsing fruit. A consumed fruit stays
visible until the interpolated head reaches it; the displayed score follows
that visual arrival. The underlying score and saved game are unchanged. Only
the previous tail and fruit are retained for animation; no extra framebuffer
or body-history array is allocated. Pausing freezes the animation; loading a
checkpoint resumes from its exact rules position before interpolation restarts.

Tetris keeps the 10×20 grid, clockwise portrait orientation, controls, Game Boy
scoring, lock delay and save formats. The TFT board uses 10×10-pixel cells with
bevels and seven distinct textures, a colored ghost, crisp score/level/line
labels and next-piece preview. Line clears retain the existing timing and
pause/save behavior while using native-resolution flashes, center-out wipes,
sparks and a falling-stack animation. The OLED profile retains its original
renderers.

## Hidden Going Out mode

Hold A for 1.2 seconds in the library to enable Going Out mode. Its first home
page is a drink counter. Tap and release A to add one drink and play a liquid
pour animation; taps continue to work during the animation. Hold B for 1.2
seconds to reset the count. A short B press opens System. Use the D-pad to browse
the counter and all seven games. Hold A for 1.2 seconds on the counter to disable
the mode. Holding A during gameplay keeps its normal game function.

Both mode and count persist immediately after each change. With the mode enabled,
power-on opens the counter unless a saved game was still open when the power went off.
Disabling the mode hides the counter and all its on-screen hints, preserving the
count for next time. Reset with B when starting a new count. Library A now opens
the selected game on release so a long hold does not accidentally launch a game.
The animation never blocks input or writes flash. A failed save leaves the last
committed count intact and shows SAVE FAILED on the counter; retry the action.

While Going Out mode is enabled, Settings has a fourth row, **Drink goal**.
Use Left/Right or A to set OFF (the default) or 1–99. The goal saves immediately
and appears beneath the counter. Reaching it with an A tap plays 2.2 seconds of
confetti with a GOAL REACHED banner; the pouring animation and input keep working.
It celebrates once per count, so going past the target or restarting at the
target does not replay it. Hold B to reset the count and allow it to trigger again.
The goal setting is hidden when Going Out mode is disabled, and its saved value
is retained. A failed goal save keeps the previous target and shows SAVE FAILED
in Settings; retry the edit.

### Going Out games

The hidden library now has ten pages: Counter, Reaction Duel, High or Low,
Pass the Bomb, then the seven arcade games. Use Left/Right or Up/Down to browse;
tap A to open a game. Each party game opens with instructions. **Left returns
to its library card at any time.** Holding A on a library card returns to the
counter; hold A on the counter to leave Going Out mode. The normal library
continues to show only its seven arcade games.

- **Reaction Duel:** two players take A and B. A readies the round, then wait
  for GO before pressing your button. The first player wins; an early press
  awards the opponent a point. Presses in the same input poll tie. The wait is
  randomly 1.5–5 seconds. Reaction time and a running score are shown; **Up**
  starts the next round. A/B presses after the result are ignored, so a slower
  player's press cannot accidentally restart it. A 10-second no-response
  timeout awards no point.
- **High or Low:** A deals a shuffled 52-card deck. A guesses higher, B guesses
  lower. Aces are high; equal ranks push without changing the streak. Correct
  guesses add one to the streak; misses reset it. Cards flip to reveal the
  result. A advances, or reshuffles when the deck is finished.
- **Pass the Bomb:** A starts a hidden random 15–35-second fuse. Pass the console
  around, tapping A on each pass. The fuse spark and bomb pulse accelerate toward
  the explosion; whoever holds it at BOOM loses. A starts another round.

Party games have visual feedback and short piezo cues. They never change
the drink counter, goal or saved arcade game. Rounds and scores last for the
current game session; rebooting opens the persistent counter as before.

## Pause, power off and resume

Pause the game and wait for **SAVED** before switching off.
If the saved game was still open at power-off, the next power-on offers
**A: Resume**, **B: Library** or **Left: New game**. For Tetris, turn the console
right 90° before pressing A. Returning to the library clears that prompt.
Opening a game from the library takes you to its normal start screen.

Snake, Tetris, Breakout, Invaders, Sokoban and Micro Motorways save their complete playable state, including Snake's queued
turns, Tetris' piece bag and line-animation phase, arcade ball/bullet positions,
Sokoban's current puzzle and its undo history, and Micro Motorways' city, cars, supplies and weekly reward. Game timers remain frozen while
off. The saved run also retains its difficulty; menu settings remain separate.

There is one checkpoint, for the most recently paused game. Pausing a different
game replaces it. Opening another game keeps the previous checkpoint until
that game is paused. Finishing or restarting the saved run removes its checkpoint.
Resuming keeps the last checkpoint until the next pause, so pause again before
switching off to save your latest position. A **SAVE FAILED** message means the
current pause was not saved; resume and pause again to retry.

The firmware writes one versioned, checksummed NVS blob on each pause and verifies
it before showing SAVED. It never saves every frame. Invalid or incompatible
checkpoints are ignored at boot, leaving the library usable. Existing settings,
high scores and completed Sokoban levels use their existing NVS keys.

Doom uses a separate native save slot. During live gameplay, A+B opens a frozen
pause screen and saves the full Doom level state. Wait for **SAVED** before
switching off. At boot, A on Continue restores that level, player inventory,
position, enemies and world state. Left on that screen deletes its checkpoint
for a new game. Its save does not
replace the shared game checkpoint. After resuming, pause again to save newer
progress. Saves require a living player in an active level; title/demo screens
use the original Doom menu instead. Leaving Doom restarts the MCU and returns
directly to the library, freeing the engine's tasks and working memory.

Settings include three starting speeds, solid or wrapping walls, and 180-degree
screen rotation. Snake accelerates after every five foods. Best score and
settings persist in ESP32 NVS. Tetris has a separate saved best score, seven-piece
bags, a next-piece preview, a landing ghost, wall/floor kicks, 400 ms lock delay
and increasing gravity every ten lines. Speed settings apply to Snake and Tetris;
the wall setting applies to Snake. Breakout and Invaders use fixed 16 ms simulation
ticks so their speed does not depend on I²C transfer time. Each has a separate
saved high score, recorded at game over, exit or restart. Sokoban saves level
completion, and pausing saves an unfinished puzzle for resume. There is no battery indicator because no battery
sense pin was specified.

Tetris uses seven distinct monochrome tile textures for the I/O/T/S/Z/J/L pieces,
shown on falling pieces, the next-piece preview and the settled stack. Ghosts
remain outlines. The header alternates between total lines and current level.

Line-clear scoring follows the [original Game Boy instruction booklet](https://www.videogamemanual.com/gameboy/Tetris%20(USA).pdf):

| Lines cleared together | Base points |
| --- | --- |
| Single | 40 |
| Double | 100 |
| Triple | 300 |
| Tetris (four lines) | 1200 |

Multiply the base points by the current level + 1. Level begins at zero and
increases every ten lines. A Tetris therefore earns 7.5 times as much as four
separate singles. The footer briefly shows the clear type and awarded points.
Completed rows flash, wipe outwards from the center, then the stack slides down.
The animation lasts 420 ms for smaller clears and 650 ms for a Tetris. Gravity
and new-piece movement wait for it to finish; A can pause/resume the animation.
Soft drop still adds one point per cell and hard drop adds two per cell, retaining
the existing controls and modern hard-drop convenience. Classic scoring has its
own saved best-score record; the previous record remains stored separately.

The I²C bus and display driver both use 400 kHz, including after transfers.
The old 30 FPS cap has been removed: frames are requested at 60 FPS, with actual
refresh limited by full-frame I²C transfer. On this connected console, telemetry
measured 37 FPS and 25.1 ms per transfer. Serial telemetry measures actual
refresh and transfer times. This uses the
SSD1306's specified I²C timing rather than overclocking the bus.

## Build

Use Arduino ESP32 core 3.3.8, Adafruit SSD1306, Adafruit GFX and Adafruit BusIO,
plus the adapted `libraries/DiablitoOLED` library in this Arduino workspace.
Board: ESP32S3 Dev Module, 4MB flash, DIO, USB hardware CDC, **QSPI PSRAM enabled**.
The connected SuperMini was detected as 4MB flash / 2MB QSPI PSRAM. FQBN:

```
esp32:esp32:esp32s3:USBMode=hwcdc,CDCOnBoot=cdc,FlashSize=4M,FlashMode=dio,PSRAM=enabled
```

To build the archived Doom variant explicitly:

```sh
python3 MiniConsole/tools/build_doom.py --legacy-doom
```

For first installation, also write Doom's compressed game data to its dedicated
partition. Use the actual connected USB port:

```sh
python3 MiniConsole/tools/build_doom.py --port /dev/cu.usbmodem101 --assets
```

For subsequent firmware updates, omit `--assets`. The script defaults to this
Mac's Arduino CLI/esptool installations; `ARDUINO_CLI` and `ESPTOOL` override
them. `partitions.csv` preserves the existing NVS at 0x9000, allocates 1,351,680
bytes for the application, 24 KiB at 0x15a000 for cartridge saves, 512 KiB
at 0x160000 for one ROM, 2 MiB at 0x1e0000 for WHD, and 128 KiB at 0x3e0000 for
Doom save slots. No full-chip erase or padded merged image is used.

The engine is adapted from [DIABLITO](https://github.com/aedile/DIABLITO), commit
`8602f28e31e9c35c7b6198f5235543cea9a53588`, descended from rp2040-doom and
Chocolate Doom. Original notices and GPL-2.0-or-later COPYING are retained in
`libraries/DiablitoOLED`. Game assets are the upstream compressed Doom shareware
episode (`DiablitoS3OLED/build-artifacts/doom1.whd`); they have a separate license
from the engine. The OLED renderer downsamples the engine's actual textured
frames to monochrome with dithering and adds readable health/ammo/armor text.
Doom sound events use simplified piezo effects; original sampled audio and music
remain disabled. This port includes nine shareware maps, but hardware
validation covers E1M1 gameplay, pause/save/load and launcher return; it does not
claim a complete playthrough. Small original menu text is a practical OLED limit.

Before this update, the entire original 4MB flash was backed up to
`backups/pre-doom-full-flash.bin` with its SHA-256 beside it. Restoring that file
to address 0x0 restores the old firmware, partition layout, settings and saves
as they were at backup time, replacing any later progress. The pre-port source
is also archived in `backups/pre-doom-20261013.tar.gz`.

Run all portable rule tests and real Adafruit GFX framebuffer/controller checks
from the Arduino workspace:

```sh
sh MiniConsole/tests/run_tests.sh
```

The tests use AddressSanitizer and UndefinedBehaviorSanitizer. They cover Snake
and Tetris regression rules, arcade collisions/lives/waves, solutions for every
Sokoban puzzle, undo history, button debounce, navigation, rotation, pause timing,
score/progress state, the line-clear animation, and power-cycle resume for all
original games and Micro Motorways. Checkpoint tests cover frozen gravity/lock/animation timers, full undo
history, write failures, corruption, truncation and version mismatch. Host checks use hardware
stubs; an ESP32 build and live OLED telemetry are separate validations.
Going Out checks use debounced GPIO edges for short/long presses, one-shot reset,
hidden navigation, pouring framebuffers, flash write failures, reboot persistence,
existing game-save preservation, count bounds and clock wraparound.
Two additional party suites cover reaction false starts/ties/timeouts, 500 shuffled
52-card decks and 500 fuse samples, clock wrap, complete hidden-library navigation,
real GPIO A/B presses, card-flip timing, a pass exactly at bomb expiry, retries,
screen rotation, reboot behavior, and unchanged counter/goal/game-save flash.
The host tests verify Doom cartridge navigation using a stub; the actual Doom
engine, graphics and native flash save/load are tested on the connected S3.

To regenerate screenshots of the actual monochrome framebuffers:

```sh
mkdir -p /tmp/miniconsole-preview
sh MiniConsole/tests/run_tests.sh /tmp/miniconsole-preview
python3 MiniConsole/tests/render_preview.py /tmp/miniconsole-preview MiniConsole/preview
```

Serial at 115200 reports OLED detection, button presses, refresh rate and a heartbeat every
five seconds. A missing display is retried every two seconds. The OLED controller
is assumed to be SSD1306; an SH1106 needs a different display driver.

## Theme and music update (2026-11-09)

Blocks is now displayed as TETRIS throughout both display profiles. Its internal
game ID, checkpoint format and classic-score NVS key are unchanged, so existing
runs and records remain valid. Snake, Tetris and the native Sokoban renderer offer themed backgrounds while
keeping game objects colorful; Invaders' empty playfield and full-screen margins
are black regardless of the selected theme or background-matching toggle. The traditional melody is synthesized
by `TetrisMusic.h`, sharing GPIO4 with the sound-effects scheduler.

`theme-music-validation/` contains the build/test logs and current update record.
Tests cover every preset plus a custom palette, exact 180-degree rendering,
unchanged game rules, seven distinct Mono Tetris textures, black Invaders pixels,
background restoration, music looping, clock wrap, pause, mute and sound-effect
priority. No repeated backup is needed while the console state is unchanged.

## Independent music and game-background controls (2026-11-09)

System → Settings now includes Match system theme (TFT), Music and Mute as
separate rows. Match system theme and Music default to On; each is saved as
its own verified NVS boolean (gameTheme / musicOn), preserving other settings
and checkpoints. A failed save keeps the requested runtime state, shows SAVE
FAILED and allows A on that setting to retry. No setting writes flash per frame.

The backgrounds and HUD follow the selected theme when matching is enabled.
Gameplay objects keep fixed colors: green snake/red fruit, seven distinct
Tetris colors, and blue-clothed Sokoban player, amber crates, green filled
crates, blue targets and colored stone walls. Invaders remains black.

music-controls-validation/ records builds, tests, frame previews and upload.

### Evergreen menu theme (v4.7.1)

Select **Evergreen** in Settings → Appearance for a deep green background,
red accents and warm cream text with the usual gold highlights. It saves like
the other themes and also appears in the web installer's theme list and presets.
Existing preset IDs and custom palettes are preserved.

### Flip 7 input fix (v4.7.2)

Setup and card selection now respond to a single D-pad tap, with holding still
repeating navigation. The debounce regression test uses actual 40 ms GPIO
taps and separately checks A draws and tap/hold B behavior.


## ESP Lights remote

Open **System → Tools → ESP Lights**. Use Up/Down to pick a row and Left/Right to change it. Use **A** to send the current zone settings. **B** returns to Tools. You can target receiver A, receiver L, or both, and zone 1, 2, 3, or all three. The app shows receiver A's telemetry when available. **Sent** means the console queued the command on the radio.

The normal build speaks the existing ESP Lights unencrypted protocol on channel 1. For encrypted receivers, copy [EspLightsPeers.example.h](EspLightsPeers.example.h) to `EspLightsPeers.h` in the sketch, set the existing installation PMK, and set the receiver station MACs and unique per-pair LMKs. Register this console's station MAC and matching LMK in `CONTROLLER_PEERS` on each receiver. Build the firmware locally. The peer header is ignored by Git. An encrypted build uses encrypted unicast and requires matching receiver configuration.
