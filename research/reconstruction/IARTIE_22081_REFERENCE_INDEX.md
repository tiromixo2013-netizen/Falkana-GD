# iArtie GD 2.2081 function reference index

An index-only map of function names and source line locations was generated from the iArtie 2.2081 reconstruction. No source bodies are included in this index.

- Repository: https://github.com/iArtie/GD-2.2081-Decompiled
- PlayerObject.cpp blob: `8e11e6ee9774a27d548955403c3b7aad63a593cb`
- GJBaseGameLayer.cpp blob: `3b5d026075deb92f8f3a4ff7709d2bb777825d55`
- GameObject.cpp blob: `fb3e824e6b4ec9f6b615787a6bb5175e777c9fe6`
- Index: `IARTIE_22081_REFERENCE_FUNCTION_INDEX.csv`
- Indexed definitions: 205 PlayerObject, 352 GJBaseGameLayer, 239 GameObject.

## High-priority function locations

| Class | Method | Source line |
|---|---|---:|
| PlayerObject | updateMove | 8821 |
| PlayerObject | updateJump | 8308 |
| PlayerObject | updateStateVariables | 9761 |
| PlayerObject | updateInternalActions | 8303 |
| PlayerObject | collidedWithObject | 372 / 378 |
| PlayerObject | collidedWithSlopeInternal | 3600 |
| GJBaseGameLayer | processMoveActionsStep | 4600 |
| GJBaseGameLayer | updateTimeWarp | 11018 |
| GJBaseGameLayer | update | 12848 |
| GameObject | getObjectRect | 2657 |
| GameObject | slopeYPos | 5747 |

## Important source-quality warning

The iArtie repository has no declared license in GitHub repository metadata, so its source is not copied into Falkana. It is used only as a read-only reverse-engineering cross-reference alongside the pinned Geode 2.2081 bindings and the Android ARM64 Ghidra output.

Some iArtie entries are incomplete. In particular, its `GameObject::slopeYPos` implementation is an explicit TODO returning `0.0`; it is not usable and was not ported. Ghidra run 48 independently recovered the actual Android 2.2081 `GameObject::slopeYPos` bodies; see `GAMEOBJECT_SLOPE_Y_POS_BATCH_11_ARM64_EVIDENCE.md`. Any method used as behavioral evidence must be inspected individually and checked against the target Android binary.

## Current Ghidra 48 status

The fresh Android ARM64 inventory confirms `PlayerObject::updateMove` (Ghidra `0x0072B290`, 5,224 bytes) and `PlayerObject::updateJump` (`0x00734C40`, 4,224 bytes) are indexed but failed C decompilation. Their raw ARM64 disassembly is present in the new artifact. In contrast, `PlayerObject::updatePlayerForce`, `updateStaticForce`, `updateStateVariables`, `resetStateVariables`, `GJBaseGameLayer::update`, `processMoveActionsStep`, `updateTimeWarp`, and the three `GameObject::slopeYPos` overloads decompiled successfully.

## Immediate next targets

1. Recover the missing platformer movement branches in `PlayerObject::updateMove`, using ARM64 dataflow and Geode member declarations to map fields and constants.
2. Compare the existing Falkana `GameLayerFrameStep` against the full 2.2081 `GJBaseGameLayer::update` order; do not assume callback-name similarity means parity.
3. Resolve `GameObject::getObjectRect` and slope collision only from complete 2.2081 ARM64 evidence; do not use the placeholder `slopeYPos`.
