# Original Geometry Dash 2.2081 gameplay reconstruction map

## Evidence source
- Binary: `libcocos2dcpp.so` (Android ARM64, GD 2.2081).
- Dropbox extraction: `/GeometryDash/Falkana-GD-Extraction/full-library`.
- Ghidra enumerated **26,604 functions**; **26,449 decompilations succeeded**, **155 failed**.
- Export contains 267 C source chunks, 16 executable memory blocks (17,869,614 bytes), and 2,469,591 decoded instructions.
- The decompiler output is C-like evidence, not a compilable C++ source tree. It still needs ABI/type/class-layout/global reconstruction and replacement of Cocos runtime calls.

## Confirmed gameplay execution path

1. `GJBaseGameLayer::update(float)` — VA 0x0099D808, chunk 85, 4,392 bytes.
   - Computes a modified frame delta.
   - Can split a large delta into multiple simulation substeps.
   - Runs queued gameplay commands, resets per-step ring/collision logs, and calls the effect manager's pre-collision hook.
   - Updates player internal actions, calls `checkCollisions`, updates special player state/rotation, processes spawn objects, runs post-collision hooks, camera and effect updates.
2. `PlayerObject::update(float)` — VA 0x0073F4D8, chunk 36, 3,280 bytes.
   - Updates jump state and vertical velocity.
   - Computes horizontal movement from the current mode/speed and applies position deltas.
   - Uses mode-specific movement branches; calls `updateMove` in the relevant moving mode.
3. `GJBaseGameLayer::checkCollisions(PlayerObject*, float, bool)` — VA 0x00994970, chunk 85, 3,956 bytes.
   - Performs player-vs-level collision processing and invokes player collision response routines.
4. `GJBaseGameLayer::collisionCheckObjects(PlayerObject*, vector*, int, float)` — VA 0x0098B734, chunk 84, 4,104 bytes.
   - Processes candidate game objects for collision.
5. `PlayerObject::collidedWithObjectInternal(float, GameObject*, CCRect, bool)` — VA 0x0072EA78, chunk 35, 6,728 bytes.
   - Uses player/object bounding rectangles, previous object position and movement deltas, slope geometry and collision-state flags to resolve contact.
6. `PlayerObject::hitGround(GameObject*, bool)` — VA 0x0072CFD0, chunk 35, 1,620 bytes.
   - Resets vertical velocity, updates ground/contact state, emits game events and handles landing animation/particle state.
7. Directional contact routines: `updateCollideBottom/Top/Left/Right` at 0x0072332C, 0x0072338C, 0x007233EC and 0x00723454; `updateCollide` at 0x00724310.

## Additional recovered gameplay entry points
- `PlayLayer::init`: 0x006E5FD0 (chunk 27).
- `PlayLayer::setupHasCompleted`: 0x006DC284 (chunk 27).
- `PlayLayer::createObjectsFromSetupFinished`: 0x006D7CB0 (chunk 27).
- `PlayLayer::levelComplete`: 0x006D0B5C (chunk 26).
- `PlayLayer::destroyPlayer`: 0x006D1AE8 (chunk 26).
- `PlayLayer::resetLevel`: 0x006E5158 (chunk 27).
- `GJBaseGameLayer::playerTouchedObject`: 0x009877E0 (chunk 84).
- `GJBaseGameLayer::playerTouchedTrigger`: 0x00987514 (chunk 84).
- `GJBaseGameLayer::handleButton`: 0x0098C758 (chunk 84).
- `GJBaseGameLayer::processQueuedButtons`: 0x0098C9BC (chunk 84).
- `GJBaseGameLayer::processCommands`: 0x0098CAA0 (chunk 84).

## Important recovery gaps
- `PlayerObject::updateMove(float)` at 0x0072B290 is enumerated but Ghidra failed to decompile it (5,224-byte body). Its machine code and assembly are preserved in the extraction and must be reconstructed from AArch64 instructions.
- Some mode transitions and helpers also failed decompilation; these are not evidence that the behavior is absent.
- The class field offsets visible in the decompiler are binary-layout clues, not yet safe C++ member declarations.
- Cocos calls, virtual dispatch slots, engine scheduler, node transforms, and rendering are still dependencies to map onto Axmol adapters.

