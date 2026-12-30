# Collision candidate grid and deterministic traversal — Run 52

Source: Android ARM64 `libcocos2dcpp.so`, Ghidra artifact from run `52831739957` (SHA-256 `13c929cb97528b828705371b0e5a927d86d2232ed03798fa01ce1776d64700e5`).

## Recovered call graph

- `PlayLayer/GJBaseGameLayer::update` at `0x0099d808` calls `checkCollisions` at `0x00994970`.
- `checkCollisions` calls `collisionCheckObjects` at `0x0098b734` for candidate vectors collected from the layer's section grid, and once more for a separate overflow/special vector at layer offset `+0x35C8` with count `+0x35E0`.
- `updateCollisionBlocks` at `0x00960e4c` calls `checkCollisionBlocks` at `0x0095b57c` for nearby section buckets and separate fallback buckets.

## Player candidate traversal

The decompiled `checkCollisions` does not simply scan every level object. It derives a bounded range of section indices around the player's current position, then traverses the selected section buckets.

Observed details:
- The section grid arrays are rooted around layer offsets `+0x3598` and `+0x35A0`; per-section candidate vectors and counts are accessed through the grid.
- The traversal calculates a bounded vertical section range using layer scale values at `+0x3688` and `+0x368C`, clamps against available section arrays, and iterates the selected buckets.
- Per-bucket object vectors are sorted with the function pointer `mIDCompSort` before processing when the corresponding bit in a per-section 64-bit visited mask is set.
- After sorting, object indices at `GameObject +0x270` are rewritten to match the sorted vector order.
- The corresponding visited bit is cleared after the sort/update operation.
- Each non-null bucket vector is passed to `collisionCheckObjects` with its explicit object count.
- A separate vector at layer `+0x35C8` / count `+0x35E0` is processed after the section-grid loop.

This shows that candidate order is intentionally normalized by object ID for selected buckets. Do not replace it with unordered hash iteration or nondeterministic worker completion order.

## Collision-block grid traversal

`updateCollisionBlocks` derives section ranges from each object's rectangle, using the layer's horizontal/vertical scale factors at `+0x3688` and `+0x368C`. It then visits neighboring section buckets and invokes `checkCollisionBlocks` on their vectors. Additional fallback vectors exist at layer offsets `+0x35E8` / count `+0x3600` and `+0x3608` / count `+0x3620`.

The block path also updates/removes section membership using swap-with-last array operations and repairs the moved object's stored index. Some objects are routed through special buckets rather than the ordinary section grid.

## Engineering consequences

1. Preserve section indexing, clamping, and fallback buckets before optimizing the narrow phase.
2. Preserve the mID sort and visited-bit behavior; the same object may be encountered through multiple candidate routes, so the deduplication state is part of correctness.
3. Keep the stateful collision dispatch serial. A safe future optimization boundary is parallel, read-only section candidate collection from an immutable frame snapshot, followed by deterministic merge/sort and serial dispatch. That is a design option, not evidence that the original game parallelizes collision work.
4. Existing Falkana broadphase/chunk code must be compared against this recovered section-grid behavior before being replaced or declared equivalent.

## Evidence limits

The exact semantic names of the layer offsets and some section-index variables are not yet proven. The notes intentionally retain offsets and observed operations rather than inventing field names. The recovered routines establish the traversal and sorting pattern, not full runtime parity.
