# Slope support linked-list traversal — batch 08

Date: 2026-12-26
Function: `PlayerObject::collidedWithObjectInternal`
Ghidra VA: `0x0072EA78`; ELF VA: `0x0062EA78`.

## Implemented
- Added `SlopeSupportTraversalGates` for the early `+0x994` / signed `+0xB48` gate and the `+0x988`, `+0x989`, `+0x6E0`, tracked-object conditions.
- Preserved the original all-candidates versus tracked-`+0x668` candidate selection.
- Kept the two distinct virtual `+0x528` rectangle-intersection calls as separate callbacks.
- Ported the `slopeYPos` / `slopeFloorTop` classification in source order, retaining independent `bVar4`, `bVar5`, and `bVar6` values and the combined-flag early exit.
- Added counters and an early-stop indicator for regression visibility.

## Regression coverage
- Confirms `bVar5` can be set before `bVar4`, and the later floor-top candidate terminates the traversal with all three flags set.
- Confirms the `+0x994 && signed(+0xB48) < 1` early bypass.
- Confirms the `+0x6E0`-only traversal path filters to the tracked candidate when one exists.
- Confirms both rectangle callbacks run in order for each candidate that reaches the slope test.

## Boundary
This is a source-order port of the support-list classification loop only. It does not complete the remaining vertical-contact state machine, nor does it make the generic AABB resolver production-equivalent. Engine virtual calls remain injected callbacks.

## CI
- Android ARM64 core build run: `51981291601` (in progress at report creation).
- Axmol/Vulkan Android shared-library link gate: `51981291602` (in progress).
- Standalone C++ build and test run: `51981291656` (in progress).

Do not treat the batch as CI-verified until all relevant runs complete successfully.