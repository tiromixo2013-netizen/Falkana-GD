# GD 2.2081 gameplay core flow — verified reconstruction pass

Source: original ARM64 `libcocos2dcpp.so`, Ghidra decompilation chunks 26, 35, 36, 84 and 85. Addresses are Ghidra listing VAs. This document separates confirmed native behavior from still-unrecovered pieces.

## 1. Whole-library status

The archive contains 26,604 enumerated functions, 26,449 successful C decompilations, 155 failed decompilations, 267 decompiled C chunks and 2,469,591 decoded instructions. This is a broad static extraction, not a ready-to-build source tree. In particular, the most important player movement routine `updateMove` and jump routine `updateJump` are among the decompiler failures and require assembly-level recovery.

## 2. Main game-layer frame pipeline

Native entry: `GJBaseGameLayer::update(float)`, Ghidra VA `0x0099d808`, 4,392 bytes, decompilation OK (chunk 85).

The recovered method contains a real frame orchestration pipeline, not just a single player update:

1. Samples the platform timestamp and calls `tryResumeAudio`.
2. Chooses the effective frame delta, including `getModifiedDelta` and time-modification state; computes a substep delta against the configured step value at layer offset `+0x330`.
3. Resets per-frame player collision/ring bookkeeping and updates player-side internal actions and special/rotation/effect state.
4. Runs effect-manager spawn-trigger work and time-modification processing.
5. Calls `processCommands`.
6. Runs the effect-manager pre-collision phase.
7. Updates timers and prepares movement actions.
8. Runs `processMoveActionsStep`, followed by effect-manager post-move actions.
9. Checks spawn objects and save-position objects.
10. Computes portal bounds and updates collision blocks.
11. Runs effect-manager post-collision processing.
12. Checks player repulsion and state objects; processes game-state triggers and tween actions.
13. Updates camera, checkpoint tests, special/timer/queued labels, proximity-volume effects, and visual/audio helper layers.

The source contains two-player handling (player pointers at layer offsets `+0xdf8` and `+0xe00`) and branches for substepping/time-modified updates. This means a replacement loop must preserve phase order and both-player semantics; collapsing it into a generic `updatePlayer(); checkCollision();` loop would not match the original.

### Confirmed call names present in this frame method

`tryResumeAudio`, `getModifiedDelta`, `shouldUseSubstepForButton`, `GJEffectManager::updateSpawnTriggers`, `updateTimeMod`, `processCommands`, `GJEffectManager::preCollisionCheck`, `GJEffectManager::updateTimers`, `GJEffectManager::prepareMoveActions`, `processMoveActionsStep`, `GJEffectManager::postMoveActions`, `checkSpawnObjects`, `updateSavePositionObjects`, `updateCollisionBlocks`, `GJEffectManager::postCollisionCheck`, `checkRepellPlayer`, `processStateObjects`, `GJGameState::processStateTriggers`, `GJGameState::updateTweenActions`, `updateCamera`, `PlayerObject::updateCheckpointTest`, `updateSpecialLabels`, `updateTimerLabels`, `updateQueuedLabels`, `updateProximityVolumeEffects`, and `checkCollisions`.

## 3. Player frame update and motion

Native entry: `PlayerObject::update(float)`, Ghidra VA `0x0073f4d8`, 3,280 bytes, decompilation OK (chunk 36).

Confirmed behavior from the recovered C:

- Applies time-based color transitions and clamps Y velocity at offset `+0x978` to bounds loaded from native constants.
- Handles the frozen/disabled player state before normal movement.
- Records current/previous position and clears a per-frame accumulator.
- Calls `updateJump(this, scaledDelta)` before applying gravity and horizontal movement.
- Applies mode-dependent gravity using flags at offsets including `+0x991`, `+0x992`, `+0x993`, `+0x994`, `+0x995`, `+0x996`, `+0x99c`, gravity scale `+0x9c8`, gravity factor `+0xb60`, and the native direction byte at `+0x997`.
- Uses `addToYVelocity`, which routes through `setYVelocity` and therefore applies native velocity quantization.
- Has separate platformer/alternate horizontal movement handling using `+0xb40`, `+0xac8`, `+0xb5c`, and mode/rotation helpers.
- Calls `updateMove(this, scaledDelta)` on the relevant movement path.
- Updates dash animation, jump/state variables, streaks, particles, and action state.

Important: the native C output does not recover the body of `updateMove`; it is 5,224 bytes and Ghidra marks it FAILED. Its exact integration, slope and horizontal movement logic still needs ARM64 control-flow recovery. The body of `updateJump` is also marked FAILED (4,224 bytes), and its separate assembly call graph is documented in `GD22081_UPDATEJUMP_NATIVE_CALL_GRAPH.md` and `GD22081_UPDATEJUMP_HELPER_RECOVERY_ROUND2.md`.

## 4. Collision pipeline

### 4.1 Candidate object processing

Native entry: `GJBaseGameLayer::collisionCheckObjects(PlayerObject*, vector<GameObject*>*, int, float)`, Ghidra VA `0x0098b734`, 4,104 bytes, decompilation OK (chunk 84).

Confirmed behavior:

- Reads the player's collision rectangle and its min/max X/Y bounds.
- Iterates a supplied candidate-object vector.
- Skips certain object classes/flags before dispatching by object type.
- Uses object/player eligibility checks, object bounds, rectangle/OBB overlap helpers, and circular collision checks.
- Routes many object categories into distinct behaviors: rings and touchable objects, mode-switch portals, gravity portals, dual toggles, scale toggles, teleport, bump/grav-bump, slopes, triggers, pickups/coins, and object destruction.
- Emits player/game events during relevant interactions.
- Maintains trigger activation/unique-trigger state through the effect manager.

