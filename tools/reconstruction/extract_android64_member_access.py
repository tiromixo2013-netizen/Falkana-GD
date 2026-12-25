#!/usr/bin/env python3
"""Extract byte-offset member-access evidence from preserved Ghidra C output.

The output is evidence only: it does not invent field names or declare a C++
layout. Every offset must still be checked against raw ARM64 instructions,
constructors/destructors, vtables, and Android-specific object size.
"""
from __future__ import annotations
import csv
import re
import sys
from collections import defaultdict
from pathlib import Path

TARGETS = {
    "PlayerObject", "GameObject", "GJBaseGameLayer", "PlayLayer",
    "GameManager", "EffectGameObject", "CheckpointGameObject",
    "EndLevelLayer", "LevelSettingsObject", "PlayerCheckpoint",
}
BLOCK_RE = re.compile(r"/\*\s*=====\s*(0x[0-9a-fA-F]+|[0-9a-fA-F]+)\s+([^*]+?)\s*=====\s*\*/")
ABI_RE = re.compile(r"/\*\s*ABI signature:\s*(.*?)\s*\*/", re.S)
CAST_ACCESS_RE = re.compile(
    r"\*\s*\(\s*([^)]+?)\s*\)\s*\(\s*(this|param_\d+)\s*\+\s*(0x[0-9a-fA-F]+|\d+)\s*\)"
)
INDEX_ACCESS_RE = re.compile(r"\b(this|param_\d+)\s*\[\s*(0x[0-9a-fA-F]+|\d+)\s*\]")

def split_args(text: str) -> list[str]:
    if not text.strip():
        return []
    out, start = [], 0
    depth = {"(": 0, "<": 0, "[": 0}
    pairs = {")": "(", ">": "<", "]": "["}
    for i, ch in enumerate(text):
        if ch in depth:
            depth[ch] += 1
        elif ch in pairs:
            depth[pairs[ch]] = max(0, depth[pairs[ch]] - 1)
        elif ch == "," and not any(depth.values()):
            out.append(text[start:i].strip())
            start = i + 1
    tail = text[start:].strip()
    if tail:
        out.append(tail)
    return out

def var_classes(signature: str) -> dict[str, str]:
    result = {}
    for cls, var in re.findall(r"\b([A-Za-z_]\w*)\s*\*\s*(this|param_\d+)\b", signature):
        if cls in TARGETS:
            result[var] = cls
    return result

def access_width(cast: str) -> tuple[int, str]:
    t = re.sub(r"\b(?:const|volatile|struct|class)\b", "", cast).strip()
    # In *(T *)(base + offset), T is the loaded/stored field type.
    if t.endswith("*"):
        t = t[:-1].strip()
    widths = {
        "undefined1": 1, "byte": 1, "char": 1, "bool": 1,
        "undefined2": 2, "short": 2, "ushort": 2,
        "undefined4": 4, "int": 4, "uint": 4, "float": 4,
        "undefined8": 8, "long": 8, "ulong": 8, "double": 8,
    }
    if t.endswith("*"):
        return 8, "pointer"
    if t in widths:
        return widths[t], t
    return 0, t or "unknown"

def access_kind(code: str, end: int) -> str:
    tail = code[end:end + 16]
    if re.match(r"\s*(?:=(?!=)|\+=|-=|\*=|/=|%=|\+\+|--)", tail):
        return "write"
    return "read"

def main():
    if len(sys.argv) != 3:
        raise SystemExit("usage: extract_android64_member_access.py decompiled-core.c output-dir")
    src = Path(sys.argv[1]).read_text(encoding="utf-8", errors="replace")
    out = Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    blocks = list(BLOCK_RE.finditer(src))
    evidence = defaultdict(lambda: {
        "read_count": 0, "write_count": 0, "functions": set(),
        "types": set(), "examples": set(),
    })
    function_count = 0
    for i, marker in enumerate(blocks):
        start = marker.end()
        end = blocks[i + 1].start() if i + 1 < len(blocks) else len(src)
        block = src[start:end]
        abi = ABI_RE.search(block)
        if not abi:
            continue
        signature = abi.group(1)
        mapping = var_classes(signature)
        if not mapping:
            continue
        function_count += 1
        function_name = marker.group(2).strip()
        for match in CAST_ACCESS_RE.finditer(block):
            cast, var, off_text = match.groups()
            cls = mapping.get(var)
            if not cls:
                continue
            offset = int(off_text, 0)
            width, field_type = access_width(cast)
            kind = access_kind(block, match.end())
            row = evidence[(cls, offset, width)]
            row[f"{kind}_count"] += 1
            row["functions"].add(function_name)
            row["types"].add(field_type)
            row["examples"].add(f"{function_name}:{cast.strip()}")
        for match in INDEX_ACCESS_RE.finditer(block):
            var, off_text = match.groups()
            cls = mapping.get(var)
            if not cls:
                continue
            offset = int(off_text, 0)
            kind = access_kind(block, match.end())
            row = evidence[(cls, offset, 0)]
            row[f"{kind}_count"] += 1
            row["functions"].add(function_name)
            row["types"].add("untyped-index-expression")
            row["examples"].add(f"{function_name}:index-expression")

    rows = []
    for (cls, offset, width), data in sorted(evidence.items()):
        rows.append({
            "class": cls,
            "offset_hex": f"0x{offset:x}",
            "offset_decimal": offset,
            "access_width_bytes": width or "unknown",
            "read_count": data["read_count"],
            "write_count": data["write_count"],
            "total_accesses": data["read_count"] + data["write_count"],
            "type_candidates": ";".join(sorted(data["types"])),
            "function_count": len(data["functions"]),
            "functions": ";".join(sorted(data["functions"])),
            "examples": ";".join(sorted(data["examples"])[:12]),
            "status": "decompiler-evidence-needs-ARM64-validation",
        })
    with (out / "android64_member_access_evidence.csv").open("w", newline="", encoding="utf-8") as f:
        fields = list(rows[0]) if rows else [
            "class", "offset_hex", "offset_decimal", "access_width_bytes",
            "read_count", "write_count", "total_accesses", "type_candidates",
            "function_count", "functions", "examples", "status"
        ]
        w = csv.DictWriter(f, fieldnames=fields)
        w.writeheader()
        w.writerows(rows)
    summary = [
        "Android ARM64 member-access evidence (Ghidra decompiler output)",
        f"Function blocks with recognized target-class this/parameter pointers: {function_count}",
        f"Distinct class/offset/width evidence rows: {len(rows)}",
        "No field names or final object layouts are inferred.",
        "All offsets require validation against raw ARM64 loads/stores and constructor/destructor evidence.",
        "",
    ]
    for cls in sorted(TARGETS):
        selected = [r for r in rows if r["class"] == cls]
        if not selected:
            continue
        summary.append(f"{cls}: {len(selected)} distinct offset/width observations")
        for row in sorted(selected, key=lambda x: int(x["total_accesses"]), reverse=True)[:12]:
            summary.append(
                f"  {row['offset_hex']} width={row['access_width_bytes']} "
                f"R={row['read_count']} W={row['write_count']} "
                f"functions={row['function_count']} types={row['type_candidates']}"
            )
    (out / "ANDROID64_MEMBER_ACCESS_SUMMARY.txt").write_text("\n".join(summary) + "\n", encoding="utf-8")
    print("\n".join(summary))

if __name__ == "__main__":
    main()
