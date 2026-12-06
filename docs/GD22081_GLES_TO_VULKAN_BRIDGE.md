# Geometry Dash 2.2081 — original-library-compatible Falkana engine

## Correct project objective

Falkana is **not a replacement game and not a clean-room rewrite of Geometry Dash gameplay**. The original Geometry Dash 2.2081 game library remains the source of truth for game commands, gameplay behavior, physics, collisions, object logic, level semantics and update ordering.

The project goal is to integrate the Falkana engine implementation into the original library/runtime boundary so that the original library's existing commands and expectations continue to work, while the old engine's internal services are replaced by Falkana's optimized implementations. In other words: **preserve the original library's contract; replace the engine implementation behind that contract.**

This also means previously extracted and implemented work is retained and integrated. Do not discard the existing Core modules, ABI research, physics/collision findings, render optimizations, memory work, or GPU motion/depth work merely because integration is incomplete.

## Required architecture

```
Original Geometry Dash 2.2081 game code and library contract
  - original gameplay commands and call sequence
  - original physics, collision, object and level semantics
  - original ABI/API expectations and data layouts
                 |
                 v
Falkana compatibility/integration boundary
  - ABI-compatible entry points, symbols, calling conventions
  - verified object layouts, vtables and ownership/lifetime rules
  - original command semantics mapped to Falkana services
                 |
                 v
Falkana engine implementation
  - scene/object lifecycle and scheduling
  - resource and texture management
  - render submission and batching
  - CPU/RAM and GPU-side optimizations
  - Vulkan renderer and synchronization
                 |
                 v
Android Vulkan backend (target: Adreno 610)
```

The original game logic must continue to issue the commands it already knows. Falkana must understand those commands through a compatible ABI/API boundary and execute them using its own implementations. The game must not be replaced by a separate approximation that merely resembles its behavior.

## Vulkan-only rendering with original command compatibility

The legacy ARM64 `libcocos2dcpp.so` imports 84 GLES symbols. Those imports describe part of the original engine command interface; they do not mean Falkana should load or execute the GLES driver.

The intended final arrangement is:

- Preserve the original library's required ABI/API surface and command semantics wherever necessary for binary compatibility.
- Implement the corresponding engine/render services inside Falkana, backed by Axmol RHI/Vulkan.
- Do not link to or call the Android `libGLESv2.so` driver; do not create a GLES renderer or runtime fallback.
- Do not simply delete the 84 symbols from the original ELF while leaving unresolved call sites.
- Replace the old engine implementation behind the compatible boundary, then verify the final dependency/import graph and runtime behavior.

The 84-symbol inventory in `EngineAdapter/Gd22081GlesImportManifest.h` is an ABI compatibility/audit inventory. It must be used to decide which original command entry points need a Vulkan-backed implementation or safe handling. It is not permission to load GLES, and it must not be discarded before all callers are accounted for.

## Compatibility work already recorded

The following work is part of the project and must be carried forward:

- Original ARM64 ELF analysis: ELF64, AArch64, combined engine/game library, imported symbols and exported symbols catalogued.
- Exact inventory of 84 GLES imports and the original library's dynamic symbol surface.
- `CCObject` ABI work: verified reference-count field at `+0x14`, ARM64-compatible retain/release behavior and original vtable deletion behavior; tests were reported passing.
- Existing ABI research for Cocos object ownership and the next compatibility surfaces: autorelease pool / `CCPoolManager`, `CCNode` layout and vtables, `CCDirector` and `CCScheduler` sequencing.
- Extracted Geometry Dash gameplay research and Core modules for verified physics predicates, jump eligibility, slope velocity, collision helpers, trigger/portal behavior, update pipeline and level/object handling.
- Rendering and CPU/RAM optimization work, including object transform/batch planning and GPU motion/depth history components. Some of this remains partial or not connected to the live game path.

These are not disposable experiments. The task is to connect and complete their compatibility/integration layers.

## Integration rules

