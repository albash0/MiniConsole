"""Build and package the MiniConsole GitHub Pages installer."""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "installer"
DEFAULT_OUTPUT = SOURCE / "dist"
MARKER = b"MCPRESETv1::DATA" + bytes(20)
BUNDLES = [
    ("tft-full", "TFT library", "tft", True),
    ("oled-full", "OLED library", "oled", False),
]

def factory_capacity():
    table = ROOT / "MiniConsole" / "partitions.csv"
    line = next(line for line in table.read_text().splitlines() if line.startswith("factory,"))
    _, _, _, address, size, *_ = line.split(",")
    assert int(address, 0) == 0x10000
    return int(size, 0)

def arduino_data():
    if path := os.environ.get("ARDUINO_DIRECTORIES_DATA"):
        return Path(path)
    if sys.platform == "darwin":
        return Path.home() / "Library/Arduino15"
    if sys.platform == "win32":
        return Path(os.environ["LOCALAPPDATA"]) / "Arduino15"
    return Path.home() / ".arduino15"

def entry(path, output, label):
    data = path.read_bytes()
    return {"path": path.relative_to(output).as_posix(), "bytes": len(data),
            "sha256": hashlib.sha256(data).hexdigest(), "label": label}

def install_file(source, dest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, dest)
    return dest

def package(builds, output, boot_app):
    output.mkdir(parents=True, exist_ok=True)
    for name in ("index.html", "style.css", "app.mjs", "image.mjs", "flash.mjs", "presets.mjs", "presets.json"):
        install_file(SOURCE / name, output / name)
    app_size = factory_capacity()
    common = output / "firmware/common"
    table = install_file(builds / "tft-full" / "MiniConsole.ino.partitions.bin", common / "partitions.bin")
    ota = install_file(boot_app, common / "boot_app0.bin")
    version = re.search(r'FIRMWARE_VERSION\[\] = "([^"]+)"', (ROOT / "MiniConsole/MiniConsole.ino").read_text()).group(1)
    catalog = {"version": 1, "firmwareVersion": version, "appCapacity": app_size, "partitions": entry(table, output, "Partition table"),
               "bootApp": entry(ota, output, "Boot app data"), "bundles": {}}

    reference = table.read_bytes()
    if len(reference) != 3072 or ota.stat().st_size != 8192:
        raise SystemExit("Unexpected first-install file size")
    for slug, title, screen, gb in BUNDLES:
        folder = builds / slug
        if (folder / "MiniConsole.ino.partitions.bin").read_bytes() != reference:
            raise SystemExit(f"{slug}: partition layout differs")
        app = folder / "MiniConsole.ino.bin"
        data = app.read_bytes()
        if len(data) > app_size or data.count(MARKER) != 1 or version.encode() not in data:
            raise SystemExit(f"{slug}: app size or preset slot failed validation")
        dest = output / "firmware" / slug
        boot = install_file(folder / "MiniConsole.ino.bootloader.bin", dest / "bootloader.bin")
        binary = install_file(app, dest / "app.bin")
        catalog["bundles"][slug] = {
            "title": title, "display": screen, "snes": screen == "tft", "gameBoy": gb,
            "app": entry(binary, output, "Application image"),
            "bootloader": entry(boot, output, "Bootloader"),
        }
        print(f"{slug}: {len(data):,} bytes", flush=True)
    (output / "firmware/catalog.json").write_text(json.dumps(catalog, indent=2) + "\n")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--build-root", type=Path, default=SOURCE / "build")
    parser.add_argument("--from-builds", action="store_true", help="package existing builds instead of compiling")
    parser.add_argument("--boot-app", type=Path, default=arduino_data() / "packages/esp32/hardware/esp32/3.3.8/tools/partitions/boot_app0.bin")
    args = parser.parse_args()
    if not args.from_builds:
        for slug, _, screen, gb in BUNDLES:
            flags = ["--without-doom"] + ([] if gb else ["--without-game-boy"])
            subprocess.run([sys.executable, str(ROOT / "MiniConsole/tools/build_doom.py"),
                            "--display", screen, "--build-dir", str(args.build_root / slug), *flags],
                           cwd=ROOT, check=True)
    package(args.build_root, args.output, args.boot_app)
    print(args.output.resolve())

if __name__ == "__main__":
    main()
