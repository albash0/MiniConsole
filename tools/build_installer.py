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
    ("tft-full", "TFT Complete", "tft", True),
    ("tft-standard", "TFT Standard", "tft", True),
    ("tft-arcade", "TFT Arcade", "tft", False),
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

def package(builds, archives, output, boot_app, version=None):
    output.mkdir(parents=True, exist_ok=True)
    for name in ("index.html", "style.css", "app.mjs", "image.mjs", "flash.mjs", "presets.mjs", "presets.json"):
        install_file(SOURCE / name, output / name)
    for name in ("finished-oled-and-tft-angle.jpg", "oled-protoboard-to-tft-pcb.jpg",
                 "tft-enclosure-fit-test.jpg"):
        install_file(ROOT / "docs/media/photos" / name, output / "photos" / name)

    app_size = factory_capacity()
    common = output / "firmware/common"
    table = install_file(builds / "tft-full" / "MiniConsole.ino.partitions.bin", common / "partitions.bin")
    ota = install_file(boot_app, common / "boot_app0.bin")
    if version is None:
        sketch = (ROOT / "MiniConsole/MiniConsole.ino").read_text()
        version = re.search(r'FIRMWARE_VERSION\[\] = "([^"]+)"', sketch).group(1)
    if not re.search(r"^## " + re.escape(version) + r"\s*$", (ROOT / "CHANGELOG.md").read_text(), re.MULTILINE):
        raise SystemExit(f"Missing release notes for {version} in CHANGELOG.md")

    catalog = {"version": 1, "firmwareVersion": version, "appCapacity": app_size, "partitions": entry(table, output, "Partition table"),
               "bootApp": entry(ota, output, "Boot app data"), "bundles": {}, "archives": {}}

    reference = table.read_bytes()
    if len(reference) != 3072 or ota.stat().st_size != 8192:
        raise SystemExit("Unexpected first-install file size")
    def package_release(release_version, release_builds, release_output):
        bundles = {}
        for slug, title, screen, gb in BUNDLES:
            folder = release_builds / slug
            if release_version.startswith("v4.") and slug in ("tft-standard", "tft-arcade"):
                continue
            if release_version.startswith("v4.") and slug == "tft-full":
                title = "TFT library"
            if (folder / "MiniConsole.ino.partitions.bin").read_bytes() != reference:
                raise SystemExit(f"{release_version} {slug}: partition layout differs")
            app = folder / "MiniConsole.ino.bin"
            data = app.read_bytes()
            if len(data) > app_size or data.count(MARKER) != 1 or release_version.encode() + b"\0" not in data:
                raise SystemExit(f"{release_version} {slug}: app size, preset slot or firmware version failed validation")
            dest = release_output / slug
            boot = install_file(folder / "MiniConsole.ino.bootloader.bin", dest / "bootloader.bin")
            binary = install_file(app, dest / "app.bin")
            bundles[slug] = {
                "title": title, "display": screen, "snes": slug == "tft-full", "gameBoy": gb,
                "firmwareVersion": release_version,
                "app": entry(binary, output, "Application image"),
                "bootloader": entry(boot, output, "Bootloader"),
            }
            print(f"{release_version} {slug}: {len(data):,} bytes", flush=True)
        return bundles

    catalog["bundles"] = package_release(version, builds, output / "firmware")
    release_dirs = (folder for folder in archives.iterdir()
                    if folder.is_dir() and re.fullmatch(r"v\d+\.\d+(?:\.\d+)?", folder.name)
                    and folder.name != version)
    for folder in sorted(release_dirs, key=lambda p: tuple(map(int, p.name[1:].split("."))), reverse=True):
        catalog["archives"][folder.name] = package_release(
            folder.name, folder, output / "firmware" / folder.name)
    (output / "firmware/catalog.json").write_text(json.dumps(catalog, indent=2) + "\n")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--build-root", type=Path, default=SOURCE / "build")
    parser.add_argument("--archive-root", type=Path, default=SOURCE / "firmware")
    parser.add_argument("--from-builds", action="store_true", help="package existing builds instead of compiling")
    parser.add_argument("--boot-app", type=Path, default=arduino_data() / "packages/esp32/hardware/esp32/3.3.8/tools/partitions/boot_app0.bin")
    parser.add_argument("--version", help="select a prebuilt firmware version when using --from-builds")
    args = parser.parse_args()
    if args.version and not args.from_builds:
        parser.error("--version requires --from-builds")
    if not args.from_builds:
        for slug, _, screen, gb in BUNDLES:
            edition = {"tft-full": "complete", "tft-arcade": "arcade"}.get(slug, "standard")
            flags = ["--without-doom", "--edition", edition] + ([] if gb else ["--without-game-boy"])
            subprocess.run([sys.executable, str(ROOT / "MiniConsole/tools/build_doom.py"),
                            "--display", screen, "--build-dir", str(args.build_root / slug), *flags],
                           cwd=ROOT, check=True)
    package(args.build_root, args.archive_root, args.output, args.boot_app, args.version)
    print(args.output.resolve())

if __name__ == "__main__":
    main()
