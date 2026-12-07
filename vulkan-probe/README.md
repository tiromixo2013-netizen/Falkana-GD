# Falkana Android Vulkan Probe

This is a standalone ARM64 Android NativeActivity. It is intentionally separate from the Geometry Dash runtime and does not patch or load `libcocos2dcpp.so`.

## What it checks

1. Queries the Vulkan loader API version and enumerates instance extensions.
2. Creates a baseline `VkInstance` without optional extensions.
3. Enumerates physical devices, properties, core features, queue families, and device extensions.
4. Attempts a minimal `VkDevice` with one graphics queue, no optional features, and no device extensions.
5. When an Android native window is available, creates a second instance with `VK_KHR_surface` and `VK_KHR_android_surface`.
6. Creates an Android surface, queries present support for each queue family **before** device creation, and attempts a device with `VK_KHR_swapchain`.
7. Queries surface capabilities/formats/present modes and attempts a minimal FIFO swapchain.

No validation layers are required. Every important Vulkan result is written to Android logcat under tag `FalkanaVkProbe`.

## Build

CI builds an installable ARM64 debug APK and uploads it as artifact `falkana-vulkan-probe-arm64-debug`.

Local build prerequisites: Android SDK, NDK 27.2.12479018, CMake 3.22.1, Java 17, and Gradle 8.9.

```bash
cd vulkan-probe
gradle --no-daemon :app:assembleDebug
```

APK output:

```
app/build/outputs/apk/debug/app-debug.apk
```

## Test on the Galaxy M14

Install and launch:

```bash
adb install -r app-debug.apk
adb shell monkey -p org.falkana.vulkanprobe 1
```

Capture the complete probe log:

```bash
adb logcat -c
adb shell monkey -p org.falkana.vulkanprobe 1
adb logcat -d -s FalkanaVkProbe:I '*:S'
```

For a complete device log, use:

```bash
adb logcat -d > falkana-vulkan-probe-full-logcat.txt
```

Send the complete `FalkanaVkProbe` output, including failures and numeric `VkResult` values.

## Interpretation and limits

- Baseline `vkCreateInstance` / `vkCreateDevice` success proves only basic loader/device creation.
- Surface support and swapchain success are separate gates.
- A successful swapchain creation does not yet prove rendering or presentation; this probe does not submit command buffers or call `vkQueuePresentKHR`.
- The app does not yet compare Axmol's exact requested feature/extension set. That comparison is a later diagnostic step after the baseline and surface results are known.
- This is a hardware/driver diagnostic, not a Geometry Dash replacement build.
