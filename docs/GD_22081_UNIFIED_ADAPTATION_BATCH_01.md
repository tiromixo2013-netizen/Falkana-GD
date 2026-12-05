# Geometry Dash 2.2081 -> Falkana: Unified adaptation batch 01

This batch is deliberately separate from the direct-port batch. It contains routines that cannot be safely transplanted as isolated scalar functions because their behavior depends on RobTop object state, Cocos ownership/virtual dispatch, or ordering across multiple functions.

## Batch scope

### Player simulation (port together)
- `PlayerObject::update(float)`
- `PlayerObject::updateJump(float)`
- `PlayerObject::updateMove(float)`
- `PlayerObject::flipGravity(bool,bool)`
- `PlayerObject::hitGround(GameObject*,bool)`
- `PlayerObject::hitGroundNoJump(GameObject*,bool)`

Required adaptation: define Falkana's typed PlayerState and per-mode state, map all source fields to named members, preserve float precision and update ordering, and keep input buffering/time domains intact. Do not transplant raw offsets.

### Collision and landing (port together)
- `PlayerObject::collidedWithObjectInternal`
- `PlayerObject::collidedWithSlopeInternal`
- `GJBaseGameLayer::collisionCheckObjects`
- `GJBaseGameLayer::checkCollisions`

Required adaptation: preserve iteration order, filters, OBB/bounds checks, activation state, collision response and side effects. Spatial index may provide candidate objects only; it must not reorder or omit behaviorally relevant candidates.

### Ring, trigger, and spawn execution (port together)
- `PlayerObject::ringJump`
- `GJBaseGameLayer::playerTouchedRing`
- `GJBaseGameLayer::playerTouchedTrigger`
- `GJBaseGameLayer::processCommands`
- `GJEffectManager::updateSpawnTriggers`
- triggered-ID registry methods.

Required adaptation: preserve trigger IDs, pair-key registry semantics, queue compaction/ownership, activation ordering, player-mode gates, and virtual dispatch effects. Map each old virtual call to an explicit Falkana interface only after the receiver type and override behavior are proven.

### Layer update, camera, and lifecycle
- `GJBaseGameLayer::update`, `postUpdate`, time-warp and checkpoint paths.
- camera transforms, end checks, replay/practice state, level completion and persistence.

Required adaptation: retain the verified 15-phase update ordering as the integration scaffold, but replace placeholder callbacks with mapped original behavior. No phase may silently advance when required callbacks are missing.

## Required shared Falkana interfaces

1. `PlayerState`: mode, gravity, velocity, rotation, grounded/slope state, buffered inputs, dash/ring/spider/robot state.
2. `GameObjectState`: stable ID, type, groups, transform, hitbox/OBB, activation flags, trigger parameters.
3. `TriggerRuntime`: ordered pair-key registry, stable spawn-action queue, deterministic command processing.
4. `CollisionWorld`: stable object iteration plus broadphase candidate query; original narrowphase and response remain authoritative.
5. `SimulationFrame`: delta-time domains, frame index, input snapshot, checkpoint/replay state.

## Acceptance gates

- No Cocos headers or Cocos runtime symbols in Falkana Core.
- No raw RobTop offsets outside extraction/adapter code.
- Per-function reference tests against recorded original behavior.
- Deterministic ordering tests for update, collision, trigger, and spawn queues.
- Android ARM64 build and on-device gameplay verification before replacing the old library.

This batch is a porting specification and dependency grouping, not a claim that these functions are already implemented.