# Geometry Dash 2.2081 -> Falkana: Direct-port batch 01

This batch is intentionally limited to routines whose behavior can be represented without Cocos object ownership, RobTop object layout, scene graph state, or engine callbacks.

## Included direct ports

| Original routine / behavior | Falkana implementation | Evidence/status |
|---|---|---|
| `PlayerObject::flipMod()` gravity direction | `Core/Gd22OriginalPredicates.h::flipMod` | Returns +1 when gravity flag is clear and -1 when set; test added. |
| `PlayerObject::isSafeFlip(float)` | `Core/Gd22OriginalPredicates.h::isSafeFlip` | Exact comparison shape recorded from ARM64 body at 0x629aa0; typed scalar inputs; Core unit tests pass. |
| `PlayerObject::playerIsFalling(float)` | `Core/Gd22OriginalPredicates.h::playerIsFalling` | Exact comparison shape recorded from ARM64 body at 0x6252d0; gravity-flip branch preserved; Core unit tests pass. |
| `PlayerObject::getModifiedSlopeYVel` | `Core/Gd22SlopeVelocity.cpp` | Standalone arithmetic port; threshold and float-precision constants preserved. |
| `PlayerObject::setYVelocity` fractional quantization sequence | `Core/Gd22VelocityQuantization.cpp` | AArch64 truncation + FRINTA-equivalent rounding sequence represented with `std::trunc` and `std::round`; unit tests present. |
| `GJBaseGameLayer::update` frame subdivision and timing domains | `Core/Gd22StepPlan.cpp` | Extracted step-count expression and three delta-time domains; tests cover normal, slow/fast timewarp and fractional frames. |

These implementations are portable algorithm transfers, not binary function copies. They deliberately take scalar/typed inputs and do not depend on Cocos types or RobTop memory offsets at runtime.

## Existing independent helpers retained (not claimed as exact RobTop ports)

- `Gd22GroundJumpEligibility`: decision gate only; upstream state arbitration and resulting jump physics remain to be ported.
- `ObjectCollision`, `CollisionPass`: Falkana helper geometry and fallback hitboxes. They are not yet equivalent to the original OBB/collision routines.
- `PlayerMotionKernel`: approximate implementation; do not treat as production-parity physics.

## Deferred to the unified adaptation batch

These routines have engine/object/state dependencies and must be ported as one coherent batch after their call graph and field semantics are mapped:

1. `PlayerObject::updateJump`, `updateMove`, `update`.
2. `flipGravity`, `hitGround`, `hitGroundNoJump`.
3. `collidedWithObjectInternal`, `collidedWithSlopeInternal`.
4. `ringJump`, `playerTouchedRing`, `playerTouchedTrigger`.
5. `GJBaseGameLayer::collisionCheckObjects`, `checkCollisions`, `update`.
6. Trigger queue/registry and spawn-action execution.
7. Camera, time warp, checkpoints, replay, and level lifecycle.

## OBB2D extraction gate

Do not include `OBB2D::overlaps1Way` in the direct batch until the full ELF symbol lookup and extraction produce the exact body and the axis/extent layout is verified. The current workflow extraction change is committed, but no successful run/artifact has yet been confirmed. The existing AABB helper must not be substituted and described as OBB parity.

## Verification

- Falkana Core CI run `47487637301` passed its configure, build, and CTest steps for the first predicate batch.
- This does not verify Android runtime integration or parity of the complete gameplay loop.
- No old Cocos library removal is authorized by this batch.

## Acceptance rule

Only functions with a verified original instruction/body or exact control-flow evidence and deterministic unit tests enter the direct batch. Everything depending on object layouts, virtual dispatch, scene graph, engine lifecycle, or cross-function state moves to the adaptation batch.