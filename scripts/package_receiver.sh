#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
hex="$root/upstream/firmware-bluetooth/build/zephyr/remapper.hex"
dest="$root/artifacts/raytac-receiver"
test -s "$hex"
mkdir -p "$dest"
# Reject images that might overwrite stock MBR, settings, or the Nordic DFU bootloader.
python3 - "$hex" <<'PY'
from intelhex import IntelHex
import sys
segments = IntelHex(sys.argv[1]).segments()
if not segments or any(start < 0x1000 or end > 0xec000 for start, end in segments):
    raise SystemExit(f"Unexpected application HEX segments: {segments!r}")
if segments[0][0] != 0x1000:
    raise SystemExit(f"Application must start at 0x1000: {segments!r}")
print("Validated application-only HEX:", segments)
PY
cp "$hex" "$dest/shared_raytac_dongle.hex"
nrfutil pkg generate --hw-version 52 --sd-req 0x00 \
    --application "$dest/shared_raytac_dongle.hex" --application-version 1 \
    "$dest/shared_raytac_dongle.zip"
unzip -t "$dest/shared_raytac_dongle.zip"
(cd "$dest" && sha256sum shared_raytac_dongle.zip shared_raytac_dongle.hex > SHA256SUMS)
