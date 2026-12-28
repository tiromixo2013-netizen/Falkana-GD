# Geometry Dash 2.2081 collision pipeline recovery

Source: ARM64 `libcocos2dcpp.so`, targeted Ghidra runs
[`52318731978`](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/52318731978) and
[`52322421882`](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/52322421882).
The second artifact includes the recovered comparator C body.

## Recovery status

The targeted pass covered 27 functions. Two collision functions produced C output:
- `GJBaseGameLayer::collisionCheckObjects` at `0x0098b734` (4,104 body bytes).
- `GJBaseGameLayer::checkCollisions` at `0x00994970` (3,956 body bytes).

The other 25 targets did not produce C in this pass; their normalized decompiler output is P-code, with ARM64 assembly and xrefs also exported. P-code/assembly are evidence for further reconstruction, not a completed C++ implementation. The run's success means the extraction job completed, not that all 27 functions decompiled to C.

## Recovered broadphase and narrowphase structure

### `collisionCheckObjects`

Observed behavior from the decompiler output:

1. Reads the player's current collision rectangle and caches its min/max X/Y bounds.
2. Iterates the supplied candidate vector in its existing order.
3. Skips objects with object type `7`, the byte flag at object offset `0x28a`, or the byte flag at `0x3ba`.
4. Routes object types `0` and `0x15` into a persistent candidate vector stored in the layer near offsets `0x3200..0x3210`.
5. Routes object types `2` and `0x2f` into a second candidate vector near `0x3220..0x3230`.
6. For other types, calls the object's player-collision predicate first. It then uses a rectangle overlap test when the object's float field at `+0x374` is non-positive; otherwise it calls `playerCircleCollision`.
7. When the object's flag at `+0x2e8` is set and the relevant game-layer option permits it, performs a two-axis OBB SAT check using `OBB2D::overlaps1Way(A,B)` and the reverse `overlaps1Way(B,A)`. Both directions must pass.
8. Calls `canTouchObject` before processing touch behavior. The recovered switch includes gravity portals (types `3` and `4`), ring objects (type `0x2e`), and other object cases. Portal handling records the portal position/object on the player, flips gravity, plays the shine effect, invokes the object's touch callback, and emits the corresponding game event.

The two candidate vectors are accumulated in the layer rather than immediately handled in this function. Their exact semantic names should remain provisional until matched against all consumers and field initialization.

### `checkCollisions`

Observed behavior:

1. Clears and saves player collision state, then calls `PlayerObject::preCollision`.
2. Computes player half-height and collision tolerances, including a scale adjustment when the player scale differs from 1.
3. Applies vertical lower/upper boundary checks and player-mode-specific handling. The decompile shows ground hits, head hits, safe-flip checks, velocity checks, and collision-state updates.
4. Before collision dispatch, sorts selected per-group object vectors with the comparator at `PTR_mIDCompSort_0132e6f0` using the standard introsort/insertion-sort path, then writes each sorted object's ordinal to its field at `+0x270`. This is a real ordering step and must not be omitted or replaced by arbitrary parallel ordering. The comparator body is now recovered as `Global::mIDCompSort` at `0x009547dc`: it compares the unsigned 32-bit value at `GameObject + 0x384` and returns true only when the left value is strictly less than the right value. Thus the sort is ascending by that field, with equality not treated as less-than. The pointer slot at `0x0132e6f0` resolves to this function. The semantic name of field `+0x384` remains unknown; do not label it as object ID without corroborating evidence.
5. Calls `collisionCheckObjects` for selected per-group vectors and later for an additional vector at layer offset `+0x35c8` (count at `+0x35e0`). The recovered direct xrefs include call sites at `0x00994e58` and `0x00995214`; the additional-vector call is also visible in the function body.
6. Filters disabled groups and tests either rectangle overlap or `playerCircleCollision`; flagged objects also receive the two-way OBB overlap check.
7. If the call is not in the non-mutating/test mode, dispatches the object collision callback through the layer vtable.
8. Removes the placed checkpoint when the player state requires it, and calls `PlayerObject::postCollision` on the normal completion path.

