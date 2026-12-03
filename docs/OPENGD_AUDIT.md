# OpenGD source audit — Falkana

Audit date: 2026-12-03
Upstream: https://github.com/Open-GD/OpenGD
Audited upstream branch: `main`
Audited upstream commit: `2a0e30793d86247ad5839a26a8f0ee586f9e84dd`

## Findings

- OpenGD is a C++ / CMake project built on Axmol APIs (`ax::` namespace).
- Main source tree contains game and UI classes such as `PlayLayer`, `BaseGameLayer`, `PlayerObject`, `GameObject`, `GameManager`, level/editor/browser layers and toolbox helpers.
- `CMakeLists.txt` expects an external Axmol root via `AX_ROOT` (or an embedded `axmol/` directory); it builds the common `Source/*.cpp` set and adds Android JNI entry point when targeting Android.
- Android project uses Gradle + externalNativeBuild/CMake and a `libaxmol` Gradle module. The app module sets ABI filters from Axmol properties and links the native app as a shared library.
- `PlayLayer` and `BaseGameLayer` are tightly coupled to Axmol scene graph, audio, sprite batching, resource loading and UI. They are not a clean engine-independent gameplay module yet.
- `BaseGameLayer::init` creates effect management, batch nodes and loads the level. The current source also contains a commented-out multithreading experiment; do not treat it as a working threaded simulation.
- OpenGD README explicitly says the repository is unmaintained and gameplay is being rewritten; levels are not currently playable. It also requires external Geometry Dash 2.1/2.2 resources to run.
- License is GPL-3.0. Any distributed derivative must retain notices and satisfy GPL-3.0. Do not commit proprietary Geometry Dash APK assets/resources to this repository.

## Engine migration correction\n\nThe inspected upstream revision is already Axmol-based, not a Cocos2d-x runtime that needs a wholesale engine replacement. Falkana's job is to keep Axmol as the only engine, remove any future Cocos2d-x dependencies, and refactor OpenGD gameplay/presentation boundaries. See `docs/AXMOL_ONLY_MIGRATION.md`. Do not mechanically rename APIs or duplicate an engine migration.\n\n## Axmol version decision

Axmol's current repository documents:
- `dev`: v3 pre-release line, C++23, Android Vulkan + GL backends (GL maps to OpenGL ES on Android).
- `release/2.x`: stable v2 LTS, C++20; do not assume v2 has the v3 Vulkan RHI.

For the first renderer prototype, pin Axmol `dev` to commit:
`e0e8181770ff914e54ae33be61dab2595430303c`

This is a moving development line even when pinned; upgrades must be deliberate. Vulkan 1.1+ is a runtime requirement to verify, not a feature proven by a successful compile. GLES 3.x must be queried at runtime.

## Reuse plan

Potentially reusable after code review and tests:
- Gameplay object model and level parsing concepts in `GameObject`, `EffectGameObject`, `BaseGameLayer`, `PlayLayer`.
- Player movement and collision behavior in `PlayerObject` and related collision helpers.
- Existing UI/level-management concepts where they do not depend on proprietary assets or unsupported server behavior.

Do not bulk-copy the entire source tree before the audit. Extract simulation rules behind a small interface first; isolate Axmol nodes, audio, textures, and input in adapters.

## Android blockers / checks before a device build

1. Pin and fetch the Axmol commit above, then verify Android setup scripts, Gradle plugin, NDK and CMake requirements.
2. Verify `libaxmol` project wiring and Android manifest/application activity.
3. Build a minimal ARM64 shell with GLES first; add Vulkan as a separately tested backend.
4. Probe Vulkan API version and GLES version on device before exposing backend choices.
5. Test fixed-step simulation determinism independently from display refresh and FPS cap.

## Foundation code added in this branch

- `Core/SimulationClock.*`: configurable fixed-step accumulator with bounded catch-up and explicit dropped-time reporting. It does not choose Geometry Dash's tick rate; the game integration must determine that from verified gameplay behavior.
- `EngineAdapter/RendererBackend.h`: backend capability model and Vulkan 1.1 / GLES 3+ checks; no real renderer initialization yet.
- `Mods/API/ModAPI.h`: minimal versioned mod lifecycle contract. No package loader or native code execution is implemented yet.

These are scaffolding interfaces, not a playable game or a completed Android build.
