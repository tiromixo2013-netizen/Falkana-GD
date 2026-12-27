#!/usr/bin/env python3
"""Recover ObjectToolbox integer-key -> frame-name entries from Ghidra ARM64 exports.

The script intentionally performs conservative linear constant propagation over the
exported init routine. Unresolved entries are retained in CSV rather than guessed.
"""
from __future__ import annotations

import argparse
import csv
import re
from pathlib import Path


def load_segments(directory: Path) -> list[tuple[int, bytes]]:
    segments: list[tuple[int, bytes]] = []
    for path in sorted(directory.glob("objecttoolbox_strings_*.bin")):
        match = re.search(r"_([0-9a-fA-F]+)\.bin$", path.name)
        if match:
            segments.append((int(match.group(1), 16), path.read_bytes()))
    return segments


def read_string(segments: list[tuple[int, bytes]], pointer: int, length: int) -> str | None:
    for base, data in segments:
        offset = pointer - base
        if 0 <= offset < len(data):
            raw = data[offset : offset + max(length, 1)]
            raw = raw.split(b"\0", 1)[0]
            try:
                value = raw.decode("utf-8")
            except UnicodeDecodeError:
                return None
            if value and all(ch.isprintable() for ch in value):
                return value
    return None


def recover(assembly: Path, segments: list[tuple[int, bytes]]) -> list[dict[str, object]]:
    registers: dict[str, int] = {}
    stack: dict[int, int] = {}
    pending_key: int | None = None
    results: list[dict[str, object]] = []

    for line in assembly.read_text(encoding="utf-8", errors="replace").splitlines():
        match = re.match(r"([0-9a-fA-F]+):\s+(.+)", line)
        if not match:
            continue
        address = int(match.group(1), 16)
        instruction = match.group(2).strip()

        match = re.match(r"str\s+(x\d+),\s*\[x29,\s*#(0x[0-9a-fA-F]+|\d+)\]", instruction)
        if match:
            register, offset = match.groups()
            if register in registers:
                stack[int(offset, 0)] = registers[register]
            else:
                stack.pop(int(offset, 0), None)
            continue

        match = re.match(r"ldr\s+(x\d+),\s*\[x29,\s*#(0x[0-9a-fA-F]+|\d+)\]", instruction)
        if match:
            register, offset = match.groups()
            value = stack.get(int(offset, 0))
            if value is None:
                registers.pop(register, None)
            else:
                registers[register] = value
            continue

        match = re.match(r"adrp\s+(x\d+),\s*(0x[0-9a-fA-F]+)", instruction)
        if match:
            register, value = match.groups()
            registers[register] = int(value, 16)
            continue

        match = re.match(
            r"add\s+(x\d+),\s*(x\d+),\s*#(0x[0-9a-fA-F]+|\d+)",
            instruction,
        )
        if match:
            destination, source, immediate = match.groups()
            if source in registers:
                registers[destination] = registers[source] + int(immediate, 0)
            else:
                registers.pop(destination, None)
            continue

        match = re.match(
            r"mov\s+([xw]\d+),\s*([xw]\d+|#(?:0x[0-9a-fA-F]+|\d+))",
            instruction,
        )
        if match:
            destination, source = match.groups()
            destination = "x" + destination[1:]
            source_register = "x" + source[1:] if source[0] in "xw" else None
            if source.startswith("#"):
                registers[destination] = int(source[1:], 0)
            elif source_register in registers:
                registers[destination] = registers[source_register]
            else:
                registers.pop(destination, None)
            continue

        match = re.match(r"str\s+w(\d+),\s*\[x29,\s*#0x160\]", instruction)
        if match:
            pending_key = registers.get("x" + match.group(1))
            continue

        if "bl 0x008ef63c" in instruction:
            # This is the map insertion call for the most recently stored key.
            continue

        if "bl 0x00e1798c" in instruction and pending_key is not None:
            pointer = registers.get("x1")
            length = registers.get("x2")
            frame_name = (
                read_string(segments, pointer, length)
                if pointer is not None and length is not None
                else None
            )
            results.append(
                {
                    "factory_key": pending_key,
                    "frame_name": frame_name or "",
                    "string_address": f"0x{pointer:08x}" if pointer is not None else "",
                    "string_length": length if length is not None else "",
                    "init_callsite": f"0x{address:08x}",
                    "status": "resolved" if frame_name else "unresolved",
                }
            )
            pending_key = None
            for index in range(19):
                registers.pop(f"x{index}", None)

    return results


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input-dir", type=Path, required=True)
    parser.add_argument("--assembly", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    assembly = args.assembly or args.input_dir / "0x008ef958_FUN_008ef958.asm.txt"
    segments = load_segments(args.input_dir)
    rows = recover(assembly, segments)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    fields = [
        "factory_key",
        "frame_name",
        "string_address",
        "string_length",
        "init_callsite",
        "status",
    ]
    with args.output.open("w", newline="", encoding="utf-8") as output:
        writer = csv.DictWriter(output, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)

    resolved = sum(row["status"] == "resolved" for row in rows)
    unique_keys = len({row["factory_key"] for row in rows})
    print(
        f"Recovered {len(rows)} entries; {resolved} names resolved; "
        f"{len(rows) - resolved} unresolved; {unique_keys} distinct keys."
    )


if __name__ == "__main__":
    main()
