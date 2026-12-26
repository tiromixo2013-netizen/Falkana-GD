# Collision deferred queues — Batch 16 ARM64 evidence

## Source binary and functions

Source: Geometry Dash 2.2081 Android ARM64 `libcocos2dcpp.so`, SHA-256
`dda3752ab3a912fd2293561e157ecc98eca799056abd9223a331c1c514175df7`.

Ghidra run 49 artifact: `falkana-gd-apk-analysis-51989457986`.

- `GJBaseGameLayer::collisionCheckObjects`: Ghidra entry `0x0098B734`, 4,104 bytes, successful C decompilation.
- `GJBaseGameLayer::checkCollisions`: Ghidra entry `0x00994970`, 3,956 bytes, successful C decompilation.
- Bodies inspected: `decompiled/0x98b734.c` and `decompiled/0x994970.c`.

## Verified candidate classification

At the beginning of `collisionCheckObjects`, the player collision rectangle is fetched through vtable slot `+0x520`. For each object in the supplied vector, the original loop applies these rules in this order:

1. Skip object type 7.
2. Skip if byte flag `GameObject +0x28A` is set.
3. Skip if byte flag `GameObject +0x3BA` is set.
4. Type 0 and type `0x15` are appended to the first deferred queue at `GJBaseGameLayer +0x3200`; its count is `+0x31F4`.
5. Type 2 and type `0x2F` are appended to a different deferred queue at `GJBaseGameLayer +0x3220`; its count is `+0x3218`.
6. Only all other types enter the immediate candidate path: virtual `canCollideWithPlayer` at slot `+0x5F8`, collision rectangle selection, AABB or circle test, optional OBB SAT test, then `canTouchObject`.

The two deferred classes are not interchangeable. Types 0/`0x15` are later processed by `PlayerObject::collidedWithObject` in reverse insertion order, with the player rectangle refreshed after each accepted collision. Types 2/`0x2F` are later tested in a separate forward pass; an overlap either returns the collision result when the caller's flag is set or invokes the game-layer callback at vtable slot `+0x500` and returns.

For the immediate path, type `0x19` first requests the special collision rectangle through vtable slot `+0x528` with arguments (2,2); the normal object rectangle is restored for subsequent slope collision dispatch. Other objects use vtable slot `+0x520`. The float at `GameObject +0x374` selects AABB (<= 0) versus `playerCircleCollision` (> 0). The optional OBB check is gated by byte `GameObject +0x2E8` and the game setting at `GJBaseGameLayer +0xE08 +0x1B7`. `canTouchObject` is called only after these geometric tests.

## Batch 16 code change

The previous engine-independent `CollisionCandidatePipeline::collect` correctly deferred types 0 and `0x15`, but incorrectly allowed types 2 and `0x2F` to flow through the immediate candidate geometry path. Corrected this by adding `CollisionCallbacks::queueDeferredSecondary` and routing types 2/`0x2F` into that separate callback before `canCollide`, rectangle selection, circle/OBB checks, or `canTouch`.

Tests assert that types 0/`0x15` reach only the primary deferred callback; types 2/`0x2F` reach only the secondary callback; neither secondary type is returned as an immediate candidate; and normal immediate candidates plus type-`0x19` special-rectangle behavior remain intact.

## Correction: forward immediate dispatch vs reverse deferred pass

The reverse loop at the end of the first deferred stage in `checkCollisions` is **not** the immediate-candidate pass. `collisionCheckObjects` handles ordinary candidates inline while scanning its input vector from index 0 upward. It executes each type-specific effect at that point and refreshes player bounds only in explicit slope/ring paths that jump to the common refresh label.

After all spatial buckets and the extra object list have been scanned, `checkCollisions` walks the primary type-0/`0x15` queue from `count - 1` down to zero. It skips group-disabled objects, checks current player/object rectangles, optionally calls `PlayerObject::testForMoving` for moving objects, then calls `PlayerObject::collidedWithObject` and refreshes the player rectangle after each accepted object.

The API was corrected:

- Renamed the misleading `CollisionImmediatePass` abstraction to `CollisionDeferredObjectPass`.
- Its input is now explicitly the already-built primary deferred queue; it no longer calls `CollisionCandidatePipeline::collect`.
- It retains reverse iteration and post-resolution player-bounds refresh, which belong to this deferred pass.
- The immediate candidate collector preserves source-vector order, ready for a separate forward type-dispatch adapter.

The regression test now passes type 0 and type `0x15` deferred objects and verifies reverse callback order with a bounds refresh after each resolution. This prevents accidentally reverse-processing ordinary portal/ring/trigger/slope candidates.

## Scope and remaining work

This batch repairs the classification and pass-ownership boundary only. It does not claim the complete deferred processing passes or the large type-specific action switch are ported. Next: implement and test the exact `checkCollisions` deferred-pass eligibility rules, then recover the `collisionCheckObjects` object-type dispatch table (portals, rings, triggers, slopes, coins, dual portals, teleporters, etc.) behind explicit engine callbacks.

