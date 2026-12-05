# Vulkan 1.1 device initialization safety policy

This policy exists to avoid the earlier failure at `vkCreateDevice` caused by requesting an optional feature without proving that the selected physical device supports it.

## Required initialization order

1. Create the Vulkan instance and surface using Axmol's normal Android path.
2. Enumerate physical devices and read `VkPhysicalDeviceProperties`.
3. Reject a selected physical device whose `apiVersion` is below Vulkan 1.1. A newer loader version is not proof that the physical device supports 1.1.
4. Enumerate device extensions and verify `VK_KHR_swapchain` before adding it to the enabled list.
5. Query core features and extension feature structs using `vkGetPhysicalDeviceFeatures2` with a correctly linked `pNext` chain.
6. Build a fresh device-create feature chain containing only features that were both advertised by the relevant extension/core version and returned as supported by the feature query.
7. Enable only extensions actually enumerated on that physical device.
8. Create the logical device. If it fails, preserve and report the exact `VkResult`; do not silently retry with a different renderer or GLES.

## Current Falkana patch policy

- Vulkan 1.1 physical-device minimum is checked before optional feature-chain setup.
- Core `samplerAnisotropy` and `geometryShader` are enabled only when their core feature bits are reported supported by the physical device.
- Timeline semaphore is enabled only when it is core in the reported Vulkan version, or the Vulkan 1.1 extension is present, AND the queried `timelineSemaphore` feature bit is true.
- `VK_EXT_extended_dynamic_state` is enabled only when the extension is enumerated and the queried `extendedDynamicState` bit is true. If not, Axmol uses baked input-assembly state.
- Extended Dynamic State 2/3 are deliberately disabled; the pipeline does not require them.
- QCOM tile features are diagnostic-only. They are never added to the logical-device feature chain by Falkana.
- No Vulkan 1.2/1.3 feature structure is requested merely because headers expose its type.
- There is no OpenGL/GLES fallback in the Android configuration.

## Rules for future optimizations

- GMEM/tile shading, synchronization2, dynamic rendering, descriptor indexing, buffer device address, and other optional capabilities must each have an extension/version check AND a queried feature bit before use.
- Never infer feature support from the GPU model name, extension presence alone, Vulkan loader version, or header definitions.
- Do not pass a feature struct with a requested `VK_TRUE` bit unless that exact bit was returned supported.
- Keep optional features disabled by default until a consumer exists and a target-device test passes.
- If optional feature initialization fails, fall back only to the Vulkan 1.1 baseline implementation, not GLES.
- The first device-validation target is the user's Adreno 610 device. The result must include physical-device API version, driver version, enabled extension list, enabled feature list, and exact `VkResult` from `vkCreateDevice`.

## Status

The patch's feature-chain logic has been reviewed against the pinned Axmol `GraphicsDeviceVK.cpp` at `e0e8181770ff914e54ae33be61dab2595430303c`. Android CI is the next compile gate. Runtime device creation still requires testing on hardware; source review is not a device pass.
