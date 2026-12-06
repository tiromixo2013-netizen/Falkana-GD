import importlib.util
import tempfile
import unittest
from pathlib import Path

MODULE_PATH = Path(__file__).resolve().parents[1] / "audit_gles_shader_sources.py"
SPEC = importlib.util.spec_from_file_location("audit_gles_shader_sources", MODULE_PATH)
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC and SPEC.loader
SPEC.loader.exec_module(MODULE)


class ShaderSourceAuditTests(unittest.TestCase):
    def test_detects_legacy_vertex_shader_and_precision(self):
        source = """#version 100
precision highp float;
attribute vec4 a_position;
void main() { gl_Position = a_position; }
"""
        result = MODULE.analyze_source(source, "fixture.vsh")
        self.assertIsNotNone(result)
        self.assertEqual(result["stage_guess"], "vertex")
        self.assertEqual(result["version_directive"], "100")
        self.assertIn("precision highp float;", result["precision_qualifiers"])

    def test_detects_fragment_shader_and_extensions(self):
        source = """#extension GL_OES_standard_derivatives : enable
precision mediump float;
void main() { gl_FragColor = vec4(1.0); }
"""
        result = MODULE.analyze_source(source, "fixture.fsh")
        self.assertIsNotNone(result)
        self.assertEqual(result["stage_guess"], "fragment")
        self.assertEqual(result["dialect_guess"], "likely GLSL ES 1.00 (implicit version)")
        self.assertEqual(result["extension_directives"], ["GL_OES_standard_derivatives : enable"])

    def test_ignores_unrelated_text(self):
        self.assertIsNone(MODULE.analyze_source("Geometry Dash level object list", "plain.txt"))

    def test_scans_printable_shader_string_from_elf_like_blob(self):
        shader = b"#version 100\nprecision mediump float;\nvoid main(){gl_FragColor=vec4(1.0);}"
        blob = bytes((0x7f, 0x45, 0x4c, 0x46)) + bytes(24) + shader + bytes(1)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "libgame.so"
            path.write_bytes(blob)
            results = MODULE.scan_path(path, 1024 * 1024)
        self.assertEqual(len(results), 1)
        self.assertEqual(results[0]["stage_guess"], "fragment")
        self.assertEqual(results[0]["offset"], 28)


if __name__ == "__main__":
    unittest.main()