The exact meanings of several raw player/layer offsets and some decompiler-generated temporary types are not assigned here. They must be resolved through constructor/init writes, getters/setters, and the remaining callers before introducing named fields.

## Section-vector sorting recovery

The follow-up run [`52324461954`](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/52324461954) successfully recovered `GJBaseGameLayer::sortSectionVector` at `0x00995d80` as C (756 body bytes).

Observed behavior:

- It walks two parallel families of section buckets: the first uses layer vector storage at `+0x3598/+0x35a0` and companion per-bucket count/index data rooted at `+0x3640`; the second uses `+0x35b0/+0x35b8` with companion data rooted at `+0x3658`.
- Each non-null section bucket contains one or more vectors of object pointers. Each non-empty vector is sorted with the same `mIDCompSort` comparator using the C++ introsort/insertion-sort implementation.
- After sorting each vector, it writes the zero-based position of each object into that object's integer field at `+0x270`.
- The first family is typed by Ghidra as `GameObject*`; the second as `EffectGameObject*`. The comparator accepts both through `GameObject*` references.
- The recovered xrefs show `sortSectionVector` called from `PlayLayer::resetLevel` at `0x006e57c4`. The direct decompilation of `PlayLayer::resetLevel` (entry `0x006e5158`) shows this sequence: call `GJBaseGameLayer::resetLevelVariables` (`0x0098a930`), iterate the level's object collection, recalculate each object's section coordinates, and call `reorderObjectSection` (`0x00960d08`) when its section coordinates change; then call `updatePlayerCollisionBlocks` (`0x00960d40`) and later `sortSectionVector` (`0x00995d80`). The direct `resetLevelVariables` decompile (2,316 body bytes) resets many gameplay/event/effect state containers, but it does not clear/reallocate the primary section bucket arrays at `+0x3598/+0x35b0`. It does traverse a distinct section-like structure rooted at `+0x3580` when a flag at `+0x31e0` is set; do not conflate this with the two previously identified object-vector families. The direct `reorderObjectSection` body is only 56 bytes: it calls `removeObjectFromSection` at `0x00960b54`, then invokes the layer vtable slot `+0x510` with the same object (likely the matching insertion operation, but its exact method identity remains unresolved). `updatePlayerCollisionBlocks` updates the two player collision-block objects at `+0x3110` and `+0x3118`: it copies collision dimensions/scale-related values, recalculates their oriented boxes, and reorders both objects into sections. This establishes that reset repositions/reinserts player collision blocks and reconciles changed object sections before the bulk sort; bucket allocation/clearing and dirty-flag semantics remain unresolved. Separately, the iArtie reconstruction shows `checkCollisions` lazily sorts only the currently visited non-effect section buckets whose dirty flag is set, clears that flag, writes `m_innerSectionIndex`, and then dispatches `collisionCheckObjects`. The Android decompile independently confirms inline sorting in `checkCollisions`; verify the dirty-flag detail against direct binary output and preserve it separately from the bulk helper.
- The independently reconstructed iArtie 2.2081 source names these structures `m_nonEffectObjects`, `m_collisionBlockSections`, `m_nonEffectObjectsSizes`, and `m_collisionBlockSectionSizes`, and names the `+0x270` per-object ordinal `m_innerSectionIndex`. Its `sortSectionVector` implementation matches the binary's two-family traversal, unique-ID ordering, and ordinal writes. See [iArtie GJBaseGameLayer.cpp](https://github.com/iArtie/GD-2.2081-Decompiled/blob/main/src/Layers/GJBaseGameLayer.cpp) and [GJBaseGameLayer.h](https://github.com/iArtie/GD-2.2081-Decompiled/blob/main/src/Layers/GJBaseGameLayer.h). Treat this as corroborating reconstructed source, while the Android binary remains the primary evidence.

