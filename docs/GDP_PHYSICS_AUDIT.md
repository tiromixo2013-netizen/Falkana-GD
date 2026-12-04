# GDP 2.2 Physics Audit

## Scope and reference

This audit records a source-level comparison between Falkana's current engine-independent core and the decompiled Geometry Dash 2.2 reference in [camila314/gdp, branch `2.2`](https://github.com/camila314/gdp/tree/2.2).

GDP is a decompilation/reference project, not a complete, buildable Geometry Dash source tree and not an Axmol port. Its functions depend on RobTop/Cocos2d classes, object state, collision state, and engine services. Treat it as a behavioral reference; do not copy its ABI assumptions, object layouts, or Cocos types into Falkana's core.

The branch's root listing contains no `LICENSE` file. Until the repository owner clarifies licensing, Falkana should link to and analyze the reference rather than copy substantial source text or code. OpenGD-derived files remain subject to their own GPL-3.0 obligations; this audit does not change those obligations.

## Findings from inspected GDP 2.2 files

| GDP 2.2 source | Observed responsibility | Falkana implication |
|---|---|---|
| `GJBaseGameLayer/GJBaseGameLayer_update.cpp` | Main simulation loop, timewarp, per-step ordering, effect/collision phases, player updates, state triggers, camera and post-update work | The current generic fixed-step clock is only a scheduler. A faithful game loop must preserve the ordered phases and timewarp remainder behavior. |
| `PlayerObject/PlayerObject_updateJump.cpp` | Vehicle-specific vertical motion, jump buffering, gravity modifiers, swing/dash/flying modes, slope and platformer interactions | The current `PlayerMotionKernel` is a simplified OpenGD-derived prototype, not a GDP 2.2 implementation. Replace it incrementally from complete, understood behavior branches. |
| `PlayerObject/PlayerObject_collidedWithObjectInternal.cpp` | Solid/hazard/passable object collision, player rects, platformer side collision, snapping, breakable blocks and damage | Existing generic AABB/collision helpers are not yet RobTop-equivalent. Collision resolution needs stateful porting, not just geometric overlap. |
| `PlayerObject/PlayerObject_collidedWithSlopeInternal.cpp` | Moving-slope velocity, slope direction, gravity orientation, slope attachment, hazards, ground response and slope rotation | Existing slope helper covers only slope height geometry; it does not implement slope attachment or response. |
| `GameObject/GameObject_slopeYPos.cpp` | Slope line interpolation and hazard offset | Falkana's slope-height helper should be regression-tested against this formula, including out-of-range X and hazard floor/ceiling offsets. |
| `PlayerObject/PlayerObject_updateShipRotation.cpp` | Ship/bird/dart/swing rotation target and interpolation rules | A separate rotation kernel is needed; do not fold this into vertical velocity. |

## Simulation frequency and timewarp

The inspected GDP 2.2 update loop computes:

```cpp
stepCount = fmax(1.0, (delta * 240.0) / fmin(m_timewarp, 1));
physicsDelta = delta / stepCount;
physicsSecond = (delta * 60.0) / stepCount;
warpedPhysicsDelta = (delta / m_timewarp) / stepCount;
```

Important consequences:

- 240 is the target subdivision basis, not proof that every callback is always exactly 1/240 second. The actual step count is calculated from the modified frame delta and current timewarp.
- `physicsDelta`, `physicsSecond`, and `warpedPhysicsDelta` serve different call sites. Player `update` receives `physicsSecond`; many other systems receive `physicsDelta`; warped clocks receive `warpedPhysicsDelta`.
- Timewarp can change during a simulation step. GDP preserves the unused portion in `m_deltaRemainder` and re-enters update to process it under the new timewarp. A fixed-rate accumulator that discards this behavior is not equivalent.
- The phase order is significant: spawn triggers and time mods; commands and ring/collision reset; effect pre-collision; velocity sampling and effect timers/move actions; verify damage and collision blocks; player internal actions and player update; collision checks and special updates; spawn objects, rotations, save-position objects and end checks; effect post-collision, repell/state objects, state triggers/tweens, camera and snapshots.
- Render FPS must not be used as a substitute for simulation frequency.

Falkana's `SimulationClock` remains a generic configurable fixed-step scheduler. `Gd22StepPlan` implements the inspected GDP subdivision formula and exposes the three per-step delta domains (`physicsDelta`, `physicsSecond`, and `warpedPhysicsDelta`). `Gd22SimulationPipeline::runAdaptive` now checks the live timewarp after the end-check/save-position phase; if it changed while substeps remain, it completes the current step's post-collision/state/camera phases and replans only the remaining substep time under the new timewarp. A regression test covers a 1/60-second frame changing timewarp from 1.0 to 0.5 after its first substep (one old-timewarp step followed by six new-timewarp steps). This is still a timing/phase adapter, not a completed Geometry Dash physics clock: live RobTop player/effect callbacks and the original game scene remain outstanding.

