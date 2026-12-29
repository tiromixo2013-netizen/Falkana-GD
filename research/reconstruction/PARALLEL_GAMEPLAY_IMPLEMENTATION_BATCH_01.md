# Parallel gameplay implementation — first deterministic snapshot kernel

## Change
- Added `include/falkana/gameplay/enter_easing_batch.hpp`.
- The kernel handles the pass-through and table-interpolation branches of Android64 `GJBaseGameLayer::getEnterEasingValue` (VA `0x0095846c`).
- Each input is a value snapshot. Each worker writes only to its own output index; no live GameLayer, GameObject, group container, callbacks, RNG, or Axmol object is touched.
- The `-2` GameToolbox branch is explicitly rejected by this worker kernel and remains on the serial path.
- The two binary scale constants are explicit parameters because their exact values have not yet been verified. This prevents inventing constants or claiming bit-exact parity.
- Invalid table indices and non-finite/out-of-range inputs are marked invalid instead of reading outside the snapshot.
- Extended worker-pool tests to compare serial and parallel results, including invalid/delegated cases.

## Still serial by design
The recovered bodies show that `processAreaTransformGroupAction`, `transformAreaObjects`, `processFollowActions`, `processMoveActions`, `processAdvancedFollowActions`, `processAreaTintGroupAction`, and `processAreaRotateGroupAction` perform shared object/container writes, callbacks, claims, sorting/compaction, or RNG-dependent state changes. They are not dispatched wholesale. Their next implementation step is to extract immutable per-object numeric inputs and apply results in original order.

## Validation boundary
This is a deterministic calculation kernel and unit-test change, not a live game integration or phone benchmark. It does not yet accelerate the running Geometry Dash build. Before runtime wiring, recover exact scale constants, verify index semantics against original output, and add snapshot producer/consumer lifetime tests.
