# SPDX-License-Identifier: LGPL-2.1-or-later
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import metag_minim as m
from import_qemu_table import derive


class MiniMTest(unittest.TestCase):
    def test_untrusted_table(self):
        with self.assertRaisesRegex(ValueError, "SHA-256"):
            derive(b"minim_table[] = {};")

    def test_short_long_and_extended(self):
        # Synthetic halfwords; no firmware bytes or listings are fixtures.
        vectors = [(0x0002, 0x00000200), (0x1000, 0x10000000),
                   (0xB0001234, 0xAC001234), (0xC0001234, 0x1020C400)]
        for packed, expected in vectors:
            with self.subTest(packed=hex(packed)):
                words = [packed] if packed < 65536 else [packed >> 16, packed & 65535]
                self.assertEqual(m.decode_one(words), (expected, len(words)))
                encoded = m.encode_one(expected)
                self.assertEqual(m.decode_one(list(encoded)), (expected, len(encoded)))

    def test_mixed_stream_map(self):
        data = struct.pack("<6H", 0x0002, 0xB000, 0x1234, 0xC000, 0x1234, 0x1000)
        expanded, rows = m.decode(data)
        self.assertEqual(expanded, struct.pack("<4I", 0x200, 0xAC001234,
                                               0x1020C400, 0x10000000))
        self.assertEqual([row["compressed_offset"] for row in rows], [0, 2, 6, 10])
        self.assertEqual([row["halfwords"] for row in rows], [1, 2, 2, 1])

    def test_malformed_and_unknown(self):
        for data, message in [(b"\0", "even"), (b"\0\xb0", "truncated"),
                              (b"\0\xc0", "truncated"),
                              (b"\0\xb0\xff\xff", "unmatched")]:
            with self.subTest(data=data):
                with self.assertRaisesRegex(ValueError, message):
                    m.decode(data)
        result, rows = m.decode(b"\0\xb0\xff\xff", allow_unmatched=True)
        self.assertEqual(result, b"\xff" * 4)
        self.assertIn("unmatched", rows[0]["status"])

    def test_cli_strict_error_leaves_no_output(self):
        with tempfile.TemporaryDirectory() as tmp:
            target = Path(tmp) / "out.bin"
            source = Path(tmp) / "in.bin"
            source.write_bytes(b"\0\xb0")
            call = subprocess.run([sys.executable, m.__file__, "unpack", str(source),
                                  str(target)], capture_output=True, text=True)
            self.assertEqual(call.returncode, 2)
            self.assertIn("truncated", call.stderr)
            self.assertFalse(target.exists())


if __name__ == "__main__":
    unittest.main()
