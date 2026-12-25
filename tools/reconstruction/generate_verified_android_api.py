#!/usr/bin/env python3
"""Generate a conservative Android ARM64 API manifest from Geode Broma + Ghidra.

Only exact class/name/parameter-type matches are emitted. This does not recover
class layouts or method bodies, and it deliberately excludes aggregate-by-value
parameters and unsupported C++ types from callable typedefs.
"""
from __future__ import annotations
import csv
import hashlib
import re
import sys
from pathlib import Path

TARGETS = {
    "PlayerObject", "GameObject", "GJBaseGameLayer", "PlayLayer",
    "GameManager", "EffectGameObject", "CheckpointGameObject",
    "EndLevelLayer", "LevelSettingsObject", "PlayerCheckpoint",
}
CLASS_RE = re.compile(r"^\s*class\s+([A-Za-z_]\w*)\s*(?::\s*([^{]+))?\s*\{")
METHOD_RE = re.compile(
    r"^\s*(?:(?:virtual|static|explicit|inline|friend)\s+)*"
    r"(.*?)\s+([~A-Za-z_]\w*)\s*\((.*)\)\s*(?:const\s*)?(?:=\s*(.*?))?;\s*$"
)

def split_args(text: str) -> list[str]:
    if not text or text.strip() == "void":
        return []
    parts, start = [], 0
    depth = {"(": 0, "<": 0, "[": 0, "{": 0}
    close = {")": "(", ">": "<", "]": "[", "}": "{"}
    for i, ch in enumerate(text):
        if ch in depth:
            depth[ch] += 1
        elif ch in close:
            key = close[ch]
            depth[key] = max(0, depth[key] - 1)
        elif ch == "," and not any(depth.values()):
            parts.append(text[start:i].strip())
            start = i + 1
    tail = text[start:].strip()
    if tail:
        parts.append(tail)
    return parts

def strip_param_name(arg: str) -> str:
    arg = re.sub(r"\s*=\s*.+$", "", arg.strip())
    # Ghidra and Broma emit ordinary named parameters in this inventory.
    arg = re.sub(r"\s+[A-Za-z_]\w*$", "", arg)
    return arg.strip()

def norm_type(value: str) -> str:
    value = strip_param_name(value)
    value = re.sub(r"\b(?:class|struct|enum)\s+", "", value)
    value = value.replace("cocos2d::", "").replace("gd::", "")
    value = re.sub(r"\s+", " ", value).strip()
    value = re.sub(r"\s*([*&])\s*", r"\1", value)
    return value

def parse_broma(path: Path):
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    rows = []
    current = None
    depth = 0
    android_link = False
    for n, raw in enumerate(lines, 1):
        line = raw.strip()
        if re.match(r"^\[\[link\(android\)(?:,.*)?\]\]$", line):
            android_link = True
            continue
        cm = CLASS_RE.match(raw)
        if cm and current is None:
            current = cm.group(1)
            depth = raw.count("{") - raw.count("}")
            if not android_link:
                current = None
            android_link = False
            continue
        if current:
            mm = METHOD_RE.match(raw)
            if mm:
                ret, name, params, attrs = mm.groups()
                args = split_args(params)
                rows.append({
                    "class": current, "method": name, "return_type": ret.strip(),
                    "params": params.strip(), "arg_types": [norm_type(x) for x in args],
                    "arg_count": len(args), "line": n,
                    "is_static": bool(re.search(r"\bstatic\b", raw)),
                    "is_virtual": bool(re.search(r"\bvirtual\b", raw)),
                })
            depth += raw.count("{") - raw.count("}")
            if depth <= 0:
                current = None
                depth = 0
    return rows

def parse_ghidra(path: Path):
    rows = []
    with path.open(encoding="utf-8", errors="replace", newline="") as f:
        for row in csv.DictReader(f, delimiter="\t"):
            sig = row.get("signature", "")
            m = re.search(r"\(([A-Za-z_]\w*)\s*\*\s*(?:this|param_1)(?:,|\))", sig)
            owner = m.group(1) if m else ""
            sm = re.search(r"\b[A-Za-z_]\w*\s*\((.*)\)\s*$", sig)
            args = split_args(sm.group(1)) if sm else []
            if args and re.search(r"\b(?:this|param_1)\s*$", args[0]):
                args = args[1:]
            rows.append({
                **row, "owner": owner,
                "arg_types": [norm_type(x) for x in args],
                "arg_count": len(args),
            })
    return rows

