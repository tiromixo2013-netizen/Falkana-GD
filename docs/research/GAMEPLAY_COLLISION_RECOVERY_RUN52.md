# Gameplay collision recovery — Run 52

Source
- Repository: tiromixo2013-netizen/Falkana-GD
- Branch: toolchain/reverse-engineering-lab
- Workflow run: 52831739957
- Artifact: falkana-targeted-ghidra-recovery-52831739957
- Artifact SHA-256: 13c929cb97528b828705371b0e5a927d86d2232ed03798fa01ce1776d64700e5
- Binary: Android ARM64 `libcocos2dcpp.so`

## Newly recovered C functions

| Function | VA | Body bytes | Status |
|---|---:|---:|---|
| `GJBaseGameLayer::collisionCheckObjects` | `0x0098b734` | 4104 | C |
| `GJBaseGameLayer::checkCollisions` | `0x00994970` | 3956 | C |
| `GJBaseGameLayer::checkCollisionBlocks` | `0x0095b57c` | 472 | C |
| `GJBaseGameLayer::destroyObject` | `0x0098b248` | 288 | C |
| `GJBaseGameLayer::removeObjectFromSection` | `0x00960b54` | 436 | C |

These are original-binary decompilation outputs. They are not yet a Falkana port or runtime-parity proof.

## collisionCheckObjects: verified pipeline

1. Reads the player's collision rectangle through the player vtable slot at `+0x520`, then caches min/max X/Y.
2. Iterates the supplied candidate vector in its existing order.
3. Skips objects whose object type is 7, whose byte at object offset `+0x28A` is set, or whose byte at `+0x3BA` is set.
4. Types 0 and 0x15 are appended to a layer-owned vector at offsets around `+0x3200`; they do not go through the normal per-object activation branch in this function.
5. Other objects first pass the virtual `should collide with player`-like check at vtable offset `+0x5F8`.
6. For ordinary rectangular objects, a broad-phase AABB overlap test compares object bounds against the cached player bounds. Objects with positive `+0x374` use `playerCircleCollision` instead.
7. When the object/player collision-shape flag at `+0x2E8` requires it, the code obtains both OBBs and runs `OBB2D::overlaps1Way` in both directions (a separating-axis test pattern). Failed OBB overlap rejects the candidate.
8. `canTouchObject` gates the subsequent type-specific action dispatch.
9. The dispatch includes gravity portals, mode portals, bump/grav-bump objects, rings, flip triggers and other effect-object cases. It calls the gameplay methods and trigger/event callbacks in the original order.

Important: the function consumes a prebuilt candidate vector; it does not itself establish the spatial partition or prove that all candidates are present. Candidate ordering and the special type-0/type-0x15 path must be preserved when reconstructing the caller.

## checkCollisions: verified responsibilities

- Starts by preserving and clearing a player collision-state byte, then calls `PlayerObject::preCollision`.
- Computes player half-height and scale-related vertical margins, and branches on flight/roll/spider/gravity state.
- Handles lower and upper world/portal bounds, including safe-flip and head-hit logic.
- Corrects player position through the player's virtual position setter and invokes `hitGround`, `pushDown`, and `updateCollide` where the original branches require them.
- Reads/writes player fields including `+0xAC8`, `+0x9E4`, and mode/gravity bytes. Their broader semantics should not be inferred from this function alone.
- This routine is substantially more than an AABB test: it contains stateful vertical boundary response and mode-dependent collision resolution.

## checkCollisionBlocks

The narrow block-list pass:
- Reads the candidate object's group/section-related integer at `+0x384) (Ghidra byte notation `param_1 + 900`).
- Uses the object's rectangle and the player's rectangle for AABB rejection.
- Rejects same-group candidates.
- If either object requests oriented collision handling, checks OBB overlap in both directions.
- Calls the layer's virtual collision-block handler with the two objects' identifiers at `+0x680`.

## Object removal / destruction ordering

- `destroyObject` performs pickup particle/effect handling when applicable, calls `GameObject::playDestroyObjectAnim`, then `GameObject::destroyObject`, and emits a game event for object type `0x15`.
- `removeObjectFromSection` removes entries using swap-with-last array updates and repairs stored indices. It has separate paths for special object type `0x718`, type 7, and normal objects, including a section bitset update. This is not a stable-order erase.

## Porting constraints and next work

- Keep broad-phase candidate generation separate from narrow-phase shape tests.
- Preserve input candidate order and the two-direction OBB overlap checks.
- Keep collision-trigger callbacks and object destruction/removal ordering serial and deterministic.
- Do not parallelize state-mutating collision dispatch, RNG, player callbacks, or object deletion. Parallel broad-phase read-only candidate generation may be considered only after stable snapshots and deterministic merge ordering exist.
- Next inspect the caller that constructs the candidate vectors, the section/grid indexing functions, and the remaining `collisionCheckObjects` dispatch cases. Then map these routines to existing Falkana collision code before changing implementation.
