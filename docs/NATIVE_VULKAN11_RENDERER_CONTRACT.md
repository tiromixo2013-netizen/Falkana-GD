# Native Vulkan 1.1 renderer contract for retail Geometry Dash

Status: implementation contract / integration gate. This document does not claim that retail Geometry Dash is currently rendered by Vulkan.

## Goal

Replace the retail game's GLES command execution with a native Vulkan 1.1 renderer while retaining the game's existing update loop, gameplay state, physics, collision logic, audio, assets, and save data. ANGLE is not part of this path: no GLES-to-Vulkan translation is allowed.

## Repository boundary

- Keep the existing ANGLE/EGL branches unchanged and usable as the known-good fallback.
- Keep the Geode diagnostic mod as a diagnostic/telemetry package. Geode loads too late to own the first Android EGL setup reliably.
- A Geode package alone cannot install an Android Java host bootstrap before the retail Activity creates its GLSurfaceView EGL context.
- Any bootstrap that must run before Cocos must be integrated by the Android host/packaging layer (or an equivalent supported early native loading mechanism). Do not silently assume a Geode hook provides this ordering.
- Do not reuse the separate Axmol engine rewrite as if it were already a renderer replacement inside the retail process.

## Required architecture

```
Retail Android Activity / Surface lifecycle
  -> early native host bootstrap (before Cocos EGL initialization)
  -> ANativeWindow ownership and lifecycle coordinator
  -> Vulkan 1.1 instance + Android surface + device + swapchain
  -> native Cocos-compatible rendering backend
  -> existing Geometry Dash gameplay/update/physics code
```

The host bootstrap is responsible only for lifecycle and native-window handoff. The renderer is responsible for translating the game's rendering operations. Creating a VkInstance, VkSurfaceKHR, VkDevice, or VkSwapchainKHR alone is not a renderer.

## Non-negotiable safety rules

1. Never destroy EGL objects from a different thread or pretend an EGL surface is released because an ANativeWindow reference was acquired.
2. Never create a Vulkan surface against a window that is still owned by an active EGL surface. Treat `VK_ERROR_NATIVE_WINDOW_IN_USE_KHR` as a hard ownership failure.
3. Do not disable or bypass the retail EGL path until the replacement renderer can render and present a verified frame on the same lifecycle.
4. All surface create/destroy, pause/resume, resize, and context-loss transitions must be serialized with the Android render-thread lifecycle.
5. Keep Vulkan API version at 1.1. Query optional extensions/features and enable only those actually advertised by the physical device. Do not assume QCOM tile extensions or GMEM access.
6. The renderer must support the retail game's required GLES behavior; unsupported calls must be inventoried, not silently ignored.
7. Keep a fail-closed fallback to the untouched EGL path during bring-up.

## Renderer implementation inventory

Before replacing the retail GLES dispatch, inventory the actual imports and runtime calls used by `libcocos2dcpp.so`, including:

- EGL lifecycle and presentation ownership (host responsibility).
- GLES shader/program creation, compile/link, uniforms, attributes, buffers, vertex arrays.
- Texture creation/upload, formats, filtering, wrapping, mipmaps, compressed texture paths.
- Framebuffer/renderbuffer attachments, depth/stencil, clears, blending, scissor, viewport, masks.
- Draw arrays/elements, instancing if used, readback/query/sync paths if used.
- Shader language/version assumptions, precision qualifiers, extensions, and GLSL-to-SPIR-V translation strategy.
- Resource deletion, context recreation, and all pause/resume paths.

Build a call-coverage table from the actual retail binary and runtime traces. Do not infer full coverage from a short symbol list.

## Acceptance gates

### Gate A — host lifecycle
- Early bootstrap demonstrably executes before the retail Cocos EGL context is created.
- It receives the exact Android Surface/ANativeWindow used by the retail render host.
- Pause/resume and surface recreation are handled without stealing or double-owning the window.
- Evidence includes ordered logs with thread IDs and lifecycle events.

### Gate B — Vulkan presentation
- Vulkan loader and physical device report API >= 1.1.
- Android surface is created only after ownership is valid.
- A swapchain is created for the actual game window.
- At least one Vulkan command buffer is submitted and a frame is presented using `vkQueueSubmit` and `vkQueuePresentKHR`.
- A visible test frame is captured and correlated with the Vulkan submit/present logs.

### Gate C — game renderer
- Cocos-compatible resource and draw operations are implemented and mapped.
- A real Geometry Dash menu frame is rendered through Vulkan, not a diagnostic clear-only frame.
- Menus, text, sprites, effects, gameplay, pause/resume, and level transitions are verified.
- No GLES renderer or ANGLE translation is active for the game's draw calls.

### Gate D — compatibility
- Existing gameplay/update/physics/collision behavior remains unchanged and is regression-tested.
- Geode loader remains operational; individual mods using raw GLES are audited and adapted as needed.
- Memory lifetime, synchronization, and GPU/CPU frame pacing are validated on Adreno 610 and a Mali device.

## Current verified status

The safe EGL handoff branch builds a Geode diagnostic package. The previous device report showed `VK_ERROR_NATIVE_WINDOW_IN_USE_KHR`, which proves the game EGL path still owns the native window at the time of the Vulkan surface attempt. Therefore Gates A–D are not yet passed. Do not report native Vulkan game rendering as complete.

## Next implementation unit

The next code change must be an Android host integration that can run before the retail Cocos EGL initialization and can coordinate the existing render thread. It must be built and tested as part of the actual Android host package. A standalone Geode mod cannot satisfy this prerequisite by itself. Once Gate A passes, implement a Vulkan clear/present smoke test (Gate B), then the Cocos renderer backend (Gate C).