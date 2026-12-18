# Geode + existing early bridge: native Vulkan integration

The project target remains a Geode `.geode` mod. No APK repackaging workflow is part of this target.

## Existing early bridge reuse
The repository already contains an early Android bootstrap experiment in the historical ANGLE branch. Its useful architectural property is that the host loads the bridge before `libcocos2dcpp.so`. Its implementation is ANGLE-specific and must not be reused as a GLES forwarding path.

The native Vulkan branch now defines a separate ABI:
- `NativeHostBridge/include/falkana_vk_bridge_api.h`
- `NativeHostBridge/src/falkana_vk_early_bridge.cpp`

The new bootstrap only loads `libfalkana_vulkan_backend.so` when the app-private startup request is enabled. It exports a small diagnostics/lifecycle ABI that a Geode mod can consume later. It does not load ANGLE, EGL, or system GLES as a fallback renderer.

## Intended ownership
- Early bridge: loaded by the already-existing pre-Cocos host mechanism; initializes the Vulkan backend before the Cocos library is loaded.
- Vulkan backend DSO: owns Vulkan instance/device/surface/swapchain and the GLES-semantics translation implementation.
- Geode `.geode`: user-facing toggle, status, diagnostics, and supported settings. It must not pretend to create the early bootstrap after Cocos has already loaded.
- Original Cocos/gameplay: unchanged initially.

## Packaging boundary
The final user-facing deliverable is the Geode mod. The early bridge and Vulkan backend must be supplied through the already-existing early-bridge delivery mechanism or a loader-supported native dependency mechanism. Do not modify or rebuild the retail APK as part of this workflow. Before claiming this works, verify on-device that the existing bridge really loads these two DSOs before the Cocos DSO and that Geode can query the exported ABI.

If the current early-bridge mechanism cannot provide native DSOs to the process without APK modification, stop and report that precise limitation rather than quietly changing the delivery target.

## Current status
- ABI header added.
- Early Vulkan bootstrap source added.
- Backend implementation does not exist yet.
- No build-system target currently proves these new files compile or are packaged.
- No Geode consumer wiring is implemented yet.
- No Vulkan surface, swapchain, submit/present, GLES translation, or Cocos frame has passed on device.

## Next implementation unit
1. Add an Android ARM64 CMake target for the early bridge and backend, independent of Axmol/ANGLE.
2. Implement the backend's Android Vulkan 1.1 host and surface lifecycle.
3. Wire the existing early bridge to load the backend before Cocos using the already-established mechanism.
4. Add Geode-side ABI consumption and status controls.
5. Only then implement GLES semantics and connect original Cocos callbacks.
