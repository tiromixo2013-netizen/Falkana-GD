#!/usr/bin/env python3
"""Extract Android ARM64 class-member access evidence from a full Ghidra export.

Input directory must contain functions.csv and decompiled/*.c as emitted by
ExportFunctionInventory.java. Offsets are observations only, never field names
or a final C++ object layout.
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
CAST_ACCESS_RE = re.compile(
    r"\*\s*\(\s*([^)]+?)\s*\)\s*\(\s*(this|param_\d+)\s*\+\s*(0x[0-9a-fA-F]+|\d+)\s*\)"
)
INDEX_ACCESS_RE = re.compile(r"\b(this|param_\d+)\s*\[\s*(0x[0-9a-fA-F]+|\d+)\s*\]")

def var_classes(signature: str) -> dict[str, str]:
    result = {}
    for cls, var in re.findall(r"\b([A-Za-z_]\w*)\s*\*\s*(this|param_\d+)\b", signature):
        if cls in TARGETS:
            result[var] = cls
    return result

def access_width(cast: str) -> tuple[int, str]:
    t = re.sub(r"\b(?:const|volatile|struct|class)\b", "", cast).strip()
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
    return (widths[t], t) if t in widths else (0, t or "unknown")

def access_kind(code: str, end: int) -> str:
    if re.match(r"\s*(?:=(?!=)|\+=|-=|\*=|/=|%=|\+\+|--)", code[end:end + 16]):
        return "write"
    return "read"

def main():
    if len(sys.argv) != 3:
        raise SystemExit("usage: extract_full_library_member_access.py ghidra-lib-output-dir output-dir")
    root, out = Path(sys.argv[1]), Path(sys.argv[2])
    inventory = root / "functions.csv"
    source_dir = root / "decompiled"
    if not inventory.is_file() or not source_dir.is_dir():
        raise SystemExit(f"Expected functions.csv and decompiled/ under {root}")
    out.mkdir(parents=True, exist_ok=True)

    evidence = defaultdict(lambda: {
        "read_count": 0, "write_count": 0, "functions": set(),
        "types": set(), "examples": set(), "lifecycle_read": 0,
        "lifecycle_write": 0,
    })
    lifecycle = []
    recognized_functions = 0
    analyzed_files = 0
    skipped_missing = 0

    with inventory.open(encoding="utf-8", errors="replace", newline="") as f:
        rows = list(csv.DictReader(f))
    for meta in rows:
        if meta.get("decompile_status") != "success":
            continue
        rel = meta.get("decompiled_file", "")
        if not rel:
            continue
        path = source_dir / Path(rel).name
        if not path.is_file():
            skipped_missing += 1
            continue
        signature = meta.get("signature", "")
        mapping = var_classes(signature)
        if not mapping:
            continue
        code = path.read_text(encoding="utf-8", errors="replace")
        analyzed_files += 1
        name = meta.get("name", path.stem)
        entry = meta.get("entry", "")
        lifecycle_classes = {
            cls for cls in mapping.values()
            if name == cls or name == "~" + cls
        }
        if lifecycle_classes:
            for cls in sorted(lifecycle_classes):
                lifecycle.append({
                    "class": cls, "kind": "constructor" if name == cls else "destructor",
                    "entry": entry, "name": name, "signature": signature,
                    "body_bytes": meta.get("body_bytes", ""),
                    "decompiled_file": path.name,
                })
        local_hits = 0
        for match in CAST_ACCESS_RE.finditer(code):
            cast, var, off_text = match.groups()
            cls = mapping.get(var)
            if not cls:
                continue
            offset = int(off_text, 0)
            width, field_type = access_width(cast)
            kind = access_kind(code, match.end())
            row = evidence[(cls, offset, width)]
            row[f"{kind}_count"] += 1
            if cls in lifecycle_classes:
                row[f"lifecycle_{kind}"] += 1
            row["functions"].add(f"{name}@{entry}")
            row["types"].add(field_type)
            row["examples"].add(f"{name}@{entry}:{cast.strip()}")
            local_hits += 1
        for match in INDEX_ACCESS_RE.finditer(code):
            var, off_text = match.groups()
            cls = mapping.get(var)
            if not cls:
                continue
            offset = int(off_text, 0)
            kind = access_kind(code, match.end())
            row = evidence[(cls, offset, 0)]
            row[f"{kind}_count"] += 1
            if cls in lifecycle_classes:
                row[f"lifecycle_{kind}"] += 1
            row["functions"].add(f"{name}@{entry}")
            row["types"].add("untyped-index-expression")
            row["examples"].add(f"{name}@{entry}:index-expression")
            local_hits += 1
        if local_hits:
            recognized_functions += 1

    fields = [
        "class", "offset_hex", "offset_decimal", "access_width_bytes",
        "read_count", "write_count", "lifecycle_read_count", "lifecycle_write_count",
        "total_accesses", "type_candidates", "function_count", "functions",
        "examples", "status",
    ]
    output_rows = []
    for (cls, offset, width), data in sorted(evidence.items()):
        output_rows.append({
            "class": cls, "offset_hex": f"0x{offset:x}", "offset_decimal": offset,
            "access_width_bytes": width or "unknown",
            "read_count": data["read_count"], "write_count": data["write_count"],
            "lifecycle_read_count": data["lifecycle_read"],
            "lifecycle_write_count": data["lifecycle_write"],
            "total_accesses": data["read_count"] + data["write_count"],
            "type_candidates": ";".join(sorted(data["types"])),
            "function_count": len(data["functions"]),
            "functions": ";".join(sorted(data["functions"])),
            "examples": ";".join(sorted(data["examples"])[:20]),
            "status": "decompiler-evidence-needs-ARM64-validation",
        })
    with (out / "android64_full_library_member_access.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=fields)
        w.writeheader()
        w.writerows(output_rows)
    with (out / "android64_class_lifecycle_functions.csv").open("w", newline="", encoding="utf-8") as f:
        life_fields = ["class", "kind", "entry", "name", "signature", "body_bytes", "decompiled_file"]
        w = csv.DictWriter(f, fieldnames=life_fields)
        w.writeheader()
        w.writerows(lifecycle)

    summary = [
        "Full Android ARM64 class-member access evidence",
        f"Function inventory rows: {len(rows)}",
        f"Decompiled source files analyzed for target-class pointers: {analyzed_files}",
        f"Functions with at least one captured target-class member access: {recognized_functions}",
        f"Missing decompiled files referenced by inventory: {skipped_missing}",
        f"Distinct class/offset/width evidence rows: {len(output_rows)}",
        f"Constructor/destructor functions found: {len(lifecycle)}",
        "Offsets and access widths are decompiler observations, not verified C++ layout declarations.",
        "Validate every candidate against raw ARM64 instructions and lifecycle initialization before naming fields.",
        "",
    ]
    for cls in sorted(TARGETS):
        selected = [r for r in output_rows if r["class"] == cls]
        life = [r for r in lifecycle if r["class"] == cls]
        if not selected and not life:
            continue
        summary.append(f"{cls}: {len(selected)} offset/width observations; lifecycle functions={len(life)}")
        for row in sorted(selected, key=lambda x: int(x["total_accesses"]), reverse=True)[:20]:
            summary.append(
                f"  {row['offset_hex']} width={row['access_width_bytes']} "
                f"R={row['read_count']} W={row['write_count']} "
                f"lifeR={row['lifecycle_read_count']} lifeW={row['lifecycle_write_count']} "
                f"functions={row['function_count']} types={row['type_candidates']}"
            )
    (out / "ANDROID64_FULL_LIBRARY_LAYOUT_SUMMARY.txt").write_text("\n".join(summary) + "\n", encoding="utf-8")
    print("\n".join(summary))

if __name__ == "__main__":
    main()
