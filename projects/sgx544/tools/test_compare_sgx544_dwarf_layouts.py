#!/usr/bin/env python3
"""Host tests for cross-module DWARF layout comparisons."""

from __future__ import annotations

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from compare_sgx544_dwarf_layouts import compare_maps


class CompareDwarfLayoutsTest(unittest.TestCase):
    def test_equal_structures_and_enums(self) -> None:
        left = {
            "source": "rev112.ko",
            "structures": {"_KICK_": [{"byte_size": 12}]},
            "enumerations": {"_CMD_": [{"values": [0, -1]}]},
        }
        right = {
            "source": "rev115.ko",
            "structures": {"_KICK_": [{"byte_size": 12}]},
            "enumerations": {"_CMD_": [{"values": [0, -1]}]},
        }
        result = compare_maps(left, right)
        self.assertTrue(result["all_match"])
        self.assertEqual(result["structures"]["_KICK_"], "match")
        self.assertEqual(result["enumerations"]["_CMD_"], "match")

    def test_layout_changes_are_reported(self) -> None:
        left = {"structures": {"_KICK_": [{"byte_size": 12}]}}
        right = {"structures": {"_KICK_": [{"byte_size": 16}]}}
        result = compare_maps(left, right)
        self.assertFalse(result["all_match"])
        self.assertEqual(result["structures"]["_KICK_"], "different")

    def test_missing_items_are_reported(self) -> None:
        left = {"enumerations": {"_CMD_": [{"values": [0]}]}}
        right = {"enumerations": {}}
        result = compare_maps(left, right)
        self.assertFalse(result["all_match"])
        self.assertEqual(result["enumerations"]["_CMD_"], "missing-right")


if __name__ == "__main__":
    unittest.main()
