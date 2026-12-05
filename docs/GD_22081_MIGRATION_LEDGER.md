# Geometry Dash 2.2081 -> Falkana migration ledger

Snapshot: 2026-12-05  
Target: original Geometry Dash Android 2.2081 ARM64 library, verified APK SHA-256:
`51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`

This ledger is the single migration index. It distinguishes extracted evidence, reconstructed behavior, code already ported, and live integration. "Extracted" never means "ported"; a disassembly is evidence, not source code.

## 1. Source and extraction inventory

| Evidence set | Verified result | Meaning / boundary |
|---|---:|---|
| Dynamic ELF symbols | 26,694 defined; 421 undefined | Symbol inventory; not a count of all source functions. |
| RTTI / vtables | 928 typeinfo objects; 925 vtable objects | Static ABI/type evidence. |
| Vtable relocations | 110,276 relocated entries scanned | Slot identities require address-point and receiver validation. |
| Exact gameplay ranges | 146 ELF symbol-bounded function ranges | Exact ARM64 instruction bodies, not reconstructed C++. |
| Gameplay string-led candidates | 4,541 matched strings; 250 candidate functions | Research candidates only; not 250 verified source reconstructions. |
| Indirect dispatch inventory | 551 two-load vptr/slot-pattern sites | 201 slot identities mapped; 350 candidate slots; 160 unmatched by this narrow pattern. |

Primary evidence:
- `gd2081-exact-gameplay-ranges` artifact, workflow run 47481129220 (and earlier repeated exports).
- `gd2081-elf-rtti-vtable-evidence` artifact, workflow run 47482072336.
- `geometry-dash-2.2081-gameplay-physics-research` artifacts, including run 47475133049.
- ABI boundary / migration decision and indirect-dispatch reports in Falkana-GD-Assets/research.

## 2. Direct behavior already ported into Falkana Core

| Original evidence | Falkana artifact | Status |
|---|---|---|
| 41 indirect dispatch sites in `collisionCheckObjects` and partial 36-site map in `checkCollisions` | `Gd22CollisionVTableContract.h` | ABI slots and callsite contract recorded; derived receivers and full collision behavior remain unresolved. |

| Original behavior | Falkana implementation | Status |
|---|---|---|
| OBB broad-phase AABB + two-way projection candidate | `Gd22ObbCandidate.h` | Reusable candidate helper + tests; not wired into live GameObject collision loop. |

| Original behavior | Falkana implementation | Status |
|---|---|---|
| `GJBaseGameLayer::playerTouchedRing` callback/guard order | `Gd22RingTouchDispatch.h` | Orchestration order ported; receiver-specific slot `0x710` resolves to `RingObject::powerOnObject(int)` with argument from layer +976; engine callbacks and ringJump implementation remain external. |

| Original behavior | Falkana implementation | Status |
|---|---|---|
| Gravity direction multiplier (`flipMod`) | `Gd22OriginalPredicates::flipMod` | Ported; Core tests pass. |
| Safe-flip predicate | `Gd22OriginalPredicates::isSafeFlip` | Ported; Core tests pass. |
| Falling predicate | `Gd22OriginalPredicates::playerIsFalling` | Ported; comparison direction corrected; Core tests pass. |
| Bug-compatible falling predicate | `Gd22OriginalPredicates::playerIsFallingBugged` | Ported with branch/precision behavior; Core tests pass. |
| Flying-state predicate | `Gd22OriginalPredicates::isFlying` | Ported as OR of original state flags; Core tests pass. |
| Slope Y velocity scalar | `Gd22SlopeVelocity::apply` | Ported; Core tests pass. |
| Y velocity quantization | `Gd22VelocityQuantization::apply` | Ported; Core tests pass. |
| Add-to-Y-velocity | `Gd22VerifiedPhysics::addToYVelocity` | Ported as add then original quantization path; Core tests pass. |
| Frame/timewarp step plan | `Gd22StepPlan` | Ported as timing helper; tests cover normal, slow/fast, fractional, zero and invalid timewarp cases. |

Umbrella API: `Core/Gd22VerifiedPhysics.h` and `Core/Gd22DirectPortBatch.h`.

These are isolated typed/scalar ports. They are not yet attached to a live RobTop-compatible player object or complete simulation loop.

## 3. Existing Falkana helpers that are NOT yet RobTop parity ports

| Existing code | Current meaning | Do not claim |
|---|---|---|
| `ObjectCollision` | Falkana transform/AABB/slope geometry helpers | Exact original OBB/collision parity. |
| `CollisionPass` | Falkana collision/hazard/trigger helper pass | Equivalent to original `collisionCheckObjects` or `checkCollisions`. |
| `PlayerMotionKernel` | Approximate movement kernel | Production-parity player physics. |
| `TriggerDispatcher` | Trigger ordering/activation support | Complete original trigger manager/action behavior. |
| `Gd22GroundJumpEligibility` | Jump eligibility decision gate | Full `updateJump` / jump physics. |
| `Gd22SimulationPipeline` | 15-phase orchestration skeleton | Implemented RobTop callbacks. |

## 4. Extracted and analyzed behavior still requiring port/adaptation

