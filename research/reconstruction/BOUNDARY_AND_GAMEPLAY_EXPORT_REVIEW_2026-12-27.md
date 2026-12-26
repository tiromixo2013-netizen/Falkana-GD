# Boundary and gameplay export review — 2026-12-27

## Source artifacts inspected

- Engine/game boundary run: GitHub Actions run 52021629208, artifact gd-engine-game-boundary, artifact ID 17941300623.
- Targeted gameplay export run: GitHub Actions run 52021649746, artifact gameplay-physics-targeted-export, artifact ID 17940943198.
- Input binary: Geometry Dash 2.2081 Android ARM64 libcocos2dcpp.so from the existing Ghidra analysis artifact.

## Targeted gameplay export result

The focused pipeline found all 35 requested addresses and exported 33 decompiler C bodies. Two decompilations failed with the same Ghidra low-level error: Overriding symbol with different type size.

- PlayerObject::updateMove(float), Ghidra 0x0072B290 / ELF VA 0x0062B290, 5,224-byte Ghidra body.
- PlayerObject::updateJump(float), Ghidra 0x00734C40 / ELF VA 0x00634C40, 4,224-byte Ghidra body.

For both failures the artifact still contains the raw ARM64 instruction listing and incoming-reference report. These are recoverable reconstruction targets; the failure is in Ghidra's C decompiler, not a missing function body.

Important successful exports include PlayLayer::init (0x006E5FD0), setupHasCompleted (0x006DC284), createObjectsFromSetupFinished (0x006D7CB0), levelComplete (0x006D0B5C), resetLevel (0x006E5158), GJBaseGameLayer::update (0x0099D808), and PlayerObject::update (0x0073F4D8), plus game-layer command, movement, rotation, transform, area-action and effect-manager routines.

The successful PlayLayer::init decompilation demonstrates why the binary is not Cocos-only: the same function performs GD-specific level retention, game-variable/state initialization, recording decisions, gravity-effect sprite setup and gameplay-layer construction while calling Cocos services such as CCDirector, CCArray and CCObject. Game behavior and engine service calls are interleaved in one original binary.

## Boundary export: first pass was not fit for ownership counts

The first boundary artifact contains 26,604 functions and 199,640 call/reference edges. Its original namespace-only heuristic classified 25,766 unclassified, 837 game_candidate and 1 engine_candidate.

Inspection shows that the 837 game_candidate entries were largely <EXTERNAL> imports such as pthread, libc, OpenGL and FMOD symbols. Most internal functions are named FUN_<address> under Ghidra's Global namespace. Therefore the original bucket counts do not measure the amount of engine or game code and must not be used to claim that the library has only one engine function or hundreds of game functions.

A conservative classifier was committed in tools/ghidra/ExportEngineGameBoundary.java at commit e880631641d14adefd57fd10791febf8d2c4ca173a9d712d3fad69a4980c0131. It separates likely engine API imports, third-party imports and platform/runtime imports; labels the 35 explicitly known gameplay targets as game candidates; leaves anonymous internal FUN_<address> functions unclassified rather than guessing; and documents that unknown functions need demangling, RTTI/vtable, call-graph, cross-reference and decompiler evidence.

The boundary workflow job was re-run after this change. Its new attempt must complete and its artifact must be inspected before using revised counts.

## What this says about the Axmol replacement boundary

The original libcocos2dcpp.so is a combined binary containing Geometry Dash gameplay code, Cocos2d-x engine code, and third-party/platform dependencies. Gameplay functions call Cocos APIs directly, so deleting Cocos symbols from the original binary or merely renaming types is not a valid replacement.

The intended split remains: recover GD-owned state transitions, algorithms, object data and gameplay orchestration into engine-neutral Falkana C++; replace only engine-facing services (scene graph, sprites, textures, actions, timing/scheduling, input/window and rendering) with Axmol-native adapters; keep FMOD and platform APIs as separately identified dependency boundaries; preserve original ARM64 evidence and raw offsets until cross-routine evidence justifies typed fields; and verify actual runtime wiring separately. A successful Axmol shared-library build is not proof that the original GD level/player lifecycle is running.

## Current C++ reconstruction mapping

Existing engine-neutral C++ ports cover selected player state, movement math, collision contacts, collision pipeline, game-layer frame-step coordination, substep planning, command/move-action ordering and trigger queue behavior. They are typed semantic ports and bounded reconstruction slices, not mechanical conversions of all Ghidra C files.

For updateMove, existing code covers entry delta scaling, current-X-velocity selection, reverse-player transition, damping arithmetic and one fused velocity increment. Remaining work includes upstream acceleration selection, the rest of the +0xAC8 branch graph, mode-specific movement, state resets, rotation and animation calls.

For updateJump, existing code covers fall predicates, velocity quantization, non-flying base velocity arithmetic, clamp/rotation gate, jump activation/accounting and flying gravity-flip transition slices. Remaining work includes complete branch guards, full flying/non-flying control flow, additional clamps and side effects.

Do not describe either routine as fully ported until its complete branch graph and observable state writes are covered by tests against ARM64 evidence.

## Next actions

1. Inspect the rerun conservative boundary artifact and verify external-import buckets.
2. Extend the boundary pass with ELF symbol/demangling data, vtable/RTTI evidence and cross-bucket call neighborhoods; keep unknown internal functions explicitly unknown.
3. Build a function-level correspondence matrix: original address/name, C/ASM evidence, matching Falkana C++ unit, reconstruction type, tests and remaining gaps.
4. Continue exact updateMove and updateJump branch slices from raw instruction listings, without changing the original physics cadence or inventing missing predicates.