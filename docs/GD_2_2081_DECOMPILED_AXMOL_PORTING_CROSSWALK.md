# Geometry Dash 2.2081 Decompleted → Falkana/Axmol porting crosswalk

## Source identity and pinning

This audit uses the public source project **iArtie/GD-2.2081-Decompiled** at commit
`d08ca95bec53a6b7a8f17a40cd5574a59e3ab850`. It is a decompiled/reconstructed
source tree for GD 2.2081, not the GDP physics project and not Falkana's own
Android ARM64 Ghidra extraction.

Primary source files inspected:

- `src/Layers/GJBaseGameLayer.cpp` — blob
  `3b5d026075deb92f8f3a4ff7709d2bb777825d55`
- `src/Objects/PlayerObject.cpp` — blob
  `8e11e6ee9774a27d548955403c3b7aad63a593cb`
- `src/Objects/GameObject.cpp` — blob
  `fb3e824e6b4ec9f6b615787a6bb5175e777c9fe6`
- `src/Layers/PlayLayer.cpp` — blob
  `604643beb0d566be6162d296c04f824ee8460b00`
- `src/Objects/PlayerObject.h` — blob
  `bf2bdcff4c530023f4d190ef9a3417f6af2d5424`

This source is a behavioral/reference input. It is not an Android ABI contract:
do not copy its Cocos types, vtable slots, field offsets, pointer ownership, or
calling conventions into the ARM64 adapter without independent verification.

## High-value recovered behavior

### GJBaseGameLayer::update

The decompiled implementation supplies a useful top-level gameplay ordering:

1. Resume audio and handle the not-started/loading branch (timewarp, total-time
   accounting, effects, player effects, gradients/shader, postUpdate, guide art,
   audio visualizer, timestamp).
2. Compute modified delta; reject non-positive modified time.
3. Clear per-player collision flags and synchronize unlocked player positions.
4. Derive substep count from clamped timewarp and split the frame delta.
5. Per substep:
   - process commands;
   - reset touched-ring and collision logs;
   - run effect-manager pre-collision work and clear spawn tuples;
   - sample player displacement/rotation into effect-manager state;
   - update effect timers and prepare/process/post movement actions;
   - update verify-damage state;
   - run player 1 collision checks and, in dual mode, player 2 internal actions
     and collision checks;
   - advance level time;
   - process spawn objects on half ticks;
   - update player rotations and ship-rotation state;
   - update save-position objects, portal-height state, end checks and timestamp;
   - on half ticks, run post-collision effects, repel checks, state objects and
     state triggers;
   - update tween actions, camera, snapshots and checkpoints.
6. Apply queued timewarp, update labels/player positions, perform level-flip and
   camera-shake bookkeeping, then update effects/players/gradients/shaders,
   postUpdate, guide art, proximity volume and audio visualization.

The exact call order above is a source-derived reference. Falkana must retain the
Android ARM64-confirmed order where it differs; use the native Ghidra findings as
the authority for the target binary.

### Mapping to Falkana's existing 15-phase pipeline

The existing `Core/Gd22SimulationPipeline.h` already defines these phase slots.
The mapping below is a responsibility crosswalk, not proof that the callbacks
are currently implemented or installed.

| Falkana phase | Decompleted responsibility to connect |
|---|---|
| SpawnTriggers | Spawn channel/trigger processing, preserving trigger ordering and half-tick conditions |
| TimeModifications | Modified delta, timewarp and queued timewarp transition |
| CommandsAndCollisionReset | processCommands; reset touched rings and collision logs |
| EffectsPreCollision | effect-manager pre-collision check; clear per-step spawn tuples |
| VelocitySamplingAndEffectTimers | sample player movement/rotation; update timers and movement actions |
| DamageAndCollisionBlocks | verify-damage and collision-block bookkeeping |
| PlayerInternalAndUpdate | player internal actions and PlayerObject update work |
| CollisionChecksAndSpecialUpdates | ordered player/object collision pass; dual-player special handling |
| SpawnObjectsAndRotations | half-tick spawn processing and player rotation updates |
| EndChecksAndSavePositions | save-position objects, portal height, end checks and level-time bookkeeping |
| EffectsPostCollision | post-collision effect-manager work |
| RepellAndStateObjects | repel checks and state-object processing |
| StateTriggersAndTweens | state triggers and tween actions |
| Camera | camera update |
| Snapshots | snapshot and checkpoint processing |

