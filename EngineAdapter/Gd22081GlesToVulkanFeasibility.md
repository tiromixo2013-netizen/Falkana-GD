# Geometry Dash 2.2081 GLES-to-Vulkan conversion feasibility

Target binary: `libcocos2dcpp.so` (ARM64, Build ID
`ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`).

Scope: the 84 distinct undefined `gl*` imports recorded in
`Gd22081GlesImportManifest.h`. This is a feasibility assessment, not an
implementation or proof of runtime compatibility.

## Decision

**Feasible in principle: YES. Direct one-function-to-one-function substitution:
NO.**

The replacement should be a Vulkan-native shared library named
`libFalkanaGLVk.so`. It exports the exact 84 imported GLES symbol names and
ARM64-compatible C ABI, but internally maintains the subset of GLES2 state
used by the game and records/translates that state into Vulkan resources,
pipelines, descriptors, command buffers, and synchronization. It must not
load, link to, or call a system GLES implementation or create an EGL/GLES
context.

This is a compatibility ABI at the binary boundary, not a GLES renderer:
Vulkan is the only graphics backend.

## Per-group feasibility

| Group | Imports | Feasibility | Vulkan implementation strategy |
|---|---:|---|---|
| Buffers | 5 | High | GL-name to VkBuffer allocation table; staging/device-local memory; preserve ARRAY/ELEMENT binding and BufferData/SubData semantics. |
| Textures | 10 | High, with format caveats | GL-name to VkImage/VkImageView/sampler; upload staging; format mapping; mip generation via Vulkan blit or compute. Compressed formats must be checked against device features. |
| Shader/program | 13 | Medium-high, major subsystem | Capture GLSL ES source; translate/compile to SPIR-V (including GLES precision, varying, built-ins and coordinate conventions); emulate attach/compile/link/status/log/source queries; build VkShaderModule and VkPipeline. |
| Vertex input | 4 | High | Track enabled attributes, pointer/stride/type/normalization and buffer offsets; construct Vulkan vertex bindings/attributes and account for GLES default values. |
| Draw | 2 | High | Translate draw arrays/elements into Vulkan draw commands; preserve index type, offsets, primitive topology and ordering. |
| Framebuffers | 8 | Medium-high | GL FBO/RBO names map to VkImage attachments and VkFramebuffer/render-pass compatibility; implement completeness checks and attachment lifetime. |
| Raster state | 15 | Medium | Store GLES state and bake it into Vulkan pipeline variants/dynamic state. Scissor, viewport, blend, depth, stencil and clear are mappable; line width and some exact legacy behavior depend on device features. |
| Uniforms | 17 | High | Map GL program/location to descriptor-backed uniform storage or push constants; preserve location lookup, current-program rules, matrix transpose rules and update ordering. |
| Query/readback | 10 | Medium | Emulate state/error/string queries; read pixels through image-to-buffer copy plus staging/readback and required synchronization. This is correct but can be expensive and must preserve pack/alignment rules. |

Counts above total 84 imports. They are counted from the checked-in manifest.

## Highest-risk compatibility points

1. **Shader translation:** GLES shader source cannot be passed directly to Vulkan. A GLSL ES-to-SPIR-V path and program-link reflection are required. Preserve attribute locations, varying interfaces, uniforms, precision qualifiers, built-ins, texture coordinate conventions and fragment output behavior.
2. **Implicit state:** GLES is stateful. Calls such as `glBindBuffer`, `glUseProgram`, `glActiveTexture`, `glEnable`, `glBlendFunc` and `glVertexAttribPointer` mutate state that later draw calls consume. The bridge must snapshot/resolve the full draw state in original call order.
3. **Pipeline creation:** Vulkan pipelines are immutable objects. GL state changes require compatible pipeline lookup/creation, not an immediate GL-style state toggle.
4. **Framebuffer semantics:** FBO completeness, attachment dimensions/formats, render-pass compatibility and switching targets must match the game's expectations.
5. **Readback and queries:** `glReadPixels`, `glGetIntegerv`, `glGetFloatv`, `glGetBooleanv`, `glIsEnabled` and `glGetError` require a software-maintained GL state model and, for pixels, explicit Vulkan readback.
6. **Ordering and lifetime:** GL object deletion/binding semantics and deferred GPU use require reference tracking so resources are not destroyed while submitted command buffers still use them.
7. **Surface/presentation ownership:** The bridge must use Falkana's existing Vulkan instance/device/queue and coordinate with its swapchain/render-pass ownership. It must not create an independent graphics device or EGL surface.

## Implementation sequence

1. Audit the actual call sites and shader assets in the original binary; identify formats, extensions, state combinations and readback use.
2. Define `libFalkanaGLVk.so` ABI exports for all 84 names with exact prototypes and a symbol-coverage test.
3. Implement GL object-name tables and state tracking (buffers, textures, shaders/programs, vertex attributes, FBOs and raster state).
4. Implement GLES shader translation to SPIR-V and program reflection/link behavior.
5. Connect draw submission to Falkana's existing Vulkan binding and render queue; add pipeline cache and resource lifetime tracking.
6. Implement query/error/readback semantics.
7. Test against the original binary and compare rendered output and behavior on the target Adreno 610 Vulkan device.
8. Only after all symbols resolve and runtime tests pass, rewrite the original ELF `DT_NEEDED` entry from `libGLESv2.so` to `libFalkanaGLVk.so`. Verify the packaged APK has no system GLES dependency and no unresolved GL imports.

## Explicit non-goals

- Do not call system GLES behind the replacement library.
- Do not keep a GLES renderer as fallback.
- Do not remove the `DT_NEEDED` entry before the replacement library exports every required symbol.
- Do not claim the original game is running on Vulkan until the original binary loads and gameplay/rendering tests pass.

## Current evidence boundary

The import manifest and original ELF dependency inventory are present in the
repository. The existing Falkana Vulkan renderer/binding/render-queue work is
the integration target. The 84-symbol replacement library, shader translator,
state machine, ELF rewrite, original-library loader integration and full
device validation remain implementation work.
