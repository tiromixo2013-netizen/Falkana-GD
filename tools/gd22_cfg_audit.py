#!/usr/bin/env python3
"""Conservative CFG/call/offset inventory for exact AArch64 objdump ranges."""
import argparse
import json
import re
from pathlib import Path

HEADER = re.compile(r"^===== (.*?) \| start=(0x[0-9a-fA-F]+) \| ELF_size=(\d+) bytes \| stop=(0x[0-9a-fA-F]+) =====$")
INSN = re.compile(r"^\s*([0-9a-fA-F]+):\s+[0-9a-fA-F]+\s+([A-Za-z0-9.]+)\s*(.*?)\s*$")
BRANCHES = {"b", "b.eq", "b.ne", "b.cs", "b.hs", "b.cc", "b.lo", "b.mi", "b.pl", "b.vs", "b.vc", "b.hi", "b.ls", "b.ge", "b.lt", "b.gt", "b.le", "cbz", "cbnz", "tbz", "tbnz"}
CALLS = {"bl", "blr"}
MEM = re.compile(r"\[\s*([xw]\d+|sp)\s*(?:,\s*#?(-?(?:0x[0-9a-fA-F]+|\d+)))?")

def parse(path):
    functions, current = [], None
    for line in Path(path).read_text(errors="replace").splitlines():
        h = HEADER.match(line)
        if h:
            if current:
                functions.append(current)
            current = {"name": h.group(1), "start": int(h.group(2), 16),
                       "size": int(h.group(3)), "stop": int(h.group(4), 16), "insns": []}
            continue
        if current:
            m = INSN.match(line)
            if m:
                current["insns"].append((int(m.group(1), 16), m.group(2).lower(), m.group(3)))
    if current:
        functions.append(current)
    return functions

def analyze(f):
    aliases = set()
    for pc, op, args in f["insns"]:
        m = re.search(r"\bmov\s+(x\d+),\s*x0\b", op + " " + args)
        if m:
            aliases.add(m.group(1))
    branches, calls, offsets = [], [], set()
    for pc, op, args in f["insns"]:
        if op in BRANCHES or op in CALLS:
            m = re.search(r"\b([0-9a-fA-F]{5,16})\s*<", args)
            target = int(m.group(1), 16) if m else None
            row = {"pc": hex(pc), "op": op, "target": hex(target) if target is not None else None,
                   "internal": (f["start"] <= target < f["stop"]) if target is not None else None}
            (calls if op in CALLS else branches).append(row)
        for m in MEM.finditer(args):
            if m.group(1) in aliases:
                offsets.add(int(m.group(2), 0) if m.group(2) else 0)
    return {"symbol": f["name"], "elf_va": hex(f["start"]), "size_bytes": f["size"],
            "instruction_count": len(f["insns"]), "branches": branches, "calls": calls,
            "candidate_this_offsets": [hex(x) for x in sorted(offsets)],
            "warning": "Offsets are memory operands through registers copied from x0; alias lifetime and field semantics are not proven."}

def main():
    p = argparse.ArgumentParser()
    p.add_argument("disassembly")
    p.add_argument("--json", required=True)
    p.add_argument("--functions", nargs="*", default=[])
    a = p.parse_args()
    fs = parse(a.disassembly)
    if a.functions:
        fs = [f for f in fs if any(k.lower() in f["name"].lower() for k in a.functions)]
        missing = [k for k in a.functions if not any(k.lower() in f["name"].lower() for f in fs)]
        if missing:
            raise SystemExit("Missing requested symbols: " + ", ".join(missing))
    if not fs:
        raise SystemExit("No symbol-bounded functions parsed")
    for f in fs:
        if not f["insns"] or any(not (f["start"] <= x[0] < f["stop"]) for x in f["insns"]):
            raise SystemExit("Invalid instruction range: " + f["name"])
    Path(a.json).write_text(json.dumps({
        "source": "Exact Geometry Dash 2.2081 Android ARM64 ELF symbol-bounded disassembly",
        "address_space": "ELF virtual addresses",
        "warning": "Static evidence only; this report does not reconstruct C++ semantics or authorize runtime calls into the original library.",
        "functions": [analyze(f) for f in fs]
    }, indent=2) + "\n")
    print("Audited", len(fs), "native functions")

if __name__ == "__main__":
    main()
