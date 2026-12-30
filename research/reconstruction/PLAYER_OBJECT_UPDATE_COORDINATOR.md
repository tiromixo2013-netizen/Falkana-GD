# PlayerObject::update(float) coordinator — Android 2.2081 recovery

Source binary: `libcocos2dcpp.so` from APK-analysis artifact `17808611257`.
Function: Ghidra VA `0x0073F4D8` (ELF VA `0x0063F4D8`).
Decompiled body: `Ghidra-Decompilation/libcocos2dcpp/decompiled/0x73f4d8.c`.

This function is the coordinator around the larger `updateJump` and `updateMove` routines. Its C decompilation succeeded, unlike those two large routines. This note records the confirmed ordering and the first exact pre-motion state slice; it does not claim a complete PlayerObject update port.

## Binary constants recovered from the original ELF

Ghidra's import base is `0x00100000`; read literal data at `Ghidra VA - 0x00100000`.

| Ghidra literal | ELF VA | Type | Value | Observed use |
|---|---:|---|---:|---|
| `0x007401F8` | `0x006401F8` | float | 0.9 | Multiplies incoming frame delta before `updateJump` |
| `0x007401F4` | `0x006401F4` | float | 0.4 | Later update/animation branch |
| `0x007401F0` | `0x006401F0` | float | 0.6 | Mode-selected update branch |
| `0x00740218` | `0x00640218` | float | 0.1 | Fallback branch value |
| `0x00740200` | `0x00640200` | double | +1000.0 | Upper vertical and conditional horizontal velocity bound |
| `0x00740208` | `0x00640208` | double | -1000.0 | Lower vertical and conditional horizontal velocity bound |
| `0x00740210` | `0x00640210` | double | 12.94 | Accumulated vertical-motion timing term |
| `0x00740220` | `0x00640220` | double | 0.02 | Position smoothing / residual movement |
| `0x00740228` | `0x00640228` | float | 0.06 | Particle deactivation delay |

## Exact entry clamp — now ported

At function entry, before the `+0x998` early branch:

1. Clamp double vertical velocity at `PlayerObject +0x978` using nested comparisons against +1000.0 and -1000.0.
2. Only if byte `+0xB40` is set, apply the same clamp to the stored horizontal velocity at `+0xAC8`.
3. Continue to the next update gate.

The nested comparison order is preserved in `PlayerVelocityBounds`; it is intentionally not replaced with `std::clamp`. Under unordered NaN comparisons the original upper-bound branch assigns +1000.0, and the regression test locks that behavior.

Files:
- `include/falkana/gameplay/player_velocity_bounds.hpp`
- `src/gameplay/player_velocity_bounds.cpp`
- `tests/gameplay/player_velocity_bounds_tests.cpp`

The helper is a pure source-backed slice. It is not yet wired into an engine-facing PlayerObject adapter.

## Mode-dependent vertical acceleration — now ported

The C decompilation selects a float coefficient after `updateJump`, then evaluates the acceleration as two float multiplications in order:

`float delta = (jumpDelta * float(+0xB60)) * selectedCoefficient`

Only after both FMUL operations is the result widened to double and passed to `addToYVelocity`.

The coefficient branch priority and exact binary float values are:

| Condition (in priority order) | Coefficient |
|---|---:|
| signed `+0xB58 < 1` | 0.1 |
| `+0x991` and `+0x9C8 == 1.0f` | 0.47 |
| `+0x991` and `+0x9C8 != 1.0f` | 0.5875 |
| `+0x992` and `+0x9C8 == 1.0f` | 0.58 |
| `+0x992` and `+0x9C8 != 1.0f` | 0.725 |
| `+0x99C` and `+0x9C8 == 1.0f` | 0.4 |
| `+0x99C` and `+0x9C8 != 1.0f` | 0.6153846383 |
| `+0x993 || +0x996` | 0.6 |
| none of the above and `+0x995` clear | 1.0 |
| none of the above and `+0x995` set | retain initial 0.9 |

When the resulting double delta is nonzero, the routine sets `+0x92A`. It also accumulates into double `+0x810` only when the delta sign matches the gravity direction (`+0x997` clear with positive delta, or set with negative delta):

`timer += (delta / 12.9399995803833) * 1.5`

The implementation keeps the raw offsets, exact branch priority, the \`+0xB58 < 1\` bypass, float product order, double timer arithmetic, and sign gate in:

- `include/falkana/gameplay/player_vertical_acceleration.hpp`
- `src/gameplay/player_vertical_acceleration.cpp`
- `tests/gameplay/player_vertical_acceleration_tests.cpp`

The companion entry clamp is implemented in `PlayerVelocityBounds`. Both remain pure helpers pending integration through a complete engine-facing PlayerObject state adapter.

## Confirmed motion/update order

When `+0x998` is clear and `+0xA02` is clear, the decompiled coordinator shows:

1. Compute `jumpDelta = incomingFrameDelta * 0.9f`.
2. Call `updateJump(jumpDelta)`.
3. Select a mode/flag-dependent vertical acceleration path. The coefficient selection depends on the flying/vehicle flags (`+0x991`, `+0x992`, `+0x99C`, `+0x993`, `+0x996`, `+0x995`) and scale `+0x9C8`; it is not one universal gravity constant.
4. Apply vertical acceleration through `addToYVelocity`; if nonzero, set `+0x92A`. A direction-sensitive term also accumulates into `+0x810`.
5. If `+0xB40` is set, update stored X velocity `+0xAC8` using `+0xB5C * jumpDelta`, set `+0xB64` when the increment is nonzero, and conditionally run normal-mode rotation. Then call `updateMove(jumpDelta)`.
6. Resolve current horizontal velocity through `getCurrentXVelocity()`; multiply it by the original incoming frame delta (not the already-scaled `jumpDelta`) for position movement.
7. Apply gravity/reverse/scale/dual-player-related branches using `+0x994`, `+0x9BC`, `+0x95D`, `+0x99A`, `+0x99B`, and `+0x560`; update position through the engine virtual setter.
8. Update the residual movement fields `+0x9A8` and `+0x9B0` using the binary 0.02 factor.
9. Continue particle/streak/dash presentation and finally call `updateJumpVariables()` followed by `updateStateVariables()`.

The `+0x998` early path bypasses the main position/movement section but still reaches later presentation/update logic. Preserve this distinction when implementing the coordinator.

## Relationship to existing C++

- `PlayerUpdatePort` is only a callback-based orchestration seam; it is not a complete port of this 3,280-byte routine.
- `PlayerMoveDeltaMath::currentXVelocity` matches the recovered `getCurrentXVelocity` helper: use `+0xAC8` when `+0xB40` is set, otherwise `double(float(+0x9CC)) * double(+0x798)`.
- `PlayerJumpVelocityMath`, `PlayerMovementDamping`, and `PlayerVelocityStep` cover isolated instruction-backed slices of `updateJump` / `updateMove`; their preconditions remain caller-owned.
- `PlayerVelocityBounds` adds the exact entry clamp but remains a standalone helper until the engine adapter has the complete raw field view.

## Next implementation boundary

The next coordinator slice should model the `+0xA02` gate, the mode-dependent vertical-acceleration coefficient selection, and the `+0xB40` stored-X-velocity update. Recover the binary literals and branch order first, then test the pure decision/math layer. Keep Cocos actions, particle systems, streaks, and virtual position writes behind ordered callbacks. Do not parallelize these stateful steps.