### Player movement and gravity
- `PlayerObject::updateJump` — ELF VA `0x00634c40`, 4,284 bytes; exact disassembly exists; Ghidra C normalization failed.
- `PlayerObject::updateMove` — ELF VA `0x0062b290`, 5,512 bytes; exact disassembly exists; Ghidra C normalization failed.
- `PlayerObject::flipGravity` — ELF VA `0x0062e7d8`, 520 bytes; exact disassembly exists; Ghidra C normalization failed.
- `PlayerObject::ringJump` — ELF VA `0x0063bc08`, 2,972 bytes; exact disassembly exists; Ghidra C normalization failed.
- `PlayerObject::update`, `updateInternalActions`, `updateSpecial`, `updateRotation`, `updateJumpVariables`, `hitGround`, `hitGroundNoJump` — extracted/identified in exact ranges or symbol research; require state/field and dependency mapping before port.

### Collision and object interaction
- Full OBB2D exact-range family has now been exported as ARM64 disassembly (11 symbol-bounded functions); see `docs/GD_22081_OBB2D_EXACT_BODY_AUDIT.md`. This is extraction evidence, not yet a Falkana port. A follow-up instruction audit found an unresolved cached-field offset: `computeAxes()` writes doubles at +408/+416, while `overlaps1Way()` reads +416/+424; do not port until +424 is traced.
- `GJBaseGameLayer::collisionCheckObjects` — 4,132 bytes; 41 indirect sites inventoried, many base slots identified.
- `GJBaseGameLayer::checkCollisions` — 3,956 bytes; 36 indirect sites inventoried, with some receiver/override identities unresolved.
- `PlayerObject::collidedWithObjectInternal` — 6,768 bytes; 54 indirect sites audited; several concrete receiver paths remain unresolved.
- `PlayerObject::collidedWithSlopeInternal` — extracted as a gameplay target; full behavior still requires typed adaptation.
- `OBB2D::overlaps1Way` — candidate direct algorithm port; do not mark as integrated until exact body, axes/extents, touching-edge behavior, and tests are confirmed.

### Ring power-on and spawn-circle direct-port progress (Batch 04)
- Exact bodies for `EnhancedGameObject::powerOnObject`, `RingObject::powerOnObject`, and `RingObject::spawnCircle` were extracted from the SHA-256-verified 2.2081 ELF.
- Falkana models the exact base stores, the pre-call powered snapshot, the three ring spawn gates, and `CCCircleWave::create(5.0f, 55.0f, 0.25f, false)`.
- Engine-specific wave positioning, follow behavior, child/layer attachment, state fields on CCCircleWave, and `PlayLayer::addCircle` are still callback responsibilities and are not migrated.
 
### OBB direct-port progress (Batch 05)\n- Exact `OBB2D::computeAxes` scalar port is in `Core/Gd22ObbProjection.h`; the +416/+424 projection stores are now understood.\n- Finite-coordinate one-way projection test and bidirectional wrapper are implemented with overlap/separation/touching tests.\n- `orderCorners` is ported for finite inputs with the original corner winding. Still missing: exact `calculateWithCenter` construction, full unordered/NaN branch parity, collision filters, and live integration. Do not call OBB collision parity complete.\n\n### SpawnTriggerAction direct-port progress (Batch 06)\n- Exact `SpawnTriggerAction::step(float)` and `isFinished()` bodies are ported in `Core/Gd22SpawnTriggerAction.h`. The delta is widened to double, accumulated at +16, compared with duration +8, and stored in finished byte +0; byte +1 is the early-return gate.\n- Tests cover accumulation, completion, overshoot, skip/finished gates, zero duration, NaN delta, and stable allocation-free queue stepping. Initialization, action ownership, queue compaction, and manager virtual callbacks remain unported.\n\n### Triggers, rings, and queues
- `GJBaseGameLayer::playerTouchedTrigger` — 716 bytes; trigger guard, dispatch order, and side effects analyzed.
- `GJBaseGameLayer::playerTouchedRing` — 168 bytes; ring state/event and `powerOnObject` dispatch analyzed.
- `GJBaseGameLayer::processCommands` — 416 bytes; counters, branch/conversion behavior, queued-button/replay calls analyzed.
- `GJEffectManager::updateSpawnTriggers` — 1,076 bytes; action stride `0x48`, step/completion/compaction paths analyzed.
- `GJEffectManager::hasBeenTriggered` / `storeTriggeredID` — pair-key registry semantics analyzed; preserve key order, insertion and reset behavior.
- Manager virtual slots +8/+16/+24 and some SpawnTriggerAction semantics remain unresolved.
- `RingObject::powerOnObject(int)` and `EnhancedGameObject::powerOnObject(int)` bodies have been inspected and represented in `Core/Gd22PowerOnObject.h` as typed state/guard operations; the associated engine-specific side effects still require integration.

### Main update, timing, camera, and lifecycle
- `GJBaseGameLayer::update(float)` — 4,392 bytes; direct call order and 34 indirect sites analyzed, including repeated/substep paths.
- Timewarp, camera, checkpoints, save-position objects, replay, state triggers, damage/end checks and effect-manager phases are identified in the call map; each still needs implementation and parity validation.
- Preserve the original order/conditions; the 15-phase pipeline is only a scaffold.

## 5. Simulation integration status

