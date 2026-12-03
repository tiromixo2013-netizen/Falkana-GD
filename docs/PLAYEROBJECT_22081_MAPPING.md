# PlayerObject 2.2081 Mapping and Physics Gap

## Purpose

This document prevents the current engine-independent movement prototype from being mistaken for a RobTop-compatible implementation. The target reference is Geometry Dash 2.2081 Android ARM64. Geode bindings are used for class/member shape; GDP branch `2.2` is used as a readable, decompiled behavior reference. Neither source is an Axmol-ready implementation.

## 2.2081 binding evidence

Source: https://github.com/gdsolver/geode-bindings/tree/main/bindings/2.2081

The 2.2081 `GeometryDash.bro` declaration exposes these relevant PlayerObject methods:

- `update(float dt)`
- `addToYVelocity(double yVelocity, int type)`
- `flipGravity(bool flip, bool noEffects)`
- `hitGround(GameObject* object, bool notFlipped)`
- `hitGroundNoJump(GameObject* object, bool notFlipped)`
- `collidedWithObjectInternal(...)`
- `collidedWithSlopeInternal(...)`
- `handleRotatedCollisionInternal(...)`

The declaration also exposes relevant state such as `m_yVelocity`, `m_gravity`, `m_gravityMod`, `m_vehicleSize`, `m_isOnGround`, `m_isOnGround2/3/4`, `m_isUpsideDown`, `m_isShip`, `m_isBird`, `m_isBall`, `m_isDart`, `m_isRobot`, `m_isSpider`, `m_isSwing`, `m_isPlatformer`, and `m_isDead`.

The 2.2081 GJBaseGameLayer declaration exposes `update(float dt)`, `updateTimeWarp(float)`, `applyTimeWarp(float)`, `m_effectManager`, `m_player1`, `m_player2`, `m_objects`, and `m_gameState`. These are structural declarations, not method bodies. Platform offsets listed for Windows/macOS/iOS must not be reused as Android ARM64 addresses.

## GDP 2.2 behavior reference

Source: https://github.com/camila314/gdp/tree/2.2

### Player jump/update behavior

The decompiled `PlayerObject::updateJump` shows that movement depends on substantially more state than the current `PlayerMotionState` contains:

- buffered jump and ring-jump state (`m_jumpBuffered`, `m_stateRingJump`)
- button ordering and platformer directional input
- slope contact, slope angle, ice-block threshold, slope velocity and prior slope state
- boost/pad state, robot acceleration, and landing-time state
- vehicle size, gravity multiplier and upside-down direction
- mode-specific sprite/rotation/game-event transitions
- platformer-only horizontal movement and landing restrictions

The readable decompilation identifies `usedGravity = 0.9582` for ball/flying/spider cases, otherwise `m_gravity`, then applies `m_gravityMod`. It distinguishes ship, bird, swing and dart behavior inside the flying branch; ground behavior separately distinguishes ball/spider/swing, robot and ordinary modes. Mini/flying scaling and velocity clamps are conditional, not a single generic jump impulse.

The decompilation contains unknown variables and at least one malformed-looking expression. Treat it as a behavioral map to verify, not unquestionable source truth.

### Game-layer update timing

GDP `GJBaseGameLayer::update` uses three different time quantities per substep:

- `physicsDelta = delta / stepCount`
- `physicsSecond = (delta * 60) / stepCount`
- `warpedPhysicsDelta = (delta / timewarp) / stepCount`

The player `update` call receives `physicsSecond`; effect timers, internal actions, special updates, and movement actions use `physicsDelta` or `warpedPhysicsDelta` according to their call sites. Do not collapse these domains into one dt.

If a timewarp change occurs while substeps remain, GDP moves the unused substep portion into `m_deltaRemainder`, exits the current loop, completes post-step work, then re-enters `update(0)` to consume the remainder under the new timewarp. This behavior is not yet implemented by `Gd22StepPlan`.

## Current Falkana status

`Core/PlayerMotionKernel.*` remains an engine-independent prototype based partly on OpenGD patterns. It is **not** yet a faithful RobTop 2.2 player implementation and is not wired to Axmol.

Known gaps to resolve before using it as gameplay physics:

1. Replace the generic mode branch with explicit RobTop mode flags and exact branch behavior.
2. Model buffered inputs, ring/pad/boost state, platformer directional state and slope state.
3. Preserve the distinct delta domains above.
4. Port collision response and landing/ground-state transitions together with jump logic; jump equations alone are insufficient.
5. Add tests from isolated GDP behavior cases, then compare against the 2.2081 Android binary/reference behavior where possible.
6. Only then connect the engine-independent kernel to the Axmol PlayerObject adapter.

## Implementation rule

Do not add guessed constants or mark a movement mode as complete just because a simple unit test passes. Every ported branch must record its source method, required state, time domain, assumptions, and test coverage.
