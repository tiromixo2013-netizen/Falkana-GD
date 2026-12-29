# Parallel gameplay implementation — position-limit snapshot batch

## Binary evidence
- `Global::applyPositionLimits`, Android64 VA `0x0095c2d0`, 412 bytes.
- The ARM64 body calls the GameObject virtual getter at vtable slot `+0x540` for each non-null limit object, then applies clamps in this order: lower X, lower Y, upper X, upper Y.
- Getter calls are object/engine reads and remain on the simulation thread. The arithmetic after values have been copied is independent per command.

## Change
- Added `include/falkana/gameplay/position_limit_batch.hpp`.
- Each input contains the initial point, four copied bound values, and presence flags.
- The batch reproduces the source clamp order and uses disjoint output slots with the existing WorkerPool.
- Added serial-versus-parallel equality coverage for 2048 synthetic snapshots.

## Scope and limits
This is a detached arithmetic kernel only. It is not wired into `getRotateCommandAngleDelta` or `processMoveActionsStep`; the original virtual getter reads and the subsequent direction/rotation command state remain serial. No claim is made that this small clamp alone is a major hotspot or that it improves device FPS. Integration requires batching several already-resolved rotate-command snapshots while preserving command order and the exact ARM64 floating-point behavior.
