# Geometry Dash 2.2081 native predicate ports

Source: the verified Android ARM64 native library from Geometry Dash 2.2081, inspected with Ghidra. This note records narrow routines whose control flow was normalized successfully. Raw offsets remain evidence identifiers, not public semantic field names.

## PlayerObject::isFlying

- ELF VA: `0x006253bc`
- Ghidra VA: `0x007253bc`
- Native decompilation: successful
- Core adapter: `Gd22OriginalPredicates::isFlying`
- Input: four independently supplied source-state bytes corresponding to raw PlayerObject offsets `+0x991`, `+0x992`, `+0x994`, and `+0x99c`.

The native function checks the first byte, then the second, then the third; if all three are zero it returns the fourth. Therefore the exact boolean result is the OR of those four bytes. The Core adapter expresses this behavior over typed booleans and does not read native object memory.

Regression coverage independently sets each source flag, tests the all-false case, and tests the all-true case in `gd22_original_predicates_tests.cpp`.

## Scope

This is a predicate port only. It does not implement a flight mode, alter player state, select a physics model, or prove that the four raw bytes have stable semantic names outside this native routine. The caller must provide values from a separately verified state owner.