The existing phase skeleton has these 15 phases:
1. SpawnTriggers
2. TimeModifications
3. CommandsAndCollisionReset
4. EffectsPreCollision
5. VelocitySamplingAndEffectTimers
6. DamageAndCollisionBlocks
7. PlayerInternalAndUpdate
8. CollisionChecksAndSpecialUpdates
9. SpawnObjectsAndRotations
10. EndChecksAndSavePositions
11. EffectsPostCollision
12. RepellAndStateObjects
13. StateTriggersAndTweens
14. Camera
15. Snapshots

Current blocker: `Gd22AxmolRuntime::hasSimulationCallbacks()` requires all 15 callbacks, and the app scene does not yet attach a complete gameplay runtime. Therefore no valid RobTop simulation frame is currently advanced by this callback table. The current Android app is an Axmol/Vulkan asset-and-level rendering milestone, not a playable full port.

## 6. Ordered next work — avoid re-extracting completed evidence

1. **Consume existing artifacts first.** Do not rerun symbol, RTTI, exact-range, or 146-function extraction unless a named missing body or failed artifact is identified.
2. **Finish review of pending extraction only where it adds missing readable C output.** Current run 47489874412 targets Ghidra normalization of `updateJump`, `updateMove`, `flipGravity`, and `ringJump`; inspect its result before starting another pass.
3. **Direct-port only proven standalone algorithms.** OBB2D is next only after exact-body/axis validation. Add reference tests before marking it verified.
4. **Build typed state adapters.** Map PlayerObject/GameObject fields and side effects into explicit Falkana state; do not transplant raw Cocos object layouts or vtables.
5. **Port coherent dependency groups:** movement/gravity, then collision/OBB, then ring/trigger/queue, then main update/camera/checkpoints/lifecycle.
6. **Connect all 15 phases only when their real implementations exist.** No empty/no-op callbacks to make the frame counter advance.
7. **Parity gate:** compare deterministic state transitions against the original 2.2081 reference on matching inputs; keep original `libcocos2dcpp.so` until gameplay parity and runtime stability are proven.

## 7. Safety / architecture boundary

The original `libcocos2dcpp.so` combines RobTop gameplay and substantial Cocos2d-x implementation in one ELF, and imports GLES. It is not a standalone physics library that can safely be loaded beside Axmol. Do not delete or replace it until the Vulkan-only Falkana port implements and validates gameplay, object lifecycle, ownership, and state transitions.

## 8. Current verified CI evidence

- Core CI run `47489729903`: succeeded for the verified scalar-physics port.
- Android Vulkan run `47489874353`: was still in progress at the last status check; no new APK success is claimed here.
- Ghidra physics extraction run `47489874412`: was still in progress at the last status check; no new C-decompilation success is claimed here.

## 8. Batch execution and timeout policy

The work-package order, hard time budgets, dependency gates, and asynchronous CI policy are maintained in [`docs/GD_22081_BATCH_EXECUTION_CONTRACT.md`](GD_22081_BATCH_EXECUTION_CONTRACT.md). These are budgets and gates, not a claim that incomplete gameplay ports have been completed.


## 9. 2026-12-05 continued batch execution

- The Ghidra download failure in run `47491502664` was isolated to the GitHub Releases API request: HTTP 403 rate limit. APK verification, ARM64 extraction, OBB symbol extraction, and artifact upload had already succeeded; this was not a binary or Ghidra-script error.
- Updated the Ghidra release lookup to authenticate with the Actions-provided token and retry transient/API failures with bounded backoff.
- Split `.github/workflows/extract-native-physics.yml` into two independent jobs:
  1. `prepare-native`: verify original APK SHA-256, extract ARM64 ELF and APK asset inventory, export OBB2D body, and upload `gd2081-native-analysis-inputs`.
  2. `decompile-physics`: download only that intermediate artifact, obtain Ghidra, run the targeted decompiler, package outputs, and upload research artifact.
- This means a failure in Ghidra/decompilation can be retried as the second job without repeating APK download, ELF extraction, or OBB export.
- New split-workflow run: `47491810374`; `prepare-native` is currently executing. Its downstream `decompile-physics` job is gated on the intermediate artifact.
- Independent Android Vulkan workflow run: `47491810321`; native engine compilation is still in progress. No APK success is claimed yet.
- The OBB +424 cached-field discrepancy remains unresolved. No guessed OBB layout or live collision replacement has been committed.
- Gameplay runtime integration remains gated: the 15 RobTop phase callbacks are not yet backed by complete implementations, and the existing player/collision/trigger helpers remain non-parity support code.


## 10. Batch package disposition (current evidence)

| Package | Current disposition | Evidence / gate |
|---|---|---|
| A — resolve OBB +424 | BLOCKED | `computeAxes` writes +408/+416 while `overlaps1Way` reads +416/+424; constructor/writer chain still not fully correlated. |
| B — typed OBB port | BLOCKED | No typed cache layout or exact portable implementation is committed; do not substitute generic SAT. |
| C — spatial candidate adapter | PARTIAL | `GdLevelSpatialIndex` builds from decoded level objects and exposes player-X collision candidate queries; `AxmolGdLevelScene` retains it. No live player/collision-phase consumer is connected yet. Existing deterministic-order tests pass in the Core CI baseline. |
| D — collision dispatch audit | PARTIAL | Exact function ranges, indirect-dispatch counts, and both one-way OBB callsites are recorded; unresolved receiver/override identities and filters still prevent a complete port. |
| E — movement/jump/gravity | PARTIAL | Isolated predicates, slope-Y scalar, velocity quantization, add-Y-velocity, and step planning are ported/tested. Full `updateJump`, `updateMove`, and `flipGravity` remain unported. |
| F — rings/portals/triggers | PARTIAL | Ring touch order, trigger entry point, command queue, spawn-trigger stride and ID registry behavior have been audited. Complete manager/action and portal side effects remain unported. |
| G — connect 15 simulation phases | BLOCKED | No real implementations exist for all 15 callbacks; partial/no-op callback tables are intentionally rejected. |
| H — runtime/player lifecycle | BLOCKED | Level rendering and spatial index exist, but no RobTop-compatible player/object lifecycle is connected to `Gd22AxmolRuntime`. |
| I — parity/build checkpoint | RUNNING | Native extraction/decompile workflow `47491810374` and Android Vulkan workflow `47491810321` are independently running. Neither is yet a completed parity or playable-APK result. |

