# SPDX-License-Identifier: MIT
import unittest
from triangle_packet import packet, SELECTOR_BITS


class TriangleFragment(unittest.TestCase):
    def test_observed_words(self):
        self.assertEqual(packet(4,3,4099,0,0,8192,0,48,0),
                         (0x81c00003,4096,0x01000000,0x003fffff,0x200,3))

    def test_selector_table(self):
        for i,bits in enumerate(SELECTOR_BITS):
            self.assertEqual(packet(i,0,0,0,0,0,0,0,0)[0],
                             0x81c00000 | bits)

    def test_sourced_or_fields(self):
        self.assertEqual(packet(0,0,3,1,0x100,0x12345670,3,
                                0xfedcba90,0x100),
                         (0x81c00008,0,0x01000101,0x003fffff,
                          0x01234567,0x0fedcba9))

    def test_reject_unknown_ranges_and_types(self):
        for selector in (-1,8,0xffffffff,True):
            with self.assertRaises(ValueError):
                packet(selector,0,0,0,0,0,0,0,0)
        with self.assertRaises(ValueError):
            packet(0,0,0,0,0,0,0,0,-1)


if __name__ == "__main__":
    unittest.main()