This routine is not a generic AABB-only collision handler. It is a type-dispatch layer over object-specific collision semantics.

### 4.2 Per-player collision resolution

Native entry: `GJBaseGameLayer::checkCollisions(PlayerObject*, float, bool)`, Ghidra VA `0x00994970`, 3,956 bytes, decompilation OK (chunk 85).

Confirmed behavior:

- Starts with `PlayerObject::preCollision`, resets prior collision bookkeeping, and derives collision extents from player size/scale/mode state.
- Handles world/portal vertical bounds and player-specific exceptions.
- Performs ground/head/side resolution and checks gravity direction, flight/mode state, safe-flip/head-test flags, and the player's current velocity.
- Calls `collisionCheckObjects` for the candidate object set.
- Uses `PlayerObject::hitGround`, `updateCollide`, `destroyFromHitHead`, `isSafeHeadTest`, `canStickToGround`, `pushDown`, `setYVelocity`, `testForMoving`, `collidedWithObject`, and checkpoint cleanup.
- Finishes with `PlayerObject::postCollision`.

### 4.3 Player-object collision response

Native entry: `PlayerObject::collidedWithObjectInternal(float, GameObject*, CCRect, bool)`, Ghidra VA `0x0072ea78`, 6,728 bytes, decompilation OK (chunk 35).

Confirmed behavior includes mode- and gravity-aware collision margins, last-position/scale-position deltas, one-way and moving-object cases, and distinct responses based on the object's collision properties. It also invokes slope/object helpers and can destroy objects through the game layer. The function must be ported with its object flags and movement history, not replaced by a simple rectangle intersection.

### 4.4 Ground contact

Native entry: `PlayerObject::hitGround(GameObject*, bool)`, Ghidra VA `0x0072cfd0`, 1,620 bytes, decompilation OK (chunk 35).

Confirmed behavior:

- Records the contacted object's short identifier (or zero for no object) at player offset `+0x9c4`.
- Clears a contact-related flag and evaluates falling thresholds to emit game events.
- Emits different event IDs depending on the falling velocity bands, and additional event IDs for vertical snap/correction distance.
- Zeros Y velocity through `setYVelocity(0)`.
- Clears another state byte and conditionally toggles ground/particle state when not in a special collision, level-flip, or related mode.

## 5. Death and completion

### Death: `PlayLayer::destroyPlayer(PlayerObject*, GameObject*)`

Ghidra VA `0x006d1ae8`, 2,124 bytes, decompilation OK (chunk 26).

Confirmed order includes guard checks, stopping tagged actions, restoring layer state, `commitJumps`, `GJEffectManager::playerDied`, optional camera shake, setting death/in-progress flags, `PlayerObject::playerDestroyed`, dual-player handling, percentage/best-score updates, statistics/rewards, audio stop/pause/effects, and UI/dialog paths. This is substantially more than deleting the player sprite.

### Completion: `PlayLayer::levelComplete()`

Ghidra VA `0x006d0b5c`, 2,708 bytes, decompilation OK (chunk 26).

Confirmed behavior includes playing completion effects for both players, normalizing the completion timer, setting completion state, evaluating level type/conditions, constructing record/capacity text, saving scores/percentages, processing collected user coins/items, reporting percentages, awarding currency/diamonds/keys, updating completion achievements/statistics, and scheduling completion/UI actions.

## 6. High-priority gaps before a real Axmol gameplay port

| Native area | Current evidence | Remaining work |
|---|---|---|
| Main frame loop | C recovered | Map every field/global and reproduce exact substep order in Axmol |
| Player update | C recovered | Finish constants/field typing and verify two-player/time-step behavior |
| `updateJump` | Assembly only | Recover complete branch graph, literals, and helper side effects |
| `updateMove` | Assembly only | Recover complete movement/slope/integration state machine |
| Collision candidate scan | C recovered | Rebuild candidate broad phase and object-type mapping |
| Per-player collision | C recovered | Recover every branch and exact rectangle/OBB/portal constants |
| Object response | C recovered | Type GameObject flags, slope rules, moving-object deltas, and callbacks |
| Death/completion | C recovered | Replace save/stat/audio/UI services and preserve exact state transitions |
| Trigger/effect system | 437 GJBaseGameLayer and 188 EffectGameObject signatures reference these types | Reconstruct trigger IDs, timing, ordering, and effect-manager data structures |
| GameObject behavior | 981 signatures reference GameObject | Split visual/resource methods from gameplay-affecting object state |

## 7. Porting rule

No method should be marked `ported` because a similarly named Axmol function exists. A method is only eligible for gameplay integration when its native branches, touched fields, callees, constants, and emitted events are mapped and covered by source-backed tests. Cocos rendering/audio/resource calls should be translated into Axmol services while the original gameplay state transitions remain explicit and testable.

## Source files

- Dropbox `full-library/functions.tsv`
- Dropbox `full-library/decompiled/part-00026.c`
- Dropbox `full-library/decompiled/part-00035.c`
- Dropbox `full-library/decompiled/part-00036.c`
- Dropbox `full-library/decompiled/part-00084.c`
- Dropbox `full-library/decompiled/part-00085.c`