This disposition is intentionally conservative: PARTIAL means a bounded subset is implemented or audited, not that the full gameplay feature is complete.


## 11. Eight-logical-CPU scheduling work (2026-12-05)

- Commit `ea260e0d678118414fcfbf6479959400a37c88e009da040805b82d50d7401a5f` updates `EngineAdapter/AxmolGdLevelScene.cpp` from a fixed three-worker preprocessing pool to a device-reported worker budget: `min(7, hardware_concurrency - 1)`, with a one-worker fallback when the runtime reports one/zero usable logical CPUs.
- The persistent Axmol JobSystem processes disjoint ranges of immutable decoded level objects and writes disjoint `xPositions` elements. The main thread waits for all handles before building the section index or touching the Axmol scene graph.
- No CPU affinity is forced; Android's scheduler retains control of big/LITTLE placement, migration, and thermal policy. The seven-worker maximum is a ceiling, not a request to keep all cores busy continuously.
- Scope remains one-time CPU-only level-coordinate preprocessing. This does not parallelize RobTop physics, collision response, trigger side effects, scene graph mutation, Vulkan command submission, or audio. Those require separate dependency and deterministic-order audits.
- Core CI run `47493184729` completed successfully after this change. Android Vulkan run `47493184978` was still configuring at the last check; the earlier Android run `47492957663` was still compiling. No APK success is claimed for the scheduler change until the new Android workflow completes.
- Native research run `47492957637`: `prepare-native` succeeded and `decompile-physics` remained active; do not repeat the successful preparation job.


## 12. Shared coordinate preprocessing for both indexes (2026-12-05)

- Added `GdLevelSpatialIndex::buildFromXPositions(std::span<const double>)` so the gameplay collision-candidate index can consume the already-prepared immutable X-coordinate buffer.
- `AxmolGdLevelScene::init()` now runs the coordinate extraction once, then builds both the gameplay spatial index and render section index from that same buffer. Previously the gameplay index performed its own serial `object.x()` scan before the parallel preprocessing pass, duplicating property extraction and reducing the value of the worker pool.
- Kept the original `build(std::span<const GdLevelObject>)` API as a compatibility wrapper; it extracts positions and delegates to the new path.
- Added coverage in `gd_level_spatial_index_tests.cpp` to compare candidates from pre-extracted coordinates with the existing object-based build path.
- CI triggered by this change: Core run `47493356054` and Android Vulkan run `47493356072` are in progress; Android run `47493334720` for the preceding implementation commit is also in progress. No success is claimed until the jobs finish.
- This improves one-time level preprocessing only. It does not yet parallelize live collision queries or RobTop gameplay phases.


## 13. Rendering batching audit and live draw telemetry (2026-12-05)

- Audited the pinned Axmol commit `e0e8181770ff914e54ae33be61dab2595430303c` rather than assuming Cocos-era batching behavior.
- Axmol's `Renderer::drawBatchedTriangles()` already coalesces consecutive `TrianglesCommand` entries when their material IDs match and batching is not explicitly skipped. The merge is order-preserving; it does not reorder transparent sprites. Therefore the safest first optimization is to retain stable scene z/arrival ordering and allow the Vulkan renderer's native contiguous-material batching to combine compatible sprites.
- Axmol also provides `SpriteBatchNode`, but it is restricted to one texture and sprite descendants; separate atlas textures and interleaved z-order can require multiple batches and can alter ordering if grouped carelessly. We are not forcing all level sprites into a single batch node.
- Axmol `CustomCommand` supports instanced element/array draws, but this is only a low-level capability. Falkana has not yet supplied an instanced sprite shader, per-instance atlas data/buffer lifecycle, material grouping, or ordering-safe submission. Instanced rendering is therefore NOT marked implemented.
- Added a live diagnostics label to `AxmolGdLevelScene`. Its `update()` reads `Director::getRenderer()->getDrawnBatches()` and `getDrawnVertices()` before Director clears those counters for the next render, so the overlay reports actual previous-frame renderer counters, alongside the current rendered-sprite count.
- This is measurement instrumentation, not a performance improvement by itself. It gives us a baseline for future batching/instancing A/B tests.
- Object pooling is deferred until Falkana has a dynamic gameplay object lifecycle. The current level scene creates its static render sprites once and retains them; pooling those objects now would add complexity without reducing repeated create/destroy work.
- CI for telemetry changes: Android Vulkan build is triggered by commits `e4470ace23ce2574dc48de56bb6897eeb37faff0909f03be9df9eb0d77aab38a` and `7aa71f6b0cd4ec057a95880b8ba6ec4706511bdf388e94bfe0bd330cf51978f4`; verify the newest workflow before claiming compile success.


