"""Package already-built MiniConsole firmware and the matching release notes."""
from hashlib import sha256
from pathlib import Path
import re
import sys
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parents[1]
NAMES = ("oled-full", "tft-arcade", "tft-standard", "tft-full", "tft-breakout")
IMAGE_VERSION = re.compile(r'FIRMWARE_VERSION\[\] = "([^"]+)"')


def package(version):
    if not re.fullmatch(r"v\d+\.\d+\.\d+(?:-beta)?", version):
        raise SystemExit("Expected a firmware tag like v5.2.0 or v5.3.0-beta")
    sketch = (ROOT / "MiniConsole/MiniConsole.ino").read_text()
    match = IMAGE_VERSION.search(sketch)
    if not match or match[1] != version:
        raise SystemExit("Firmware source version differs from the requested release")
    changelog = (ROOT / "CHANGELOG.md").read_text()
    section = re.search(r"^## " + re.escape(version) + r"\s*\n(.*?)(?=^## |\Z)", changelog, re.DOTALL | re.MULTILINE)
    if not section or not section[1].strip():
        raise SystemExit(f"Missing release notes for {version}")
    base = ROOT / "installer/firmware"
    out = ROOT / "release-out"
    out.mkdir(exist_ok=True)
    out.joinpath("notes.md").write_text(section[1].strip() + "\n")
    sums = []
    app_capacity = 0x14A000
    names = NAMES
    if (base / version / "tft-p7").is_dir():
        names += ("tft-p7",)
    for name in names:
        folder = base / version / name
        app = folder / "MiniConsole.ino.bin"
        image = app.read_bytes()
        if not image or len(image) > app_capacity or version.encode() + b"\0" not in image:
            raise SystemExit(f"Invalid application image for {name}")
        archive = out / f"MiniConsole-{version}-{name}.zip"
        with ZipFile(archive, "w", ZIP_DEFLATED) as packet:
            for file in (app, folder / "MiniConsole.ino.bootloader.bin",
                         folder / "MiniConsole.ino.partitions.bin", base / "common/boot_app0.bin"):
                packet.write(file, file.name)
        sums.append(f"{sha256(archive.read_bytes()).hexdigest()}  {archive.name}")
    out.joinpath("SHA256SUMS").write_text("\n".join(sums) + "\n")


if __name__ == "__main__":
    package(sys.argv[1])