The sort key at `GameObject +0x384` maps to Geode 2.2081's `GameObject::m_uniqueID` member. This mapping is strongly corroborated by the adjacent layout: Geode places `m_objectRadius` at `+0x374`, matching the radius read at that offset in `collisionCheckObjects`, followed by `m_uniqueID` at `+0x384`, `m_objectType` at `+0x388`, and `m_savedObjectType` at `+0x38c`. Therefore `mIDCompSort` is ascending by `m_uniqueID`, not by `m_objectID` (the latter appears later in the class layout). The field at `+0x270` is demonstrably assigned the sorted ordinal in this function. Geode 2.2081 independently names the member at this exact position `m_innerSectionIndex`, with adjacent `m_someOtherIndex`, `m_outerSectionIndex`, and `m_middleSectionIndex`; the iArtie reconstruction uses the same `m_innerSectionIndex` name. Its `GameObject::assignUniqueID` reconstruction assigns monotonically increasing IDs from a resettable counter (starting at 10 in that source), which explains why sorting by `m_uniqueID` preserves creation-order-like ordering; treat the exact counter lifecycle as corroborating source until independently confirmed against Android constructor/call paths.

## Architecture implications

- Preserve candidate iteration order, the `mIDCompSort` sort stage, assigned object ordinals, and callback order. The recovered loops are order-sensitive and may mutate player/object state.
- Do not parallelize collision resolution or reorder candidates based only on the existence of a worker pool. A safe future parallel stage may calculate independent broadphase bounds/candidate flags, but all stateful collision callbacks and resolution must remain in original order unless equivalence is proven.
- Keep logical collision geometry in the engine-neutral Game Core. Axmol should provide transforms/rendering and any required geometry inputs through the adapter, not own gameplay collision semantics.
- These functions are still expressed in decompiler output with Cocos types and vtable offsets. That is evidence about the original binary, not permission to add Cocos2d-x runtime dependencies or compatibility facades to Falkana.

## Next recovery work

1. Inspect `removeObjectFromSection` (`0x00960b54`) and resolve the `reorderObjectSection` vtable slot `+0x510` to identify the matching insertion routine; then trace bucket allocation, clearing, dirty flags, and readers/writers near layer offsets `0x3598` and `0x35b0`.
2. Recover semantic names and types for player/layer fields used by the collision functions using Geode SDK definitions plus binary evidence.
3. Continue recovering the 25 P-code-only targets, starting with `PlayerObject::updateMove`, `updateJump`, `ringJump`, `spiderTestJumpX/Y`, and the mode toggles.
4. Build an engine-neutral collision test harness and compare candidate ordering, boundary behavior, and callback traces against the recovered control flow before wiring it into Axmol.


## Section removal and reinsertion recovery (run 15)

Targeted Ghidra run [52349894479](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/52349894479) completed successfully and exported `removeObjectFromSection` at `0x00960b54` as C (436 body bytes), together with assembly and xrefs. The binary establishes:

- `GameObject +0x274` is the outer section index; a negative value exits without touching buckets.
- `GameObject +0x278` is the middle section index, and `GameObject +0x26c` is the ordinal in the primary section vector. The routine decrements that bucket's live count and fills the removed slot with the former last element, then repairs the moved object's `+0x26c` ordinal. This is swap-with-last removal, not stable erase; preserve it exactly.
- The primary section family is rooted at layer `+0x3580`, with live per-bucket counts at `+0x3628`.
- If `GameObject +0x3f4 == 0x718` (the iArtie source identifies this as extended-collision object ID 1816), the routine removes it from the collision-block family. When the byte at `+0x27c` is clear it removes from the per-section collision-block bucket rooted at `+0x35b0`, counts at `+0x3658`, using object ordinal `+0x270`; when set it removes from the global collision-block vector at layer `+0x35e8`, count `+0x3600`.
- For non-decoration objects (binary object type at `+0x388 != 7`), the same `+0x27c` split selects either the per-section non-effect bucket rooted at layer `+0x3598`, counts at `+0x3640`, or the global extended-collision vector at `+0x35c8`, count `+0x35e0`. The per-section path also sets a bit in the dirty bitmap rooted at layer `+0x3670`, indexed by outer section and middle section (word index `middle >> 6`, bit `middle & 63`).
- Thus the object has distinct indices: `+0x26c` for the primary section vector and `+0x270` for the relevant secondary collision/non-effect collection. Do not conflate them.

