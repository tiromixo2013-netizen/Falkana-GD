# Native Vulkan bootstrap inside the Geode package

## Implemented in this branch

1. The build workflow compiles the Android ARM64 Vulkan backend and early bridge.
2. CI copies both DSOs into `Mods/Geode/vulkan-diagnostics/resources/vulkan/` before the Geode package step.
3. `mod.json` includes the `resources/vulkan` folder, so both DSOs are shipped inside the `.geode` artifact.
4. At Geode mod load, `stageAndLoadNativeVulkanBridge()` copies the resource files into the mod's private temp directory and validates each as an AArch64 ELF.
5. Geode opens `libfalkana_vk_early_bridge.so` with `RTLD_GLOBAL` and calls `falkana_vk_bootstrap_init_v1` explicitly. This does not depend on Java invoking `JNI_OnLoad` for a DSO loaded with native `dlopen`.
6. The bridge reads `files/falkana-vulkan-startup-request`; if enabled, it loads `libfalkana_vulkan_backend.so` from the same directory.
7. The Geode setting writes the next-launch request and remains restart-gated.

## Why this fits the existing Cocos boundary

The earlier Geode renderer experiments already contain a transactional Cocos GOT relocation patcher and EGL hooks. That mechanism can patch Cocos GLES import slots before the first EGL window-surface call, even though `libcocos2dcpp.so` has already been loaded. The patcher in this branch is not yet connected to Native Vulkan targets; its existing dispatch targets are legacy ANGLE-specific and must not be enabled for this Vulkan-only path.

## GLES ABI audit now included in the native backend build

- The exact 84-symbol Geometry Dash 2.2081 GLES import manifest is now copied into `NativeHostBridge/gles/include/`.
- `Gd22081GlesAbi.h` adds compile-time signature checks against the Android NDK GLES2 declarations for all 84 imported functions.
- `NativeHostBridge/backend/CMakeLists.txt` compiles `gles_abi_audit.cpp` into the Vulkan backend build. This verifies the ABI declarations compile without linking the Android GLES driver.
- This is an ABI inventory/compile gate only: it does not export a replacement `libGLESv2.so`, redirect Cocos relocations, or implement the GLES calls.
## Remaining work to render Geometry Dash through Vulkan

- Implement a complete, ABI-correct Vulkan-backed thunk for every required Cocos GLES import slot (85 relocation slots in the device audit; 84 unique names in the static manifest).
- Implement the EGL host facade so the original Cocos lifecycle can obtain the required display/config/context/surface semantics while the Vulkan backend owns the Android window. The Vulkan surface must be created before the original EGL path claims the window, or after a real GLThread-owned release.
- Route `eglSwapBuffers`/Cocos frame boundaries into Vulkan queue submission and presentation.
- Validate shaders, buffer/texture uploads, vertex input, draw calls, blend/scissor/viewport, framebuffer operations, readback/query behavior, synchronization and GLES error semantics.
- Prove actual Geometry Dash scene frames are presented through Vulkan on the Galaxy M14. A loaded DSO, Vulkan device, or swapchain alone is not sufficient.

## Safety invariants

- No APK modification or repackaging; the `.geode` carries the native resources.
- No ANGLE runtime or GLES fallback in the final Native Vulkan path.
- Never create a Vulkan Android surface while EGL still owns the same `ANativeWindow`.
- Do not redirect Cocos GLES GOT slots to placeholder stubs.
- Keep original Geometry Dash gameplay, physics, collision order, touch, FMOD, saves and update sequence intact.