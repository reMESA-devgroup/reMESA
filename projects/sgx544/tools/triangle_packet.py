#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Serialize a six-dword fragment from observed GLES emitter input fields."""
import argparse
import json
from pathlib import Path
import struct

SELECTOR_BITS = (8, 4, 4, 4, 0, 12, 16, 8)


def packet(selector, context_19c, field_2e7, word2_a, word2_b,
           address_14e4, extra_98, address_14e8, extra_9c):
    values = (selector, context_19c, field_2e7, word2_a, word2_b,
              address_14e4, extra_98, address_14e8, extra_9c)
    if any(type(v) is not int or not 0 <= v <= 0xffffffff for v in values):
        raise ValueError("all inputs must be unsigned 32-bit integers")
    if selector >= len(SELECTOR_BITS):
        raise ValueError("selector outside observed eight-entry table")
    return (
        0x81c00000 | SELECTOR_BITS[selector] | context_19c,
        field_2e7 & 0xfffffffc,
        word2_a | word2_b | 0x01000000,
        0x003fffff,
        (address_14e4 >> 4) | extra_98,
        (address_14e8 >> 4) | extra_9c,
    )


def build(params, folder):
    words = packet(**params)
    folder.mkdir(parents=True, exist_ok=False)
    (folder / "vdm-fragment.bin").write_bytes(struct.pack("<6I", *words))
    (folder / "record.json").write_text(json.dumps(dict(
        scope="offline partial fragment; inputs are raw emitter fields",
        inputs=params, words=[f"{v:08x}" for v in words]), indent=2) + "\n")
    return words


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("inputs", type=Path)
    parser.add_argument("new_folder", type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(build(json.loads(args.inputs.read_text()), args.new_folder)))
    except (ValueError, OSError) as error:
        parser.error(str(error))
