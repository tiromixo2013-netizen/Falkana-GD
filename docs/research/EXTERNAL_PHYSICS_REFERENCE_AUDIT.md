# External Geometry Dash Physics Reference Audit

Branch: `toolchain/reverse-engineering-lab`

## Purpose

Record what can safely be learned from public decompilation projects before extending Falkana's independently recovered Android Geometry Dash 2.2081 collision and physics implementation. These repositories are references, not proof that their code matches our Android binary.

## Sources inspected

- `iArtie/GD-2.2081-Decompiled`, default branch `main`.
  - README describes a 2.2081 reconstruction with 608 C++ source files and 608 headers.
  - README explicitly says it has never been compiled and that large classes may be incomplete or incorrectly reconstructed.
  - Inspected: `src/Layers/GJBaseGameLayer.cpp`, `src/Objects/PlayerObject.cpp`, `src/Objects/GameObject.cpp`, `src/Utils/OBB2D.cpp`.
- `camila314/gdp`, branch `2.2`, tree SHA `43e2c361348ad1bdc7e5948aa719a4fb5a037d07`.
  - Inspected the full source bodies for player object collision response, slope collision response, jump update, and snap-to-object behavior.
  - The collision implementation comments say its member definitions match bindings commit `20ae4b1`; the repository README itself does not claim Android 2.2081 parity.

## Confirmed useful overlap

### iArtie: layer-level collision candidate traversal

`GJBaseGameLayer::collisionCheckObjects` includes a useful readable implementation of:

1. Filtering decorations, group-disabled objects, and disabled objects.
2. Routing solids/breakables and hazards into separate later collision lists.
3. Skipping the collision-block object family in this pass.
4. Calling the per-player activation guard before geometric tests.
5. Using a widened rectangle for slopes (2.0, 2.0), otherwise the normal object rectangle.
6. Choosing rectangle overlap for non-circular objects and the player-circle test for positive-radius objects.
7. Applying the two-direction OBB test under the radius-fix setting gate.
8. Calling `canTouchObject` only after the geometric checks.
9. Dispatching portals, pads, rings, coins, dual portals, slopes, teleporters, collectibles, and other interaction types.
10. Refreshing the player's collision rectangle after slope, teleport, and selected ring interactions.

This is a strong structural cross-check for our recovered `GJBaseGameLayer::collisionCheckObjects` at Android ELF VA `0x0098b734`, but our own Ghidra output remains authoritative for the target binary.

### iArtie: known gaps in the published reconstruction

The inspected 2.2081 reconstruction contains explicit placeholders in critical geometry/player methods:

- `PlayerObject::collidedWithObject(...)` returns `false`.
- `OBB2D::overlaps1Way()` returns `false`.
- `GameObject::slopeYPos()` returns `0.0`.

Therefore, do not treat iArtie's repository as a complete working collision/physics implementation. Its layer-level dispatch is useful, but these stubs prevent it from serving as a complete drop-in collision engine.

### GDP: detailed player response and movement references

The GDP branch contains substantial implementations for:

- `PlayerObject::collidedWithObjectInternal`
- `PlayerObject::collidedWithSlopeInternal`
- `PlayerObject::updateJump`
- `PlayerObject::checkSnapJumpToObject`
- `PlayerObject::updateRotation` and `updateShipRotation`
- `GameObject::slopeYPos`
- `GJBaseGameLayer::update`

These are especially useful because our Android Ghidra export marked `PlayerObject::updateJump` and `PlayerObject::updateMove` as failed decompilations. GDP can guide control-flow recovery and identify state dependencies, but its branch/version and member layout must be verified against our 2.2081 ELF before adopting any constants or behavior.

## Cross-reference against Falkana's recovered Android 2.2081 work

| Area | Falkana Android recovery | External reference value | Next verification |
|---|---|---|---|
| Layer collision scan | `checkCollisions` VA `0x00994970`; `collisionCheckObjects` VA `0x0098b734` | iArtie has readable layer scan and type dispatch | Compare every gate, loop order, queue order, and post-collision bounds refresh |
| OBB narrowphase | Android path recovered; OBB checks are directional and require both directions | iArtie exposes the gate but its `overlaps1Way` body is a stub | Recover exact OBB projection math from our binary; do not use the stub |
| Player object response | `updateJump` VA `0x00734c40` and `updateMove` VA `0x0072b290` failed decompilation | GDP supplies readable jump/collision/slope response bodies | Compare call graph, constants, fields, and ARM64 disassembly |
| Slope response | Layer routes type 0x19 to slope handler and refreshes bounds | GDP has detailed slope response and `slopeYPos` | Verify slope coordinate conventions, sideways mode, and hazard transitions |
| Deferred solids/hazards | Our Android scan has separate deferred queues and later passes | iArtie shows separate solid/hazard lists | Preserve exact order and re-test behavior after each callback |
| Trigger/portal dispatch | Falkana has type dispatch and callback-order tests | iArtie provides a readable switch reference | Compare type IDs and side effects; Android binary wins on conflicts |