## Axmol porting boundary
Keep gameplay state/update/collision logic separate from rendering and scene ownership. Reconstruct typed gameplay interfaces first (player state, object state, collision geometry, triggers, level setup, checkpoints, completion/death), then implement Axmol-facing adapters for transforms, scheduling, input and rendering. Do not compile the raw decompiler output or bind the original Cocos shared library into the Axmol runtime.

## Preserved source
See `original-gameplay-core.decompiled.c` for selected original decompiler output, including the core update, collision, input, setup, checkpoint and completion routines. Source blocks retain their Ghidra addresses and ABI comments.

## Static findings: simulation tick and trigger/action pipeline

The preserved decompilation of `GJBaseGameLayer::update(float)` at `0x0099D808` shows that the simulation work is organized as an internal substep loop, not simply one unconditional player update per rendered frame.

- The function derives a substep count (`local_60`) from the modified delta and the configured timestep (`this + 0x330)); the visible pseudocode computes a scaled ratio, converts it to an integer, and clamps the minimum count to one.
- Inside the loop it repeatedly advances time/state, calls `processCommands`, clears per-step player ring/collision logs, invokes effect-manager pre-collision work, prepares and processes move actions, and performs player update/collision/state work.
- The movement/action path is explicitly present in the loop: `GJEffectManager::prepareMoveActions` → `GJBaseGameLayer::processMoveActionsStep` → `GJEffectManager::postMoveActions`.
- The player path includes `PlayerObject::updateInternalActions`, the player's virtual update call, `checkCollisions`, `PlayerObject::updateSpecial`, and rotation updates. The dual-player path repeats corresponding work when enabled.
- Camera, tween/state triggers, checkpoint tests, effects, gradient/shader layers, guide art, audio visualizers and other presentation updates are also present in the outer update path. They must be separated from core physics before optimization.

### Trigger/action functions to profile next

The gameplay function index identifies these concrete bodies for the next targeted export:

| Function | Address | Indexed body size |
|---|---:|---:|
| `processAreaEffects` | `0x0099C22C` | 2,956 bytes |
| `processAreaActions` | `0x0099CDC4` | 1,008 bytes |
| `processMoveActionsStep` | `0x0099D1B4` | 304 bytes |
| `prepareMoveActions` | `0x009B4F00` | 4,680 bytes |
| `postMoveActions` | `0x009AF240` | 224 bytes |
| `processCommands` | `0x0098CAA0` | 416 bytes |
| `shouldUseSubstepForButton` | `0x00964370` | 196 bytes |
| `getModifiedDelta` | `0x00966168` | 172 bytes |

These are **static profiling candidates**, not measured hotspots. The index confirms their names, addresses and body sizes; it does not establish per-call cost or how many active trigger objects a particular level processes.

### Interpretation for dense transform/3D-effect levels

A level that simulates depth through many moving/scaling objects could load the move-action and area-effect pipeline on every simulation substep. This is a plausible explanation to test for a scene such as Astralith, but the current binary evidence does not prove that Astralith uses a particular trigger count or that perspective math is its dominant cost.

The next measurement must distinguish:
1. time and invocation count for the substep loop;
2. move-action preparation/step/post work and area-effect processing;
3. player state/physics work;
4. collision work;
5. outer-frame presentation/effects work.

Do not infer a dominant bottleneck from function size alone. Preserve 240 TPS as the target and optimize only after per-function timing and invocation counts are available.

## Targeted Ghidra export script added

Added `tools/ghidra/ExportPhysicsPipeline.java` on `toolchain/reverse-engineering-lab`.

It targets the update loop, trigger/move-action functions, delta/substep helpers, and player update functions. For each function it exports:
- decompiler C output (or a separate decompile error file);
- complete instruction listing for the function body;
- incoming references and direct outgoing call references;
- a CSV summary with function address, name, body size and decompile status.

This is an export utility only; it does not patch the original game or claim to profile runtime CPU time. Run it from the existing Ghidra headless post-script stage with one argument for the output directory. The next workflow integration should invoke this script against the same analyzed `libcocos2dcpp.so` program and upload the resulting directory as an artifact.


## Exported physics-pipeline findings (2026-12-26)

The focused Ghidra workflow completed successfully on run `51872666762`. Artifact: `physics-pipeline-targeted-export` (artifact ID `17882342006`). The export contains all 12 requested targets, including C output for 10 functions and preserved ARM64 assembly/XREF output for all 12.

### Confirmed call frequency / pipeline structure

- `GJBaseGameLayer::update` calls `prepareMoveActions`, `processMoveActionsStep`, and `postMoveActions` inside its internal substep loop. These are therefore repeated per simulation substep, not merely once per rendered frame.
- `processMoveActionsStep` calls, in sequence, `processDynamicObjectActions(1)`, `processTransformActions`, `processRotationActions`, `processDynamicObjectActions(0)`, `processMoveActions`, `processPlayerFollowActions`, `processAdvancedFollowActions`, `processFollowActions`, and `processAreaActions`. If dual-player/multi-object modes are enabled, further work can occur around the player path.
- `processAreaActions` calls `processAreaEffects` three times for effect categories 2, 1, and 0 before iterating its pending GameObject list. It then updates per-object position/transform state, rect dirtiness, and its working lists.
- `processAreaEffects` contains a sort path over its `EnterEffectInstance` vector (introsort plus insertion-sort handling) when the vector is non-empty, then iterates the instances and their area-action arrays. This is a strong static candidate for repeated CPU cost when many active area effects exist. It is not yet a measured hotspot.
- `prepareMoveActions` clears/reinitializes multiple hash-table/vector/tree-backed working structures, walks linked command collections, resets/recycles `CCMoveCNode` objects, and iterates a contiguous `GroupCommandObject2` command range to step commands and populate move-command maps/vectors. Some paths include hash lookup/insertion and vector growth; this suggests command-count- and allocation-sensitive CPU work inside every substep.
- `processMoveActionsStep` also iterates a pending move-command list and calls `tryGetMoveCommandNode` for each entry before dispatching the action processors above.

### Decompiler status and evidence limits

- Successfully decompiled: `GJBaseGameLayer::update`, `prepareMoveActions`, `processAreaEffects`, `processAreaActions`, `processMoveActionsStep`, `postMoveActions`, `processCommands`, `shouldUseSubstepForButton`, `getModifiedDelta`, and `PlayerObject::update`.
- `PlayerObject::updateMove` (0x0072B290, 5,224-byte body) and `PlayerObject::updateJump` (0x00734C40, 4,224-byte body) still fail Ghidra decompilation with `Overriding symbol with different type size`. Their full ARM64 assembly and XREF exports were preserved; this is a tooling/type-recovery issue, not missing machine code.
- The current export is static analysis. It does not measure wall-clock CPU time, prove which candidate dominates, or justify changing physics tick rate.

### Next engineering step

Add low-overhead runtime counters/timers around the per-substep stages (especially prepare-move, each action processor, area effects/actions, player update, and collision as a separate comparison category). Record invocation counts and inclusive/exclusive CPU time per rendered frame, plus active command/effect/object counts. Compare a light level against Skeletal Shenanigans and Astralith while holding 240 TPS constant. Optimize the measured dominant path while preserving simulation semantics and audio synchronization.


### Player update assembly findings

The successful `PlayerObject::update` decompilation confirms calls to `updateJump` and `updateMove` on conditional branches, plus `updateJumpVariables`, state-variable updates and rotation/animation work. The two large leaf routines remain unavailable as C because of Ghidra's type-size conflict, but their full assembly and call references are in the artifact:

- `updateMove` (0x0072B290): calls `cosf`, `memcmp`, `rand`, `clampf`, rotation conversion/update helpers, mode/reverse-player helpers, animation/tween helpers, and multiple `operator.delete` sites. These calls are branch-dependent; the presence of `operator.delete` does not establish per-tick allocation/free churn.
- `updateJump` (0x00734C40): calls `rand`, falling/flying/movement-state predicates, gravity/velocity setters, jump-count helpers, slope velocity, spider/platformer jump helpers, event/animation functions, and rotation helpers. The `rand` call is present in the body, but its frequency and runtime cost are not yet known.

Next reverse-engineering pass should recover readable pseudocode for these two routines by resolving the conflicting Ghidra symbol/data types, then map the hot branches to Geode SDK types and hooks. Do not replace these routines with guessed C++ based only on the assembly call list.


## Geode 2.2081 binding cross-check (2026-12-26)

Cross-checked the recovered function signatures against `geode-sdk/bindings`, `bindings/2.2081/GeometryDash.bro`. This supplies authoritative C++ prototypes for the instrumentation design:

- `GJBaseGameLayer::update(float dt)` is virtual.
- `GJBaseGameLayer::processAreaActions(float dt, bool visibleFrame)`.
- `GJBaseGameLayer::processAreaEffects(gd::vector<EnterEffectInstance>* effects, GJAreaActionType type, float dt, bool visibleFrame)`.
- `GJBaseGameLayer::processMoveActionsStep(float dt, bool visibleFrame)`.
- `GJBaseGameLayer::processCommands(float dt, bool isHalfTick, bool isLastTick)`.
- `GJBaseGameLayer::checkCollisions(PlayerObject* object, float dt, bool ignoreDamage)`.
- `GJBaseGameLayer::getModifiedDelta(float dt)` returns `double`.
- `GJEffectManager::prepareMoveActions(float dt, bool intermediate)` and `GJEffectManager::postMoveActions()`.

Important limitation: the .bro entries expose Windows/macOS/iOS/M1 addresses, not Android ARM64 addresses. Their signatures are useful for type/ABI cross-checking, but those non-Android offsets must never be copied into an Android hook. Android hook addresses must come from the matching 2.2081 ARM64 ELF/Ghidra export, and the module-base calculation plus calling convention must be verified before enabling any manual address hook.

The instrumentation should start with an outer `GJBaseGameLayer::update(float)` frame wrapper, then add the internal timing probes using the verified Android addresses and signatures. Record inclusive and exclusive timing separately; `processMoveActionsStep` is a dispatcher, so summing its inclusive time with its children would double-count. No profiler mod has been built or installed yet.


Geode Android base-address API cross-check:
- The current Geode SDK declares `geode::base::get()` on Android and implements it by locating `JNI_OnLoad` in the game library with `dlsym`, then using `dladdr` to obtain the image base.
- This gives the profiler a supported module-base primitive; it does **not** by itself prove that a Ghidra virtual address is a simple RVA. Before a manual hook is enabled, compare the ELF PT_LOAD/image base and the Ghidra memory map, then verify the resolved address lies inside the expected executable segment. Add a fail-closed check and disable the probe if any check fails.


## Physics CPU Profiler mod scaffold (2026-12-26)

Added a standalone Geode mod under `physics-profiler/`, separate from the Falkana gameplay-core reconstruction library:
- Target: Android64, Geometry Dash 2.2081, Geode v5.11.2.
- Hooks: `GJBaseGameLayer::update`, `getModifiedDelta`, `processCommands`, `processMoveActionsStep`, `processAreaActions`, `processAreaEffects`, `checkCollisions`; `GJEffectManager::prepareMoveActions` and `postMoveActions`; `PlayerObject::update`, `updateMove`, and `updateJump`.
- Measurement: call count, inclusive nanoseconds, exclusive nanoseconds (subtracting nested child scopes), and maximum observed duration; output every three seconds to the Geode log.
- Active only during the current PlayLayer's update; no TPS/delta/physics/collision/rendering changes.
- Android ARM64 ELF LOAD segment begins at virtual address 0; the Ghidra addresses are inside the executable LOAD segment. The mod currently uses Geode's generated binding hooks rather than raw address hooks, so it does not hardcode these offsets.
- Workflow: `.github/workflows/build-physics-profiler.yml` builds Android64 using `geode-sdk/build-geode-mod`, Geode v5.11.2.
- Status: source and workflow committed; build has not yet been run or validated. Trigger the workflow manually from Actions, then inspect compiler output before installing. The profiler must be treated as experimental until it builds and survives a device test.
