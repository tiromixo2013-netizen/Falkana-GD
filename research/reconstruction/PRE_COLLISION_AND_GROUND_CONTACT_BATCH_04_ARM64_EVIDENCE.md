# Pre-collision reset and ground-contact response — batch 04

Date: 2026-12-26  
Target: Geometry Dash 2.2081 Android64, `libcocos2dcpp.so`  
Ghidra image base: `0x00100000`; ELF VA = Ghidra VA - `0x00100000`.

## Primary recovered routines

| Routine | Ghidra VA | ELF VA | Body bytes |
|---|---:|---:|---:|
| `PlayerObject::hitGround(GameObject*, bool)` | `0x0072CFD0` | `0x0062CFD0` | 1,620 |
| `PlayerObject::preCollision()` | `0x00733130` | `0x00633130` | 320 |

Source: exact Ghidra decompiler outputs `Ghidra-Decompilation/libcocos2dcpp/decompiled/0x72cfd0.c` and `0x733130.c` in the analysis archive, checked against the matching ELF literal pool.

## A. Exact hitGround gameplay transitions

1. Read signed `int16_t GameObject +0x3E6`, or zero for null; sign-extend to `PlayerObject +0x9C4`.
2. Save the pre-reset vertical velocity from `+0x978`; clear `+0xAF8`; call `flipMod()`.
3. Only when `GJBaseGameLayer* +0xC18` is non-null and byte flag `+0x994` is false, perform the falling-event chain in strict order:
   - `playerIsFalling(-14)` → event 5
   - else `playerIsFalling(-8)` → event 4
   - else `playerIsFalling(-4)` → event 3
   - else `playerIsFalling(-1)` → event 2 if old `+0x9E4` is false, otherwise event 1.
4. In the same game-layer gate, if float `+0xC34` is nonzero, calculate `abs(+0xC34 - playerY)`. For positive deltas, use strict thresholds:
   - greater than 450 → event `0x44`
   - else greater than 300 → event `0x43`
   - else greater than 150 → event `0x42`
   - else greater than 7.5 → event `0x41`.
   Clear `+0xC34` after processing, including when the delta is too small to emit.
5. Unconditionally call `setYVelocity(0.0, type)` and clear `+0xAE9`.
6. Save the original velocity test: if `oldVelocity * flipMod() <= 5.0`, set `+0x999=1` and copy double `+0xA70` to `+0x9E8`.
7. Set `+0x9E4=1`, `+0xA01=!param_2`, `+0x7C8=1`, and integer `+0xAAC=2`.

The particle-system selection/reset, streak point, animated landing art, rotation cleanup, and final player-position capture remain engine/presentation side effects and are not claimed as ported by this batch.

## B. Binary constants verified in the ELF

The literal pool at ELF VA `0x0062D658` contains consecutive float values:
- `0x0062D658` = 450.0f
- `0x0062D65C` = 300.0f
- `0x0062D660` = 150.0f
- `0x0062D664` = 90.0f

The hitGround event-delta comparisons use the first three values and literal 7.5f. The 90.0f value is used in the particle-system branch. The double at `0x0062D668` is not assigned a semantic name in this batch.

## C. Exact preCollision state-reset order

The recovered `PlayerObject::preCollision()` performs:
1. `+0xB08 = +0x9E4`.
2. Clear byte `+0x820`.
3. `+0x989 = +0x988`, then clear `+0x988`.
4. Zero four doubles at `+0x930,+0x938,+0x940,+0x948`.
5. If `+0x9E4` is true, `+0xB29` and `+0xB2A` are false, and signed int `+0xB0C > 0): clear `+0xB0C` and copy double `+0xA70` to `+0xB10`.
6. If byte `+0x659` is false, set it true; otherwise clear pointer `+0x660`.
7. Free the linked nodes rooted at `+0x6D8) in next-pointer order.
8. Zero the pointer array at `+0x6C8` for `+0x6D0` pointer entries (count × 8 bytes on ARM64).
9. Clear `+0x6E0` and `+0x6D8`.
10. If `+0x660` remains non-null, read its 32-bit key at object offset `+0x384` and insert it into the freshly cleared collision map.
11. If `+0x668` is non-null, read its `+0x384` key and insert it too.

The implementation exposes cleanup and map operations as ordered adapter callbacks. It does not dereference Android object addresses in the portable gameplay core.

## D. Code added in this batch

- `PlayerPreCollisionState` and `PlayerPreCollision::run` implement the state writes and exact callback ordering above.
- `GroundContactSystem::hit` now applies the game-layer/`+0x994` event gate, the four falling thresholds, moving-ground events `0x41..0x44`, signed event material, unconditional velocity reset, and saved-velocity `+0x999/+0x9E8` transition.
- Regression tests cover callback order, both remembered-object branches, conditional `+0xB0C` reset, event thresholds, gate suppression, signed event ID, and saved velocity.

## E. Remaining gaps

Still not ported: particle emitter behavior, streak/animation/rotation cleanup, exact `stopRotation`/action side effects, complete moving-platform state semantics beyond the observed event delta, and full object collision resolution. The next large unit is `collidedWithObjectInternal` (6,728 bytes): split it into support/slope contacts, vertical and head contacts, moving objects, hazards, portal/trigger activation, and safe-flip branches. Do not claim collision parity until these are integrated with the grouped collision traversal and device tests.
