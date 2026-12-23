#!/usr/bin/env python3
import struct
import tempfile
import unittest
from pathlib import Path
from unittest import mock
from convert_textures_to_astc import (ASTC_MAGIC, PVR3_MAGIC, PVR_ASTC_6X6,
                                      convert_one, validate_pvr_data, wrap_astc_as_pvr)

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


    def test_removes_source_only_after_validated_conversion(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "texture.png"
            source.write_bytes(b"source-image")
            astc_header = ASTC_MAGIC + bytes((6, 6, 1))
            astc_header += (12).to_bytes(3, "little")
            astc_header += (12).to_bytes(3, "little")
            astc_header += (1).to_bytes(3, "little")
            astc_data = astc_header + bytes(64)

            def fake_encoder(args, **kwargs):
                Path(args[3]).write_bytes(astc_data)

            with mock.patch("convert_textures_to_astc.subprocess.run", side_effect=fake_encoder):
                result = convert_one(source, "fake-astcenc", "-fastest", False, True)

            output = Path(directory) / "texture.astc.pvr"
            self.assertFalse(source.exists())
            self.assertTrue(output.is_file())
            self.assertEqual(result["status"], "converted_original_removed")
            self.assertEqual(validate_pvr_data(output.read_bytes()), (12, 12))

    def test_preserves_source_when_encoder_fails(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "texture.png"
            source.write_bytes(b"source-image")
            with mock.patch("convert_textures_to_astc.subprocess.run",
                            side_effect=RuntimeError("encoder failure")):
                with self.assertRaises(RuntimeError):
                    convert_one(source, "fake-astcenc", "-fastest", False, True)
            self.assertTrue(source.is_file())
            self.assertFalse((Path(directory) / "texture.astc.pvr").exists())

    def test_rejects_wrong_footprint(self):
        header = ASTC_MAGIC + bytes((4, 4, 1))
        header += (6).to_bytes(3, "little") + (6).to_bytes(3, "little") + (1).to_bytes(3, "little")
        with self.assertRaises(ValueError):
            wrap_astc_as_pvr(header + bytes(16))

if __name__ == "__main__":
    unittest.main()
