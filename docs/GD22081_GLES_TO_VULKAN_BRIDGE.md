# Geometry Dash 2.2081: Vulkan-only native port

## Binding decision

Falkana is a **Vulkan-only replacement runtime**. It does not translate GLES calls at runtime, does not export a GLES compatibility ABI, and does not load or fall back to `libGLESv2.so`.

The old Geometry Dash 2.2081 Android binary imports 84 GLES symbols. That binary cannot be made GLES-free by merely deleting `libGLESv2.so` from `DT_NEEDED`: its relocations still require those symbols. Falkana therefore treats the old ELF and its decompilation as research/reference material, and ports the required game and engine behavior into Falkana's own native runtime.

## Target architecture

```
Geometry Dash 2.2081 research data
  - symbols, strings, decompilation, ELF metadata
  - validated behavior notes and test fixtures
                 |
                 v
Falkana native gameplay runtime
  - game loop and lifecycle
  - player/object state and callbacks
  - physics, collision, triggers and timing
  - level/resource model
                 |
                 v
Axmol RHI / Vulkan backend only
  - Vulkan buffers, images, pipelines and descriptors
  - Vulkan command recording and presentation
                 |
                 v
Android Vulkan 1.1+ (Adreno 610 target)
```

The original Cocos2d/GLES renderer is not part of the shipped runtime. Cocos-facing source APIs may be used as temporary porting references, but they must be replaced by native Falkana/Axmol interfaces before release. No binary shim is considered an acceptable final implementation.

## Vulkan-only build contract

Android configuration must force:

- `AX_ENABLE_VK=ON`
- `AX_ENABLE_GL=OFF`
- `AX_RENDER_API=vk`

The Android artifact must not link to or package `libGLESv2.so`, must not contain GLES imports, and must not select an OpenGL/GLES backend at runtime. The 84-symbol inventory in `EngineAdapter/Gd22081GlesImportManifest.h` is retained only as an audit checklist for proving that the legacy GLES dependency has not leaked into Falkana. It is not an implementation target.

## Porting rules: preserve behavior, replace implementation

1. Preserve original gameplay semantics: update ordering, fixed/variable time behavior, player state transitions, gravity, jump, slopes, collision ordering, triggers, object activation, death/retry and callbacks.
2. Reimplement rendering and resource ownership using Axmol RHI/Vulkan APIs. Do not emulate GLES state or expose GLES entry points.
3. Keep CPU gameplay state authoritative. GPU auxiliary data (motion/depth/history) is optional and must never change collision or physics outcomes.
4. Treat decompiled functions as research candidates, not verified source. For every ported routine, retain its original ELF address, size, disassembly/decompilation reference, assumptions, and regression tests.
5. Port in small independently testable subsystems. Do not replace a subsystem until its behavior is compared against known original-game cases.
6. Keep all Vulkan work on Axmol's owned device/queue and obey its frame, command-buffer, render-target, synchronization and surface lifecycle.

## Integration objective: replace the old engine library

The intended deliverable is not a separate approximation of Geometry Dash and not a clean-room rewrite of all gameplay rules. Falkana's library is intended to **replace the old engine/game runtime library**. Existing original-game logic recovered from the 2.2081 research must be adapted to Falkana's types, ownership model, update pipeline, object model, resource interfaces and Vulkan renderer, then integrated into the library.

### Compatibility and integration layers

- **Behavior compatibility:** retain original function semantics and state transitions wherever evidence supports them. Do not substitute guessed physics, collision boxes, timing or trigger rules.
- **State compatibility:** map recovered original fields and predicates into typed Falkana state adapters. Keep offsets and source evidence beside each mapped field; never treat an adapter snapshot as the complete original class unless proven.
- **Subsystem compatibility:** adapt player, object, collision, trigger, portal, level and update routines to Falkana interfaces. Connect the adapted routines to the actual runtime pipeline rather than leaving them as isolated research helpers or injected empty callbacks.
- **Engine replacement:** replace old Cocos2d/GLES engine services with Falkana/Axmol Vulkan services: lifecycle, scheduling, node/object ownership, resource loading, sprite/texture handling, rendering, input and audio integration as required. The old engine binary is not loaded alongside Falkana.
- **Library integration:** compile the compatible gameplay modules into Falkana's native library and expose the expected app/runtime entry points from that library. The final library—not a wrapper around the old one—owns the game loop and gameplay state.

