#!/usr/bin/env python3
"""Conservative x19 ('this') memory-access cross-reference for exact ARM64 ranges.

This deliberately tracks only an explicit mov x19, x0 alias and invalidates it
when x19/w19 is written. It does not claim full CFG or semantic field recovery.
"""
import argparse
import json
import re
from pathlib import Path

HEADER = re.compile(r"^===== (.*?) \\| start=(0x[0-9a-fA-F]+) \\| ELF_size=(\\d+) bytes \\| stop=(0x[0-9a-fA-F]+) =====$")
INSN = re.compile(r"^\\s*([0-9a-fA-F]+):\\s+[0-9a-fA-F]+\\s+([A-Za-z0-9.]+)\\s*(.*?)\\s*$")
MEM = re.compile(r"\\[x19(?:,\\s*#(0x[0-9a-fA-F]+|\\d+))?\\]")
TARGETS = (
    "PlayerObject::init(", "PlayerObject::resetObject()",
    "PlayerObject::resetStateVariables()", "PlayerObject::updateJump(",
    "PlayerObject::updateMove(", "PlayerObject::update(float)",
    "PlayerObject::flipGravity(", "PlayerObject::hitGround(",
    "PlayerObject::preSlopeCollision("
)

def parse(path):
    out, current = [], None
    for line in Path(path).read_text(errors="replace").splitlines():
        h = HEADER.match(line)
        if h:
            if current:
                out.append(current)
            current = {"name": h.group(1), "start": int(h.group(2), 16), "ins": []}
            continue
        if current:
            m = INSN.match(line)
            if m:
                current["ins"].append((int(m.group(1), 16), m.group(2).lower(), m.group(3)))
    if current:
        out.append(current)
    return out

def accesses(fn):
    alias, rows = False, []
    for pc, op, args in fn["ins"]:
        if op == "mov" and re.search(r"\\bx19,\\s*x0\\b", args):
            alias = True
            continue
        if alias:
            for m in MEM.finditer(args):
                off = int(m.group(1), 0) if m.group(1) else 0
                store = op.startswith(("str", "stp", "stur", "stlr", "stxr"))
                rows.append({"pc": hex(pc), "op": op, "offset": hex(off),
                             "kind": "write" if store else "read", "asm": args})
        if re.match(r"^(?:x19|w19)\\s*,", args.strip()):
            alias = False
    return rows

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("disassembly")
    ap.add_argument("--json", required=True)
    args = ap.parse_args()
    funcs = {f["name"]: f for f in parse(args.disassembly)}
    found = {name: accesses(f) for name, f in funcs.items() if any(t in name for t in TARGETS)}
    reset = {a["offset"]: a for a in found.get("PlayerObject::resetObject()", [])
             if a["kind"] == "write"}
    report = {
        "source": "Exact GD 2.2081 Android ARM64 symbol-bounded disassembly",
        "method": "Conservative linear scan of explicit x19-based memory operands only after mov x19,x0; alias invalidated on every later x19/w19 destination write. Not full CFG/dataflow analysis.",
        "warning": "Raw offsets are not semantic field definitions. No typed runtime accessors are authorized by this report.",
        "reset_object_write_count": len(reset), "functions": []
    }
    names = ("PlayerObject::updateJump(", "PlayerObject::updateMove(",
             "PlayerObject::update(float)", "PlayerObject::flipGravity(",
             "PlayerObject::hitGround(", "PlayerObject::preSlopeCollision(")
    for name, rows in found.items():
        if not any(name.startswith(n) for n in names):
            continue
        by = {}
        for row in rows:
            by.setdefault(row["offset"], []).append(row)
        intersections = []
        for off in sorted(by, key=lambda x: int(x, 16)):
            if off in reset:
                intersections.append({
                    "offset": off,
                    "gameplay_accesses": [{k: v for k, v in r.items() if k != "offset"} for r in by[off]],
                    "reset_write": {k: v for k, v in reset[off].items() if k != "offset"}
                })
        report["functions"].append({
            "symbol": name, "x19_memory_access_count": len(rows),
            "unique_offsets": sorted(by, key=lambda x: int(x, 16)),
            "intersections_with_resetObject_writes": intersections
        })
    Path(args.json).write_text(json.dumps(report, indent=2) + "\\n")
    print("Audited", len(report["functions"]), "gameplay functions;",
          len(reset), "resetObject writes")

if __name__ == "__main__":
    main()
