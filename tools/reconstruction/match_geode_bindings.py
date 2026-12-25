#!/usr/bin/env python3
"""Cross-reference Geode Broma declarations with Falkana's Ghidra function index.

This is intentionally an evidence/indexing tool, not a C++ code generator.
It never treats non-Android addresses as Android addresses.
"""
from __future__ import annotations
import csv, re, sys
from pathlib import Path
from collections import defaultdict

if len(sys.argv) != 4:
    raise SystemExit("usage: match_geode_bindings.py GeometryDash.bro gameplay-class-function-index.tsv output-dir")
broma_path, ghidra_path, out_dir = map(Path, sys.argv[1:])
out_dir.mkdir(parents=True, exist_ok=True)
source = broma_path.read_text(encoding="utf-8", errors="replace").splitlines()

class_re = re.compile(r"^\s*class\s+([A-Za-z_]\w*)\s*(?::\s*([^\{]+))?\s*\{")
method_re = re.compile(r"^\s*(?:(?:virtual|static|explicit|inline)\s+)*(.*?)\s+([~A-Za-z_]\w*)\s*\((.*)\)\s*(?:const\s*)?(?:=\s*(.*?))?;\s*$")
addr_re = re.compile(r"([A-Za-z0-9_]+)\s+(0x[0-9A-Fa-f]+|inline)")
def split_cpp_parameters(text):
    """Split C++ parameters on commas outside nested delimiters."""
    if not text or text.strip() == "void":
        return []
    parts, start = [], 0
    depths = {"(": 0, "<": 0, "[": 0, "{": 0}
    pairs = {")": "(", ">": "<", "]": "[", "}": "{"}
    for i, ch in enumerate(text):
        if ch in depths:
            depths[ch] += 1
        elif ch in pairs:
            key = pairs[ch]
            depths[key] = max(0, depths[key] - 1)
        elif ch == "," and not any(depths.values()):
            parts.append(text[start:i].strip())
            start = i + 1
    tail = text[start:].strip()
    if tail:
        parts.append(tail)
    return parts

classes = []
methods = []
members = []
current = None
depth = 0
for lineno, raw in enumerate(source, 1):
    line = raw.strip()
    if not line or line.startswith("//") or line.startswith("#"):
        continue
    cm = class_re.match(raw)
    if cm and current is None:
        current = {"class": cm.group(1), "bases": (cm.group(2) or "").strip(), "line": lineno}
        classes.append(current)
        depth = raw.count("{") - raw.count("}")
        continue
    if current is not None:
        # Broma declarations are one line; method definitions with bodies are excluded.
        mm = method_re.match(raw)
        if mm:
            ret, name, params, platform_text = mm.groups()
            params = params.strip()
            platforms = ";".join(f"{p}={v}" for p, v in addr_re.findall(platform_text or ""))
            methods.append({
                "class": current["class"], "method": name, "return_type": ret.strip(),
                "parameters": params, "parameter_count": len(split_cpp_parameters(params)), "platform_tokens": platforms, "broma_line": lineno
            })
        elif "(" not in line and ";" in line and not line.startswith("PAD"):
            # Keep member declarations as evidence; ignore attributes and pads.
            member = line.split(";", 1)[0].strip()
            if member and not member.startswith("[[") and not member.startswith("using "):
                members.append({"class": current["class"], "declaration": member, "broma_line": lineno})
        depth += raw.count("{") - raw.count("}")
        if depth <= 0:
            current = None
            depth = 0

ghidra_rows = []
with ghidra_path.open(encoding="utf-8", errors="replace", newline="") as f:
    reader = csv.DictReader(f, delimiter="\t")
    for row in reader:
        sig = row.get("signature", "")
        owner = ""
        m = re.search(r"\(([A-Za-z_]\w*)\s*\*\s*this(?:[,)]|$)", sig)
        if m:
            owner = m.group(1)
        else:
            # Ghidra sometimes emits a class as the first pointer parameter on cdecl thunks.
            m = re.search(r"\(([A-Za-z_]\w*)\s*\*\s*param_1(?:[,)]|$)", sig)
            if m:
                owner = m.group(1)
        # Parse the Ghidra prototype while respecting nested template/function types.
        params_text = ""
        sm = re.search(r"\b[A-Za-z_]\w*\s*\((.*)\)\s*$", sig)
        if sm:
            params_text = sm.group(1).strip()
        parsed_params = split_cpp_parameters(params_text) if params_text else []
        if parsed_params and re.search(r"\b(?:this|param_1)\s*$", parsed_params[0]):
            parsed_params = parsed_params[1:]
        ghidra_rows.append({**row, "owner": owner, "ghidra_arity": len(parsed_params) if params_text else -1})

by_key = defaultdict(list)
by_name = defaultdict(list)
for row in ghidra_rows:
    by_key[(row["owner"], row.get("name", ""))].append(row)
    by_name[row.get("name", "")].append(row)

