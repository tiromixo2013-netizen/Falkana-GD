# GD 2.2081 ARM64 player and collision control-flow audit

Source: exact symbol-bounded AArch64 disassembly extracted from the SHA-256-verified Geometry Dash 2.2081 Android APK:
`51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`.

The instruction ranges are ELF virtual addresses and sizes from the original symbol table. Counts below were generated from the exact disassembly artifact, not estimated from source names.

| Original routine | ELF VA | Size | Branches | Calls |
|---|---:|---:|---:|---:|
| PlayerObject::updateJump | 0x00634c40 | 4,284 B | 241 | 88 |
| PlayerObject::updateMove | 0x0062b290 | 5,512 B | 357 | 66 |
| PlayerObject::update | 0x0063f4d8 | 3,324 B | 154 | 93 |
| PlayerObject::flipGravity | 0x0062e7d8 | 520 B | 23 | 14 |
| PlayerObject::hitGround | 0x0062cfd0 | 1,664 B | 74 | 53 |
| PlayerObject::preSlopeCollision | 0x00633270 | 1,252 B | 47 | 36 |
| PlayerObject::collidedWithObjectInternal | 0x0062ea78 | 6,768 B | 342 | 180 |
| GJBaseGameLayer::update | 0x0089d808 | 4,392 B | 125 | 127 |
| GJBaseGameLayer::collisionCheckObjects | 0x0088b734 | 4,132 B | 113 | 172 |
| GJBaseGameLayer::checkCollisions | 0x00894970 | 3,956 B | 143 | 114 |
| GJBaseGameLayer::updateTimeMod | 0x0085b220 | 120 B | 4 | 3 |
| GJBaseGameLayer::processMoveActionsStep | 0x0089d1b4 | 304 B | 7 | 10 |

## Consequences for the port

- The main player update functions are large, branch-heavy routines with many internal calls. Replacing them with the current compact PlayerMotionKernel would discard substantial original behavior.
- Collision is not one AABB predicate: the original object and layer routines contain hundreds of branches/calls and depend on GameObject virtual dispatch, object bounds, OBB state and mutable layer/player state.
- The native function ranges are now encoded in `Core/Gd22NativeFunctionManifest.h`, with compile-time and unit-test checks so future ports cannot silently drift to wrong addresses or sizes.
- `tools/gd22_cfg_audit.py` regenerates a machine-readable call/branch/candidate-offset inventory from the exact disassembly artifact.

## Offset caution

The script reports candidate offsets only when a memory operand uses a register copied from incoming `x0`. It does not perform full register-liveness analysis. Such offsets are not field names and must be cross-checked against `PlayerObject::init`, reset paths, and all relevant callsites before use.

## Additional exact direct port

`PlayerObject::hitGroundNoJump(GameObject*, bool)` (ELF `0x0062d670`, 68 bytes) is now represented by `Gd22HitGroundNoJump.h`. The wrapper calls the hit-ground callback with a null object and the original boolean, then restores the exact three saved fields at offsets `+0x999`, `+0x9e4`, and `+0x9e8`. A test mutates all three fields inside the callback and verifies restoration, including exception unwinding. The raw offset names are deliberately retained; no unverified semantic labels are assigned.


- `PlayerObject::playerIsMovingUp()` (ELF `0x0062537c`, 28 bytes) is now a strict sign predicate: positive Y velocity for normal gravity and negative Y velocity for flipped gravity. Tests cover both signs, signed zero, and NaN.
- `PlayerObject::resetCollisionValues()` (ELF `0x006232e4`, 24 bytes) clears exactly four doubles at offsets `+0x930`, `+0x938`, `+0x940`, and `+0x948`.
- All three small direct ports are exported through `Gd22DirectPortBatch.h`.

## Additional exact manager ports

- `GJBaseGameLayer::updateTimeMod(float,bool,bool)` (ELF `0x0085b220`, 120 bytes) now has a typed adapter preserving the original branch: either store the layer time-mod and flag, or clear those stored values and apply the time-mod to player 1 and conditionally player 2. Tests verify write/reset order and the secondary-player branch.
- `GJBaseGameLayer::processMoveActionsStep(float,bool)` (ELF `0x0089d1b4`, 304 bytes) now has an ordered callback adapter for the exact manager call sequence: reset step counters, mark move command nodes, dynamic actions before transforms, transform actions, rotation actions, dynamic actions after transforms, move actions, player follow, advanced follow, follow, area actions, and the conditional quick position update. Tests verify the sequence and reject incomplete callback sets.
- These are exact orchestration contracts, not fake implementations of the managers. Their callbacks still need concrete game-state owners before the live runtime can enable them.

- `PlayerObject::updateInternalActions(float)` (ELF `0x00631f4c`, 12 bytes) now forwards the frame delta to the player's action manager with the original `false` flag.
- `PlayerObject::gameEventTriggered(int,int)` (ELF `0x00623f78`, 24 bytes) now preserves the null-layer early return and forwards event ID, player ID (original offset `+0x384`), and extra argument in original order.
- Both forwarding paths are exported in the direct-port batch and have dedicated tests.

## Runtime integration status

The active Axmol level scene owns the guarded GD22 runtime host, but the 15 phase callbacks remain intentionally uninstalled. No approximate player movement or AABB collision has been connected to the live scene. The next implementation gate is a field/branch map cross-checked against constructor/reset code, followed by deterministic reference traces and only then authoritative player rendering.
