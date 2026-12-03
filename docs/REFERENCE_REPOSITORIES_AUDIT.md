# External Reference Repositories Audit (Geometry Dash 2.2 / 2.2081)

Audit date: 2026-12-03

This document records repository-level inspection for the proposed references. None of these repositories is a plug-and-play Axmol game implementation. Their claims are treated as claims until verified against source, the target 2.2081 binary, and runtime behavior.

## Executive decision

Use a layered reference strategy:

1. **GDP, branch `2.2`** remains the primary source for inspected physics behavior. Its focused decompilations are more useful for individual movement/collision functions than broad class stubs.
2. **Geode bindings, `bindings/2.2081`** is the structural map for the exact target version: class names, member declarations, method signatures, virtual ordering, and platform-specific addresses. It is not implementation source.
3. **apersonwhomakesstuff/GD-2.2-Android-DECOMP** is a secondary research lead for ARM64/Android object layout and selected system behavior, but its own README and source show that much of PlayerObject behavior is approximate or stubbed. Do not use it as a physics truth source.
4. **CallocGD/GD-2.205-Decompiled** is historical background only. Its README says it is no longer in use and points to the 2.206 repository; it explicitly says it is not a matching decompilation. Do not treat it as a 2.2081 implementation.
5. **GD-Decompiled-2-2/cpp** is an archived community source project. It has only a very small commit history, and its latest commit describes an unfinished Cocos wrapper. It is not evidence of a complete or verified 2.2 source reconstruction.

## Repository findings

### 1. GDP — primary physics reference

Repository: https://github.com/camila314/gdp/tree/2.2

- The `2.2` branch is the default branch.
- The README describes focused Geometry Dash physics decompilation.
- The inspected files include the main GJBaseGameLayer update loop, player jump update, solid collision, slope collision, slope Y position, and ship rotation.
- This is focused function-level reference material, not a complete engine/game source tree.
- No LICENSE file was present at the inspected branch root. Until licensing is clarified, keep GDP as a linked research reference and avoid copying substantial source text/code into Falkana.

### 2. Geode bindings — exact 2.2081 structure reference

Repository: https://github.com/gdsolver/geode-bindings/tree/main/bindings/2.2081

The 2.2081 directory exists and contains `GeometryDash.bro`, `Cocos2d.bro`, `FMOD.bro`, `Kazmath.bro`, and supporting binding files.

The inspected `GeometryDash.bro` contains declarations for:
- `PlayerObject`
- `GJBaseGameLayer`
- `GJEffectManager`
- `EffectGameObject`
- `ShaderLayer`
- `GameObject`
- `PlayLayer`

These declarations are valuable for designing Falkana's own state model and adapters, but they do not provide the method bodies. Addresses and member offsets are version/platform-specific. Never use a Windows address as an Android ARM64 address, and never treat a binding declaration as proof of behavior.

### 3. apersonwhomakesstuff/GD-2.2-Android-DECOMP — partial ARM64 research

Repository: https://github.com/apersonwhomakesstuff/GD-2.2-Android-DECOMP

Verified repository facts:
- Public C++ repository, MIT license.
- Latest inspected commit is dated 2026-02-03.
- It contains files named `PlayerObject.cpp`, `GJBaseGameLayer.cpp`, and `GJEffectManager.cpp`, among others.
- The README describes itself as a recreation based on ARM64 disassembly and labels several areas as incomplete.

Important quality caveats from direct source inspection:
- `PlayerObject.hpp`, `GJBaseGameLayer.hpp`, and `GJEffectManager.hpp` are only forward-declaration stubs in the inspected tree.
- `PlayerObject.cpp` contains explicitly approximate values/logic (for example, a placeholder ring jump impulse), simplified collision and slope handling, and unimplemented checkpoint/input behavior.
- `GJBaseGameLayer.cpp` mixes class definitions and illustrative/decompiled snippets; at least one shown function contains an apparent syntax break. It is not a build-ready complete class implementation.
- `GJEffectManager.cpp` describes inferred containers and cleanup structures, but destructor/container reconstruction is not equivalent to a functioning trigger/effect runtime.
- The README's progress table itself says effect timeline scheduling and full trigger execution are incomplete, and PlayLayer runtime loop/tick processing has not started.