matched = []
for decl in methods:
    candidates = by_key.get((decl["class"], decl["method"]), [])
    match_kind = "class+name" if candidates else ""
    if not candidates:
        candidates = by_name.get(decl["method"], [])
        match_kind = "name-only" if candidates else "unmatched"
    # Parameter count is a useful overload discriminator, but not a complete ABI proof.
    arity_candidates = [x for x in candidates if x.get("ghidra_arity", -1) == decl["parameter_count"]]
    entries = sorted({x.get("entry", "") for x in candidates if x.get("entry")})
    statuses = sorted({x.get("decompile_status", "") for x in candidates if x.get("decompile_status")})
    matched.append({
        **decl,
        "match_kind": match_kind,
        "ghidra_match_count": len(candidates),
        "arity_match_count": len(arity_candidates),
        "arity_match_entries": ";".join(sorted({x.get("entry", "") for x in arity_candidates if x.get("entry")})),
        "ghidra_entries": ";".join(entries),
        "ghidra_statuses": ";".join(statuses),
    })

def write_csv(name, rows, fields):
    with (out_dir / name).open("w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fields, extrasaction="ignore")
        w.writeheader()
        w.writerows(rows)

write_csv("geode_class_inheritance.csv", classes, ["class", "bases", "line"])
write_csv("geode_method_ghidra_matches.csv", matched, [
    "class", "method", "return_type", "parameters", "parameter_count", "platform_tokens", "broma_line",
    "match_kind", "ghidra_match_count", "arity_match_count", "arity_match_entries", "ghidra_entries", "ghidra_statuses"
])
write_csv("geode_member_declarations.csv", members, ["class", "declaration", "broma_line"])

core_classes = {
    "PlayerObject", "GameObject", "GJBaseGameLayer", "PlayLayer",
    "GameManager", "EffectGameObject", "CheckpointGameObject",
    "EndLevelLayer", "LevelSettingsObject", "PlayerCheckpoint"
}
core_rows = [row for row in matched if row["class"] in core_classes]
write_csv("core_gameplay_matches.csv", core_rows, [
    "class", "method", "return_type", "parameters", "parameter_count", "broma_line",
    "match_kind", "ghidra_match_count", "arity_match_count", "arity_match_entries", "ghidra_entries", "ghidra_statuses"
])
# Focused report: high-value gameplay entry points and collision-related methods.
focus_names = {
    "updateMove", "updateJump", "getCurrentXVelocity", "doReversePlayer",
    "update", "checkCollisions", "collisionCheck", "collidedWithObject",
    "collideWithObject", "getObjectRect", "getObjectRect2", "objectCollision",
    "playerTouchedObject", "checkForCollision", "checkForCollisionWithPlayer",
    "incrementJumps", "resetLevel", "levelComplete"
}
focused = [r for r in core_rows if r["method"] in focus_names or
           (r["class"] == "GameObject" and any(k in r["method"].lower() for k in ("collid", "rect", "touch")))]
write_csv("core_gameplay_focus.csv", focused, [
    "class", "method", "return_type", "parameters", "parameter_count",
    "match_kind", "ghidra_match_count", "arity_match_count",
    "arity_match_entries", "ghidra_entries", "ghidra_statuses"
])
core_class_counts = defaultdict(int)
for row in core_rows:
    core_class_counts[row["class"]] += 1

exact = sum(x["match_kind"] == "class+name" for x in matched)
name_only = sum(x["match_kind"] == "name-only" for x in matched)
unmatched = sum(x["match_kind"] == "unmatched" for x in matched)
multi = sum(x["ghidra_match_count"] > 1 for x in matched)
android_addr = sum(bool(re.search(r"(?:^|;)android(?:32|64)?=0x", x["platform_tokens"])) for x in matched)
summary = [
    "Geode Broma ↔ Ghidra cross-reference",
    f"Broma classes: {len(classes)}",
    f"Broma method declarations parsed: {len(methods)}",
    f"Broma member declarations captured: {len(members)}",
    f"Exact class+method matches: {exact}",
    f"Name-only fallback matches (ambiguous owner): {name_only}",
    f"Unmatched declarations: {unmatched}",
    f"Declarations with multiple Ghidra candidates: {multi}",
    f"Declarations with at least one same-arity candidate: {sum(bool(x['arity_match_count']) for x in matched)}",
    f"Declarations carrying Android numeric addresses: {android_addr}",
    f"Core gameplay class declarations cross-referenced: {len(core_rows)}",
    "Core class breakdown: " + "; ".join(f"{k}={v}" for k, v in sorted(core_class_counts.items())),
    "",
    "IMPORTANT: a match is a name-level cross-reference, not proof of identical ABI or implementation.",
    "Same-arity matches narrow overloads but do not prove parameter types, ABI, or implementation.",
    "Validate prototype, platform, ELF address, class layout and calling convention against the exact 2.2081 ARM64 binary.",
    "Do not reinterpret PAD android64 values as function addresses."
]
(out_dir / "MATCH_SUMMARY.txt").write_text("\n".join(summary) + "\n", encoding="utf-8")
print("\n".join(summary))
