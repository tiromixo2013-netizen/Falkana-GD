# Falkana direct Vulkan renderer — GLES removal contract

Status: architecture gate only. This document does not claim a working Geometry Dash Vulkan renderer.

## User requirement
Geometry Dash must issue native Vulkan rendering work. GLES and EGL must be absent from the active rendering path. Do not implement GLES entry points that translate or emulate GLES calls into Vulkan. Do not use ANGLE, a GLES proxy, a GLES compatibility DSO, or a fake EGL context.

## Required end state
- Android host owns a plain SurfaceView/ANativeWindow; no GLSurfaceView and no EGL context/surface.
- Vulkan 1.1 is the only graphics API used by the game renderer.
- Geometry Dash scene rendering uses Vulkan-native render passes, pipelines, descriptor sets, buffers, images, samplers, command buffers, synchronization and presentation.
- Cocos gameplay systems that are independent of rendering (scheduler/update order, physics, collision, input mapping, audio/FM0D, save data and Geode lifecycle) are preserved and connected to the new renderer.
- No active dependency on libGLESv2.so, libEGL.so, GLES symbols, EGL context creation or EGL swap.
- If any required game/plugin path still invokes GLES, it is not considered complete; migrate that code to the Vulkan renderer API or explicitly keep it out of the direct-renderer build.

## Critical binary/source finding
The currently audited retail libcocos2dcpp.so imports libGLESv2.so and 84 GLESv2 symbols, while Java GLSurfaceView owns EGL lifecycle. The repository does not contain the complete Cocos2d-x renderer source or a rebuildable Geometry Dash engine source tree. A Geode mod and the current Vulkan bootstrap cannot remove those imports or replace the renderer implementation.

Therefore a direct renderer cannot be achieved by changing only the current Geode mod or adding a Vulkan backend DSO. It requires one of:
1. the exact Cocos2d-x engine source/build configuration used for the retail game, so the renderer can be replaced and libcocos2dcpp.so rebuilt without GLES/EGL; or
2. a controlled replacement of the complete Cocos rendering subsystem and host integration, with verified interfaces to the retained gameplay systems.

Do not claim that the original retail Cocos binary is GLES-free unless its rebuilt ELF has no GLES/EGL DT_NEEDED entries or imported symbols and on-device traces confirm no GLES/EGL calls.

## Vulkan renderer implementation work
The replacement renderer must provide:
- Vulkan instance/device/queue selection with Vulkan 1.1 baseline and capability-gated optional features.
- Surface/swapchain lifecycle, resize, rotation, pause/resume and safe render-thread ownership.
- Native scene graph traversal and batching, preserving Cocos z-order, transforms, opacity, color, blend, clipping/scissor and texture coordinates.
- Vulkan vertex/index buffers, staging uploads, device-local memory and explicit resource lifetime.
- Texture/image formats including ETC2 and ASTC when supported, with safe fallback formats that remain Vulkan-native.
- Shader assets authored/compiled for Vulkan (SPIR-V); no runtime GLSL ES compatibility translation.
- Descriptor/pipeline caching, render-pass management, command-buffer batching and synchronization.
- Sprite, label/font, particle, layer, menu, transition, FBO-equivalent render target and post-process support required by actual GD scenes.
- Instrumentation proving every presented gameplay frame was produced by Vulkan command buffers.

## Proof gates
1. SOURCE_GATE: exact engine source/build is available and maps to the retail binary/version.
2. HOST_GATE: plain SurfaceView + Vulkan 1.1 swapchain and visible test render pass work on target.
3. ENGINE_GATE: rebuilt engine has no GLES/EGL imports or dependencies.
4. SCENE_GATE: original GD menu and representative gameplay scenes render through Vulkan-native draw calls.
5. PARITY_GATE: touch, timing, physics, collisions, FMOD, saves, transitions, pause/resume and Geode behavior pass.
6. DEVICE_GATE: on-device traces and screenshots on Snapdragon 680 / Adreno 610 prove no GLES/EGL rendering calls remain.

## Current status
The existing native Vulkan Geode artifact is only a bootstrap/diagnostics package. The current backend is a host/swapchain prototype; it does not render Geometry Dash. Existing docs describing a GLES-semantics Vulkan compatibility DSO are superseded by this direct-renderer contract and must not be used as the implementation target.