Decision: use this repository only as a hypothesis generator for Android/ARM64 layout and selected areas that can be independently confirmed. Do not import its current PlayerObject movement or effect manager wholesale, and do not label its physics as clean-room verified.

### 4. CallocGD/GD-2.205-Decompiled — superseded historical source

Repository: https://github.com/CallocGD/GD-2.205-Decompiled

The README says:
- It contains material from 2.204 and Android 2.205.
- It is no longer in use and points contributors to the 2.206 repository.
- It is not a matching decompilation.
- Its associated documentation is mainly 2.11 and may be stale for 2.2 additions.

Decision: useful for historical comparison and discovering class names or older behavior, but not a source of truth for target version 2.2081. If a useful function is found, compare it against GDP 2.2 and 2.2081 bindings first.

### 5. GD-Decompiled-2-2/cpp — archived and incomplete

Repository: https://github.com/GD-Decompiled-2-2/cpp

Verified facts:
- The repository is archived/read-only.
- Its README calls it Geometry Dash C++ source.
- The repository has only three commits in the inspected history.
- The latest commit (2025-11-07) says an unfinished Cocos wrapper was added and might be implemented in the future.
- The organization describes the work as an initial binary disassembly with ongoing code hygiene and renaming of cryptic functions.

Decision: inspect individual files if they contain a useful, verifiable function, but do not use the repository as a complete reconstructed game or Axmol port. The existence of a `src` directory does not prove that gameplay classes or complete 2.2 methods are present.

## How this changes Falkana's implementation

### Physics and player

- Keep the current `Gd22StepPlan` as a timing primitive derived from GDP's update loop; it is not the complete simulation loop.
- Use Geode 2.2081 bindings to enumerate the target player state and distinguish fields/methods by target version.
- Use GDP 2.2 for behavior where the full function has been inspected.
- Cross-check Android-specific hypotheses against the Android decomp project only when they agree with GDP behavior or can be validated against the original 2.2081 APK.
- Do not copy approximate placeholder logic into `PlayerMotionKernel`. Port complete, understood branches and keep uncertain values isolated and marked.

### Effects, triggers, and shaders

- Use the 2.2081 bindings to inventory effect-related classes and API surfaces, especially `GJEffectManager`, `EffectGameObject`, `ShaderLayer`, and `GJBaseGameLayer`.
- Use GDP's update loop for ordering and state timing where covered.
- Use OpenGD Remastered as an Axmol architecture/presentation reference, not as proof of exact RobTop 2.2 behavior.
- Treat the Android decomp's `GJEffectManager` data-layout notes as unverified hypotheses. Reconstruct a safe, engine-independent effect scheduler and command model instead of reproducing binary container offsets.
- Implement shader effects as Axmol-native rendering passes/materials. Do not transplant old Cocos shader setup without checking Axmol's shader, render-texture, coordinate, and lifecycle APIs.

## Planned implementation sequence

1. Complete the GDP 2.2 physics audit and retain the new step-plan tests.
2. Build a 2.2081 binding inventory for PlayerObject and GJBaseGameLayer fields/methods.
3. Replace the simplified movement kernel in small, independently tested behavior families.
4. Build a stateful collision/slope response layer and compare against original gameplay.
5. Inventory 2.2081 effect types and trigger dispatch surfaces from bindings.
6. Implement effect timing, group/color/opacity/move/rotate/scale channels and trigger queues in the engine-independent core.
7. Implement Axmol adapters for sprites, actions, render textures, shader passes, audio, and camera.
8. Verify all of the above in a playable test scene against the user's 2.2081 APK.

## Non-claims

This audit does not establish that any listed decompilation is complete, that its functions are all correct, or that Falkana currently implements the corresponding game features. No original game assets are included or copied by this document.