## Current Falkana gap assessment

### `Core/SimulationClock.*`

Status: reusable generic fixed-step scheduler only.

Required next work:
1. Extend the new `Gd22StepPlan` with the remaining mid-frame timewarp-change/remainder behavior, then integrate it into the ordered simulation pipeline.
2. Model timewarp changes during a step and carry the remaining frame time forward rather than silently applying the old timewarp to it.
3. Preserve a configurable catch-up safety policy without changing the normal-frame step plan.
4. Add deterministic tests for timewarp below/equal/above 1, non-integral frame deltas, and a timewarp change partway through a frame.

### `Core/PlayerMotionKernel.*`

Status: simplified prototype. The current kernel has a single compact state and approximated per-mode branches. It omits many GDP fields and interactions, including jump buffer/ring state, robot and spider-specific behavior, swing behavior, slope state, acceleration state, platformer horizontal state, and RobTop's separate ground flags. Its constants and branch behavior must not be treated as verified 2.2 physics.

Required next work:
1. Expand the state model only as each field is justified by inspected GDP 2.2 behavior.
2. Port and test one behavior family at a time (normal cube/robot/spider ground jump; then flying modes; then ball/swing; then slope/platformer interactions).
3. Preserve distinctions between `m_isOnGround`, `m_isOnGround2`, jump-buffer state, and slope state rather than collapsing them into one boolean.
4. Add golden/reference tests for edge cases and compare against the original game before claiming parity.

### Collision and slopes

Current `ObjectCollision` and `CollisionPass` provide engine-independent geometric helpers. They are useful infrastructure but do not yet reproduce GDP collision ordering, object-specific response, stateful snapping, slope attachment, moving-slope response, or damage decisions. The existing trigger dispatcher and portal transition state helper likewise remain policy/state helpers, not a live Axmol gameplay implementation.

## Implementation order

1. Finish the GDP 2.2 audit for the complete update loop and the full jump/collision functions, recording decompiler ambiguities.
2. Add a dedicated `Gd22StepPlan` and tests without breaking the generic `SimulationClock` API.
3. Port the 2.2 player state model and movement branches in small testable slices.
4. Port collision resolution and slope attachment/state transitions.
5. Port effect/trigger execution in the GDP-observed phase order, using OpenGD Remastered only for missing Axmol integration patterns and presentation/effect architecture.
6. Add Axmol adapters and wire the core into an actual playable scene.
7. Compare physics, collision outcomes, and replay determinism against the original Geometry Dash 2.2 APK.

## Accuracy and build claims

A source audit is not runtime parity. GDP is decompiled and contains uncertain variable names and at least one visibly malformed-looking expression in the inspected jump source. Resolve those uncertainties against original gameplay behavior; do not reproduce apparent decompiler artifacts as facts.

At this audit stage:
- GDP 2.2 has been inspected as a primary behavioral reference.
- Falkana has not yet completed a RobTop-equivalent physics port.
- `Gd22AxmolRuntime` now provides an Axmol `Node` update adapter and calls the ordered adaptive phase pipeline, but no original Geometry Dash `PlayerObject`, `GJBaseGameLayer`, level object graph, or gameplay callbacks have been connected.
- The current engine-independent helpers are not yet wired into a playable Axmol scene.
- Vulkan/GLES capability checks do not by themselves establish that both renderers are initialized and rendering the game.


## Ground-jump eligibility slice

Core/Gd22GroundJumpEligibility.* isolates the entry condition at the start of GDP's grounded-jump branch. It evaluates the source conditions:

- The player is on the primary ground flag.
- A jump is buffered and either a ring-jump state is active or the player is not a robot.
- The player is not dashing.
- In platformer mode, the previously computed sliding/input gate must pass.
- A qualifying spider jump is routed to the spider-specific jump path; other qualifying players enter the standard grounded-jump path.

The platformerSlideGatePassed input is deliberately supplied by the caller. GDP computes it using horizontal-input arbitration and sliding-time state, including a preceding conditional reset. This slice does not reproduce that computation and must not be used until the caller supplies the correctly derived value. It also does not execute jump side effects, velocity changes, animations, events, slope boosts, or ball gravity flips.

Dedicated tests cover the positive standard/spider routes and rejection for missing ground, missing buffered input, robot-without-ring, dashing, and a failed platformer gate. These tests validate this isolated decision only, not the full updateJump function.
