#!/usr/bin/env python3
"""Heuristically locate embedded GLSL ES shader sources in a game ELF or asset tree.

This is an evidence-gathering tool only. It does not compile, translate, or
prove that every runtime-generated shader has been recovered.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path
from typing import Iterable

TEXT_SHADER_SUFFIXES = {
    ".glsl", ".vert", ".frag", ".vs", ".fs", ".vsh", ".fsh", ".shader"
}
BINARY_SUFFIXES = {".so", ".bin", ".dat", ".pak", ".obb"}
PRINTABLE_RUN = re.compile(rb"[\x09\x0a\x0d\x20-\x7e]{12,}")
VERSION_RE = re.compile(r"^\s*#\s*version\s+([^\r\n]+)", re.MULTILINE)
EXTENSION_RE = re.compile(r"^\s*#\s*extension\s+([^\r\n]+)", re.MULTILINE)

MARKERS = (
    "void main", "gl_Position", "gl_FragColor", "gl_FragData",
    "attribute ", "varying ", "uniform ", "precision ",
    "layout(", "texture2D(", "texture(", "sampler2D",
)


def analyze_source(source: str, origin: str, offset: int | None = None) -> dict[str, object] | None:
    normalized = source.replace(chr(0), "")
    markers = [marker for marker in MARKERS if marker in normalized]
    has_main = "void main" in normalized
    has_stage_builtin = any(x in normalized for x in ("gl_Position", "gl_FragColor", "gl_FragData"))
    if not (has_main or (len(markers) >= 3 and has_stage_builtin)):
        return None

    version_match = VERSION_RE.search(normalized)
    version = version_match.group(1).strip() if version_match else None
    if "gl_Position" in normalized:
        stage = "vertex"
    elif any(x in normalized for x in ("gl_FragColor", "gl_FragData", "layout(location")):
        stage = "fragment"
    else:
        stage = "unknown"

    if version:
        dialect = "GLSL ES " + version if "es" in version.lower() or version.strip() == "100" else "GLSL version " + version
    elif "attribute " in normalized or "varying " in normalized or "gl_FragColor" in normalized:
        dialect = "likely GLSL ES 1.00 (implicit version)"
    else:
        dialect = "version not identified"

    return {
        "origin": origin,
        "offset": offset,
        "stage_guess": stage,
        "version_directive": version,
        "dialect_guess": dialect,
         "precision_qualifiers": sorted(set(re.findall(r"\bprecision\s+(?:lowp|mediump|highp)\s+\w+\s*;", normalized))),
        "extension_directives": EXTENSION_RE.findall(normalized),
        "markers": markers,
        "source": normalized[:65536],
    }


def scan_binary(data: bytes, origin: str) -> list[dict[str, object]]:
    found: list[dict[str, object]] = []
    for match in PRINTABLE_RUN.finditer(data):
        source = match.group().decode("ascii", errors="replace")
        candidate = analyze_source(source, origin, match.start())
        if candidate is not None:
            found.append(candidate)
    return found


def scan_path(path: Path, max_file_bytes: int) -> list[dict[str, object]]:
    files: Iterable[Path] = sorted(p for p in path.rglob("*") if p.is_file()) if path.is_dir() else [path]
    results: list[dict[str, object]] = []
    for file_path in files:
        try:
            size = file_path.stat().st_size
            if size > max_file_bytes:
                continue
            data = file_path.read_bytes()
        except OSError as exc:
            print(f"warning: cannot read {file_path}: {exc}", file=sys.stderr)
            continue

        if file_path.suffix.lower() in TEXT_SHADER_SUFFIXES:
            candidate = analyze_source(data.decode("utf-8", errors="replace"), str(file_path))
            if candidate is not None:
                results.append(candidate)
        elif file_path.suffix.lower() in BINARY_SUFFIXES or data[:4] == bytes((0x7f, 0x45, 0x4c, 0x46)):
            results.extend(scan_binary(data, str(file_path)))
        else:
            # Also inspect small text-like assets (for example plist/xml bundles).
            if 0 not in data[:4096]:
                candidate = analyze_source(data.decode("utf-8", errors="replace"), str(file_path))
                if candidate is not None:
                    results.append(candidate)

    # Remove exact duplicate source fragments while retaining the first location.
    unique: list[dict[str, object]] = []
    seen: set[str] = set()
    for item in results:
        key = str(item["source"])
        if key not in seen:
            seen.add(key)
            unique.append(item)
    return unique


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path, help="original .so file, shader file, or extracted asset directory")
    parser.add_argument("--max-file-mb", type=int, default=128, help="skip files larger than this (default: 128 MiB)")
    parser.add_argument("--output", type=Path, help="write JSON report to this path instead of stdout")
    args = parser.parse_args()
    if not args.input.exists():
        parser.error(f"input does not exist: {args.input}")
    if args.max_file_mb < 1:
        parser.error("--max-file-mb must be positive")

    candidates = scan_path(args.input, args.max_file_mb * 1024 * 1024)
    report = {
        "input": str(args.input),
        "candidate_count": len(candidates),
        "candidates": candidates,
        "limitations": [
            "Heuristic scan only: false positives and false negatives are possible.",
            "Dynamically assembled, encrypted, compressed, or generated shader source may not appear as printable strings.",
            "A candidate is not proof of a shader actually submitted by Geometry Dash at runtime.",
            "Capture runtime glShaderSource arguments to establish the complete shader set and exact source boundaries.",
        ],
    }
    rendered = json.dumps(report, indent=2, ensure_ascii=False)
    if args.output:
        args.output.write_text(rendered + "\n", encoding="utf-8")
    else:
        print(rendered)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
