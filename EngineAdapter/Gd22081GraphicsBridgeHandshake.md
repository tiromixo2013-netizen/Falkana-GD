# Falkana graphics bridge handshake test

This first engine-owned handoff contract verifies that binary-facing command
intake can enqueue typed engine commands, deliver them to a Vulkan backend
interface in FIFO order, and preserve upload payload bytes.

The automated test uses a recording Vulkan sink. It validates command
transport and ordering only; it does not claim GPU rendering, complete GLES
semantic coverage, or original Geometry Dash runtime compatibility. The
production Vulkan sink must map commands to native Vulkan resources and
command-buffer work using Falkana's existing Axmol Vulkan binding and render
callback.

During migration, keep the original libGLESv2.so dependency loader-resolvable
if required by the original ELF. A retained compatibility file must be only
an ABI-preserving trampoline into Falkana's command intake: no GLES renderer
and no calls to Android's GLES driver. Do not remove required symbols until
all 84 imports are covered and original-binary loading is validated.

The engine handoff now also has an Axmol render-hook adapter in
`Gd22081GraphicsBridgeRenderHook.h`. It queues a bridge flush through
`Gd22081RenderQueue`, so the executor is invoked from Axmol's ordered RHI
callback with the active `GraphicsContext` and `RenderTarget`. The executor
interface is intentionally injected: this adapter establishes frame/order
integration but does not itself encode Vulkan commands. A concrete executor
must use Falkana's Vulkan-native resource and pipeline implementation; it
must not call GLES or create a second Vulkan device.

The render hook and executor are scaffolding until a concrete executor is
implemented and tested against the Axmol Vulkan RHI. Call `scheduleFrame`
again on later frames while bridge commands remain pending after a failed
encode; the bridge preserves the failed command and its unexecuted tail.

The command vocabulary in `Gd22081GraphicsCommandBridge.h` now includes
semantic operations for buffers, textures, shader/program lifecycle, uniforms,
vertex input, framebuffer/renderbuffer attachments, raster state, draws, state
queries and pixel readback. Per-command scalar slots and copied payload bytes
provide a transport format for ABI thunks. This is a command schema only: it
does not mean that the 84 imported symbols have been mapped, exported or
implemented. Synchronous query/readback behavior still requires dedicated
shadow-state and synchronization semantics before ABI entry points can use it.

## Live Axmol Vulkan resource path

`Gd22081VulkanResourceStore` now owns original numeric buffer/texture names
and allocates the corresponding resources through
`ax::rhi::GraphicsCore::device()`. It refuses to operate unless the active
backend is Vulkan. Buffer storage replacement, bounded sub-data updates,
texture creation, uncompressed/compressed uploads and explicit deletion are
implemented through Axmol RHI objects; releasing the RHI objects delegates
native Vulkan lifetime handling to Axmol.

`Gd22081AxmolVulkanResourceExecutor` consumes the typed bridge commands for
buffer and texture create/delete/upload and array/element buffer binding. The
command argument contract is documented in the bridge header. It deliberately
returns failure for shader/program, framebuffer, draw, raster-state and query
commands that are not yet implemented, causing the bridge to retain the
unexecuted tail instead of silently dropping work.

Android startup runs a small real RHI smoke test: create/update/delete a
Vulkan buffer, create/upload/delete an RGBA8 texture, and verify both names
were removed. A PASS log confirms RHI resource allocation and upload only; it
does not prove a visible draw, shader translation, GLES import coverage or
Geometry Dash binary compatibility. Target-device execution remains pending.

## GLES object-name boundary

The ABI groundwork now includes `Gd22081GlObjectNameRegistry.h`, a Vulkan-neutral registry for the six GLES object namespaces used by the imported binary (buffers, textures, framebuffers, renderbuffers, shaders and programs). It allocates nonzero names, keeps namespaces independent, rejects duplicate reservations and supports deletion/lookup. This is the name/lifetime layer needed by future `glGen*` and `glCreate*` thunks; it does not allocate GPU resources or export GLES symbols. The registry has a dedicated CTest target.
