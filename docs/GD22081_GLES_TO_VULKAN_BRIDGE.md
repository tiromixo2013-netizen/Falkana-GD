# Geometry Dash 2.2081: replace the GLES runtime dependency with Falkana Vulkan

## Decision

The Android game ELF imports 84 `gl*` symbols from `libGLESv2.so`. Falkana must not enable Axmol OpenGL/GLES and must not silently fall back to the system GLES driver.

The intended binary boundary is:

```
libcocos2dcpp.so (original game + Cocos runtime; unchanged gameplay)
       |
       | 84 imported gl* ABI entry points
       v
libFalkanaVkCompat.so (Falkana-owned ABI shim; no GLES driver calls)
       |
       | explicit state translation / Vulkan commands
       v
Axmol's existing VkInstance / VkPhysicalDevice / VkDevice / queues
       |
       v
Vulkan 1.1+ render targets and presentation
```

The final repackaging step changes the original ELF's `DT_NEEDED` entry from
`libGLESv2.so` to `libFalkanaVkCompat.so` and packages that bridge. The bridge
exports the exact imported symbol names and ABI signatures, but its
implementation is Vulkan-only. This removes the system GLES runtime dependency;
it does **not** mean the binary-facing function names magically become Vulkan
calls. They remain a compatibility ABI at the boundary.

Do not patch the ELF dependency until the bridge exports and implements every
imported function used by the exact binary and passes relocation/load tests.

## Import inventory

The source of truth is `EngineAdapter/Gd22081GlesImportManifest.h`, generated
from the undefined dynamic symbols of the verified Geometry Dash 2.2081
ARM64 `libcocos2dcpp.so`. It records exactly 84 unique imports. The companion
`Gd22081GlesAbi.h` includes Khronos Android NDK GLES2 declarations and
compile-time checks the exact function-pointer prototype for every import
against its `PFNGL...PROC` type and the manifest count.

| Group | Translation responsibility |
|---|---|
| Buffers | GL buffer handles/storage/subranges -> VkBuffer + memory allocations and upload staging |
| Textures | GL texture objects, formats, mipmaps, pixel unpack state -> VkImage, VkImageView, sampler and upload staging |
| Shader/program | GLSL ES source, compile/link/log/status -> GLSL ES to SPIR-V, VkShaderModule and cached VkPipeline layouts |
| Vertex input | attribute arrays/pointers/strides -> VkVertexInput* state and bound VkBuffer offsets |
| Uniforms | uniform locations and typed writes -> reflected SPIR-V bindings, descriptor sets and uniform buffers |
| Framebuffers | attachments/status/renderbuffer storage -> VkImage views and VkFramebuffer/render-pass compatibility |
| Raster state | blend/depth/stencil/scissor/viewport/clear -> immutable or cached VkPipeline state plus dynamic commands |
| Draw | arrays/elements -> VkCmdDraw / VkCmdDrawIndexed after state validation |
| Query/readback | GL state queries/errors/strings and glReadPixels -> bridge-maintained state; readback only through explicit staging copies |

The exact function-name manifest is the ABI coverage checklist. Prototype
checks prove declaration compatibility only; they do not mean the Vulkan
wrapper functions have been exported or implemented.

## Axmol Vulkan integration

The pinned Axmol revision provides `ax::rhi::VulkanInterop`. Axmol publishes
its engine-owned `VkInstance`, `VkPhysicalDevice`, `VkDevice`, graphics queue
and queue-family index through `setVulkanBinding()`. Falkana registers
`Gd22081VulkanBindingCapture` before graphics initialization and captures
those handles. The bridge must use this shared device; it must not create a
duplicate Vulkan device.

Axmol's normal `Renderer` already provides an ordered `CallbackCommand`.
The renderer flushes earlier queued draw commands before invoking it, so it
is a suitable insertion point for a batch of original-game draw operations.
However, the stock callback exposes no RHI context. Falkana now carries
`tools/patch_axmol_rhi_callback.py`, applied during Android CMake configure,
which adds `Renderer::addRhiCallbackCommand()`. That callback receives
Axmol's active `GraphicsContext` and current `RenderTarget` at the ordered
callback point. It can therefore record through the existing frame context
rather than opening a second device/context or submitting an unsynchronized
queue.

`EngineAdapter/Gd22081RenderQueue.h` is the queue seam: wrappers enqueue
translated operations in call order; the engine schedules one Axmol RHI
callback to drain them in that order. The original game renderer still needs
to be wired to schedule this queue at its render boundary. Individual GLES
operations still need real Vulkan/RHI implementations.

## Required implementation layers

1. **ABI exports:** implement all exact Khronos GLES signatures from the NDK
   headers and export every manifest symbol with default visibility. The
   compile-time prototype checks are in place; actual exports are not.