## Direct Android recovery: OBB projection and slope geometry

The original ARM64 Ghidra export was re-opened from workflow artifact `51646236498` and confirms:

- `OBB2D::computeAxes` VA `0x0068D340`: derives two edge axes from corners 0→1 and 0→3. Each edge vector is scaled by the reciprocal of its squared length; this is a scale-equivalent projection axis for the separating-axis comparison.
- `OBB2D::overlaps1Way` VA `0x0068DA54`: projects all four corners of the other OBB onto each of this OBB's two axes, compares against the inclusive interval `[axisOrigin, axisOrigin + 1]`, then repeats for the second axis.
- `OBB2D::overlaps` VA `0x0068DC50`: calls `overlaps1Way(this, other)`, returns false on separation, then calls `overlaps1Way(other, this)`. Both directional passes are required.
- Falkana's current `Obb::overlaps` uses the equivalent four-axis SAT formulation (two axes from each box) and strict separation comparisons, so edge-touch remains overlap. New tests cover exact edge contact, a small positive gap, and rotated boxes. No second OBB implementation is warranted.
- `GameObject::slopeYPos(float)` VA `0x007479F4`, `slopeYPos(CCRect)` VA `0x00747B2C`, and `slopeYPos(GameObject*)` VA `0x00747B8C` were recovered. The rectangle overload selects minX or maxX according to `slopeFloorTop` and the orientation flag at `GameObject +0x428`; the float overload uses the normal object rect vtable getter `+0x520`, the slope height/width ratio, orientation, and an optional ±4 offset when `GameObject +0x430` is set.
- `GameObject::slopeFloorTop()` VA `0x007479D0` tests the slope type at `+0x42C` using the recovered bit expression. Ghidra rendered the float-returning slope method as `void`, so its return register and the meanings of the two local slope-dimension fields must be checked against ARM64 disassembly before implementing it. Do not infer the dimensions from decompiler local names.

## GDP (camila314/gdp, branch 2.2) source audit

Repository: https://github.com/camila314/gdp/tree/2.2

The complete branch tree was enumerated. Relevant source files include `PlayerObject_updateJump.cpp`, `PlayerObject_collidedWithObjectInternal.cpp`, `PlayerObject_collidedWithSlopeInternal.cpp`, `GameObject_slopeYPos.cpp`, `PlayerObject_updateRotation.cpp`, and `PlayerObject_updateShipRotation.cpp`. There is **no `PlayerObject_updateMove.cpp` or separately named updateMove implementation** in this branch; do not claim GDP supplies it.

### updateJump findings (full 483-line source inspected)

- Input precedence: when left and right are both held, `m_leftPressedFirst` decides which direction wins.
- Platformer slope guard: steep slopes clear grounded state at 40 degrees on ice blocks and 80 degrees otherwise.
- A per-step jump-related random/state value is updated before the vehicle-specific branches; preserve its ordering and RNG side effects rather than parallelizing it.
- Gravity source is selected by vehicle: ball, flying modes, and spider use the 0.9582 base; other ground modes use `m_gravity`; all are then modified by `m_gravityMod`.
- Mini sizing changes the jump/flight scale (including the 0.8/0.85 branches). Flying behavior then splits into swing, bird/UFO, dart/wave-like, and ship paths, with acceleration state, ring-jump handling, game events, and distinct gravity coefficients.
- Grounded jump requires the grounded flag, buffered input/ring state, no dash, and the platformer sliding gate. Spider delegates to `spiderTestJump`; ball flips gravity and scales resulting Y velocity by 0.6; robot changes its jump animation and uses half base jump velocity.
- Slope jump carry uses the slope velocity and a 1.4× cap, with a distinct modified-slope-velocity path and ball exception.
- Robot held-jump acceleration, boosted/falling state transitions, terminal vertical velocity clamp (+15/-15), fall rotation, sprite fall animations, and final buffered-input history updates are part of this same routine.
- The source contains an RNG/state sequence whose semantics should be recovered from the Android target rather than copied blindly. GDP's branch and its bindings-repository commit are not proof of exact parity with our Android 2.2081 binary.

### collidedWithObjectInternal findings

