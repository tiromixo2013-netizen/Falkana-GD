# Player movement/jump parallelism boundary — ARM64 P-code audit

Date: 2026-12-29  
Binary: Geometry Dash 2.2081 Android ARM64 `libcocos2dcpp.so`  
Source artifact: targeted Ghidra recovery run 52407992286  
Branch at audit: `toolchain/reverse-engineering-lab`

## Why this audit exists

The performance goal is to distribute expensive physics work across CPU cores without changing gameplay. The recovered player update routines are state machines, not independent per-axis kernels. This audit records what the normalized P-code actually establishes before any worker-pool integration is attempted.

## Instruction-stream inventory

The normalized P-code exports were counted directly from the preserved artifact:

| Routine | P-code lines | CALL operations | CBRANCH operations | STORE operations |
|---|---:|---:|---:|---:|
| `PlayerObject::updateMove(float)` at Ghidra 0x0072B290 | 7,938 | 51 | 262 | 57 |
| `PlayerObject::updateJump(float)` at Ghidra 0x00734C40 | 5,702 | 84 | 181 | 43 |

These counts are operation occurrences in the exported P-code, not unique source-level calls or basic-block counts.

## updateMove: confirmed serialization dependencies

The instruction stream contains ordered read/modify/write paths over the same PlayerObject. Confirmed calls include:

- `playDynamicSpiderRun`, `isInNormalMode`, `flipMod`
- `doReversePlayer(false/true)`
- `exitPlatformerAnimateJump`
- `runRotateAction`, `convertToClosestRotation`, `updateRotation`
- sprite animation operations `tweenToAnimation` and `runAnimation`
- `cosf`, `rand`, and C++ string/vector/shared-pointer support

The routine repeatedly updates the stored horizontal velocity at +0xAC8 and related state. Its branches can also mutate mode/rotation/reverse flags and invoke animation/gameplay callbacks. Those operations share the same object state and are branch-ordered.

### Safe conclusion

Do not dispatch the full `updateMove` routine, its mode branches, or its callbacks across worker threads. The recovered code does not establish independent writes or a commutative operation order. Keep the state machine on the simulation thread.

The exact pure arithmetic slices already isolated remain valid candidates for unit-tested helper functions:
- entry delta calculation (+0x9CC float × +0x798 double, with the gated cosine multiplier);
- selected current-X-velocity read (+0xAC8 or the +0x9CC/+0x798 product);
- stored-velocity damping and acceleration-accumulator damping;
- the conditional base-velocity scale and fused increment.

These helpers are useful for fidelity and later profiling, but extracting them as pure functions does not itself make the sequential state machine parallel.

## updateJump: confirmed serialization dependencies

The routine makes repeated calls to `setYVelocity` and `addToYVelocity`, queries gravity/fall/flying predicates, changes gravity, and invokes game events, rotation, effects, jump counters, and sprite animation. Important callees include:

- `flipMod`, `playerIsFalling`, `playerIsFallingBugged`, `isFlying`
- `setYVelocity`, `addToYVelocity`
- `flipGravity`, `runRotateAction`
- `gameEventTriggered`, `incrementJumps`, `getModifiedSlopeYVel`
- sprite animation and effect helpers

The vertical velocity at +0x978 is read, quantized, and written multiple times along mode-specific branches. Later branch eligibility depends on earlier writes and flag changes. The event and animation calls are observable side effects.

### Safe conclusion

Do not parallelize the internal stages of `updateJump` or move its callbacks to workers. Preserve the exact branch order, float/double conversions, quantization points, and side-effect order. The pure velocity arithmetic helpers can run as ordinary inline calculations on the simulation thread; no independent subgraph has yet been proven that would justify task dispatch.

## What can use the worker pool now

1. **Collision AABB prefilter:** already implemented as independent per-candidate calculations over immutable snapshots, with per-index result writes and ordered serial narrowphase/callback processing.
2. **Bulk transforms and render preparation:** candidate only when inputs are snapshotted and workers write disjoint output slots. Axmol scene graph mutation and Vulkan command recording/submission remain on the owning thread unless the renderer explicitly provides a thread-safe recording model.
3. **Spatial-grid build / candidate generation:** candidate when source object data is immutable for the batch and output ordering is restored deterministically before callbacks.
4. **Independent object calculations:** not yet approved merely because objects differ. First prove that the frame phase has no cross-object reads, trigger-order dependence, collision side effects, or shared mutable state.

## Next implementation gate

Before dispatching any additional physics work:
- identify a concrete loop in the recovered game update path;
- trace every read/write and callback for one iteration;
- prove disjoint output ownership and no same-frame dependency between iterations;
- preserve original iteration order when committing results;
- add serial-versus-parallel equivalence tests over deterministic fixtures;
- measure task overhead and sustained frame time on M14 and A05 before enabling a threshold by default.

Until those gates pass, the correct optimization is to parallelize the independent collision prefilter and other proven snapshot-only work, not the player's stateful movement/jump simulation.

## Current status

This document is an instruction-level concurrency boundary, not a claim that the complete player routines have been ported or optimized. Existing typed helpers remain partial slices. Live game integration and device performance measurements are still separate milestones.
