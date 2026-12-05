#!/usr/bin/env python3
"""Inspect an Android ELF shared library's runtime ABI without loading it.

Usage:
  python3 tools/inspect_android_elf_abi.py path/to/libcocos2dcpp.so
  python3 tools/inspect_android_elf_abi.py --readelf llvm-readelf path/to/lib.so

The report is an inventory, not proof that a replacement runtime is ABI-compatible.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path


def run_readelf(readelf: str, *args: str) -> str:
    result = subprocess.run(
        [readelf, *args],
        check=True,
        capture_output=True,
        text=True,
        errors="replace",
    )
    return result.stdout


def parse_header(text: str) -> dict[str, str]:
    fields: dict[str, str] = {}
    for label in ("Class", "Data", "OS/ABI", "ABI Version", "Machine", "Type"):
        match = re.search(rf"^\s*{re.escape(label)}:\s*(.+?)\s*$", text, re.MULTILINE)
        if match:
            fields[label.lower().replace("/", "_").replace(" ", "_")] = match.group(1)
    return fields


def parse_dynamic(text: str) -> dict[str, object]:
    needed = re.findall(r"\(NEEDED\).*?Shared library: \[(.*?)\]", text)
    soname_match = re.search(r"\(SONAME\).*?Library soname: \[(.*?)\]", text)
    return {"needed": needed, "soname": soname_match.group(1) if soname_match else None}


def parse_symbols(text: str) -> tuple[list[str], list[str]]:
    undefined: set[str] = set()
    defined: set[str] = set()
    for line in text.splitlines():
        # readelf --dyn-syms --wide: Num Value Size Type Bind Vis Ndx Name
        match = re.match(
            r"^\s*\d+:\s+\S+\s+\d+\s+\S+\s+\S+\s+\S+\s+(\S+)\s+(.+?)\s*$",
            line,
        )
        if not match:
            continue
        section, raw_name = match.groups()
        name = raw_name.split()[0]
        if not name or name == "0":
            continue
        (undefined if section == "UND" else defined).add(name)
    return sorted(undefined), sorted(defined)


def classify(symbols: list[str]) -> dict[str, list[str]]:
    groups = {
        "cocos_or_axmol": [],
        "jni": [],
        "egl": [],
        "gles": [],
        "vulkan": [],
        "cxx_runtime": [],
    }
    for symbol in symbols:
        base = symbol.split("@", 1)[0]
        if "cocos" in base.lower() or base.startswith("_ZN2ax"):
            groups["cocos_or_axmol"].append(symbol)
        if base.startswith("JNI_") or "Java_" in base:
            groups["jni"].append(symbol)
        if base.startswith("egl"):
            groups["egl"].append(symbol)
        if base.startswith("gl") or base.startswith("glX"):
            groups["gles"].append(symbol)
        if base.startswith("vk"):
            groups["vulkan"].append(symbol)
        if base.startswith("_Z") or base.startswith("__cxa") or base.startswith("_Unwind"):
            groups["cxx_runtime"].append(symbol)
    return groups


def inspect(path: Path, readelf: str) -> dict[str, object]:
    header = run_readelf(readelf, "-h", str(path))
    dynamic = run_readelf(readelf, "-d", str(path))
    symbols_text = run_readelf(readelf, "--dyn-syms", "--wide", str(path))
    undefined, defined = parse_symbols(symbols_text)
    return {
        "file": str(path),
        "elf": parse_header(header),
        "dynamic": parse_dynamic(dynamic),
        "undefined_dynamic_symbols": undefined,
        "defined_dynamic_symbols": defined,
        "undefined_symbol_groups": classify(undefined),
        "defined_symbol_groups": classify(defined),
        "limitations": [
            "Does not recover C++ object layouts, vtables, calling semantics, or ownership rules.",
            "Does not prove that a symbol implementation is behaviorally compatible.",
            "Inspect every DT_NEEDED dependency recursively for a complete runtime closure.",
        ],
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--readelf", default=None, help="readelf or llvm-readelf executable")
    parser.add_argument("library", type=Path, help="Android ELF shared library (.so)")
    args = parser.parse_args()

    readelf = args.readelf or shutil.which("llvm-readelf") or shutil.which("readelf")
    if not readelf:
        parser.error("Neither llvm-readelf nor readelf was found; pass --readelf.")
    if not args.library.is_file():
        parser.error(f"Input file does not exist: {args.library}")

    try:
        report = inspect(args.library, readelf)
    except subprocess.CalledProcessError as exc:
        print(exc.stderr or str(exc), file=sys.stderr)
        return exc.returncode or 1
    print(json.dumps(report, indent=2, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
