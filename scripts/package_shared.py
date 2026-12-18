#!/usr/bin/env python3
"""Collect and verify the six firmware artifacts into one downloadable archive."""
import argparse
import hashlib
from pathlib import Path
import shutil

ROOT = Path(__file__).resolve().parents[1]

EXPECTED = {
    "pro-micro-oled-receiver": (
        "shared_pro_micro_oled.uf2", "SHA256SUMS",
    ),
    "raytac-receiver": (
        "shared_raytac_dongle.hex", "shared_raytac_dongle.zip", "SHA256SUMS",
    ),
    "glove80-firmware": ("glove80.uf2",),
    "urchin-firmware": tuple(
        f"urchin_{part}.{ext}"
        for part in ("left", "right", "settings_reset")
        for ext in ("uf2", "config", "dts")
    ),
    "ferris-sweep-firmware": tuple(
        f"ferris_sweep_{part}.{ext}"
        for part in ("left", "right", "settings_reset")
        for ext in ("uf2", "config", "dts")
    ),
    "skeletyl-firmware": tuple(
        f"skeletyl_{part}.{ext}"
        for part in ("left", "right", "settings_reset")
        for ext in ("uf2", "config", "dts")
    ),
}


def file_sha256(path):
    with path.open("rb") as handle:
        return hashlib.file_digest(handle, "sha256").hexdigest()


def package(source, destination):
    # Fail before creating the combined artifact if any build result is missing.
    missing = [
        f"{artifact}/{name}"
        for artifact, names in EXPECTED.items()
        for name in names
        if not (source / artifact / name).is_file()
        or not (source / artifact / name).stat().st_size
    ]
    if missing:
        raise SystemExit("Missing or empty build outputs:\n" + "\n".join(missing))

    destination.mkdir(parents=True, exist_ok=False)
    for artifact in EXPECTED:
        # Preserve every file, including diagnostics and receiver-specific checksums.
        shutil.copytree(source / artifact, destination / artifact)

    for name in ("README.md", "SOURCES.md"):
        shutil.copy2(ROOT / name, destination / name)

    files = sorted(p for p in destination.rglob("*") if p.is_file())
    with (destination / "SHA256SUMS").open("w", encoding="utf-8") as checksums:
        for path in files:
            checksums.write(
                f"{file_sha256(path)}  {path.relative_to(destination).as_posix()}\n"
            )
    print(f"Packaged {len(files)} files from {len(EXPECTED)} firmware artifacts")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Directory containing downloaded job artifacts")
    parser.add_argument("destination", type=Path, help="New combined artifact directory")
    args = parser.parse_args()
    package(args.source, args.destination)
