# MiniConsole web installer

Build and flash TFT and OLED presets from a desktop browser. The installer
opens on the latest TFT or OLED build and can install archived firmware. Game boxes select which games appear
in the console library. Fuse Yard and Redline Relay are available from v5.2.0 on TFT Arcade and TFT Standard. To install either, use the Arcade library preset or select the games individually. Selecting SNES switches to TFT Complete, which has room for the emulators and existing arcade games. SNES, Game Boy and Switchback Sprint are available for TFT. Switchback Sprint includes solo time trials and two-lap races for 2–5 consoles. Flip 7 offers
local and 2–5-console ESP-NOW play; Pocket Partners now has 32 rooms for 2–4 consoles and uses the repaired shared link.

## Change your presets

1. Open the installer and select your display.
2. Choose a starting preset or check the games you want. Set a console name,
   theme, sound effects or music as desired.
3. Choose **Save as preset** and give it a title.
4. To edit it, select its card, make your changes, and save using the same title.
   To make another copy, use a different title.
5. Use **Manage presets** to export JSON, import it on another computer, or
   remove a local preset.

Preset changes only apply to a device when its customized firmware is installed.
Choose **Keep current** for settings you want the console to keep. The console
applies programmed settings once and keeps later edits made on the device.
Keep an exported JSON copy if you want to move presets between browsers.

To change the starter cards for everyone, create and export presets in the
installer, then replace [presets.json](presets.json) with that JSON and run the
publish workflow. Keep any starter entries you still want in the replacement
file. You can also edit the titles, game IDs and optional `display`, `name`,
`theme`, `sound` and `music` fields directly. Sound and music take `keep`, `on`,
or `off`.

## Flash a console

Open the installer in desktop Chrome or Edge, plug the ESP32-S3 in with a USB
data cable, choose the correct TFT or OLED profile, and select a **Firmware version**.
The dropdown includes the latest release and older published builds. The game
and theme choices follow the selected firmware. Press **Connect & flash** or
download the version-specific app image.
Use **Update console** for MiniConsole’s current partition layout. Updates write
the application while preserving NVS, cartridge storage and native saves.
Use **First-time install** for a blank board. The installer asks before
replacing a different layout. Confirm on the console that the new menu appears
after it restarts. If it stays in download mode after a verified write, tap RESET.

Downloaded app images contain only the application for the MiniConsole layout.
No game ROMs or Doom assets are downloaded by the installer. The site uses
Espressif’s esptool-js v0.7.1 over Web Serial. Choose matching firmware for the
consoles in a wireless group. The Flip 7 and Pocket Partners room format changed
in v4.8, and Switchback Sprint wireless play starts with v4.8.2.

On v5 the installer chooses the smallest TFT edition that includes your selections.
Native games use Arcade. Selecting Game Boy uses Standard. Selecting SNES uses
Complete. The firmware summary shows the resulting edition and size.

## Preview or publish

Install the firmware prerequisites listed in [BUILD.md](../docs/BUILD.md), then
run these commands from the repository root.

```sh
python3 tools/build_installer.py
python3 -m http.server 8765 --bind 127.0.0.1 --directory installer/dist
```

Open http://127.0.0.1:8765 in your browser. For UI changes, regenerate the static
site from already-built firmware with `python3 tools/build_installer.py --from-builds`.

For GitHub hosting, push the installer sources to your repository, choose
**GitHub Actions** under **Settings → Pages → Source**, and run
**Publish MiniConsole installer** from Actions. That workflow generates the site
and packages the latest and archived firmware under `firmware/`. Every packaged
release must use the same partition layout so normal updates write only the app.

The Pages workflow packages the committed, tested binaries on each installer
push. To rebuild a future release, run `python3 tools/build_installer.py`, test
it, and copy its three ESP image files per display into a new firmware version
folder. Update the workflow build-root and displayed version together.
