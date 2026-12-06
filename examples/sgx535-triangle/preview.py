#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Export a preview of the archived October triangle. Never opens a DRM node."""

import argparse
import hashlib
import struct
from pathlib import Path

WIDTH = HEIGHT = 32
ARCHIVE = Path(
    "docs/phase8/artifacts/FIRE3-TRIANGLE-20261006/successful-procedure/"
    "fire3-one-authorized-call/originals/color.original.bin"
)
EXPECTED = "52b2aeb7316820f955d1b9a46cb55a888efb8f74de916acd7ec7ddff6d99ebb5"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new PPM file")
    args = parser.parse_args()

    root = Path(__file__).resolve().parents[2]
    raw = (root / ARCHIVE).read_bytes()
    if len(raw) != WIDTH * HEIGHT * 4 or hashlib.sha256(raw).hexdigest() != EXPECTED:
        parser.exit(1, "The archived readback does not match the October result\n")

    scale = 16
    with args.output.open("xb") as out:
        out.write(f"P6\n{WIDTH * scale} {HEIGHT * scale}\n255\n".encode("ascii"))
        for y in range(HEIGHT):
            row = raw[y * WIDTH * 4 : (y + 1) * WIDTH * 4]
            rgb = b"".join(
                bytes((pixel >> 16 & 255, pixel >> 8 & 255, pixel & 255)) * scale
                for (pixel,) in struct.iter_unpack("<I", row)
            )
            out.write(rgb * scale)


if __name__ == "__main__":
    main()