1. **Preserve original behavior:** original physics, collision order, object state transitions, triggers, portals, timewarp, update ordering, level semantics and gameplay callbacks remain authoritative unless a change is separately proven behavior-equivalent.
2. **Preserve ABI/API:** match symbol names, ARM64 calling convention, argument/return types, object memory layout, vtable shape, reference counting, autorelease semantics and lifecycle expectations for each compatibility surface used by the original library.
3. **Replace internals:** implement engine services behind those contracts with Falkana's scene/runtime, resource manager, scheduler, renderer and Vulkan backend.
4. **Integrate, do not strand:** recovered Core routines and optimizations must be called by the real original command path. A standalone helper, test harness or injected callback alone is not full integration.
5. **No guessed compatibility:** each ABI item must be supported by ELF/symbol/disassembly evidence or verified tests. Mark unknown fields and behavior explicitly.
6. **Vulkan owns rendering:** all actual GPU work goes through the Vulkan device/queue and Axmol RHI lifecycle. No GLES driver calls and no GLES fallback.
7. **Retain existing work:** do not remove prior modules or research artifacts unless proven obsolete and replaced by a tested implementation.

## ABI compatibility priority

Work through the original engine contract in dependency order:

1. `CCObject`: retain/release, reference count, destruction and vtable dispatch.
2. Autorelease pool / `CCPoolManager`: pool creation, add/release ordering and frame boundaries.
3. `CCNode`: object layout, parent/child ownership, transforms, visibility, lifecycle and virtual dispatch.
4. `CCDirector` / `CCScheduler`: frame sequencing, scheduled updates, priorities, pause/resume and delta-time behavior.
5. Renderer and resources: texture/sprite/cache interfaces, render commands, batching and Vulkan resource ownership.
6. Geometry Dash-specific classes: adapt their original calls to Falkana's compatible object and engine services without rewriting their gameplay rules.

The already verified `CCObject` work must not be restarted or replaced with a generic Cocos approximation. Continue from its tests and evidence.

## Existing research candidates

The following ARM64 ELF function boundaries were identified in the 2.2081 research dump. They are candidates for validation and compatibility integration, not proof that full implementations are complete.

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

## Current implementation status — do not overstate

- The repository contains a Falkana/Axmol Android scaffold and a growing Core library.
- Android CMake currently forces `AX_ENABLE_VK=ON`, `AX_ENABLE_GL=OFF`, `AX_RENDER_API=vk`.
- The current `Gd22AxmolRuntime` is still a callback-driven integration harness; it is not yet the original library's complete compatible runtime.
- The Core collision and physics helpers are partial recovered/adapted behavior, not a complete replacement for original `PlayerObject` or `GJBaseGameLayer`.
- `CCObject` compatibility was previously verified in tests; autorelease, node/vtable and director/scheduler compatibility remain to be completed.
- The last recorded Android CI built the native engine/app library; APK packaging was still in progress at that checkpoint.
- Vulkan device creation on the target phone remains a separate device-validation blocker.

## Acceptance criteria

- [ ] Original library command/ABI surface used by Geometry Dash is mapped and implemented in Falkana.
- [ ] `CCObject` behavior remains passing and is integrated with the real runtime.
- [ ] Autorelease pool, `CCNode`, director and scheduler contracts are implemented and tested.
- [ ] Original Geometry Dash logic calls Falkana-compatible engine services without gameplay rewrite.
- [ ] Existing physics, collision, update, level, rendering, CPU/RAM and GPU motion/depth work is integrated rather than dropped.
- [ ] Render/resource commands are executed through Vulkan; no GLES driver dependency or fallback ships.
- [ ] Final ELF preserves required original-facing ABI entry points while its internal rendering implementation is Vulkan-backed.
- [ ] Differential tests cover original physics/collision/update behavior.
- [ ] Target-device tests confirm Vulkan device/swapchain creation and stable gameplay on Galaxy M14 (Snapdragon 680 / Adreno 610).

The deliverable is the original Geometry Dash library/runtime contract served by Falkana's optimized Vulkan engine implementation—not a new game, not a disconnected engine demo, and not a rewrite that discards the original commands.