Important: Decompleted's source places command processing before collision reset,
and spawn processing conditionally inside the substep. Do not move those calls
to unconditional frame-level work merely to fit a phase name. Preserve half-tick,
last-tick, dual-player, and timewarp conditions in the concrete adapter.

## Explicit source holes — do not port as working gameplay

The inspected source contains the following incomplete bodies:

| Method | Current source body/status | Falkana implication |
|---|---|---|
| `PlayerObject::update(float)` | Declared in `PlayerObject.h`; no definition found in `PlayerObject.cpp` or repository code search | Must recover from the Android ARM64 binary/Ghidra; do not synthesize a generic update and call it original |
| `PlayerObject::collidedWithObject(float, GameObject*, CCRect&, bool)` | Immediately returns `false` | Use Falkana's native `collidedWithObjectInternal` evidence and recover the wrapper/dispatch separately |
| `GameObject::update(float)` | Empty body | Do not use it as evidence of moving-object update behavior |
| `GameObject::hasBeenActivatedByPlayer(PlayerObject*)` | Immediately returns `false` | Activation semantics must be recovered from native virtual dispatch/derived overrides |
| `GJBaseGameLayer::checkSnapshot()` | Empty body | Snapshot behavior must be recovered elsewhere; checkpoints are not equivalent |
| `PlayLayer::activateEndTrigger(int,bool,bool)` | Empty body | End-trigger behavior remains unported |

Other methods in these large files may also be placeholders. Audit each body and its
call dependencies before treating it as executable source.

## Cross-check against Falkana's Android ARM64 evidence

Falkana's native map identifies these target Android ARM64 routines:

- `PlayerObject::update(float)`: `0x0063f4d8`
- `PlayerObject::updateJump(float)`: `0x00634c40`
- `PlayerObject::collidedWithObjectInternal(...)`: `0x0062ea78`
- `PlayerObject::collidedWithSlopeInternal(...)`: `0x006374a8`
- `GJBaseGameLayer::collisionCheckObjects`: `0x0088b734`

The native artifact currently preserves disassembly for several priority functions
where the export pipeline failed to produce readable C++. That disassembly and
verified ELF symbols are stronger target-version evidence than guessed source
reconstruction. In particular, the missing Decompleted `PlayerObject::update`
body is not a reason to skip the real Android function at `0x0063f4d8`.

The existing Falkana collision work (candidate filtering, scalar snapshot readers,
deferred lists and response-switch mapping) remains an adapter foundation only.
It is not yet a live `GJBaseGameLayer` collision implementation.

## Integration gates

Do not claim real Gameplay is connected until all of these are true:

1. A concrete Axmol-backed level/play-layer adapter owns the gameplay state and
   creates the real player objects from decoded level data.
2. The 15 phase callbacks are backed by real implementations; no empty callbacks
   may be installed to satisfy `hasAllCallbacks`.
3. Player update, input buffering, movement modes, collision response and landing
   state are connected and checked against Android ARM64 evidence.
4. Spawn/effect-manager services, trigger routing, checkpoints, end triggers,
   camera and snapshot behavior are connected with verified ordering.
5. The Android Vulkan build launches an actual playable level and passes input,
   collision, death/retry and completion smoke tests.

Until those gates pass, the Axmol level scene is a renderer/loader scaffold, not
a playable Geometry Dash port.
