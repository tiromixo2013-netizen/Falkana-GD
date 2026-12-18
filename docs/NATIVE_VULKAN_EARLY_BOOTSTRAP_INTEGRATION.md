# Native Vulkan early-bootstrap integration boundary

## Reused prior work

The repository's `angle-early-bootstrap-bridge-v1` branch contains the design pattern for a native bootstrap that runs from `JNI_OnLoad` before Cocos and reads an app-private startup request. Its `ANGLE_EARLY_BOOTSTRAP_BRIDGE.md` and `tests/angle-host-probe/app/src/main/cpp/angle_early_bootstrap.cpp` document that architecture. The corresponding retail packaging workflow explicitly modifies/repackages the Android host APK to put the bootstrap in the pre-Cocos load order.

## Current Vulkan path

- `NativeHostBridge/src/falkana_vk_early_bridge.cpp` is the Vulkan counterpart. Its `JNI_OnLoad` reads `/data/user/0/<package>/files/falkana-vulkan-startup-request`, then loads `libfalkana_vulkan_backend.so` if enabled.
- `falkana_vk_set_startup_request_v1` persists the next-launch preference.
- The Geode mod exposes **Request Native Vulkan at next launch** and writes the same private request file if the bridge ABI is not yet visible.
- Geode's `early-load` metadata controls Geode mod ordering; it does not make this separate JNI library execute before the host's `System.loadLibrary("cocos2dcpp")`.

## What this change proves

It connects the Geode preference/control plane to the Vulkan bootstrap request format and keeps the setting restart-gated. It does not prove that the Android retail host currently loads `libfalkana_vk_early_bridge.so` before Cocos, nor does it redirect any Cocos GLES relocation.

## Required next integration

A pre-Cocos host loader must load `libfalkana_vk_early_bridge.so` before `libcocos2dcpp.so` and make the library visible in the process linker namespace. This was previously implemented in the ANGLE retail-host packaging experiment, but that route produced a modified APK. It cannot be silently described as a Geode-only solution.

Once the bootstrap is actually present before Cocos, continue with the renderer handoff and the complete GLES-to-Vulkan implementation. A Vulkan instance/device/swapchain alone is not Cocos rendering proof. Keep the existing Cocos physics, collisions, update order, FMOD, assets, saves and touch lifecycle unchanged.

## Acceptance evidence

1. Logcat shows `VULKAN_EARLY_BRIDGE=LOADED` before the first Cocos load marker.
2. The Geode log sees `falkana_vk_get_diagnostics_v1` and reports the same bootstrap flags.
3. The startup request toggles ON/OFF across full restarts.
4. Cocos GLES imports are demonstrably routed through the selected renderer path.
5. Actual Geometry Dash frames are submitted and presented; a clear-color probe is not sufficient.