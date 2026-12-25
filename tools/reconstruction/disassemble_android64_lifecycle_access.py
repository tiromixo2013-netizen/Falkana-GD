#!/usr/bin/env python3
"""Validate class-lifecycle member offsets against raw AArch64 load/store instructions."""
from __future__ import annotations
import csv
import re
import sys
from collections import defaultdict
from pathlib import Path

from capstone import Cs, CS_ARCH_ARM64, CS_MODE_ARM
from capstone.arm64 import ARM64_OP_IMM, ARM64_OP_REG, ARM64_OP_MEM
from elftools.elf.elffile import ELFFile

TARGETS = {
    "PlayerObject", "GameObject", "GJBaseGameLayer", "PlayLayer",
    "GameManager", "EffectGameObject", "CheckpointGameObject",
    "EndLevelLayer", "LevelSettingsObject", "PlayerCheckpoint",
}
BIAS_DEFAULT = 0x100000

def norm_reg(name: str) -> str:
    if re.fullmatch(r"w\d+", name):
        return "x" + name[1:]
    return name

def operand_width(insn, operands, index: int = 0) -> int:
    if index < len(operands) and operands[index].type == ARM64_OP_REG:
        name = insn.reg_name(operands[index].reg)
        if name.startswith("q"): return 16
        if name.startswith("d"): return 8
        if name.startswith("s"): return 4
        if name.startswith("h"): return 2
        if name.startswith("b"): return 1
        if name.startswith("x"): return 8
        if name.startswith("w"): return 4
    return 0

def read_function_bytes(elf, data: bytes, va: int, size: int) -> bytes:
    for seg in elf.iter_segments():
        if seg["p_type"] != "PT_LOAD":
            continue
        start = int(seg["p_vaddr"])
        file_size = int(seg["p_filesz"])
        if start <= va and va + size <= start + file_size:
            off = int(seg["p_offset"]) + va - start
            return data[off:off + size]
    raise ValueError(f"ELF VA 0x{va:x} size 0x{size:x} is not file-backed by a PT_LOAD segment")

