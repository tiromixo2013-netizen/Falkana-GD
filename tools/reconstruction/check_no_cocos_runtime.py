#!/usr/bin/env python3
"""Reject Cocos2d-x runtime dependencies from Falkana's Axmol build inputs.

The standalone Geode physics-profiler and research/Ghidra evidence are deliberately
outside the runtime boundary: they target or describe the original GD binary.
"""
from __future__ import annotations

import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
SCAN_ROOTS = (ROOT / "src", ROOT / "include", ROOT / "android-integration")
EXTENSIONS = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx"}
CODE_BANNED = re.compile(
    r"\bcocos2d\s*::"
    r"|\bCC(?:Node|Scene|Layer|Sprite|Action|FiniteTimeAction|Texture2D|TextureCache|"
    r"Director|Point|Size|Rect|Array|Object|Dictionary|CallFunc|Sequence|DelayTime|"
    r"ScaleTo|Hide|RenderTexture|GLView)\b"
    r"|\b_ccColor[234]F?\b|\bccColor[234]F?\b"
)
INCLUDE_BANNED = re.compile(r"""^\s*#\s*include\s*[<"][^>"]*(?:cocos2d|CCNode|CCSprite|CCDirector)[^>"]*[>"]""", re.I | re.M)
LINK_BANNED = re.compile(r"\b(?:cocos2d|cocos2dcpp|libcocos2d)\b", re.I)


def strip_comments(text: str) -> str:
    # Preserve newlines so diagnostics retain source line numbers.
    text = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group()), text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def scan_source(path: pathlib.Path) -> list[str]:
    raw = path.read_text(encoding="utf-8", errors="replace")
    no_comments = strip_comments(raw)
    hits: list[str] = []
    for pattern, label in ((INCLUDE_BANNED, "Cocos include"), (CODE_BANNED, "Cocos runtime symbol")):
        for match in pattern.finditer(no_comments):
            line = no_comments.count("\n", 0, match.start()) + 1
            hits.append(f"{path.relative_to(ROOT)}:{line}: {label}: {match.group(0).strip()}")
    return hits


def main() -> int:
    failures: list[str] = []
    for base in SCAN_ROOTS:
        if not base.exists():
            continue
        for path in sorted(p for p in base.rglob("*") if p.is_file() and p.suffix in EXTENSIONS):
            failures.extend(scan_source(path))

    # Build-system references are also runtime dependencies.
    for path in (ROOT / "CMakeLists.txt", ROOT / "android-integration" / "CMakeLists.txt"):
        if path.exists():
            text = strip_comments(path.read_text(encoding="utf-8", errors="replace"))
            for match in LINK_BANNED.finditer(text):
                line = text.count("\n", 0, match.start()) + 1
                failures.append(f"{path.relative_to(ROOT)}:{line}: Cocos link/build reference: {match.group(0)}")

    if failures:
        print("Cocos2d-x references found in Falkana runtime build inputs:")
        print("\n".join(failures))
        return 1
    print("PASS: Falkana runtime source/build inputs contain no Cocos2d-x dependencies.")
    print("Excluded intentionally: research/Ghidra evidence and the separate Geode physics-profiler.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
