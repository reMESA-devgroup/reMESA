#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-2.1-or-later
"""Decode MiniM streams and compact 32-bit Meta GP words into MiniM.

MiniM descriptor data is derived from img-meta/qemu's public `minim.h` table.
The decoder is an independent Python implementation of that table's mapping;
it does not copy firmware code or routines. Decoder behavior is adapted from
the public QEMU Meta implementation. Copyright (c) 2010 Imagination
Technologies; see data/QEMU-COPYING.LIB.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import struct
import sys
from dataclasses import dataclass
from pathlib import Path


TABLE_PATH = Path(__file__).with_name("data") / "minim-table-qemu-meta-v1.3.1.json"
U32 = 0xFFFFFFFF


@dataclass
class Descriptor:
    prefix: int
    core_mask: int
    se_msb: int
    se_bits: int
    se_bit: int
    core_val: int
    enc_core: int
    ext_mask: int
    ext_val: int
    enc_ext: int
    copy_bits: int
    copy_src: int
    copy_dst: int
    dec_mask_core: int = 0
    dec_val_core: int = 0
    dec_mask_ext: int = 0
    dec_val_ext: int = 0xFFFF
    dec_mask_long: int = 0
    dec_val_long: int = 0xFFFF


def _popcount(v: int) -> int:
    return v.bit_count()


def _table() -> tuple[list[Descriptor], dict[str, object]]:
    record = json.loads(TABLE_PATH.read_text(encoding="utf-8"))
    descs = [Descriptor(*row) for row in record["descriptors"]]
    for d in descs:
        match_mask = 0xFFFF
        match_val = 0
        mask_mask = d.core_mask & d.enc_core
        val_mask = d.core_val & mask_mask
        if not d.core_mask:
            mask_mask = d.ext_mask & d.enc_core
            val_mask = d.ext_val & mask_mask
        elif d.se_bit > 0:
            mask_mask &= ~(1 << d.se_bit)

        enc_mask = d.enc_core
        while enc_mask:
            if enc_mask & 0x80000000:
                match_mask = ((match_mask << 1) | ((mask_mask >> 31) & 1)) & 0xFFFF
                match_val = ((match_val << 1) | ((val_mask >> 31) & 1)) & 0xFFFF
            enc_mask = (enc_mask << 1) & U32
            mask_mask = (mask_mask << 1) & U32
            val_mask = (val_mask << 1) & U32
        match_val |= d.prefix
        d.dec_mask_core, d.dec_val_core = match_mask, match_val & 0xFFFF

        match_mask = match_val = 0
        mask_mask = d.ext_mask & d.enc_ext
        val_mask = d.ext_val & mask_mask
        enc_mask = d.enc_ext
        while enc_mask:
            if enc_mask & 0x80000000:
                match_mask = ((match_mask << 1) | ((mask_mask >> 31) & 1)) & 0xFFFF
                match_val = ((match_val << 1) | ((val_mask >> 31) & 1)) & 0xFFFF
            enc_mask = (enc_mask << 1) & U32
            mask_mask = (mask_mask << 1) & U32
            val_mask = (val_mask << 1) & U32
        d.dec_mask_ext = d.dec_mask_long = 0
        d.dec_val_ext = d.dec_val_long = 0xFFFF
        if d.enc_core == 0x00003FFF:
            d.dec_mask_long = (match_mask | 0xF000) & 0xFFFF
            d.dec_val_long = (match_val | 0xB000) & 0xFFFF
        elif d.ext_mask:
            d.dec_mask_ext = (match_mask | 0xC000) & 0xFFFF
            d.dec_val_ext = (match_val | 0xC000) & 0xFFFF
    return descs, record


try:
    DESCRIPTORS, TABLE_META = _table()
except FileNotFoundError:
    if __name__ == "__main__" and not ({"-h", "--help"} & set(sys.argv)):
        sys.exit("MiniM descriptor cache missing; run import_qemu_table.py first.")
    if __name__ != "__main__":
        raise
    DESCRIPTORS, TABLE_META = [], {}


def minim_size(first_halfword: int) -> int:
    if (first_halfword & 0xF000) == 0xB000:
        return 2
    if (first_halfword & 0xC000) == 0xC000:
        return 2
    return 1


def decode_one(words: list[int], offset: int = 0) -> tuple[int, int]:
    if offset >= len(words):
        raise ValueError("MiniM offset is past end of stream")
    first = words[offset]
    size = minim_size(first)
    if size > len(words) - offset:
        raise ValueError(f"truncated MiniM instruction at halfword {offset}")
    core = first
    ext = long_word = 0
    if size == 2:
        second = words[offset + 1]
        if (first & 0xF000) == 0xB000:
            long_word, core = first, second
        elif (first & 0xC000) == 0xC000:
            ext, core = first, second
        else:
            raise ValueError(f"invalid 32-bit MiniM prefix 0x{first:04x}")

    chosen: Descriptor | None = None
    for d in DESCRIPTORS:
        if (d.dec_mask_core & core) != d.dec_val_core:
            continue
        if size == 1:
            chosen = d
            break
        if (d.dec_mask_ext & ext) == d.dec_val_ext:
            ext &= ~0xC000
            chosen = d
            break
        if (d.dec_mask_long & long_word) == d.dec_val_long:
            ext = long_word & ~0xF000
            chosen = d
            break
    if chosen is None:
        raise ValueError(f"unmatched MiniM encoding 0x{first:04x} at halfword {offset}")

    d = chosen
    if size == 1:
        ret = d.core_mask & d.core_val & ~d.enc_core
        ext = 0
    else:
        ret = d.ext_mask & d.ext_val & ~(d.enc_core | d.enc_ext)
    enc_core, enc_ext = d.enc_core, d.enc_ext
    bit = 0
    enc = enc_core | enc_ext
    while enc:
        if enc_core & 1:
            ret |= (core & 1) << bit
            core >>= 1
        elif enc_ext & 1:
            ret |= (ext & 1) << bit
            ext >>= 1
        enc >>= 1
        enc_core >>= 1
        enc_ext >>= 1
        bit += 1
    ret &= U32

    if size == 1 and d.se_bits:
        se_mask = (1 << d.se_bits) - 1
        se_flag = U32 if d.se_bit < 0 else ret & (1 << d.se_bit)
        se_lower = ret & (1 << (d.se_msb - d.se_bits))
        if se_flag and se_lower:
            ret |= (se_mask << ((d.se_msb - d.se_bits) + 1)) & U32
            if se_flag != U32:
                ret |= se_flag
    if d.copy_bits:
        copied = (ret >> d.copy_src) & ((1 << d.copy_bits) - 1)
        ret |= copied << d.copy_dst
    return ret & U32, size


def decode(data: bytes, *, allow_unmatched: bool = False) -> tuple[bytes, list[dict[str, object]]]:
    if len(data) % 2:
        raise ValueError("MiniM input must have an even byte length")
    words = list(struct.unpack("<" + "H" * (len(data) // 2), data))
    out = bytearray()
    mapping: list[dict[str, object]] = []
    pos = 0
    while pos < len(words):
        size = minim_size(words[pos])
        try:
            gp_word, size = decode_one(words, pos)
            status = "decoded"
        except ValueError as exc:
            if not allow_unmatched:
                raise
            gp_word, status = U32, str(exc)
        out += struct.pack("<I", gp_word)
        mapping.append({
            "expanded_index": len(mapping),
            "compressed_offset": pos * 2,
            "halfwords": size,
            "status": status,
            "expanded_word": f"0x{gp_word:08x}",
        })
        pos += size
    return bytes(out), mapping


def encode_one(gp_word: int) -> tuple[int, ...]:
    """Find a MiniM encoding that the table expands back to gp_word."""
    gp_word &= U32
    for d in DESCRIPTORS:
        core_bits = _popcount(d.enc_core)
        ext_bits = _popcount(d.enc_ext)
        core = d.dec_val_core & ~((1 << core_bits) - 1)
        ext = 0
        long_word = 0
        if d.dec_val_ext != 0xFFFF:
            ext = d.dec_val_ext & ~((1 << ext_bits) - 1)
        if d.dec_val_long != 0xFFFF:
            long_word = d.dec_val_long & ~((1 << ext_bits) - 1)

        ci = ei = 0
        for bit in range(32):
            if (d.enc_core >> bit) & 1:
                core |= ((gp_word >> bit) & 1) << ci
                ci += 1
            if (d.enc_ext >> bit) & 1:
                ext |= ((gp_word >> bit) & 1) << ei
                long_word |= ((gp_word >> bit) & 1) << ei
                ei += 1

        candidates: list[tuple[int, ...]] = [(core & 0xFFFF,)]
        if d.dec_val_ext != 0xFFFF:
            candidates.append((ext & 0xFFFF, core & 0xFFFF))
        if d.dec_val_long != 0xFFFF:
            candidates.append((long_word & 0xFFFF, core & 0xFFFF))
        for candidate in candidates:
            try:
                decoded, used = decode_one(list(candidate))
            except ValueError:
                continue
            if used == len(candidate) and decoded == gp_word:
                return candidate
    raise ValueError(f"no MiniM encoding for Meta GP word 0x{gp_word:08x}")


def compact(gp_data: bytes) -> tuple[bytes, list[dict[str, object]]]:
    if len(gp_data) % 4:
        raise ValueError("Meta GP input must contain complete 32-bit instructions")
    out = bytearray()
    mapping: list[dict[str, object]] = []
    for gp_offset in range(0, len(gp_data), 4):
        word = struct.unpack_from("<I", gp_data, gp_offset)[0]
        encoded = encode_one(word)
        minim_offset = len(out)
        out += struct.pack("<" + "H" * len(encoded), *encoded)
        mapping.append({
            "gp_offset": gp_offset,
            "gp_word": f"0x{word:08x}",
            "minim_offset": minim_offset,
            "halfwords": len(encoded),
            "minim_words": [f"0x{x:04x}" for x in encoded],
        })
    if len(out) % 4:
        out += b"\x00\x00"
    return bytes(out), mapping


def _write_map(path: Path, rows: list[dict[str, object]]) -> None:
    path.write_text(json.dumps(rows, indent=2) + "\n", encoding="utf-8")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    unpack = sub.add_parser("unpack", help="expand MiniM halfwords to Meta GP words")
    unpack.add_argument("input", type=Path)
    unpack.add_argument("output", type=Path)
    unpack.add_argument("--map", type=Path)
    unpack.add_argument("--allow-unmatched", action="store_true")
    pack = sub.add_parser("pack-gp", help="compact Meta GP words into MiniM")
    pack.add_argument("input", type=Path)
    pack.add_argument("output", type=Path)
    pack.add_argument("--map", type=Path)
    args = parser.parse_args(argv)
    try:
        data = args.input.read_bytes()
        if args.command == "unpack":
            output, rows = decode(data, allow_unmatched=args.allow_unmatched)
        else:
            output, rows = compact(data)
        args.output.write_bytes(output)
        if args.map:
            _write_map(args.map, rows)
        print(f"input_bytes={len(data)} output_bytes={len(output)} records={len(rows)}")
    except (OSError, ValueError, struct.error) as exc:
        print(f"metag_minim: {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