## 14. Off-thread render-record preparation (2026-12-05)

- Added a PreparedRenderObject staging record for each initial render candidate. It stores the catalog frame name, screen transform, optional rotation/scale, flip flags, and z-order.
- For candidate windows of at least 512 objects, the persistent Axmol JobSystem prepares records in disjoint ranges using read-only parsed object properties. Smaller windows use the serial path to avoid scheduling overhead.
- All SpriteFrameCache access, Sprite creation, Node property setters, and addChild calls remain on the main/render thread. Prepared records are consumed in the original candidate sequence, preserving stable submission order and Axmol's order-preserving contiguous-material batching.
- If any worker job does not complete successfully, the whole prepared-record array is rebuilt serially before scene-graph mutation.
- This moves object property decoding and transform preparation out of the scene-graph construction loop. It is a CPU preparation optimization only; it does not yet reduce Sprite count or prove lower frame CPU time.
- Source commit: d4822425c03af97001cd58189018eb06eea2c78d8ba3cb5e80fc91da12879408.
- Android Vulkan/Core CI for this commit has not yet been confirmed. Do not mark this package build-verified until the corresponding workflow jobs finish.
- Instanced rendering remains a separate task: Axmol's pinned CustomCommand exposes instanced draw types and instance buffers, but Falkana still needs a correct Vulkan pipeline/shader, texture/material binding, and buffer lifetime implementation. No speculative instanced path was added.


## 15. CPU setup-time instrumentation (2026-12-05)

- Added steady-clock measurements for coordinate extraction, prepared-record generation, and main-thread Sprite creation/addChild work.
- The timings are displayed with the level diagnostics so the next on-device run can distinguish preprocessing cost from scene-graph construction cost. They are one-time level-load measurements, not per-frame CPU or FPS claims.
- Source commit: b5afcad6a2c6d5c14a9d2879b306308ebb81add3a62d78c75153e6f4a69f4fc4.
- Core CI run 47494368204 is running; Android Vulkan run 47494368292 is queued. The previous prepared-record commit also produced Core success in run 47494276167; its Android run 47494276220 remains active at SDK setup.
- No on-device timing results or draw-call reduction have been measured yet.


## 16. First ordering-safe SpriteBatchNode path (2026-12-05)

- Added Axmol's native `SpriteBatchNode` to the initial level scene. It uses the pinned engine's built-in texture atlas and renderer path, avoiding a parallel custom Vulkan pipeline at this stage.
- Groups only consecutive prepared sprites that resolve to the exact same `Texture2D*` and exact same local Z. A missing frame, texture change, or Z change terminates the run. No sorting or atlas-wide regrouping is performed.
- Every sprite remains a Sprite child with its original position, scale, flip, rotation and frame. The batch parent receives the common Z; children retain insertion order at local Z 0. Distinct runs remain siblings and therefore participate in normal scene-graph Z/arrival ordering.
- A batch is used only for runs with at least two sprites. If batch creation or any sprite creation fails, successfully created sprites are attached individually with their original Z and candidate indices.
- SpriteFrameCache lookup and SpriteBatchNode/Sprite creation remain on the render thread; worker threads still prepare immutable records only.
- Added scene diagnostics for successful batch-run count and number of sprites inside those runs. Renderer drawn-batch counters remain the source for actual frame draw-call measurements.
- Source commits: `0149c667b78b793175c08cd530f634e1beef57ea0e69c840e7473d9ab738334d`, `53d30b7181fc25ed4fc0fb487676c882f73f511b53023c76400aa313ad1d7717`, `ce3baa244490178ea95db1b54c76d262986eadc37af0bf1b936a5086328762ce`, and compile-correctness fix `e85734bc0a384c74527ce199af718fb0b07e5447cfac7d543e327231691fec96`.
- Core CI run `47495129053` passed all configured Core tests. Android Vulkan run `47495151116` is in progress at Gradle setup; native compilation and APK packaging have not yet completed.
- This is actual SpriteBatchNode submission, but no device benchmark or confirmed reduction in frame draw calls/FPS/CPU is claimed until the Android build and on-device renderer counters are checked. Low-level CustomCommand instancing remains a separate future path.

## 17. Vulkan tile-local and temporal data research (2026-12-05)