def main():
    if len(sys.argv) != 6:
        raise SystemExit("usage: disassemble_android64_lifecycle_access.py ghidra-lib-dir evidence-dir elf-file output-dir ghidra-image-bias")
    root, evidence_dir, elf_path, out = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]), Path(sys.argv[4])
    bias = int(sys.argv[5], 0)
    out.mkdir(parents=True, exist_ok=True)
    inventory_path = root / "functions.csv"
    decompiler_path = evidence_dir / "android64_full_library_member_access.csv"
    if not inventory_path.is_file():
        raise SystemExit(f"Missing function inventory: {inventory_path}")

    with inventory_path.open(encoding="utf-8", errors="replace", newline="") as f:
        inventory = list(csv.DictReader(f))
    selected = []
    for meta in inventory:
        if meta.get("decompile_status") != "success":
            continue
        signature = meta.get("signature", "")
        matches = re.findall(r"\\b([A-Za-z_]\\w*)\\s*\\*\\s*(this|param_\\d+)\\b", signature)
        for cls, var in matches:
            if cls not in TARGETS:
                continue
            selected.append({
                "class": cls, "kind": "lifecycle" if meta.get("name") in {cls, "~" + cls} else "gameplay",
                "entry": meta.get("entry", ""), "name": meta.get("name", ""),
                "body_bytes": meta.get("body_bytes", ""),
            })
            break
    lifecycle = selected
    decompiler = set()
    if decompiler_path.is_file():
        with decompiler_path.open(encoding="utf-8", newline="") as f:
            for row in csv.DictReader(f):
                try:
                    decompiler.add((row["class"], int(row["offset_hex"], 16), int(row["access_width_bytes"])))
                except (ValueError, KeyError):
                    pass

    elf_data = elf_path.read_bytes()
    md = Cs(CS_ARCH_ARM64, CS_MODE_ARM)
    md.detail = True
    observed = defaultdict(lambda: {
        "reads": 0, "writes": 0, "functions": set(), "instructions": set(),
        "decompiler_match": False,
    })
    function_rows = []
    decoded_functions = 0
    decoded_instructions = 0
    errors = []

    with elf_path.open("rb") as stream:
        elf = ELFFile(stream)
        for row in lifecycle:
            cls = row["class"]
            if cls not in TARGETS:
                continue
            try:
                ghidra_entry = int(row["entry"], 16)
                elf_va = ghidra_entry - bias
                size = int(row.get("body_bytes") or "0")
                if size <= 0:
                    raise ValueError("missing body size")
                code = read_function_bytes(elf, elf_data, elf_va, size)
                aliases = {"x0": 0}
                fn_hits = 0
                fn_insns = 0
                for insn in md.disasm(code, elf_va):
                    fn_insns += 1
                    ops = insn.operands
                    mnemonic = insn.mnemonic.lower()
                    is_load = mnemonic.startswith(("ldr", "ldp", "ldur", "ldnp", "ldar", "ldaxr"))
                    is_store = mnemonic.startswith(("str", "stp", "stur", "stnp", "stlr", "stlxr"))
                    if is_load or is_store:
                        for op_index, op in enumerate(ops):
                            if op.type != ARM64_OP_MEM:
                                continue
                            base = norm_reg(insn.reg_name(op.mem.base))
                            if base not in aliases:
                                continue
                            base_offset = aliases[base]
                            disp = int(op.mem.disp)
                            if mnemonic.endswith("b"):
                                width = 1
                            elif mnemonic.endswith("h"):
                                width = 2
                            elif mnemonic.startswith("ldrsw"):
                                width = 4
                            else:
                                width = operand_width(insn, ops, 0)
                            pair = mnemonic.startswith(("ldp", "stp", "ldnp", "stnp"))
                            slots = 2 if pair else 1
                            for slot in range(slots):
                                field_offset = base_offset + disp + slot * width
                                key = (cls, field_offset, width)
                                item = observed[key]
                                if is_store:
                                    item["writes"] += 1
                                else:
                                    item["reads"] += 1
                                item["functions"].add(f"{row['name']}@{row['entry']}")
                                item["instructions"].add(f"0x{insn.address:x}:{insn.mnemonic} {insn.op_str}")
                                if (cls, field_offset, width) in decompiler:
                                    item["decompiler_match"] = True
                                fn_hits += 1
                    # Track this-pointer aliases across register moves and immediate adds.
                    if mnemonic in {"bl", "blr", "blraa", "blrab"}:
                        for n in range(19):
                            aliases.pop(f"x{n}", None)
                        continue
                    if not ops or ops[0].type != ARM64_OP_REG:
                        continue
                    dest = norm_reg(insn.reg_name(ops[0].reg))
                    if mnemonic in {"mov"} and len(ops) >= 2 and ops[1].type == ARM64_OP_REG:
                        src = norm_reg(insn.reg_name(ops[1].reg))
                        if src in aliases:
                            aliases[dest] = aliases[src]
                        else:
                            aliases.pop(dest, None)
                    elif mnemonic in {"add", "sub"} and len(ops) >= 3 and ops[1].type == ARM64_OP_REG and ops[2].type == ARM64_OP_IMM:
                        src = norm_reg(insn.reg_name(ops[1].reg))
                        if src in aliases:
                            imm = int(ops[2].imm)
                            aliases[dest] = aliases[src] + (imm if mnemonic == "add" else -imm)
                        else:
                            aliases.pop(dest, None)
                    elif is_load:
                        aliases.pop(dest, None)
                        if mnemonic.startswith(("ldp", "ldnp")) and len(ops) > 1 and ops[1].type == ARM64_OP_REG:
                            aliases.pop(norm_reg(insn.reg_name(ops[1].reg)), None)
                    else:
                        # Non-copy writes to a register invalidate its old this alias.
                        aliases.pop(dest, None)
                decoded_functions += 1
                decoded_instructions += fn_insns
                function_rows.append({
                    "class": cls, "kind": row["kind"], "entry_ghidra": row["entry"],
                    "entry_elf_va": f"0x{elf_va:08x}", "name": row["name"],
                    "body_bytes": size, "decoded_instructions": fn_insns,
                    "this_relative_memory_accesses": fn_hits,
                })
            except Exception as exc:
                errors.append(f"{row.get('class')}::{row.get('name')}@{row.get('entry')}: {exc}")

    output = []
    for (cls, offset, width), item in sorted(observed.items()):
        output.append({
            "class": cls, "offset_hex": f"0x{offset:x}", "offset_decimal": offset,
            "access_width_bytes": width,
            "read_count": item["reads"], "write_count": item["writes"],
            "total_accesses": item["reads"] + item["writes"],
            "decompiler_offset_match": item["decompiler_match"],
            "function_count": len(item["functions"]),
            "functions": ";".join(sorted(item["functions"])),
            "instructions": ";".join(sorted(item["instructions"])[:16]),
            "status": "raw-AArch64-this-relative-access",
        })
    with (out / "android64_raw_gameplay_member_access.csv").open("w", newline="", encoding="utf-8") as f:
        fields = list(output[0]) if output else [
            "class", "offset_hex", "offset_decimal", "access_width_bytes",
            "read_count", "write_count", "total_accesses", "decompiler_offset_match",
            "function_count", "functions", "instructions", "status"
        ]
        w = csv.DictWriter(f, fieldnames=fields)
        w.writeheader()
        w.writerows(output)
    with (out / "android64_raw_gameplay_functions.csv").open("w", newline="", encoding="utf-8") as f:
        fields = list(function_rows[0]) if function_rows else [
            "class", "kind", "entry_ghidra", "entry_elf_va", "name",
            "body_bytes", "decoded_instructions", "this_relative_memory_accesses"
        ]
        w = csv.DictWriter(f, fieldnames=fields)
        w.writeheader()
        w.writerows(function_rows)
    summary = [
        "Raw AArch64 gameplay and lifecycle member-access validation",
        f"Target-class functions selected from full inventory: {len(lifecycle)}",
        f"Functions successfully disassembled: {decoded_functions}",
        f"Instructions decoded: {decoded_instructions}",
        f"Distinct this-relative class/offset/width observations: {len(output)}",
        f"Offsets also present in decompiler evidence: {sum(1 for x in output if x['decompiler_offset_match'])}",
        f"Functions with mapping/disassembly errors: {len(errors)}",
        "The register tracker follows x0 through MOV/ADD/SUB and invalidates caller-saved aliases at calls.",
        "This scan includes decompiled ordinary gameplay methods whose signature exposes a target-class this pointer.",
        "Virtual helper calls and indirect object pointers are not attributed to the class; results are conservative direct this-relative accesses.",
        "",
    ]
    summary.extend(errors[:40])
    (out / "ANDROID64_RAW_GAMEPLAY_ACCESS_SUMMARY.txt").write_text("\n".join(summary) + "\n", encoding="utf-8")
    print("\n".join(summary))

if __name__ == "__main__":
    main()