### Required compatibility milestones

1. Define Falkana-owned equivalents for the original engine interfaces and data structures used by each recovered subsystem.
2. Adapt each recovered routine to those interfaces, preserving verified behavior and documenting unresolved semantics.
3. Wire adapted routines into the real player/object/game-layer lifecycle and simulation phases; remove placeholder callback-only operation as integration progresses.
4. Route resource and draw operations through the Vulkan-only renderer while keeping gameplay/physics results independent of rendering.
5. Build the replacement shared library and inspect its ELF: no dependency on the original `libcocos2dcpp.so`, no GLES imports, and no GLES runtime dependency.
6. Run differential tests for the adapted gameplay routines, then device tests for the replacement runtime.

The current `Gd22AxmolRuntime` callback harness and individual `Core` routines are integration scaffolding and partial recovered behavior. They are not yet evidence that the original engine has been replaced. The replacement is complete only when the gameplay modules are connected to the runtime and the final Android library passes the compatibility and Vulkan-only acceptance gates.

## Research candidates

Known ELF function-boundary candidates (addresses are offsets in the analyzed ARM64 image; they are not verified C++ source):

| Function | ELF offset | Size |
|---|---:|---:|
| `PlayerObject::updateJump` | `0x00634c40` | 332 |
| `PlayerObject::update` | `0x0063f4d8` | 172 |
| `PlayerObject::hitGround` | `0x0062cfd0` | 9184 |
| `PlayerObject::hitGroundNoJump` | `0x0062d670` | 7488 |
| `PlayerObject::flipGravity` | `0x0062e7d8` | 3032 |
| `PlayerObject::updateCollide` | `0x00624310` | 37968 |
| `PlayerObject::preSlopeCollision` | `0x00633270` | 11944 |
| `GJBaseGameLayer::update` | `0x0089d808` | 676 |
| `GJBaseGameLayer::updateTimeWarp` | `0x00854904` | 96 |
| `GJBaseGameLayer::collisionCheckObjects` | `0x0088b734` | 536 |
| `GJBaseGameLayer::checkCollisions` | `0x00894970` | 24 |
| `GJBaseGameLayer::updatePlayerCollisionBlocks` | `0x00860d40` | 156 |

These are prioritization hints only. Large routines such as `updateCollide` and `hitGround` must be decomposed and validated before any production implementation is claimed.

## Known blockers

- Axmol's current Vulkan device initialization has previously failed on the target Galaxy M14. A successful CI build does not prove `vkCreateDevice` succeeds on the phone.
- The current Falkana Android app is an engine/scaffold build; it is not yet the complete Geometry Dash 2.2081 runtime.
- No complete original gameplay subsystem has been proven behavior-equivalent solely by decompilation.
- Original game assets and licensing/distribution permissions must be handled separately from the runtime port.

## Acceptance gates

- [ ] Android build config proves Vulkan enabled and GL disabled.
- [ ] Final APK and native ELF have no GLES imports or GLES runtime dependency.
- [ ] No GLES compatibility shim, GLES fallback, or GLES driver call exists in shipped code.
- [ ] Vulkan instance/device/swapchain creation succeeds on Galaxy M14 (Snapdragon 680 / Adreno 610) and Galaxy A05 where supported.
- [ ] Native gameplay loop and lifecycle are implemented.
- [ ] Physics, collision, update ordering, triggers, player state transitions and retry/death behavior pass differential regression tests against Geometry Dash 2.2081.
- [ ] Level loading and required resources work without the original Cocos/GLES runtime.
- [ ] Render output and frame pacing are validated on target devices.
- [ ] Startup, pause/resume, resize, background/foreground and teardown pass on device.

## Status snapshot

Verified in CI for the current scaffold: Axmol Vulkan configuration, native engine/app-library compilation, and Android APK packaging when the corresponding workflow completes.

Not yet established: a complete Geometry Dash runtime port, gameplay parity, successful Vulkan device creation on the target phone, or a release APK that has been inspected and proven free of GLES imports.

The filename of this document is retained for continuity; its content supersedes the former GLES-to-Vulkan shim proposal.