`reorderObjectSection` at `0x00960d08` is now understood as remove-then-reinsert. Its binary body calls `removeObjectFromSection`, then dispatches through the GJBaseGameLayer vtable slot `+0x510`. The independent iArtie 2.2081 reconstruction identifies this exact second operation as `addToSection(object)`; its implementation matches the observed data structures and writes the object's outer/middle/primary indices, then places object 1816 into collision-block collections, skips decorations from the non-effect list, routes extended-collision objects to global vectors, and marks the non-effect section dirty when inserting a normal per-section object. This makes `addToSection` the strongly corroborated identity of the slot target, but the actual Android vtable pointer target still needs a direct Ghidra export before treating the method address as binary-confirmed.

The run's other targeted targets remain P-code/assembly only: `PlayerObject::updateMove` (5,224 bytes), `updateJump` (4,224), `ringJump` (2,924), spider jump tests and mode toggles. No C++ gameplay implementation was produced by this extraction. The next Ghidra pass should resolve the vtable slot target directly and export the constructor/init paths for section bucket allocation and dirty-bitmap lifecycle. Movement recovery should then proceed function-by-function from P-code and assembly, not by treating those outputs as ready-to-build C++.


## Section insertion and collision-block update recovery (run 16)

Targeted Ghidra run [52352564284](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/52352564284) completed successfully. The artifact contains C decompilation for `GJBaseGameLayer::addToSection` at `0x00978b60` (2,712 body bytes), `updateObjectSection` at `0x009614c8` (308 bytes), `updateCollisionBlocks` at `0x00960e4c` (1,656 bytes), and `LevelEditorLayer::removePlayerCollisionBlock` at `0x00761284` (72 bytes).

### `addToSection` — confirmed insertion behavior

The Android binary directly confirms the insertion implementation that was previously inferred from iArtie:

- Computes the object's outer/middle section coordinates from the double values at object offsets `+0x3a0` and `+0x3a8`, scaled by layer floats `+0x3688` and `+0x368c`. Values are bounded using binary constants at `0x009795f8` and `0x00979600`; preserve the exact clamp/truncation behavior when porting rather than replacing it with a guessed grid formula.
- Ensures the primary section bucket/count structures exist (layer `+0x3580`, counts `+0x3628`), inserts the object into its primary inner vector, and writes `GameObject +0x26c` (primary-vector ordinal), `+0x274` (outer index), and `+0x278` (middle index).
- For the special extended-collision object discriminator at `GameObject +0x3f4 == 0x718` (1816 decimal, corroborated by iArtie), it inserts into collision-block collections. With byte `+0x27c` clear, it uses per-section buckets at layer `+0x35b0` and counts `+0x3658`, writing the secondary ordinal at object `+0x270`. With `+0x27c` set, it uses the global collision-block vector at `+0x35e8`, count `+0x3600`, and writes the same secondary ordinal.
- For all other objects except binary object type `+0x388 == 7` (decoration), it inserts into the non-effect collection. With `+0x27c` clear, it uses per-section buckets at layer `+0x3598`, counts `+0x3640`, and marks the corresponding dirty bit in the bitmap at `+0x3670` (word `middle >> 6`, bit `middle & 63`). With `+0x27c` set, it uses the global extended-collision vector at `+0x35c8`, count `+0x35e0`. The secondary ordinal is again stored at object `+0x270`.
- Therefore `+0x26c` and `+0x270` are different indices into different collections. The primary section vector contains the object independently of its additional non-effect/collision-block routing.

This direct binary output upgrades `addToSection` from an iArtie-corroborated hypothesis to a recovered Android function. The exact vtable slot `+0x510` target used by `reorderObjectSection` has not yet been resolved to a raw vtable pointer, so retain that narrow caveat even though the recovered function body and matching behavior identify the insertion routine.

### `updateObjectSection` and collision-block traversal