Do not merge the two deferred queues, process both in the same direction, or route type 2/`0x2F` through the ordinary `canCollide` path.

## Batch 17 — exact primary deferred-pass gates

The run49 body at `0x994970` was re-opened and the primary deferred loop (after the spatial-bucket scan and extra-object list) was translated in source order:

1. The loop walks the primary queue from `count - 1` down to zero.
2. `GameObject::getGroupDisabled()` is checked first; disabled objects are skipped without calling `testForMoving` or collision resolution.
3. If the player moving-collision context is still enabled and signed short `GameObject +0x480 > 0`, call `PlayerObject::testForMoving(player, deltaSeconds, object)`. The context is then overwritten with the logical negation of that return value. Once a call returns true, later moving objects do not call it in this pass.
4. Compare the cached player rectangle edges against `GameObject::getObjectRectPointer()`. The rejection conditions are strict (`player.maxX < object.minX`, etc.), so edge-touching counts as overlap.
5. On overlap, call `PlayerObject::collidedWithObject(player, deltaSeconds, object)`, then fetch the player's current rectangle again and refresh all four cached edges before continuing.

Batch 17 adds explicit candidate snapshots for the signed moving-object count and group-disabled state, injectable live group-disabled and `testForMoving` callbacks, the initial moving-context input, and the remaining context in the pass result. Tests cover group-disabled short-circuiting, the moving-test call order/argument, and the one-way context clear after a successful moving test.

The engine adapter must populate the initial context from the observed `PlayerObject +0x5F0` / `+0x648` relationship, supply the real `testForMoving` and `collidedWithObject` calls, and refresh the actual player rectangle through the callback. This remains a logic port with engine callbacks, not yet a live Geode/Axmol PlayerObject binding.

## Batch 18 — separate secondary queue pass (types 2 and 0x2F)

The tail of Ghidra's `GJBaseGameLayer::checkCollisions` at `0x994970` was inspected directly from the preserved decompilation. After the primary reverse queue and placed-checkpoint removal, the secondary queue is processed independently:

1. Refresh the player's collision rectangle through vtable slot `+0x520` and call PlayerObject vtable slot `+0x610` once before scanning.
2. Iterate `GJBaseGameLayer +0x3220` in forward insertion order using count `+0x3218`.
3. Skip `GameObject::getGroupDisabled()` objects.
4. Read `GameObject::getObjectRectPointer()`. If `GameObject +0x374 <= 0`, use inclusive rectangle-edge overlap. Otherwise call `playerCircleCollision(layer, player, object)`.
5. If overlap passes and byte `GameObject +0x2E8` is set, perform two-way `OBB2D::overlaps1Way` when the rotated-collision setting at `GJBaseGameLayer +0xE08 +0x1B7` is false OR the circle radius is non-positive. Both directions must pass.
6. On the first collision, if `param_3` is true, return success without the layer callback. Otherwise call GJBaseGameLayer vtable slot `+0x500` with (layer, player, object), then return success. In either early-return path, `PlayerObject::postCollision` is not called.
7. Only if no secondary candidate collides, call `PlayerObject::postCollision(player, deltaSeconds, layer +0x3778)` and return false.

Batch 18 introduces `CollisionSecondaryObjectPass`, deliberately separate from the primary reverse pass. Its callbacks expose the one-time +0x610 preparation, group-disabled query, object-rect lookup, circle test, two-way OBB predicate, layer callback, and postCollision hook. Tests cover forward order/first-hit behavior, disabled-object skipping, both early-return modes, circle-vs-rectangle selection, OBB rejection, and the exact setting/radius OBB gate.

This is still an engine-independent pass with callbacks. The Axmol adapter must bind the actual vtable operations and object state before this becomes live runtime behavior.

The no-hit tail forwards the exact boolean at `GJBaseGameLayer +0x3778` into `PlayerObject::postCollision(player, deltaSeconds, flag)`. The pass API therefore carries this flag explicitly rather than hiding it in an adapter closure; tests assert it is forwarded only on the no-collision path.


## Batch 19 — recovered immediate object-type dispatcher

Source: Android 2.2081 Ghidra decompilation, `GJBaseGameLayer::collisionCheckObjects`, ELF VA `0x98B734`, source switch after `canTouchObject`.

Implemented `CollisionObjectAction classifyCollisionObjectType(int)` in the engine-independent gameplay core. It preserves the distinct dispatch families observed in the original switch:

