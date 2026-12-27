"""Build the OLED or TFT launcher; optionally upload firmware and Doom assets."""
import argparse, hashlib, os, re, shutil, subprocess, sys, tempfile, urllib.request
from pathlib import Path

workspace = Path(__file__).resolve().parents[2]
sketch = workspace / "MiniConsole"
factory_capacity = 0x14A000  # Factory app size in partitions.csv.
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--port", help="USB serial port; omit to build only")
parser.add_argument("--assets", action="store_true", help="install Doom WHD data, required on first installation")
bench = parser.add_mutually_exclusive_group()
bench.add_argument("--bench", action="store_true", help="enable the arcade and ROM USB diagnostics")
bench.add_argument("--crown-bench", action="store_true", help="enable the Pocket Crown USB diagnostics")
parser.add_argument("--door-debug", action="store_true", help="trace Doom Use input and door line traversal over USB")
parser.add_argument("--display", choices=("oled", "tft"), default="oled", help="display hardware profile")
parser.add_argument("--breakout-p3", action="store_true", help="use the P3 TFT carrier pin mapping and battery gauge")
parser.add_argument("--p7-interfaces", action="store_true", help="validate the P7 microSD and IR interface pin map")
parser.add_argument("--without-doom", action="store_true", help="omit Doom from the application")
parser.add_argument("--edition", choices=("standard", "arcade", "complete"), default="standard",
                    help="TFT firmware: native + GB, native only, or native + GB + SNES (size checked)")
parser.add_argument("--without-game-boy", action="store_true", help="omit the TFT Game Boy emulator")
parser.add_argument("--name", help="default console name, up to 10 letters, digits, spaces, dashes or underscores")
local_asset = workspace / "DiablitoS3OLED/build-artifacts/doom1.whd"
parser.add_argument("--asset-file", type=Path, default=local_asset if local_asset.is_file() else workspace / "assets/doom1.whd")
parser.add_argument("--fetch-assets", action="store_true", help="download and verify the upstream Doom shareware data")
parser.add_argument("--build-dir", type=Path)
args = parser.parse_args()
if args.p7_interfaces and (args.display != "tft" or not args.breakout_p3):
    parser.error("--p7-interfaces requires --display tft --breakout-p3")
if args.breakout_p3 and args.display != "tft":
    parser.error("--breakout-p3 requires --display tft")
if args.build_dir is None:
    build_name = "miniconsole-tft114-build" if args.display == "tft" else "miniconsole-doom-build"
    if args.breakout_p3:
        build_name = "miniconsole-tft114-p3-build"
    args.build_dir = Path(tempfile.gettempdir()) / build_name
if args.assets and not args.port:
    parser.error("--assets requires --port")
if args.without_doom and (args.assets or args.door_debug):
    parser.error("Doom assets and diagnostics require Doom")
if args.name is not None and (not re.fullmatch(r"[A-Za-z0-9 _-]{1,10}", args.name) or args.name != args.name.strip()):
    parser.error("--name must be 1–10 letters, digits, spaces, dashes or underscores, with no outer spaces")
mac_cli = Path("/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli")
cli = os.environ.get("ARDUINO_CLI") or shutil.which("arduino-cli") or (str(mac_cli) if mac_cli.is_file() else None)
if not cli:
    parser.error("Install arduino-cli or set ARDUINO_CLI")
mac_esptool = Path.home() / "Library/Arduino15/packages/esp32/tools/esptool_py/5.2.0/esptool"
esptool = [os.environ["ESPTOOL"]] if "ESPTOOL" in os.environ else [str(mac_esptool)] if mac_esptool.is_file() else [sys.executable, "-m", "esptool"]
fqbn = "esp32:esp32:esp32s3:USBMode=hwcdc,CDCOnBoot=cdc,FlashSize=4M,FlashMode=dio,PSRAM=enabled"
asset = args.asset_file
asset_sha = "1b3d0335b283e6132679291bf8ba026a16ef5442c3b97c00657a84e69d8100b4"
if args.fetch_assets:
    url = "https://raw.githubusercontent.com/aedile/DIABLITO/8602f28e31e9c35c7b6198f5235543cea9a53588/build-artifacts/doom1.whd"
    with urllib.request.urlopen(url, timeout=60) as response:
        data = response.read(2073677)
    if len(data) != 2073676 or hashlib.sha256(data).hexdigest() != asset_sha:
        raise SystemExit("Downloaded Doom asset failed integrity verification")
    asset.parent.mkdir(parents=True, exist_ok=True)
    asset.write_bytes(data)
