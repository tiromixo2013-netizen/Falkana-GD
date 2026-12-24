# GD 2.2081 — verified PlayerObject movement-mode rules

This slice ports three compact predicates from the original ARM64 binary into standalone C++.

## Native source evidence

| Method | Ghidra VA | Size | Ghidra status |
|---|---:|---:|---|
| `PlayerObject::isFlying()` | `0x007253bc` | 36 bytes | Decompiled |
| `PlayerObject::flipMod()` | `0x00723f90` | 20 bytes | Decompiled |
| `PlayerObject::isInNormalMode()` | `0x00726638` | 80 bytes | Decompiled |

Source files:
- `/GeometryDash/Falkana-GD-Extraction/full-library/decompiled/part-00034.c`
- `/GeometryDash/Falkana-GD-Extraction/full-library/functions.tsv`

## Exact recovered behavior

### isFlying

Returns the logical OR of the byte fields:
- `PlayerObject + 0x991` (Ship)
- `PlayerObject + 0x992` (Bird)
- `PlayerObject + 0x994` (Swing)
- `PlayerObject + 0x99c` (kept as an unnamed falling flag)

### isInNormalMode

First calls `isFlying()`; if true, returns false. Otherwise it returns true only when all three bytes are zero:
- `PlayerObject + 0x993`
- `PlayerObject + 0x995`
- `PlayerObject + 0x996`

The meaning of `0x995` is not established, so it is named `ModeFlag995`, not assigned a gameplay interpretation.

### flipMod

Returns `-1` when `PlayerObject + 0x997` is nonzero, otherwise `+1`.

## C++ integration

- `Core/Gd22MovementModeRules.h` contains pure constexpr source-backed predicates.
- `EngineAdapter/Gd22081PlayerObjectFieldOffsets.h` now names the confirmed byte at `0x995`.
- `EngineAdapter/Gd22081PlayerObjectSnapshotReader.h` reads that byte and exposes `isInNormalMode()` on the snapshot.
- `Core/tests/gd22_movement_mode_rules_tests.cpp` tests the independent flags and gravity sign.
- `Core/tests/gd22081_player_object_snapshot_reader_tests.cpp` verifies the new snapshot field and predicate.

## Scope boundary

These methods are recovered and ported as pure mode predicates. This does not port the full `updateMove` body, animation side effects, rotation actions, or the complete player state machine. The Cocos animation calls in adjacent methods still need Axmol-side replacements.

## Validation

The Core CI workflow is configured to compile and run both the new predicate test and the existing PlayerObject snapshot-reader test. The workflow result for the latest branch commit must be checked before treating the change as validated.
