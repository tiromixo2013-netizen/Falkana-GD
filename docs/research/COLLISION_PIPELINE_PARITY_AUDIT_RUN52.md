# Collision pipeline parity audit — Run 52

Date: 2026-12-30
Target: Geometry Dash 2.2081 Android64 `libcocos2dcpp.so`
Branch: `toolchain/reverse-engineering-lab`
Evidence artifact: run `52831739957`, SHA-256 `13c929cb97528b828705371b0e5a927d86d2232ed03798fa01ce1776d64700e5`

## Executive result

The current Falkana branch already models substantial parts of the collision-block path: rectangle-to-section planning, nearby section traversal, global collision-block fallback, AABB rejection, bidirectional OBB testing, and ordered callback dispatch.

However, the primary player-candidate traversal in `GJBaseGameLayer::checkCollisions` is not represented by the current `CollisionCandidatePipeline::collectSection` API. This is a concrete parity gap and should be fixed before claiming the original section-grid collision pipeline is ported.

## Binary behavior: primary player-candidate path

In recovered `checkCollisions` at `0x00994970`:
1. The layer traverses the primary section grid rooted at `+0x3598` / `+0x35A0`.
2. It derives a bounded range of outer and middle section indices around the player.
3. For each non-null per-section vector, it reads a 64-bit visited/sort mask and tests the bit corresponding to the middle-section index.
4. If the bit is set, it sorts the section's GameObject pointer vector using `mIDCompSort`.
5. After sorting, it rewrites every object's `+0x270` ordinal to its new vector index and clears that visited bit.
6. It calls `collisionCheckObjects` for the section vector in forward order.
7. After all local sections, it separately calls `collisionCheckObjects` on the global special vector at `+0x35C8` with count `+0x35E0`.

The binary sort is conditional on the per-section bit; it is not an unconditional sort of every section on every frame. Preserve the exact comparator semantics once its implementation is independently confirmed.

## Current Falkana implementation comparison

### Already represented

- `GameObjectSectionIndex` stores primary, non-effect, and collision-block membership separately.
- It tracks primary ordinals and repairs a moved object's ordinal during swap-remove.
- Collision-block rectangle/nearby section planning retains outer-major and middle-ascending traversal.
- `CollisionBlockSectionScan` resolves IDs against a snapshot, visits each bucket in supplied order, and scans global collision blocks last.
- `CollisionBlockNarrowphase` performs independent AABB math and then serial bidirectional OBB checks and callbacks.
- `CollisionCandidatePipeline::collectOrderedCandidates` preserves input candidate order and implements initial filters and deferred object queues.

### Confirmed missing behavior

1. **No primary-section collection entry point.** `CollisionCandidatePipeline::collectSection(..., SecondarySectionFamily::None, ...)` returns an empty vector. The actual `checkCollisions` primary section vectors therefore cannot be passed through this API.
2. **No primary-bucket conditional sort state.** `GameObjectSectionIndex` has secondary-family sorting and a dirty bitmap for non-effect buckets, but no primary section dirty/visited-bit equivalent.
3. **No primary-section/global-special orchestration.** Existing `collectCollisionBlocks` is specifically for `updateCollisionBlocks`; it is not the primary `checkCollisions` scan and does not append the `+0x35C8` primary special vector.
4. **Do not substitute collision-block membership for primary membership.** The original primary path iterates its own vector and may include objects also represented in other section families.

## Required implementation slice

Add a dedicated primary-candidate traversal rather than overloading `SecondarySectionFamily::None`:

- `GameObjectSectionIndex::sortPrimarySectionIfDirty(section)`: conditionally sort the primary vector by the recovered object-ID comparator and repair `primaryOrdinal` for all members.
- Mark a primary bucket dirty when insertion/removal changes its contents. Keep the sort flag per primary section, not shared with the non-effect dirty bitmap.
- `CollisionCandidatePipeline::collectPrimarySection(...)`: resolve primary IDs against the immutable frame snapshot, preserve the post-sort order, then call the existing `collectOrderedCandidates` filter/defer/narrowphase adapter.
- `collectPrimarySections(...)`: walk the already-derived section coordinate sequence in the exact binary order and append the global primary special vector last, preserving its insertion order without sorting.
- Keep the type-0/type-0x15 deferred list and type-2/type-0x2F secondary queue distinct. Their later passes have different direction/order and must not be merged into the immediate pass.
- Add tests for conditional sort, ordinal repair, empty/missing snapshot IDs, per-section order, and global special-vector last ordering.

## Parallelism boundary

The current narrowphase's independent AABB loop is parallelizable only against a stable immutable snapshot. Keep:
- per-section sorting and ordinal repair deterministic;
- candidate-vector assembly and global-vector append ordered;
- `collisionCheckObjects` stateful object activation and trigger dispatch serial;
- deferred passes, player position refresh, RNG, and object removal serial.

Do not parallelize callbacks or mutate section membership while workers are resolving candidate pointers. The current implementation's serial callbacks are the correct conservative boundary.

## Other audit notes

- `checkCollisionBlocks` in the original reads the target rectangle from virtual slot `+0x520`, candidate rectangles from `getObjectRectPointer`, skips candidate flag `+0x28A), rejects equal `+0x384` IDs, and calls the layer virtual at `+0x4B8` with both objects' `+0x680` keys.
- It runs `OBB2D::overlaps1Way` in both directions if either object's `+0x2E8` flag is set.
- The existing narrowphase models these checks, but adapter-provided `body.bounds` / `orientedBounds` must be populated from those exact getters and virtuals at runtime.
- The section-grid evidence does not prove runtime equivalence until the primary scan, global-special list, object-ID comparator, and lifecycle mutations are covered by tests.

## Conclusion

Collision-block scanning is partially represented. The primary player-candidate section traversal is a separate missing slice. Implement that next, then run the full Android64-targeted collision tests before moving to further physics ports.
