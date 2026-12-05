# GD 2.2081 live integration and parity gate

This audit separates code that is present in Falkana from code that is actually called by the Android gameplay scene. It is intentionally conservative: a matching symbol name or a passing unit test is not proof of parity with the original 2.2081 ARM64 library.

## Current live-scene facts

- `AppDelegate` launches `AxmolGdLevelScene`.
- `AxmolGdLevelScene` decodes original level 1, builds spatial/section indexes, prepares render records, and creates Axmol sprites for mapped atlas frames.
- The scene does not instantiate or attach `Gd22AxmolRuntime`.
- The scene does not create an authoritative player state, run a player update, execute object triggers, or run a live collision pass.
- `Gd22AxmolRuntime::update` is guarded by all 15 phase callbacks. No production callback set is installed by the current scene.
- Therefore the visible scene is a level-rendering proof, not live Geometry Dash gameplay. Do not wire empty callbacks to bypass the gate.

## Original-library evidence and current port boundary

The source reference is the SHA-256-verified Geometry Dash 2.2081 Android ARM64 `libcocos2dcpp.so` documented in `ANDROID_ARM64_22081_NATIVE_PHYSICS_MAP.md`.

| Original behavior | Original evidence | Falkana implementation | Parity status |
|---|---|---|---|
| flip sign / falling predicates / flying flags | Exact isolated ARM64 bodies and field offsets documented in `Gd22OriginalPredicates.h` | `Gd22OriginalPredicates`, `Gd22VerifiedPhysics` | Isolated routine tests only; not connected to live player |
| velocity setter quantization and add helper | ELF functions `0x00622ad0` / `0x00622b10` | `Gd22VelocityQuantization`, `Gd22VerifiedPhysics` | Isolated routine tests only; call-site integration not established |
| slope vertical velocity | ELF `0x00623198`, scoped behavior/constants | `Gd22SlopeVelocity` | Partial function-level port; no live slope contact integration |
| frame subdivision / timewarp plan | Original update timing analysis and phase-order research | `Gd22StepPlan`, `Gd22SimulationPipeline` | Dispatcher/plan tests; actual phase bodies are absent |
| jump / movement / complete player update | Original symbols `updateJump` `0x00634c40`, `updateMove` `0x0062b290`, `update` `0x0063f4d8` | `PlayerMotionKernel` is an approximate partial model | NOT parity-verified; original critical bodies remain unresolved in Ghidra export |
| object collision / slope collision / landing | `collidedWithObjectInternal` `0x0062ea78`, `collidedWithSlopeInternal` `0x006374a8`, `hitGround` `0x0062cfd0` | `CollisionPass`, OBB/SAT helpers | Research/geometry helpers only; receiver/vtable and live collision ordering incomplete |
| rings / pads / portals / triggers | Function and vtable/callsite research in batch documents | isolated ring-touch, spawn-trigger, registry and power-on helpers | Partial behavior only; manager callbacks and full side effects not reproduced |
| rendering | Original atlas/plist assets and level object fields | Axmol sprite scene | Visual mapping only; not full object behavior or player rendering |

## Hard blockers before live gameplay wiring

1. Recover and validate complete control flow for `PlayerObject::updateJump`, `updateMove`, `update`, `flipGravity`, collision/landing functions, and their callees from the exact ARM64 library. The current extraction notes explicitly record Ghidra decompiler failures for several critical bodies.
2. Resolve every used player field offset against the 2.2081 ARM64 object layout and constructor/init writes. Do not infer semantics from one access.
3. Resolve receiver-specific virtual dispatch for collision/touch callbacks. The shared slot at `+0x710` is not a globally identified method.
4. Build deterministic reference traces from the original library for all modes, gravity flips, slopes, buffering, rings/pads, triggers, and collision order. Compare Falkana state after each physics substep, not only end-of-level visuals.
5. Implement a real player/object state owner and populate all 15 production phase callbacks with non-placeholder behavior. Keep simulation/collision on the main thread until ordering and determinism are proven.
6. Only after parity tests pass, connect the player transform to Axmol rendering and connect collision results to object/trigger state changes.

## Release rule

A successful CMake/Android build proves compilation and packaging only. Unit tests prove only their tested isolated behavior. Neither proves original-library parity or a playable replacement. Do not remove the original library or label a build as a full replacement until the live-scene and parity gates above pass.