- Added design document `docs/VULKAN_TILE_TEMPORAL_PIPELINE.md` separating current-pass transient attachments, same-pixel subpass inputs, spatial neighborhood sampling, motion vectors, and cross-frame temporal history.
- Corrected the GMEM assumption: it is implementation-managed tile memory, not a directly allocatable application heap. Vulkan render-pass structure can enable tile-local retention, but subpass merging and actual bandwidth savings are driver-dependent.
- Standard Vulkan input attachments are same-framebuffer-coordinate reads; they are not a drop-in mechanism for arbitrary-neighborhood FSR-like upscaling. A general spatial upscaler still needs sampleable image/compute resources and may access external memory.
- Depth can be transient only when no later stage needs it. Motion/history used across frames must persist in device-local images; `DONT_CARE` is invalid for required history.
- `VK_QCOM_tile_shading` is optional, newer, non-ratified and not guaranteed by Vulkan 1.1 or the Adreno 610 target. `VK_QCOM_render_pass_shader_resolve` is a multisample resolve facility, not optical flow or a general upscaler. Fragment density maps do not generate motion vectors.
- Proposed future 2D motion path uses previous/current object transforms. The current scene is static and lacks live object transform history, so real motion vectors are not yet available.
- Memory aliasing is permitted only for compatible resources with non-overlapping live lifetimes and correct synchronization. Async compute is enabled only if a distinct compute queue exists and profiling proves useful overlap.
- Next technical task after the active Android build: add a read-only Vulkan device/extension/feature/format/memory/queue capability report and capture actual Galaxy M14 driver output. Do not enable optional vendor paths based on extension names alone.
- Research source: `docs/VULKAN_TILE_TEMPORAL_PIPELINE.md`. Supporting references include Khronos subpasses and tile-based rendering guidance, Vulkan render-pass rules, Qualcomm extension specifications, and Qualcomm Snapdragon 680 product brief.
- Android Vulkan run `47495151116` remains in progress at native engine/app library compilation; APK packaging and artifact upload are pending. No Android build success or APK is claimed.

## 18. Runtime Vulkan capability probe and temporal-pipeline audit (2026-12-05)

- Added `EngineAdapter/AxmolVulkanCapabilityProbe.h/.cpp` and call it after Axmol creates the Android RenderView. It is read-only: it does not create/enable extensions or modify the already-created VkDevice.
- The probe obtains Axmol's active `VkPhysicalDevice` through the pinned backend after checking `GraphicsCore::isVulkan()`. It logs physical-device name/vendor/device/API/driver versions; selected Qualcomm/KHR extension presence; core features; queue-family flags; memory heap/type counts including lazily-allocated types; and optimal-tiling format capabilities for RGBA8, RG16F, RGBA16F, R16F, D24S8, and D32F.
- When the pinned glad Vulkan header exposes `VK_QCOM_tile_shading` and the device advertises both `VK_QCOM_tile_properties` and `VK_QCOM_tile_shading`, the probe additionally queries `VkPhysicalDeviceTileShadingFeaturesQCOM` and `VkPhysicalDeviceTileShadingPropertiesQCOM`. Extension-name presence alone is never treated as feature support or device enablement.
- Audited existing temporal code: `TemporalObjectHistory`, `TemporalAuxiliaryShader`, `TemporalAuxiliaryTarget`, `TemporalHistoryBuffer`, and `TemporalFramePipeline` are already present and listed in the Android CMake target. The pipeline keeps color history in two RGBA8 RenderTextures and auxiliary motion/depth outputs in separate RGBA8 RenderTextures with D24S8 visibility attachments; object previous/current MVPs are staged per frame.
- Critical integration limitation: `TemporalFramePipeline` is not currently constructed or called by `AxmolGdLevelScene` or `AppDelegate`; its callbacks require a real scene traversal/material adapter. The standalone `AxmolMotionDepthCapture` helper is also not wired into the live scene. Therefore no live motion/depth attachment, temporal upscaling, TAA, or frame generation is claimed.
- Critical GMEM limitation: the current temporal implementation uses separate RenderTexture passes. It does not guarantee tile-local retention or a single merged Vulkan render pass. The new capability probe is diagnostic groundwork only; a future tile-shading path would require explicit device feature enablement during device creation and a dedicated compatible render-pass/shader implementation.
- New source commits: probe header `8068a108c410bcc029be8ebf8a692891a7b80c09d9e318aefac66745bc66e50e`, implementation `34e7e8aebafc5c3776980f90cfc51baf10e8e6d9b455a84e6774467390c5cac1`, QCOM header guard correction `a557c4b934c106ce53e6d774b9e7bbc68c14f67b6e32b0d9bb7a0410b7d5c9d7`, CMake integration `3ae050897b7b2fe0b4c278b9418061ff35fe68237348016c75af1bf6d01f68d7`, and AppDelegate startup logging `e780f5a6d359acdc8fd8590bd318c3269c855491de9f314b9ade0984b5950964`.
- Android CI for the latest source commit `e780f5a6...` is running as workflow run `47495616661`; native compile, APK packaging, and artifact upload have not yet been verified.

## 19. Auxiliary depth correctness audit (2026-12-05)

- Inspected the pinned Axmol `Renderer::visitRenderQueue()` implementation. It applies `setDepthTest(false)` and `setDepthWrite(false)` to default render queues; depth is enabled by default only for the opaque 3D queue.
- The current auxiliary depth target is rendered from ordinary 2D Sprite submissions. Although a D24S8 attachment is allocated and cleared, the current pass does not prove nearest-fragment visibility. The RGBA8 linear-depth color output follows painter/submission order unless a future depth-enabled pipeline explicitly changes this.
- Corrected the comment in `EngineAdapter/TemporalAuxiliaryTarget.h` so it no longer claims nearest-fragment depth. This is a documentation correction, not a behavior change.
- Before temporal reconstruction/FG can consume depth, implement and validate a depth-tested auxiliary pipeline with explicit depth-test/write state, or derive depth consistently from the actual 2D layer ordering. Test overlapping opaque and alpha-cutout sprites, preserving the original blend and draw order.
- The capability probe itself remains read-only and must pass Android compile before runtime results are available.

