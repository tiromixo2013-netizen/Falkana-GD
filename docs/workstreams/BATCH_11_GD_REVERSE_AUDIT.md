# Batch 11 — GD 2.2081 reverse-engineering evidence

Status: isolated evidence workstream created from verified staging head.

## Scope
- Use existing ELF symbol, relocation, vtable, and callsite inventories as evidence.
- Extend Ghidra/disassembly audit tables for the next collision and player-update function families.
- Record function VA, byte size, register/field accesses, direct calls, indirect slots, and unresolved branches.
- Distinguish exact disassembly from inferred pseudocode; never label candidates as decompiled truth.

## Exit gate
Every new port references an evidence note and exact function boundary. GDB runtime validation is optional and must not be claimed unless an actual device/debug session supplies traces.
