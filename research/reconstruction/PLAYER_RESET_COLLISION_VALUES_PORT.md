# PlayerObject::resetCollisionValues() C++ port

## Binary evidence

- Geometry Dash: Android ARM64, version 2.2081.
- ELF VA: `0x006232E4`.
- Ghidra address: `0x007232E4` (image bias `0x100000`).
- Decompiled body: `Ghidra-Decompilation/libcocos2dcpp/decompiled/0x7232e4.c`.
- Raw ELF disassembly confirms:
  - `FMOV D0, XZR`
  - `STR D0, [X0, #0x930]`
  - `STR D0, [X0, #0x938]`
  - `STR D0, [X0, #0x940]`
  - `STR D0, [X0, #0x948]`
  - `RET`

## C++ implementation

`include/falkana/recovered/player_object_reset_collision_values.hpp` and `src/gameplay/player_object_reset_collision_values.cpp` expose a narrow byte-layout port. The implementation clears exactly 32 bytes beginning at `+0x930`, corresponding to four consecutive 64-bit values. It does not assign speculative semantic names to the four slots.

## Tests and limits

The regression test seeds all four slots with nonzero bit patterns, verifies each becomes zero, and verifies the adjacent bytes at `+0x92F` and `+0x950` remain unchanged.

This is a single recovered helper routine, not the full collision system or a complete PlayerObject class layout. The caller must provide a live object with the original Android64 layout.
