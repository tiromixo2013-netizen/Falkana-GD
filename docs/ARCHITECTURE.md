# Falkana Core — Architecture Baseline

Status: architecture scaffold; not yet a port, build, or playable game.

## Upstream foundation

- Primary gameplay/code reference: https://github.com/Open-GD/OpenGD
- Upstream branch inspected: `main`
- Upstream structure observed: `Source/`, `Content/`, `proj.android/`, top-level `CMakeLists.txt`.
- OpenGD is marked unmaintained and states that gameplay is being rewritten and levels are not currently playable. Treat it as a codebase/reference to audit and selectively adapt, not as a finished game.
- OpenGD is GPL-3.0. Preserve notices and comply with GPL-3.0 for distributed derivative work. Do not copy Geometry Dash proprietary assets from an APK into this repository.

## Engine decision

Use Axmol as Falkana's only engine, behind a Falkana engine-adapter boundary. Do not include Cocos2d-x as a dependency, fallback, or compatibility engine. The audited OpenGD upstream is already Axmol-based, so this is a product refactor and gameplay-boundary cleanup, not a blind Cocos2d-to-Axmol port. See `docs/AXMOL_ONLY_MIGRATION.md`.

- Prototype renderer target: Axmol v3 beta/dev because its current project documentation lists Android Vulkan and GL backends (GL maps to OpenGL ES on Android).
- Stability fallback: Axmol 2.11.x LTS is the stable line, but its feature set must not be assumed to provide the same Vulkan RHI. Keep the engine adapter small so the backend can be revisited.
- Do not claim Vulkan 1.1+ support until Android device/runtime capability checks and an actual Vulkan build are tested.
- OpenGL ES 3.x remains a required Android target; verify the exact GLES version at runtime.

## Planned repository layout

```
Falkana/
  Core/                 lifecycle, services, configuration
  EngineAdapter/        Axmol boundary; renderer/device capability interface
  Gameplay/             fixed-step simulation, collision, input, level runtime
  Platform/Android/     Android entry points and capability probes
  Mods/
    Runtime/            plugin discovery, validation, lifecycle
    API/                stable public mod interfaces
  OmniModsGD/           in-game mod manager UI and package workflow
  UI/                   Falkana shell, settings, diagnostics
  Content/              original/test resources only
  docs/                 architecture, compatibility, build notes
```

This is a target layout, not a claim that these directories or modules are implemented yet.

## Non-negotiable design rules

1. Simulation uses a fixed timestep and is independent of render FPS, VSync, and frame pacing.
2. Rendering is behind an adapter; gameplay must not depend on Vulkan or GLES-specific calls.
3. Backend selection supports Auto / Vulkan / OpenGL ES, but only exposes a backend when runtime capability and build support both pass.
4. Mods run through a versioned API with metadata, permissions/capabilities, dependency checks, and safe enable/disable. Do not load arbitrary native code from untrusted packages by default.
5. Omni Mods GD is a lightweight in-game manager; package scanning and downloads must not block the game/render thread.
6. Hot reload is limited to reload-safe assets and scripts; native modules require restart unless a safe unload contract is proven.
7. Keep the platform shell, engine, gameplay, and mod manager separate. Avoid adding heavy optional systems to the core.
8. Treat original APK inspection as compatibility research only. Reuse only assets/code the project has rights to distribute; preserve original gameplay behavior through clean-room implementation and verified interfaces where required.

## First implementation sequence

1. Audit OpenGD's CMake, Android project, app lifecycle, gameplay classes, and resource loading. Record reusable code and blockers.
2. Pin an exact Axmol commit/tag for the prototype and build a minimal Android ARM64 app with GLES first.
3. Add Vulkan backend selection only after the same app builds and runtime probing confirms Vulkan support.
4. Establish deterministic fixed-step simulation tests before porting gameplay.
5. Port a minimal playable vertical slice, then add Omni Mods GD and the public mod API.
6. Test on Android ARM64 and keep performance/memory budgets explicit.

## Sources checked

- OpenGD README and repository: https://github.com/Open-GD/OpenGD
- Axmol repository and branch guidance: https://github.com/axmolengine/axmol
- Axmol website/release overview: https://axmol.dev/