- Gravity portals: 3 / 4.
- Flight/cube/roll/robot/spider mode portals: 5, 6, 0x10, 0x13, 0x1A, 0x1B, 0x21, 0x29.
- Bump and gravity-bump: 8, 9, 0x22, 0x2C / 10.
- Ring family: 0x0B, 0x0C, 0x0D, 0x1D, 0x20, 0x23–0x26, 0x2B; special ring 0x2E remains distinct.
- Gravity flip: 0x0E / 0x0F; reverse gravity 0x2A.
- Scale: 0x11 / 0x12.
- Triggers: 0x14 / 0x2D; spawn trigger 0x1E.
- Coin/item pickup paths: 0x16 / 0x1F.
- Dual mode: 0x17 / 0x18.
- Slope: 0x19; teleport: 0x1C; touched object: 0x28.
- Deferred queues remain separate: 0 / 0x15 primary; 2 / 0x2F secondary.
- Type 0x27 is explicitly ignored, matching the empty switch case. Unknown types map to Ignored.

This batch adds a type-to-action taxonomy and regression coverage. It does NOT yet execute each action's side effects or reproduce per-case eligibility guards, event IDs, player-state mutations, shine effects, trigger destruction, or vtable calls. Those remain the next implementation layer and must be wired through verified Geode/Axmol adapters. In particular, some families share a high-level action but have distinct original guards; the taxonomy intentionally does not erase those distinctions from the evidence.

Tests cover all grouped aliases above plus deferred families and ignored cases.


## Batch 20 — immediate collision side-effect metadata

Source: the full Ghidra body for `GJBaseGameLayer::collisionCheckObjects`, ELF VA `0x98B734`. This batch extends Batch 19's taxonomy with a per-original-type descriptor (`describeCollisionObjectDispatch`) so shared action families no longer imply shared guards or side effects.

The descriptor records the recovered activation guard, mode identifier where applicable, game-event ID, portal-position capture, `playerWillSwitchMode`, shine, object activation/consumption/destruction, post-collision player-bounds refresh, unique-coin conditional, and the transient dual-mode flag. Important exact distinctions include:

- Type 3 / 4: `canBeActivatedByPlayer`; flip normal/inverted gravity; capture portal position and portal pointer; shine; invoke portal vtable +0x5F0; events 0x32 / 0x33. The normal/inverted branch also conditionally calls layer vtable +0x598 based on player dual state and portal +0x404.
- Type 5 / 0x13: `canBeActivatedByPlayer`, `playerWillSwitchMode`, then `switchToFlyMode` with the original object type as mode argument; shine and portal vtable +0x5F0.
- Type 6: same activation and pre-switch callback, capture portal position, `switchedToMode(6)`, `modeDidChange()`, shine, portal vtable +0x5F0.
- Type 0x1A / 0x29: additionally require layer byte +0x310E == 0 before activation; they use the fly-mode switch path with the original type.
- Types 0x10 / 0x1B / 0x21: activation + `playerWillSwitchMode`, then roll/robot/spider-specific switch routine; shine and portal vtable +0x5F0.
- Types 0x0E / 0x0F: require editor byte +0x310C == 0 and activation; capture portal position; toggle flipped state; shine; portal vtable +0x5C0; events 0x35 / 0x36.
- Types 0x11 / 0x12: activation; capture portal position; toggle mini/normal scale; shine; portal vtable +0x5F0; events 0x37 / 0x38.
- Type 0x16: only when layer byte +0x3250 == 0; portal vtable +0x500 then +0x5C0, destroy object, perform unique-coin check and conditional pickup, event 0x3E.
- Type 0x1F: same editor gate; trigger-ID de-duplication gates vtable +0x500, unique-coin pickup and event 0x3E; object consumption/destruction still occurs on the non-editor path even when the trigger ID was already seen.
- Type 0x1E: trigger-ID de-duplication gates ID storage, optional spawn remap when object +0x3F4 == 0x4F4, vtable +0x500 and event 0x3F. Portal vtable +0x5C0 and object destruction occur even when the trigger ID was already seen.
- Type 0x17 / 0x18: capture portal position; dual-mode toggle on/off; type 0x17 brackets the call with manager byte +0xA78 = 1 then 0; shine; portal vtable +0x5C0; events 0x39 / 0x3A.
- Type 0x1C: activation; event 0x3B occurs before `teleportPlayer`; then player collision bounds are refreshed.
- Type 0x2A: activation; reverse current gravity; capture portal position; shine; portal vtable +0x5F0; event 0x34.
- Type 0x19 (slope) and 0x2E (special ring) refresh player bounds after their handler. Regular bump/ring/trigger/touch families dispatch to their dedicated routines without the portal side-effect sequence.

The code added here is a data contract for the future adapter, not an execution engine. It does not yet invoke these handlers, reproduce the full branch-local state mutation, or bind the raw object vtable slots to Axmol. Some branch details (for example type 3/4 dual-layer notification and spawn remap allocation) remain explicit adapter work. The tests assert representative guard/event/side-effect distinctions and the ignored 0x27 case.