The full source covers moving/scaling platform velocity, snap thresholds affected by scale/platformer/slope state, gravity inversion, passable objects, breakable blocks, top/bottom collision response, collision logging, head-hit events, no-auto-jump/flip-gravity state, and platformer left/right wall response. It is a valuable response-phase checklist, but it does not replace Android `GJBaseGameLayer::collisionCheckObjects` candidate filtering and dispatch.

### collidedWithSlopeInternal findings

The full source includes moving-slope velocity, uphill/downhill classification, player radius correction using cosine of slope angle, new-slope transitions, hazard and inverted-slope handling, platformer-specific hitboxes, grounded collision callbacks, slope velocity carry, ball rotation, and slope rotation. These branches should be reconciled with the Android source before implementation.

### slopeYPos cross-check

GDP's `GameObject_slopeYPos.cpp` computes the slope height from the object's rectangle, slope direction, and height/width ratio; hazard slopes offset the result by ±4 according to `slopeFloorTop()`. This is useful for interpreting the Android decompilation, but Android's own `slopeYPos(float)` and overloads remain the authority.

### Implementation decision

Do not transplant GDP files wholesale. Use GDP to enumerate missing branches and state transitions, then validate each candidate against the ARM64 Android 2.2081 binary (function boundaries, field offsets, call order, constants, return values, and side effects). Keep `updateJump`, slope response, collision response, and movement/position integration separate. No GDP source was copied into runtime code in this audit.

## Implementation rules

1. Do not wholesale-copy code from either repository into Falkana. The inspected repositories do not provide a verified license basis for importing their code; use them as research references unless licensing is confirmed.
2. Prefer our Android 2.2081 Ghidra pseudocode, disassembly, vtable offsets, and runtime evidence for final behavior.
3. Use iArtie primarily for 2.2081 class organization and layer-level flow, while treating its explicit stubs as missing implementations.
4. Use GDP to guide reconstruction of player response and movement functions that Ghidra failed to decompile, then validate each behavior against our Android binary.
5. Keep candidate collection and all state-mutating collision callbacks serial and in recovered source order. Parallelize only independent read-only candidate preparation against an immutable snapshot.
6. Do not claim full physics parity until deterministic tests cover cube, ship, ball, UFO, wave, robot, spider, swing, slopes, moving objects, portals, and platformer behavior.

## Immediate next tasks

1. Compare GDP's `collidedWithObjectInternal` and `collidedWithSlopeInternal` against the matching Android function call graph and field offsets.
2. Recover the failed Android `PlayerObject::updateJump` and `updateMove` functions using GDP as a control-flow checklist, not as a replacement.
3. Recover Android `OBB2D::overlaps1Way` from the original binary and add projection-axis edge-case tests.
4. Extend collision tests only after each source condition and callback order has a matching Android evidence note.


## Newly confirmed reusable PlayerObject implementations

A targeted source scan found that iArtie's 2.2081 reconstruction contains full, non-stub bodies for both:

- `PlayerObject::updateJump(float)` in `src/Objects/PlayerObject.cpp` (approximately 14,995 characters).
- `PlayerObject::updateMove(float)` in the same file (approximately 5,077 characters).

This changes the implementation strategy: these two routines should be treated as primary porting candidates, not merely conceptual references. The jump routine contains the vehicle-specific branches, gravity, ring jumps, robot/spider handling, slope carry, fall transitions, and buffered-input bookkeeping. The movement routine contains platformer input arbitration, slope/ice/sliding behavior, horizontal acceleration, and ball rotation. The published source still has unrelated stubs elsewhere, so each candidate must be checked for called methods/fields that are missing or stubbed before linking it into Falkana.

GDP additionally supplies compact implementations for `updateRotation(float)`, `updateRotation(float,float)`, and `updateTimeMod(float,bool)`. iArtie's `updateTimeMod` has the same speed presets and side effects at source level. These are high-value reuse candidates, but GDP's rotation interpolation differs from iArtie's reconstruction in some branches; prefer iArtie's 2.2081 source as the first port candidate and use GDP to flag semantic differences.

### Porting order

1. Port iArtie's `updateTimeMod` and rotation helpers first, after mapping their state/API dependencies.
2. Port iArtie's `updateJump` and `updateMove` as source-level candidates, retaining their original branch order and callback/RNG ordering.
3. Replace any called method that is a known stub in iArtie with the corresponding Android-recovered Falkana implementation.
4. Compare the port against Android ARM64 call sites, offsets, constants, and state writes. Do not copy iArtie's class layout or headers wholesale.
5. Run parity-oriented unit tests and Android build before marking a routine integrated.

The failed Ghidra decompilations of Android `PlayerObject::updateJump` (VA `0x00734c40`) and `updateMove` (VA `0x0072b290`) remain important validation targets. Source reuse accelerates reconstruction; it does not establish binary parity by itself.
