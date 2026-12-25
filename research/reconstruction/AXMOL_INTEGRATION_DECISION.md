# Axmol Integration Decision for Falkana-GD

## Decision

Use the Axmol `dev` line for the Android renderer integration, pinned to:

- Upstream: https://github.com/axmolengine/axmol
- Ref: `dev`
- Pinned commit: `41d1979b406518176f86ac459470850dbef92e77`
- Upstream license: MIT (verify and preserve all notices when vendoring/building).

Reason: the inspected `dev` engine CMake explicitly supports Android render APIs `vk` and `gl`, and selects Vulkan + GL by default on Android. It exposes `AX_RENDER_API` and compiles the selected RHI backend. This is the appropriate branch for the requested Vulkan path. The stable `release/2.x` branch is C++20 but its inspected CMake options do not expose the Android Vulkan RHI selection; it is therefore not the selected renderer branch.

## Language boundary

Axmol `dev` is C++23. Keep the recovered gameplay library as a separate target with its existing C++17 requirement initially; do not mechanically upgrade or rewrite recovered gameplay code merely to satisfy the engine. The Android app/engine integration target may use C++23. Any shared headers crossing that boundary must remain compatible with both targets.

## Required integration layers

1. **Original GD ABI layer** — recovered layouts, vtables, calling conventions, symbols, and object lifetime. No guessed class layouts.
2. **Cocos compatibility facade** — implement only the Cocos APIs actually referenced by the recovered GD code, mapping them to Axmol types and lifecycle. Keep GD logic out of this facade.
3. **Gameplay bridge** — connect the recovered `PlayerObject`, `GameObject`, `GJBaseGameLayer`, and `PlayLayer` behavior to the independent gameplay core as ABI evidence becomes verified.
4. **Axmol Android host** — Android lifecycle, input/touch coordinate mapping, asset loading, audio, and frame scheduling.
5. **Vulkan RHI** — build Axmol with `AX_RENDER_API=vk`; verify the produced Android binary and runtime device support. Do not claim Vulkan 1.1 runtime success based on compilation alone.

## Build gates

- Gate A: gameplay core builds for `arm64-v8a` (current workflow).
- Gate B: pinned Axmol engine builds for Android `arm64-v8a` with `AX_RENDER_API=vk`.
- Gate C: a minimal JNI shared library links both `falkana_gameplay` and Axmol.
- Gate D: Cocos compatibility facade compiles against real Axmol headers.
- Gate E: recovered GD entry points and assets are connected; then package APK.
- Gate F: runtime tests on Adreno 610 and Mali-G52, including touch mapping, audio, level loading, and Vulkan fallback behavior.

## Non-goals / safeguards

- This is not a fresh Geometry Dash clone or gameplay simulation.
- Do not replace GD's physics, collision, trigger, or level logic with Axmol equivalents.
- Do not add an intermediate renderer or claim the original game library has been replaced until the JNI shared library is linked and packaged.
- Do not mark a partially recovered callback coordinator as a complete implementation of its original GD method.
- Keep the existing C++ gameplay tests enabled in host CI; Android packaging can disable host test executables.

## Current status

The repository currently contains a standalone gameplay static library and its tests. It does not yet contain Axmol sources, a Cocos compatibility facade, a JNI application target, or a replacement `.so`. The next build task is Gate B, followed by Gate C.