if args.assets and (not asset.is_file() or hashlib.sha256(asset.read_bytes()).hexdigest() != asset_sha):
    parser.error("Doom data is missing or invalid. Use --fetch-assets or --asset-file PATH")
# Doom embeds source locations in its diagnostics. Keep those paths relative so
# the image size does not depend on where the repository was checked out.
cflags = f'-fms-extensions -Wno-error -w "-fmacro-prefix-map={workspace}=."'
if args.display == "tft": cflags += " -DMINICONSOLE_TFT114=1"
if args.breakout_p3: cflags += " -DMINICONSOLE_BREAKOUT_P3=1"
if args.p7_interfaces: cflags += " -DMINICONSOLE_P7_INTERFACES=1"
if args.door_debug: cflags += " -DMINICONSOLE_DOOR_DIAGNOSTICS=1"
if args.without_doom: cflags += " -DMINICONSOLE_NO_DOOM=1"
# Keep the dedicated radio diagnostics within the application partition.
if args.edition == "complete" and args.display == "tft": cflags += " -DMINICONSOLE_ENABLE_SNES=1"
if args.without_game_boy or args.crown_bench or args.edition == "arcade": cflags += " -DMINICONSOLE_NO_GAME_BOY=1"
cflags += " -DRIGHTSHIFT_IS_SAR -DFAST_LSB_WORD_ACCESS -DNO_ZERO_LUT"
cppflags = cflags + " -flto -Wno-narrowing -Wno-register"
if args.bench or args.crown_bench:
    cppflags += " -DMINICONSOLE_USB_BENCH=1"
if args.crown_bench:
    cppflags += " -DMINICONSOLE_CROWN_BENCH=1"
if args.name is not None:
    cppflags += " -DMINICONSOLE_NAME_BYTES=" + ",".join(str(code) for code in args.name.encode("ascii") + b"\0")
size_flags = []
if args.edition == "complete" and args.display == "tft":
    # Keep the combined emulator edition within the existing app partition.
    # Preserve -Os for the C emulator core while optimizing the C++ UI for size.
    size_flags = ["--build-property", 'compiler.cpp.flags=-MMD -c "@{compiler.sdk.path}/flags/c_flags" -Oz {compiler.warning_flags} {compiler.common_werror_flags}']
subprocess.run([cli, "compile", "--fqbn", fqbn, "--libraries", str(workspace / "libraries"), "--build-property", "compiler.c.extra_flags=" + cflags,
                "--build-property", "compiler.cpp.extra_flags=" + cppflags,
                "--build-property", "compiler.c.elf.extra_flags=-flto",
                "--build-property", f"upload.maximum_size={factory_capacity}",
                *size_flags, "--build-path", str(args.build_dir), str(sketch)], check=True, cwd=workspace)
binary = args.build_dir / "MiniConsole.ino.bin"
image = binary.read_bytes()
if len(image) > factory_capacity:
    raise SystemExit(f"Application image is {len(image)} bytes, exceeding the {factory_capacity}-byte factory partition")
print(f"{args.edition}: {len(image):,} bytes, {factory_capacity-len(image):,} free")
print("Application SHA-256:", hashlib.sha256(image).hexdigest(), flush=True)
if args.port:
    subprocess.run([cli, "upload", "--fqbn", fqbn, "--port", args.port,
                    "--input-dir", str(args.build_dir), str(sketch)], check=True, cwd=workspace)
    if args.assets:
        # Write only this partition. A padded merged image would overwrite NVS.
        subprocess.run(esptool + ["--chip", "esp32s3", "--port", args.port, "--baud", "460800",
                        "write-flash", "0x1e0000", str(asset)], check=True, cwd=workspace)