## 20. Packed temporal-output blend correctness (2026-12-05)

- Audited `falkana_temporal_fs.hlsl`: motion and linear-depth are encoded into RGBA8 byte channels. Normal Sprite alpha blending would mathematically mix these packed data bytes with the previously written pixel and corrupt motion/depth values.
- Updated `TemporalAuxiliaryShader::apply()` to save each Sprite's original `BlendFunc` once per auxiliary pass and set `BlendFunc::DISABLE` while writing packed auxiliary data.
- Added `restoreBlendFuncs()` and wired `TemporalFramePipeline` to restore the saved blend state immediately after each auxiliary pass's original-material restoration callback, and on pipeline invalidation. Render commands have already captured their state when the callback runs.
- This fixes a correctness prerequisite for future motion/depth use. It does not integrate the pipeline into the current scene, enable depth testing, add an upscaler, generate frames, or provide GMEM residency.
- The RGBA8 depth pass remains painter-order depth, not physical nearest-fragment depth; D24S8 is cleared but default 2D Sprite queue depth testing/writes are disabled in Axmol. Use it only with a validated 2D visibility/order policy until a dedicated depth-enabled pipeline is implemented.
- Source commits: `014a6fbbf08feef9d21c92dd4858a5b0ec5a2282276eb36a02bbadb306097dca`, `093a8d941066fbbad3956cb601c6c6d6c4af5f39a1de9c5b720136cb0761e78a`, `90d56928f543b06e15502489d96cf64e0cf005441a796be5c001f699d3145d60`, `975b97ab3a3515e693d923bbc2593279ad5a8c61152ed38f17c3ebaa60a2710d`, and `4bcdcfa7d05458133f7bcddf8ee28c9528e52e6cd565f96d5cb6609f2830cbe0`.
- Android compile for these changes is pending; Core CI does not compile the Android-only Axmol temporal adapter.

## 21. CI stale-run control (2026-12-05)

- Added per-workflow/per-ref GitHub Actions concurrency groups to `android-engine.yml` and `test-falkana-core.yml`, with `cancel-in-progress: true`. New commits on `falkana-core` cancel stale runs from the same workflow instead of leaving multiple redundant Android builds queued/running.
- Latest workflow-file commits: Android `4bdd5e6054dc9981c268cb8b97355dbcff429c7cc2a041f0daeb0209e523dbc5`; Core `3bd642cc4cc61cf13f67d3269f471dc5be76ed7604f564288889d7c1a3c73c98`.
- Latest runs for the workflow update are queued: Android `47495873865`, Core `47495873777`. Older runs created before concurrency was introduced may still be finishing; no APK is claimed.

## 22. Remove unused hardware depth attachments from auxiliary captures (2026-12-05)

- Follow-up to the depth audit: because the current 2D auxiliary pass does not enable depth testing/writes, allocating D24S8 for both motion and linear-depth RenderTextures was unnecessary.
- Changed both auxiliary RenderTextures to RGBA8 color-only targets (`PixelFormat::NONE` depth/stencil) and changed pass clears to color-only. This avoids allocating/clearing depth-stencil attachments that the current Sprite pipeline cannot use.
- Linear view depth remains encoded into the RGBA8 color output and follows painter/submission order. It is not a physical nearest-depth buffer. A later dedicated depth-enabled pipeline may add a real depth attachment when its state and ordering are validated.
- Updated `TemporalAuxiliaryTarget.h` comments to reflect the color-only targets and current semantics. No live scene integration, GMEM guarantee, upscaler, or FG is claimed.
- Source commits: `c77c85ab0c7ceb22ae5bc218777e5a1f80aeadb720b39af9ecead01dd6bb2375` and `a9d6c7a1d95ea76a85b4e76d6fbdf909c8a4771b4df907772031639590ba1bfe`.


## 18. Vulkan memory budget and peak-RAM work

- Added read-only Vulkan memory diagnostics in `EngineAdapter/AxmolVulkanCapabilityProbe.cpp`:
  - Enumerates each memory type and logs heap index plus DEVICE_LOCAL, HOST_VISIBLE, HOST_COHERENT, HOST_CACHED, and LAZILY_ALLOCATED flags.
  - Logs each heap size and flags.
  - Queries per-heap budget/usage only when `VK_EXT_memory_budget` is advertised.
  - These values are driver Vulkan accounting, not total Android RAM or a direct free-RAM guarantee.
- Added `docs/VULKAN_MEMORY_BUDGET_STRATEGY.md` with correct constraints for UMA, external memory, aliasing, lazy allocation, 16-bit formats, and subgroup operations.
- Reduced peak CPU-side level-load staging memory in `EngineAdapter/AxmolGdLevelScene.cpp`:
  - Releases render candidate and shared X/Y coordinate vectors after frame resolution.
  - Releases prepared render records and resolved frame pointer staging after sprite submission.
  - Commit: `be12dc8748540deca440b0e1915667a61e3b71a3e350cd008e4c699db7d822c5`.
