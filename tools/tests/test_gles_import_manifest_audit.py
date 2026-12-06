#!/usr/bin/env python3
"""Audit the checked-in GD 2.2081 GLES import manifest for drift."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[2]
HEADER = ROOT / "EngineAdapter" / "Gd22081GlesImportManifest.h"
ENTRY = re.compile(r'\{"(gl[A-Za-z0-9]+)",\s*GlesImportGroup::([A-Za-z]+)\}')

class GlesImportManifestAudit(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.text = HEADER.read_text(encoding="utf-8")
        cls.entries = ENTRY.findall(cls.text)

    def test_exactly_84_unique_imports(self):
        names = [name for name, _ in self.entries]
        self.assertEqual(len(names), 84)
        self.assertEqual(len(names), len(set(names)))
        self.assertIn("static_assert(kGd22081GlesImports.size() == 84)", self.text)

    def test_only_known_groups_are_used(self):
        allowed = {
            "Buffer", "Texture", "ShaderProgram", "VertexInput", "Draw",
            "Framebuffer", "RasterState", "Uniform", "QueryReadback",
        }
        self.assertTrue(self.entries)
        self.assertTrue(all(group in allowed for _, group in self.entries))

    def test_every_entry_is_a_gl_import(self):
        self.assertTrue(all(name.startswith("gl") for name, _ in self.entries))

    def test_group_counts_match_audited_inventory(self):
        from collections import Counter
        counts = Counter(group for _, group in self.entries)
        self.assertEqual(counts, {
            "Buffer": 5, "Texture": 9, "ShaderProgram": 14,
            "VertexInput": 4, "Draw": 2, "Framebuffer": 10,
            "RasterState": 16, "Uniform": 17, "QueryReadback": 7,
        })

if __name__ == "__main__":
    unittest.main()
