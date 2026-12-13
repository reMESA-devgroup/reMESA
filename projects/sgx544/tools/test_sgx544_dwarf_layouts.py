#!/usr/bin/env python3
"""Host tests for the DWARF structure-layout text extractor."""

from __future__ import annotations

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from sgx544_dwarf_layouts import (
    parse_dwarf_enumerations,
    parse_dwarfdump,
    unique_layouts,
)


SAMPLE = """\
fixture: file format elf32-littlearm

0x00000080: DW_TAG_structure_type
              DW_AT_name ("_SAMPLE_")
              DW_AT_declaration (0x01)

0x00000100: DW_TAG_structure_type
              DW_AT_name ("_SAMPLE_")
              DW_AT_byte_size (0x0c)
              DW_AT_sibling (0x00000180)

0x00000110:   DW_TAG_member
                DW_AT_name ("first")
                DW_AT_type (0x00000001 "uint32_t")
                DW_AT_data_member_location (DW_OP_plus_uconst 0x0)

0x00000120:   DW_TAG_member
                DW_AT_name ("second")
                DW_AT_type (0x00000002 "uint32_t[2]")
                DW_AT_data_member_location (DW_OP_plus_uconst 0x4)

0x00000180: NULL

0x00000200: DW_TAG_structure_type
              DW_AT_name ("_SAMPLE_")
              DW_AT_byte_size (0x0c)
              DW_AT_sibling (0x00000280)

0x00000210:   DW_TAG_member
                DW_AT_name ("first")
                DW_AT_type (0x00000003 "uint32_t")
                DW_AT_data_member_location (DW_OP_plus_uconst 0x0)

0x00000220:   DW_TAG_member
                DW_AT_name ("second")
                DW_AT_type (0x00000004 "uint32_t[2]")
                DW_AT_data_member_location (DW_OP_plus_uconst 0x4)

0x00000280: NULL
"""

ENUM_SAMPLE = """\
0x00000300: DW_TAG_enumeration_type
              DW_AT_name (\"_COMMAND_\")
              DW_AT_byte_size (0x04)
              DW_AT_sibling (0x00000340)

0x00000310:   DW_TAG_enumerator
                DW_AT_name (\"COMMAND_DRAW\")
                DW_AT_const_value (0)

0x00000320:   DW_TAG_enumerator
                DW_AT_name (\"COMMAND_FORCE_I32\")
                DW_AT_const_value (-1)

0x00000340: NULL
"""


class DwarfLayoutsTest(unittest.TestCase):
    def test_structure_and_member_fields(self) -> None:
        structures = parse_dwarfdump(SAMPLE)
        self.assertEqual(len(structures), 2)
        first = structures[0]
        self.assertEqual(first["name"], "_SAMPLE_")
        self.assertEqual(first["byte_size"], 12)
        self.assertEqual(
            first["members"],
            [
                {"name": "first", "type": "uint32_t", "offset": 0},
                {"name": "second", "type": "uint32_t[2]", "offset": 4},
            ],
        )

    def test_forward_declaration_is_not_reported_as_layout(self) -> None:
        structures = parse_dwarfdump(SAMPLE)
        self.assertTrue(all(item.get("byte_size") is not None for item in structures))

    def test_duplicate_compile_unit_layouts_are_collapsed(self) -> None:
        self.assertEqual(len(unique_layouts(parse_dwarfdump(SAMPLE))), 1)

    def test_different_type_spellings_are_retained(self) -> None:
        alternate = SAMPLE.replace("uint32_t", "unsigned int")
        structures = parse_dwarfdump(SAMPLE + alternate)
        self.assertEqual(len(unique_layouts(structures)), 2)

    def test_unresolved_member_location_is_kept_unknown(self) -> None:
        sample = SAMPLE.replace(
            "DW_AT_data_member_location (DW_OP_plus_uconst 0x4)",
            "DW_AT_data_member_location (DW_OP_fbreg -8)",
            1,
        )
        structures = parse_dwarfdump(sample)
        self.assertIsNone(structures[0]["members"][1]["offset"])

    def test_enumeration_names_and_signed_values(self) -> None:
        enums = parse_dwarf_enumerations(ENUM_SAMPLE)
        self.assertEqual(
            enums,
            [
                {
                    "name": "_COMMAND_",
                    "byte_size": 4,
                    "enumerators": [
                        {"name": "COMMAND_DRAW", "value": 0},
                        {"name": "COMMAND_FORCE_I32", "value": -1},
                    ],
                }
            ],
        )

    def test_duplicate_enumeration_copies_collapse(self) -> None:
        self.assertEqual(
            len(unique_layouts(parse_dwarf_enumerations(ENUM_SAMPLE * 2))), 1
        )


if __name__ == "__main__":
    unittest.main()
