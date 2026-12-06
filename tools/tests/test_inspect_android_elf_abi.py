import importlib.util
import unittest
from pathlib import Path

MODULE_PATH = Path(__file__).resolve().parents[1] / "inspect_android_elf_abi.py"
SPEC = importlib.util.spec_from_file_location("inspect_android_elf_abi", MODULE_PATH)
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC and SPEC.loader
SPEC.loader.exec_module(MODULE)


class ElfAbiParserTests(unittest.TestCase):
    def test_header_fields(self):
        header = """  Class: ELF64
  Data: 2's complement, little endian
  OS/ABI: UNIX - System V
  ABI Version: 0
  Machine: AArch64
  Type: DYN (Shared object file)
"""
        parsed = MODULE.parse_header(header)
        self.assertEqual(parsed["class"], "ELF64")
        self.assertEqual(parsed["machine"], "AArch64")
        self.assertEqual(parsed["os_abi"], "UNIX - System V")

    def test_dynamic_dependencies(self):
        dynamic = """ 0x0000000000000001 (NEEDED) Shared library: [liblog.so]
 0x000000000000000e (SONAME) Library soname: [libgame.so]
"""
        parsed = MODULE.parse_dynamic(dynamic)
        self.assertEqual(parsed["needed"], ["liblog.so"])
        self.assertEqual(parsed["soname"], "libgame.so")

    def test_symbol_split_and_classification(self):
        symbols = """Symbol table '.dynsym' contains 3 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     1: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND glBindTexture
     2: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND eglSwapBuffers
     3: 0000000000010000    16 FUNC    GLOBAL DEFAULT   12 _ZN7cocos2d4Node6updateEf
"""
        undefined, defined = MODULE.parse_symbols(symbols)
        self.assertEqual(undefined, ["eglSwapBuffers", "glBindTexture"])
        self.assertEqual(defined, ["_ZN7cocos2d4Node6updateEf"])
        groups = MODULE.classify(undefined)
        self.assertEqual(groups["egl"], ["eglSwapBuffers"])
        self.assertEqual(groups["gles"], ["glBindTexture"])
        self.assertEqual(MODULE.classify(defined)["cocos_or_axmol"], ["_ZN7cocos2d4Node6updateEf"])


if __name__ == "__main__":
    unittest.main()
