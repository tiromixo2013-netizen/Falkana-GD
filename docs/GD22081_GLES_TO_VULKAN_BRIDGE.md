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
ARM64 `libcocos2dcpp.so`. It records exactly 84 unique imports:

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

The exact function-name manifest is the ABI coverage checklist. It is not a
claim that the implementation already exists.

## Required implementation layers

1. **ABI exports:** use Khronos GLES 2.0/3.0 headers for exact C signatures,
   calling convention, integer widths, pointer constness and return types.
   Export every manifest symbol with default visibility. Do not invent
   signatures from names.
2. **Per-context state:** maintain GL object-name tables, current bindings,
   active texture unit, vertex attribute declarations, program/uniform state,
   framebuffer attachments, pixel-store state, enable bits and sticky GL error
   state. GL names are not Vulkan handles.
3. **Vulkan device injection:** acquire the exact Vulkan device, graphics queue,
   queue-family index, allocator and synchronization ownership from Axmol.
   Never create a second independent device for the bridge unless external
   memory and semaphore sharing are explicitly implemented and tested.
4. **Shader path:** compile the original GLSL ES source to SPIR-V (including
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
- [ ] ABI prototype test for all exported functions passes on Android ARM64.
- [ ] ELF rewrite resolves all imports to `libFalkanaVkCompat.so`; no
      `libGLESv2.so` remains in `DT_NEEDED`.
- [ ] Bridge tests cover state transitions, shader compile/link, buffers,
      textures, FBO completeness, blending, stencil, indexed/non-indexed draws,
      and readback.
- [ ] Vulkan validation layers report no lifetime, synchronization, layout or
      descriptor errors.
- [ ] Render captures match the original GLES output for representative
      Geometry Dash scenes within a documented tolerance.
- [ ] Startup, pause/resume, resize, retry/death and teardown pass on the
      Galaxy M14 (Snapdragon 680 / Adreno 610).
- [ ] Only after those gates may the original GLES dependency be removed from
      the shipped APK.

## Current status

The 84-symbol manifest has been added. No Vulkan ABI bridge implementation,
ELF dependency rewrite, or runtime parity test is claimed yet. The next code
step is to add the exact Khronos prototypes and an ABI export/coverage test,
then inject Axmol's Vulkan device/context into the bridge before implementing
resource and draw translation.