2. **Per-context state:** maintain GL object-name tables, current bindings,
   active texture unit, vertex attribute declarations, program/uniform state,
   framebuffer attachments, pixel-store state, enable bits and sticky GL error
   state. GL names are not Vulkan handles.
3. **Ordered dispatch:** route wrapper calls into `Gd22081RenderQueue` and
   schedule the drain at the original game's render boundary. Keep all calls
   from a frame in original enqueue order.
4. **Shader path:** compile original GLSL ES source to SPIR-V (including
   precision qualifiers, built-ins, varyings, uniform reflection and link
   validation). Cache shader modules, descriptor layouts and pipeline variants.
   A shader compile success must preserve the original program's observable
   status and info log.
5. **Resource path:** translate buffer/texture/framebuffer/renderbuffer
   allocation and lifetime to Vulkan resources. Honor format support,
   compression, mip levels, filtering, wrap modes, pixel alignment and
   attachment completeness. Track ownership and defer destruction until GPU
   use has completed.
6. **Draw path:** accumulate GLES state and build/cache compatible Vulkan
   pipelines. Translate vertex formats, index types, blend/depth/stencil state,
   scissor, viewport, clears and draw ordering. Preserve alpha/blend semantics
   and Cocos render ordering.
7. **Readback/query path:** implement GL queries from bridge state. For
   `glReadPixels`, use a Vulkan image-to-buffer copy plus a staging buffer and
   correct format/origin conversion; do not read back full frames during normal
   rendering.
8. **Surface/lifecycle:** bind bridge frame boundaries to Axmol's Android
   surface recreation, resize, pause/resume and queue submission. The bridge
   must not submit against a stale swapchain or command buffer.
9. **ELF rewrite/package:** only after all 84 symbols are covered, rewrite
   `DT_NEEDED`, verify no unresolved symbols remain, inspect relocations and
   load the repackaged ELF on Android. Preserve all other dependencies and
   original game code bytes where possible; record before/after hashes.

## Non-negotiable constraints

- Keep the original game logic, physics, collisions, callbacks and update order
  authoritative. This work translates rendering/API behavior only.
- Keep Falkana/Axmol Android Vulkan-only: `AX_ENABLE_VK=ON`,
  `AX_ENABLE_GL=OFF`, `AX_RENDER_API=vk`.
- No GLES driver fallback, no no-op GL stubs, no fake success statuses, and no
  dropping unsupported calls silently.
- The current branch's target-device `vkCreateDevice` failure is still a
  blocker. The bridge cannot be validated until Falkana's Vulkan device
  initialization succeeds on the target phone.
- A source-level Cocos alias header is not a binary ABI replacement. This
  bridge only removes the GLES driver dependency; replacing the bundled Cocos
  runtime remains a separate ABI/lifecycle project.

## Acceptance gates

- [ ] Manifest matches exactly 84 undefined GLES imports in the immutable ELF.
- [ ] Khronos NDK prototype checks compile for all 84 imports on Android ARM64.
- [ ] Axmol RHI callback patch applies idempotently to the pinned commit and
      compiles; callback ordering and current-target lifetime tests pass.
- [ ] Original renderer schedules the translated-command queue at the correct
      render boundary.
- [ ] All 84 ABI symbols are exported and resolve after ELF dependency rewrite;
      no `libGLESv2.so` remains in `DT_NEEDED`.
- [ ] Bridge tests cover state transitions, shader compile/link, buffers,
      textures, FBO completeness, blending, stencil, indexed/non-indexed draws,
      and readback.
- [ ] Vulkan validation layers report no lifetime, synchronization, layout or
      descriptor errors.
- [ ] Render captures match original GLES output for representative Geometry
      Dash scenes within a documented tolerance.
- [ ] Startup, pause/resume, resize, retry/death and teardown pass on the
      Galaxy M14 (Snapdragon 680 / Adreno 610).
- [ ] Only after those gates may the original GLES dependency be removed from
      the shipped APK.

## Current status

Added:
- Exact 84-symbol import manifest.
- NDK/Khronos ABI prototype checks tied to the import manifest.
- Shared Axmol Vulkan device/queue capture.
- Reproducible Axmol ordered RHI callback patch, applied from both CMake and
  Android CI.
- Thread-safe ordered command queue that receives the active RHI context and
  render target.

Not yet implemented:
- The 84 exported ABI functions and their Vulkan/RHI translations.
- Wiring the original game's render boundary to schedule the queue.
- ELF `DT_NEEDED` rewrite and packaged bridge.
- Original-vs-Vulkan render parity or target-device validation.

The Android build must pass with the Axmol patch and NDK ABI header before the
prototype/callback seam is considered build-verified. The target-device Vulkan
device-creation failure remains a separate release blocker.
