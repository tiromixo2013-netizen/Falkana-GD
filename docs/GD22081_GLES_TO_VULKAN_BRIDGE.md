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