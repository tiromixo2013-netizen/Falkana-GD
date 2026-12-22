#!/usr/bin/env python3
"""Audit GLES imports and relocations in an ELF shared library."""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path


def readelf(*args: str, elf: Path) -> str:
    result = subprocess.run(["readelf", *args, str(elf)], text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if result.returncode:
        raise RuntimeError(result.stderr.strip() or f"readelf failed: {args}")
    return result.stdout


def is_gles_symbol(name: str) -> bool:
    return ((name.startswith("gl") and len(name) > 2 and name[2].isupper()) or
            (name.startswith("egl") and len(name) > 3 and name[3].isupper()))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf", required=True, type=Path)
    parser.add_argument("--expect-gles-count", type=int)
    parser.add_argument("--expect-jump-slot", type=int)
    parser.add_argument("--expect-glob-dat", type=int)
    parser.add_argument("--require-no-gles", action="store_true")
    args = parser.parse_args()

    if not args.elf.is_file():
        parser.error(f"ELF not found: {args.elf}")

    symbols = readelf("--dyn-syms", "-W", elf=args.elf)
    imports: set[str] = set()
    for line in symbols.splitlines():
        fields = line.split()
        if len(fields) < 8 or fields[6] != "UND":
            continue
        name = fields[7].split("@", 1)[0]
        if is_gles_symbol(name):
            imports.add(name)

    relocations = readelf("-rW", elf=args.elf)
    relocation_types: Counter[str] = Counter()
    relocated_symbols: set[str] = set()
    for line in relocations.splitlines():
        match = re.match(
            r"\s*[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+(R_AARCH64_[A-Z0-9_]+)"
            r"\s+[0-9a-fA-F]+\s+(\S+)", line)
        if not match:
            continue
        kind, symbol = match.groups()
        symbol = symbol.split("@", 1)[0]
        if is_gles_symbol(symbol):
            relocation_types[kind] += 1
            relocated_symbols.add(symbol)

    dynamic = readelf("-dW", elf=args.elf)
    needed = re.findall(r"Shared library: \[(.*?)\]", dynamic)
    gles_needed = [name for name in needed
                   if name in {"libGLESv1_CM.so", "libGLESv2.so", "libGLESv3.so", "libEGL.so"}]

    print(f"ELF: {args.elf}")
    print(f"Undefined GL/EGL imports: {len(imports)}")
    print(f"GL/EGL relocation symbols: {len(relocated_symbols)}")
    print(f"GL/EGL relocation entries: {sum(relocation_types.values())}")
    for kind, count in sorted(relocation_types.items()):
        print(f"{kind}: {count}")
    print(f"GL/EGL DT_NEEDED: {', '.join(gles_needed) if gles_needed else 'none'}")

    missing_relocations = sorted(imports - relocated_symbols)
    extra_relocations = sorted(relocated_symbols - imports)
    # In Vulkan-only mode the library deliberately exports GLES ABI
    # thunks for the compatibility boundary. Their internal AArch64
    # GLOB_DAT relocations are references to definitions in this same ELF,
    # not imports from libGLES/libEGL. Only undefined dynamic imports and
    # DT_NEEDED dependencies violate the Vulkan-only boundary.
    if not args.require_no_gles:
        if missing_relocations:
            print("Imports without relocations:", ", ".join(missing_relocations), file=sys.stderr)
            return 2
        if extra_relocations:
            print("Relocations without undefined imports:", ", ".join(extra_relocations), file=sys.stderr)
            return 2
    if args.expect_gles_count is not None and len(imports) != args.expect_gles_count:
        print(f"Expected {args.expect_gles_count} imports, found {len(imports)}", file=sys.stderr)
        return 3
    if args.expect_jump_slot is not None and relocation_types["R_AARCH64_JUMP_SLOT"] != args.expect_jump_slot:
        print("Unexpected JUMP_SLOT count", file=sys.stderr)
        return 3
    if args.expect_glob_dat is not None and relocation_types["R_AARCH64_GLOB_DAT"] != args.expect_glob_dat:
        print("Unexpected GLOB_DAT count", file=sys.stderr)
        return 3
    if args.require_no_gles and (imports or gles_needed):
        print("Vulkan-only ELF still imports or depends on GLES/EGL", file=sys.stderr)
        return 4
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
