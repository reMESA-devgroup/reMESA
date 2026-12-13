#!/usr/bin/env python3
"""Host tests for hash-gated UniFlex descriptor extraction."""

from __future__ import annotations

import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from uniflex_input_descriptors import extract_descriptors


def make_elf32_fixture() -> bytes:
    section_names = b"\0.data.rel.ro.local\0.rodata\0.shstrtab\0"
    data_name = section_names.index(b".data.rel.ro.local")
    rodata_name = section_names.index(b".rodata")
    names_name = section_names.index(b".shstrtab")
    file_bytes = bytearray(0x2A0)
    file_bytes[:4] = b"\x7fELF"
    file_bytes[4:7] = bytes((1, 1, 1))
    struct.pack_into(
        "<HHIIIIIHHHHHH", file_bytes, 16,
        3, 40, 1, 0, 0, 0x200, 0, 52, 0, 0, 40, 4, 3
    )
    struct.pack_into("<III", file_bytes, 0x100, 1, 2, 0x2000)
    struct.pack_into("<III", file_bytes, 0x10C, 0, 1, 0x2004)
    file_bytes[0x120:0x128] = b"ADD\0SUB\0"
    file_bytes[0x130:0x130 + len(section_names)] = section_names

    headers = [
        (0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
        (data_name, 1, 3, 0x1000, 0x100, 24, 0, 0, 4, 0),
        (rodata_name, 1, 2, 0x2000, 0x120, 8, 0, 0, 1, 0),
        (names_name, 3, 0, 0, 0x130, len(section_names), 0, 0, 1, 0),
    ]
    for index, header in enumerate(headers):
        struct.pack_into("<IIIIIIIIII", file_bytes, 0x200 + index * 40, *header)
    return bytes(file_bytes)


class UniflexInputDescriptorsTest(unittest.TestCase):
    def test_reads_raw_words_and_referenced_names(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "fixture.so"
            payload = make_elf32_fixture()
            path.write_bytes(payload)
            result = extract_descriptors(path, 0x1000, count=2)

        self.assertEqual(result["elf_machine"], 40)
        self.assertEqual(result["table_section"], ".data.rel.ro.local")
        self.assertEqual(result["records"][0]["words"], [1, 2, 0x2000])
        self.assertEqual(result["records"][0]["name"], "ADD")
        self.assertEqual(result["records"][1]["words"], [0, 1, 0x2004])
        self.assertEqual(result["records"][1]["name"], "SUB")

    def test_hash_gate_rejects_unexpected_binary(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "fixture.so"
            path.write_bytes(make_elf32_fixture())
            with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
                extract_descriptors(path, 0x1000, count=2, expected_sha256="0" * 64)

    def test_rejects_table_outside_allocated_sections(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "fixture.so"
            path.write_bytes(make_elf32_fixture())
            with self.assertRaisesRegex(ValueError, "not in allocated PROGBITS"):
                extract_descriptors(path, 0x3000, count=2)

    def test_rejects_non_elf32_little_endian(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "fixture.so"
            payload = bytearray(make_elf32_fixture())
            payload[4] = 2
            path.write_bytes(payload)
            with self.assertRaisesRegex(ValueError, "ELF32 little-endian"):
                extract_descriptors(path, 0x1000, count=2)


if __name__ == "__main__":
    unittest.main()
