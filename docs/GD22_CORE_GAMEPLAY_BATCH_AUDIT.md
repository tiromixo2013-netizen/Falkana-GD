# GD 2.2081 core gameplay batch: control-flow evidence

This batch re-runs the audit against the exact symbol-bounded Android ARM64 disassembly for the pinned 2.2081 APK (SHA-256 `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`).

## Exact function workload

| Routine | ELF VA | Bytes | Instructions | Branches | Calls |
|---|---:|---:|---:|---:|---:|
| PlayerObject::updateJump | 0x00634c40 | 4,284 | 1,071 | 241 | 88 |
| PlayerObject::updateMove | 0x0062b290 | 5,512 | 1,378 | 357 | 66 |
| PlayerObject::update | 0x0063f4d8 | 3,324 | 831 | 154 | 93 |
| PlayerObject::flipGravity | 0x0062e7d8 | 520 | 130 | 23 | 14 |
| PlayerObject::hitGround | 0x0062cfd0 | 1,664 | 416 | 74 | 53 |
| PlayerObject::preSlopeCollision | 0x00633270 | 1,252 | 313 | 47 | 36 |
| GJBaseGameLayer::update | 0x0089d808 | 4,392 | 1,098 | 125 | 127 |
| GJBaseGameLayer::collisionCheckObjects | 0x0088b734 | 4,132 | 1,033 | 113 | 172 |
| GJBaseGameLayer::checkCollisions | 0x00894970 | 3,956 | 989 | 143 | 114 |
| **Total** | | **29,036** | **7,259** | **1,277** | **763** |

Machine-readable compact inventory: `docs/gd22-critical-function-inventory.json`.

## What this proves—and what it does not

- The player update, movement, jump, gravity, ground-contact, and layer collision paths are not interchangeable with the existing compact `PlayerMotionKernel` or the generic AABB helpers.
- The layer collision path alone contains 256 branches and 286 calls across `collisionCheckObjects` and `checkCollisions`; a single rectangle-intersection helper cannot reproduce its dispatch and side effects.
- Candidate object offsets are useful for cross-referencing constructors, reset functions, and callsites. They are not field definitions: the current static scanner does not prove register alias lifetime, object ownership, or semantic type.
- The existing direct adapters for small verified routines remain valid as narrow ports. The larger routines remain gated from the live runtime until their field map, virtual dispatch, manager side effects, and deterministic reference traces are verified.
- Render transforms must consume the authoritative player/object state after simulation. The current original-level sprite placement is static level rendering, not a live player transform implementation.

## Required order for the implementation batch

1. Reconcile every candidate player field against constructor/init/reset paths and all relevant callsites.
2. Port player update/move/jump/gravity/ground transitions with exact branch and call ordering.
3. Port collision candidate dispatch and object-specific collision side effects, retaining the original virtual-call contract.
4. Feed the authoritative state into the render transform bridge and motion/depth history.
5. Add deterministic traces against the original reference behavior before enabling the runtime phases.

No approximate callbacks are installed to make readiness appear green. The runtime stays fail-closed until these owners are real.


## Exact gravity routine evidence added

`Core/Gd22FlipGravityManifest.h` now records all 14 direct callsites and 17 explicit `x19)-based memory operations in `PlayerObject::flipGravity(bool,bool)`, with original instruction addresses and raw offsets. `Core/tests/gd22_flip_gravity_manifest_tests.cpp` checks the function bounds, sorted instruction records, and representative entries.

This manifest is an executable evidence index, not a replacement gravity implementation. The game-event, collision-log, scale/art, streak, portal and rotation side effects still need real state/manager implementations before the runtime can enable gravity transitions.


## Exact streak activation port added

`PlayerObject::activateStreak()` is now represented by `Gd22ActivateStreak`, with the verified 224-byte ELF range at `0x006295b0`. The port preserves the level-flipping / GameManager / player-flag gate, the `+0x950` active-state write, and the conditional HardStreak effect sequence. The virtual slot at vtable offset `+0x380` remains an opaque call record with argument `-1`; no semantic method name is guessed.

This is a tested control-flow/effect plan and adapter boundary only. It does not execute live Cocos streak objects or connect raw PlayerObject memory. See `docs/GD22_ACTIVATE_STREAK.md`.
