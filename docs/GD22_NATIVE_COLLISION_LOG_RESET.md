# Geometry Dash 2.2081 native collision-log reset

Source: verified ARM64 native library, Ghidra-normalized decompilation.

- Function: `PlayerObject::resetCollisionLog(bool)`
- ELF VA: `0x00622ef8`
- Ghidra VA: `0x00722ef8`
- Native decompilation: successful
- Core adapter: `Gd22ResetCollisionLog::apply`

The routine clears four distinct `CCDictionary` instances, then updates six 32-bit slots:

1. If the argument is true, slots `+0x5cc` and `+0x5c8` both become `-1`.
2. Otherwise, `+0x5cc` receives the prior value of `+0x5bc`, and `+0x5c8` receives the prior value of `+0x5b8`.
3. Slots `+0x5b8`, `+0x5bc`, `+0x5c0`, and `+0x5c4` are then set to `-1`.

The adapter takes four dictionary-like references and typed storage for those six slots. It preserves the observed operation order and both argument branches. Raw slot identifiers are retained intentionally; no higher-level semantic names are asserted.

Regression tests verify that each dictionary is cleared once, that the false branch carries forward the two prior values in the correct order, and that the true branch resets both history slots to `-1`.

## Scope

This adapter reproduces this one native helper's behavior. It does not identify which gameplay events populate the dictionaries or slots, does not own the player object, and is not yet connected to the live Axmol scene or production collision loop.