- Memory probe commit: `0f9eeb612516032eaa08cf90582d1cfac31ae76e9c8ad6f25b9f613e65776cf9`.
- Strategy document commit: `e47406c4ca2a460bdca84d7e74fed27e6eb37381b6c342f61bd9d599bfe07818`.
- No custom allocator, aliasing, external-memory sharing, or lazy transient path is implemented. No on-device RAM reduction has been measured.
- Temporal images are not currently allocated by the static level scene. If initialized at full dimensions, the two RGBA8 history images plus RGBA8 motion and depth outputs have a nominal payload of 16 bytes/pixel, excluding driver overhead.
- Android run `47495914044` was later cancelled during native compilation; APK packaging was skipped. This is not a successful Android build.


## Trigger/ring virtual-dispatch evidence — superseded by receiver-specific resolution below

- The initial pass recorded slots `0x500` and `0x5c0` as the base `triggerObject` and `triggerActivated` identities, and marked slot `0x710` unresolved pending RTTI correlation.
- The exact call instruction and relocation audit below resolves the two `0x710` uses to different receiver-specific overrides; the initial unresolved label is no longer current.


## 16. Receiver-specific slot 0x710 resolution (2026-12-05)

- The earlier unresolved label for slot `0x710` is superseded by receiver-specific proof from exact call instructions and original ELF vtable relocations.
- `GJBaseGameLayer::playerTouchedTrigger`: call instruction `0x88775c`, receiver `EffectGameObject*`, vptr-relative slot `0x710`; vtable symbol `0x1168630`, slot relocation address `0x1168d50`, target `0x640b3c` = `EnhancedGameObject::powerOnObject(int)`. The integer argument is loaded from `GJBaseGameLayer +976`.
- `GJBaseGameLayer::playerTouchedRing`: call instruction `0x88b6cc`, receiver `RingObject*`, vptr-relative slot `0x710`; vtable symbol `0x1166df0`, slot relocation address `0x1167510`, target `0x755e5c` = `RingObject::powerOnObject(int)`. The integer argument is loaded from `GJBaseGameLayer +976`.
- These are distinct receiver-specific overrides, not one shared method identity. Falkana's ring-touch callback now carries the integer argument and the subsequent `ringJump(false)` argument explicitly.
- This resolves the virtual target and argument provenance only. It does not port the full trigger manager, power-on side effects, ring circle-wave lifecycle, or connect the callback into a live RobTop simulation.


## Trigger callsite manifest (2026-12-05)

- Added `Gd22PlayerTouchedTriggerManifest.h` for seven exact calls in `GJBaseGameLayer::playerTouchedTrigger` (ELF `0x887514`, 716 bytes): `hasBeenTriggered`, `storeTriggeredID`, `triggerObject`, `triggerActivated`, receiver-specific `powerOnObject`, `removeTriggeredID`, and `SpawnTriggerGameObject::updateRemapKeys`.
- The manifest stores exact instruction addresses, receiver/target identity, and observed argument provenance; it is not a substitute for the full ordered-tree manager logic or the trigger's branch predicates.
- Added a dedicated Core test and registered it with CTest. The full trigger manager/action lifecycle remains unported.


## Unified build assembly — Geometry Dash preview identity (2026-12-05)

The `geometry-dash-unified` branch assembles the independently reviewed code batches into one Android Vulkan build candidate:

- Batch 02–09: verified scalar physics/state helpers, OBB math/candidate tests, spawn-trigger stepping, ring dispatch, collision contracts, and the exact player-touched-trigger callsite manifest.
- Batch 10–11: velocity edge-case tests, symbol-bounded reverse-audit manifest, and 28 direct update callsite records.
- Batch 12–13: 15-phase scheduler order tests and strict runtime readiness gate. The gate correctly refuses to advance simulation until all phase callbacks exist.
- Batch 14: stable allocation-free candidate filtering; existing scene renderer continues to batch only adjacent same-texture/exact-Z sprites and parallelizes CPU-only level preprocessing with up to seven worker threads.
- Android identity: launcher label and native render-view title are `Geometry Dash`; a new original green cube vector launcher icon is provided. The Android application ID remains the Falkana package ID so this preview cannot overwrite the installed official Geometry Dash app.

### Motion/depth history memory update

- `MotionDepthProvider` now uses a bounded dense object table instead of per-object `unordered_map` nodes.
- Previous NDC position is packed into two signed 16-bit values plus a 32-bit rolling frame tag: 8 bytes per object entry, with the frame sample vector reserved to the configured capacity.
- Object IDs are one-based dense indices; callers must call `reserveObjects(objectCount + 1)` before submitting. Invalid/out-of-capacity IDs are rejected.
- This is a CPU-side history-storage optimization. It is not yet proof of a live temporal upscaler or a measured RAM/FPS gain.

### Remaining integration boundary (must not be hidden)

- The active Android scene is still `AxmolGdLevelScene`, which decodes and renders original Level 1 content. It is a level-render preview, not a fully playable Geometry Dash replacement.
- `TemporalFramePipeline`, two-slot color history, and auxiliary motion/linear-depth targets exist as renderer components, but the active level scene does not yet call the capture pipeline. The auxiliary depth color target is painter-order encoded output, not a physical nearest-surface depth attachment.
- `Gd22AxmolRuntime` is not yet attached to the active scene with real RobTop phase callbacks. Its strict gate prevents placeholder callbacks from advancing a fake simulation.
- Player movement, collision response, trigger ownership, camera/game state, input/replay, and lifecycle are not yet connected end-to-end. Keep the original RobTop library/logic as fallback until behavior parity and device tests pass.
- No M14 device test or measured performance comparison has been completed for this unified branch.