- `updateObjectSection` returns if the object's outer index `+0x274` is negative. Otherwise it recomputes the two section coordinates using the same position/scale fields and bounded conversion as insertion. If either coordinate changed, it calls `reorderObjectSection` (remove then insert). If the object flag at `+0x305` is set and the resulting section lies outside the layer's current section window (`+0x30fc..+0x3108`), it stores the object in the dictionary at layer `+0x1078`, keyed by the unsigned value at object `+0x384`, and sets object flag `+0x3d6`. Do not assign semantic names to these flags/window fields until their other readers and writers are recovered.
- `updateCollisionBlocks` first checks the effect-object array at layer `+0xe18`; if non-empty it calls `updatePlayerCollisionBlocks`, then walks the effect objects in that array. It skips objects with flag `+0x28a`; for relevant extended-collision objects it derives a search region from their section coordinates or collision rectangle and invokes `checkCollisionBlocks` over the corresponding section buckets, then checks the global collision-block collection. This confirms that the `+0x35b0/+0x3658` sectioned family and `+0x35e8/+0x3600` global family are actively consumed by collision-block processing, not merely storage.
- `LevelEditorLayer::removePlayerCollisionBlock` clears its active flag at `+0x37a0` and removes both player collision-block objects at `+0x3110` and `+0x3118` from their section collections.

### Updated reconstruction order

The section lifecycle now has direct Android C evidence for insertion, removal, reordering, coordinate-change updates, reset-time reconciliation, and collision-block traversal. The remaining section-specific work is to recover the layer constructor/init and exact resize/clear lifecycle for all bucket/count/dirty-bitmap arrays, resolve the raw vtable pointer behind slot `+0x510`, and export the constants used by the coordinate conversion. Do not parallelize mutation of these vectors or collision callbacks. Candidate-bound calculations may be parallelized only if the original traversal and callback order are preserved.

The same run still exports `PlayerObject::updateMove`, `updateJump`, `ringJump`, spider jump tests, and mode-toggle functions as P-code/assembly rather than ready-to-build C++; these remain the next major gameplay-recovery targets.


## Deterministic CPU parallelization boundary (2026-12-28)

The existing `WorkerPool` is persistent and lets the calling/game thread participate. It is configured for up to six worker threads with one logical core left available for the OS on an eight-thread device. This is a scheduling ceiling, not a promise that every device should run six workers; hardware concurrency and per-stage thresholds still gate dispatch.

A first safe physics-core integration now exists in `CollisionSystem::query`:

- It accepts an optional `runtime::WorkerPool*` and a minimum-body threshold (default 256).
- The worker stage performs only independent `detectAabb` calculations over immutable `CollisionBody` snapshots.
- Each task writes a distinct pre-sized result slot; no gameplay object, player state, callback, or collection is mutated.
- The caller compacts valid contacts in original input order after the barrier.
- Contact resolution remains serial and therefore retains the exact order produced by the source body vector.
- A regression test compares serial and parallel contact IDs, sides, penetration values, and order over a 1,024-body fixture.

This is a real parallel broadphase/narrow collision-query path in the standalone gameplay physics core, but it is **not yet wired into the recovered Android `GJBaseGameLayer::checkCollisions` loop**. That live path has mutable player bounds and ordered object callbacks (including deferred queues); parallelizing its final collision tests wholesale would change semantics. Next safe work is to produce immutable per-frame section/object-bound snapshots in parallel, then consume the resulting candidates in the original sorted order and keep all player resolution, trigger callbacks, and deferred queue passes serial.

Build/test validation is running in GitHub Actions for the updated source. No performance speedup is claimed until Android device profiling measures the stage on M14 and A05.


### Second safe parallel stage: oriented-object bounds

The standalone physics core now also exposes `CollisionSystem::buildAabbSnapshot`. It transforms each immutable OBB into a world-space AABB independently, writing to the matching input index. The worker path uses 32-object chunks and a configurable threshold (default 128); the serial path uses the same calculation and output layout. The regression test compares all four AABB coordinates for 512 OBBs between serial and parallel execution.

This prepares an immutable broadphase snapshot stage for integration with recovered object/section state. It does not yet read live `GameObject` instances or alter the original Android collision loop. The Android ARM64 static core build and standalone C++ tests must both pass before considering this stage validated; device speedup still requires M14/A05 profiling.
