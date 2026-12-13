#!/usr/bin/env python3
"""Extract named 12-byte UniFlex input-descriptor records from ELF32 files.

The table address is an observed address recovered from the descriptor lookup
function. This tool labels only the raw words and referenced string; it does
not interpret UniFlex fields as hardware instructions.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import struct
import sys
from pathlib import Path
from typing import Any


class Elf32LE:
    def __init__(self, data: bytes):
        if len(data) < 52 or data[:4] != b"\x7fELF":
            raise ValueError("input is not a complete ELF file")
        if data[4] != 1 or data[5] != 1:
            raise ValueError("only ELF32 little-endian inputs are supported")
        self.data = data
        self.machine = struct.unpack_from("<H", data, 18)[0]
        shoff = struct.unpack_from("<I", data, 32)[0]
        shentsize, shnum, shstrndx = struct.unpack_from("<HHH", data, 46)
        if shentsize < 40 or shnum == 0 or shstrndx >= shnum:
            raise ValueError("invalid ELF32 section table metadata")
        if shoff + shentsize * shnum > len(data):
            raise ValueError("ELF32 section table extends beyond the file")

        headers = [
            struct.unpack_from("<IIIIIIIIII", data, shoff + i * shentsize)
            for i in range(shnum)
        ]
        names_header = headers[shstrndx]
        names = self._slice(names_header[4], names_header[5])
        self.sections: list[dict[str, Any]] = []
        for header in headers:
            name_offset = header[0]
            name = self._cstring_from(names, name_offset, len(names))
            section_type, flags, address, offset, size = (
                header[1], header[2], header[3], header[4], header[5]
            )
            if section_type != 8 and offset + size > len(data):
                raise ValueError(f"section {name!r} extends beyond the file")
            self.sections.append({
                "name": name,
                "type": section_type,
                "flags": flags,
                "address": address,
                "offset": offset,
                "size": size,
            })

    def _slice(self, offset: int, size: int) -> bytes:
        if offset < 0 or size < 0 or offset + size > len(self.data):
            raise ValueError("ELF section data extends beyond the file")
        return self.data[offset:offset + size]

    @staticmethod
    def _cstring_from(data: bytes, offset: int, limit: int) -> str:
        if offset < 0 or offset >= limit:
            return ""
        end = data.find(b"\0", offset, limit)
        if end < 0:
            raise ValueError("unterminated ELF section name/string")
        return data[offset:end].decode("ascii", errors="strict")

    def read_vaddr(self, address: int, size: int) -> tuple[bytes, str]:
        for section in self.sections:
            start = section["address"]
            end = start + section["size"]
            if (
                section["type"] == 1
                and section["flags"] & 0x2
                and start <= address
                and address + size <= end
            ):
                offset = section["offset"] + address - start
                return self._slice(offset, size), section["name"]
        raise ValueError(f"address range {address:#x}+{size:#x} is not in allocated PROGBITS")

    def read_cstring(self, address: int, max_length: int = 256) -> tuple[str, str]:
        for section in self.sections:
            start = section["address"]
            end = start + section["size"]
            if section["type"] != 1 or not section["flags"] & 0x2:
                continue
            if not start <= address < end:
                continue
            length = min(max_length, end - address)
            offset = section["offset"] + address - start
            raw = self._slice(offset, length)
            terminator = raw.find(b"\0")
            if terminator < 0:
                raise ValueError(f"string at {address:#x} has no NUL terminator")
            return raw[:terminator].decode("ascii", errors="strict"), section["name"]
        raise ValueError(f"string address {address:#x} is not in allocated PROGBITS")


def extract_descriptors(
    path: Path,
    table_vaddr: int,
    count: int = 142,
    stride: int = 12,
    name_word: int = 2,
    expected_sha256: str | None = None,
) -> dict[str, Any]:
    data = path.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if expected_sha256 and digest.lower() != expected_sha256.lower():
        raise ValueError(f"SHA-256 mismatch: expected {expected_sha256}, got {digest}")
    if count <= 0 or stride < 12 or name_word < 0 or name_word * 4 + 4 > stride:
        raise ValueError("invalid descriptor count, stride, or name-pointer word")

    elf = Elf32LE(data)
    table_bytes, table_section = elf.read_vaddr(table_vaddr, count * stride)
    rows = []
    for index in range(count):
        record = table_bytes[index * stride:(index + 1) * stride]
        words = list(struct.unpack_from("<III", record))
        pointer = struct.unpack_from("<I", record, name_word * 4)[0]
        name, name_section = elf.read_cstring(pointer)
        rows.append({
            "index": index,
            "words": words,
            "name_pointer": pointer,
            "name_section": name_section,
            "name": name,
        })
    return {
        "source": str(path),
        "sha256": digest,
        "elf_machine": elf.machine,
        "table_vaddr": table_vaddr,
        "table_section": table_section,
        "count": count,
        "stride": stride,
        "name_pointer_word": name_word,
        "records": rows,
    }


def _integer(value: str) -> int:
    return int(value, 0)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=Path, help="stripped ELF32 little-endian libusc")
    parser.add_argument("--table-vaddr", type=_integer, required=True)
    parser.add_argument("--count", type=int, default=142)
    parser.add_argument("--stride", type=int, default=12)
    parser.add_argument("--name-word", type=int, default=2)
    parser.add_argument("--expected-sha256")
    args = parser.parse_args(argv)
    try:
        result = extract_descriptors(
            args.elf, args.table_vaddr, args.count, args.stride,
            args.name_word, args.expected_sha256
        )
    except (OSError, ValueError, struct.error) as error:
        print(f"uniflex_input_descriptors: {error}", file=sys.stderr)
        return 1
    print(json.dumps(result, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
