# Collision deferred queues — Batch 16 ARM64 evidence

## Source binary and functions

Source: Geometry Dash 2.2081 Android ARM64 `libcocos2dcpp.so`, SHA-256
`dda3752ab3a912fd2293561e157ecc98eca799056abd9223a331c1c514175df7`.

Ghidra run 49 artifact: `falkana-gd-apk-analysis-51989457986`.

- `GJBaseGameLayer::collisionCheckObjects`: Ghidra entry `0x0098B734`, 4,104 bytes, successful C decompilation.
- `GJBaseGameLayer::checkCollisions`: Ghidra entry `0x00994970`, 3,956 bytes, successful C decompilation.
- The two bodies were read directly from the run 49 decompiler output `decompiled/0x98b734.c` and `decompiled/0x994970.c`.

## Verified candidate classification

At the beginning of `collisionCheckObjects`, the player collision rectangle is fetched through vtable slot `+0x520`. For each object in the supplied vector, the original loop applies these rules in this order:

1. Skip object type 7.
2. Skip if byte flag `GameObject +0x28A` is set.
3. Skip if byte flag `GameObject +0x3BA` is set.
4. Type 0 and type `0x15` are appended to the first deferred queue at `GJBaseGameLayer +0x3200`; its count is `+0x31F4`.
5. Type 2 and type `0x2F` are appended to a *different* deferred queue at `GJBaseGameLayer +0x3220`; its count is `+0x3218`.
6. Only all other types enter the immediate candidate path: virtual `canCollideWithPlayer` at slot `+0x5F8`, collision rectangle selection, AABB or circle test, optional OBB SAT test, then `canTouchObject`.

The two deferred classes are not interchangeable. Types 0/`0x15` are later processed by `PlayerObject::collidedWithObject` in reverse insertion order, with the player rectangle refreshed after each accepted collision. Types 2/`0x2F` are later tested in a separate forward pass; an overlap either returns the collision result when the caller's flag is set or invokes the game-layer callback at vtable slot `+0x500` and returns.

For the immediate path, type `0x19` first requests the special collision rectangle through vtable slot `+0x528` with arguments (2,2); the normal object rectangle is restored for subsequent slope collision dispatch. Other objects use vtable slot `+0x520`. The float at `GameObject +0x374` selects AABB (<= 0) versus `playerCircleCollision` (> 0). The optional OBB check is gated by byte `GameObject +0x2E8` and the game setting at `GJBaseGameLayer +0xE08 +0x1B7`. `canTouchObject` is called only after these geometric tests.

## Batch 16 code change

The previous engine-independent `CollisionCandidatePipeline::collect` correctly deferred types 0 and `0x15`, but incorrectly allowed types 2 and `0x2F` to flow through the immediate candidate geometry path. This disagreed with the Android binary.

Corrected it by adding `CollisionCallbacks::queueDeferredSecondary` and routing types 2/`0x2F` into that separate callback immediately after the first two deferred types and before `canCollide`, rectangle selection, circle/OBB checks, or `canTouch`.

Updated `tests/gameplay/collision_pipeline_tests.cpp` to assert:
- types 0/`0x15` still reach only the primary deferred callback;
- types 2/`0x2F` reach only the secondary deferred callback;
- neither secondary type is returned as an immediate candidate;
- original immediate candidates and type-`0x19` special rectangle behavior remain intact.

## Scope and remaining work

This batch repairs the **classification boundary only**. It does not claim the complete deferred processing passes or the large type-specific action switch are ported. The next reconstruction slices should implement and test the exact `checkCollisions` deferred-pass ordering and then recover the `collisionCheckObjects` object-type dispatch table (portals, rings, triggers, slopes, coins, dual portals, teleporters, etc.) with explicit engine callbacks. Keep game side effects behind callbacks until the actual Axmol/GD runtime adapters are wired.

Do not simplify the two deferred queues into one list, process both in the same direction, or route type 2/`0x2F` through the ordinary `canCollide` path.