def cpp_type(t: str, targets: set[str]) -> str | None:
    t = t.replace("cocos2d::", "").replace("gd::", "")
    t = re.sub(r"\s+", " ", t).strip()
    if t in {"void", "bool", "char", "signed char", "unsigned char",
             "short", "unsigned short", "int", "unsigned int",
             "long", "unsigned long", "long long", "unsigned long long",
             "float", "double", "std::size_t", "size_t"}:
        return t
    m = re.fullmatch(r"(?:const )?([A-Za-z_]\w*)\s*\*", t)
    if m and m.group(1) in targets:
        return t.replace(" ", "")
    return None

def main():
    if len(sys.argv) != 5:
        raise SystemExit("usage: generate_verified_android_api.py GeometryDash.bro gameplay-class-function-index.tsv output-dir ghidra-image-bias")
    broma_path, ghidra_path, out_dir = map(Path, sys.argv[1:4])
    bias = int(sys.argv[4], 0)
    out_dir.mkdir(parents=True, exist_ok=True)
    broma = parse_broma(broma_path)
    ghidra = parse_ghidra(ghidra_path)
    by_key = {}
    for row in ghidra:
        by_key.setdefault((row["owner"], row.get("name", "")), []).append(row)

    evidence = []
    emitted = []
    for decl in broma:
        if decl["class"] not in TARGETS or decl["method"].startswith("~") or decl["is_static"]:
            continue
        candidates = by_key.get((decl["class"], decl["method"]), [])
        exact = [g for g in candidates
                 if g["arg_count"] == decl["arg_count"]
                 and g["arg_types"] == decl["arg_types"]]
        status = "type-exact-unique" if len(exact) == 1 else (
            "type-exact-ambiguous" if exact else "no-exact-type-match")
        chosen = exact[0] if len(exact) == 1 else None
        entry = chosen.get("entry", "") if chosen else ""
        elf_va = int(entry, 16) - bias if entry else 0
        ret = cpp_type(decl["return_type"], TARGETS)
        params = [cpp_type(x, TARGETS) for x in decl["arg_types"]]
        supported = ret is not None and all(x is not None for x in params)
        if chosen and supported and elf_va > 0:
            emitted.append({
                **decl, "entry": entry, "elf_va": elf_va,
                "ghidra_signature": chosen.get("signature", ""),
                "ghidra_status": chosen.get("decompile_status", ""),
                "cpp_return": ret, "cpp_params": params,
            })
        evidence.append({
            "class": decl["class"], "method": decl["method"],
            "broma_return": decl["return_type"], "broma_params": decl["params"],
            "normalized_params": ";".join(decl["arg_types"]),
            "ghidra_candidates": len(candidates), "exact_type_candidates": len(exact),
            "match_status": status, "entry": entry,
            "elf_va": f"0x{elf_va:08x}" if elf_va else "",
            "ghidra_signature": chosen.get("signature", "") if chosen else "",
            "decompile_status": chosen.get("decompile_status", "") if chosen else "",
            "callable_typedef_supported": bool(chosen and supported),
        })

    with (out_dir / "android64_prototype_evidence.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(evidence[0]) if evidence else [])
        w.writeheader()
        w.writerows(evidence)

    header = [
        "#pragma once",
        "#include <cstdint>",
        "#include <cstddef>",
        "",
        "// Generated only from unique exact Broma/Ghidra parameter-type matches.",
        "// ELF VAs are offsets in the original library, not callable process addresses.",
        "// This header declares ABI prototypes only; it does not implement methods or class layouts.",
        "namespace falkana::recovered::android64 {",
    ]
    used_classes = sorted({x["class"] for x in emitted} |
                          {p.replace("*", "").replace("const ", "") for x in emitted
                           for p in x["cpp_params"] if p and "*" in p})
    for cls in used_classes:
        header.append(f"struct {cls};")
    header.append("")
    for row in emitted:
        args = ["{}*".format(row["class"])] + row["cpp_params"]
        sig_key = row["class"] + "::" + row["method"] + "(" + ",".join(row["arg_types"]) + ")"
        suffix = hashlib.sha1(sig_key.encode("utf-8")).hexdigest()[:8]
        alias = f"{row['class']}_{row['method']}_{suffix}"
        header.append(f"using {alias}_fn = {row['cpp_return']} (*)({', '.join(args)});")
        header.append(f"inline constexpr std::uintptr_t {alias}_elf_va = 0x{row['elf_va']:08x}u;")
        header.append("")
    header.append("} // namespace falkana::recovered::android64")
    (out_dir / "android64_verified_api.hpp").write_text("\n".join(header) + "\n", encoding="utf-8")

    print(f"Android-linked core declarations inspected: {len(evidence)}")
    print(f"Unique exact parameter-type matches: {sum(x['match_status'] == 'type-exact-unique' for x in evidence)}")
    print(f"Callable scalar/class-pointer typedefs emitted: {len(emitted)}")
    print("Class layouts and method bodies emitted: 0 (intentionally; require independent evidence)")

if __name__ == "__main__":
    main()
