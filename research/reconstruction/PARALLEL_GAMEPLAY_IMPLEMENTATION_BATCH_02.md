# Parallel gameplay implementation — Area Transform numeric snapshot batch

## Recovered boundary
The Android64 Ghidra body for `GJBaseGameLayer::processAreaTransformGroupAction` (VA `0x00973818`) resolves the group membership, area mode, radius/fade, easing branch, and target scales on the simulation thread. In the non-target-group path it then computes, for each selected object:

- `scaleX = (1 - easedProgress) * (targetScaleX - 1) + 1`
- `scaleY = (1 - easedProgress) * (targetScaleY - 1) + 1`
- `deltaX = objectScaleOffsetX * (scaleX - 1)`
- `deltaY = objectScaleOffsetY * (scaleY - 1)`

The source then applies those deltas to multiple GameObject fields, sets dirty flags, optionally calls a virtual scale setter, and may dispatch the layer callback. Those writes and callbacks remain serial and in the original object order.

## Change
- Added `include/falkana/gameplay/area_transform_scale_batch.hpp`.
- The kernel accepts copied value snapshots only and writes one result slot per input.
- It uses the existing WorkerPool at/above the caller-specified threshold; otherwise it runs serially.
- Added serial-versus-parallel equality coverage for 4096 synthetic object snapshots in the existing worker-pool test executable.

## Limits
This is a narrow arithmetic extraction, not a replacement for `processAreaTransformGroupAction` and not yet connected to its live GameLayer producer/consumer. Radius/fade selection, target-group recursion, easing-table evaluation, object state cleanup, dirty-rectangle updates, virtual calls, and callbacks remain serial. No phone benchmark or FPS improvement is claimed. The next integration step is to build immutable snapshots in the original iteration order, evaluate deltas, then commit each result in that same order after confirming the exact snapshot fields and recursion semantics.
