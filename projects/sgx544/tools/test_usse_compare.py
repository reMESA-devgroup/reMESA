# SPDX-License-Identifier: MIT
import struct
import unittest
from usse_compare import diff, fields, streams


class Compare(unittest.TestCase):
    def test_gxp(self):
        data = bytearray(172)
        data[:4] = b'GXP\0'
        struct.pack_into('<I', data, 8, len(data))
        struct.pack_into('<4I',data,60,1,156-64,1,164-72)
        self.assertEqual(streams(data,False),dict(primary=(156,bytes(8)),secondary=(164,bytes(8))))
        with self.assertRaises(ValueError):
            streams(data[:-1],False)
        struct.pack_into('<I',data,68,2)
        with self.assertRaises(ValueError):
            streams(data,False)
        with self.assertRaises(ValueError):
            streams(bytes(9),True)

    def test_move(self):
        def row(w):
            return {'primary/1':dict(word=f'{w:016x}',fields=fields(w,'vita'))}
        a = 0x38800d2183080080
        self.assertEqual(fields(a,'vita')['mask'],3)
        self.assertEqual(list(diff(row(a),row(a ^ (1<<44)))),
                         [dict(slot='primary/1',xor='0000100000000000',
                               changes={'repeat_count_raw':[0,1]})])

    def test_profiles(self):
        self.assertEqual(fields(0x18b18f80cf411100,'vita')['family'],'VMAD')
        self.assertEqual(fields(0,'vita')['family'],'VMAD2')
        self.assertNotIn('dst_ext',fields(0,'vita'))
        self.assertEqual(fields(1<<51,'p5200-mad')['dst_ext'],1)
        self.assertEqual(fields(28<<59,'vita')['family'],'SMP')
        self.assertEqual(fields(31<<59,'vita')['family'],'unknown')

if __name__ == '__main__':
    unittest.main()
