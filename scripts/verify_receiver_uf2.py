#!/usr/bin/env python3
"""Reject malformed images or writes outside the nice!nano v2 app partition."""
import pathlib
import struct
import sys

data = pathlib.Path(sys.argv[1]).read_bytes()
if not data or len(data) % 512:
    raise SystemExit("Invalid UF2 block length")
addresses = []
for offset in range(0, len(data), 512):
    block = data[offset:offset + 512]
    magic1, magic2, flags, address, size, number, count, family = struct.unpack_from("<8I", block)
    if (magic1, magic2, struct.unpack_from("<I", block, 508)[0]) != (0x0A324655, 0x9E5D5157, 0x0AB16F30):
        raise SystemExit("Invalid UF2 magic")
    if flags & 1:  # Not main flash
        continue
    if flags & 0x2000 and family != 0xADA52840:
        raise SystemExit(f"Wrong UF2 family: {family:#x}")
    if not 0 < size <= 476 or address < 0x26000 or address + size > 0xec000:
        raise SystemExit(f"Unexpected flash range: {address:#x}+{size:#x}")
    addresses.append(address)
if not addresses or min(addresses) != 0x26000:
    raise SystemExit("Application must start at 0x26000")
print(f"Verified nice!nano v2 application-only UF2: {len(addresses)} flash blocks")
