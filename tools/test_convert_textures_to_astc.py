#!/usr/bin/env python3
import struct
import unittest
from convert_textures_to_astc import (ASTC_MAGIC, PVR3_MAGIC, PVR_ASTC_6X6,
                                      validate_pvr_data, wrap_astc_as_pvr)

class AstcPvrTests(unittest.TestCase):
    def test_wraps_astc_12x12_as_pvr_v3(self):
        header = ASTC_MAGIC + bytes((6, 6, 1))
        header += (12).to_bytes(3, "little") + (12).to_bytes(3, "little") + (1).to_bytes(3, "little")
        payload = bytes(range(64))
        pvr = wrap_astc_as_pvr(header + payload)
        self.assertEqual(len(pvr), 116)
        fields = struct.unpack("<IIQIIIIIIIII", pvr[:52])
        self.assertEqual(fields[0], PVR3_MAGIC)
        self.assertEqual(fields[2], PVR_ASTC_6X6)
        self.assertEqual(fields[3], 1)
        self.assertEqual(fields[5:8], (12, 12, 1))
        self.assertEqual(pvr[52:], payload)
        self.assertEqual(validate_pvr_data(pvr), (12, 12))
        with self.assertRaises(ValueError):
            validate_pvr_data(pvr[:-1])

    def test_rejects_wrong_footprint(self):
        header = ASTC_MAGIC + bytes((4, 4, 1))
        header += (6).to_bytes(3, "little") + (6).to_bytes(3, "little") + (1).to_bytes(3, "little")
        with self.assertRaises(ValueError):
            wrap_astc_as_pvr(header + bytes(16))

if __name__ == "__main__":
    unittest.main()
