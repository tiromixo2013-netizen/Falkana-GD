# Android host integration audit — native Vulkan 1.1

Branch: `native-vulkan11-renderer-contract`

## Verified repository facts

1. `proj.android/app/src/dev/axmol/app/AppActivity.java` extends `dev.axmol.lib.AxmolActivity`. It is the standalone Falkana/Axmol application host, not the retail Geometry Dash Activity.
2. `proj.android/app/AndroidManifest.xml` declares Vulkan 1.1 as a required device feature and loads the native library named `Falkana`.
3. `App/Android/AppDelegate.cpp` selects the Axmol Vulkan minimum Android API level and creates the Axmol render view/scene. This is the separate Axmol engine path; it does not take over the retail game's existing Cocos renderer.
4. `tests/angle-host-probe/app/src/main/java/org/falkana/angleprobe/FalkanaAngleSurfaceView.java` is the existing custom SurfaceView path used by the ANGLE retail-host experiment. Its surface callback calls `nativeStartAngle`; it does not provide a native Vulkan renderer.
5. `tests/angle-host-probe/app/src/main/java/org/falkana/angleprobe/ProbeActivity.java` is an isolated diagnostic Activity. It is not the installed retail Geometry Dash Activity.
6. The Geode diagnostic package hooks the running game after the game has already entered its EGL/Cocos lifecycle. It cannot by itself guarantee pre-Cocos host ownership.

## Consequence

There are two different Android hosts in this repository:
- the standalone Axmol/Falkana host, which can use Axmol's native Vulkan backend;
- the retail Geometry Dash host experiment, which currently uses a custom SurfaceView and ANGLE/GLES proxy path.

Do not treat the standalone Axmol APK as a drop-in replacement for the retail game's host or claim it renders the retail game's original Cocos scene.

## Correct next integration target

The first viable native Vulkan host experiment belongs beside the existing isolated retail host experiment under `tests/`, not inside the Geode mod and not by modifying the standalone Axmol Activity.

Implement a separate native Vulkan host probe with:
- a Java Activity/SurfaceView receiving the host Surface lifecycle;
- a JNI bridge that acquires/releases the ANativeWindow with strict lifecycle ownership;
- Vulkan 1.1 instance/device/surface/swapchain creation;
- a minimal render pass/command buffer and a verified `vkQueueSubmit` + `vkQueuePresentKHR`;
- resize, pause/resume, and surface-destroy handling;
- logs proving thread IDs, surface generations, selected queue family, swapchain extent, submit and present results.

This probe validates the Android host and Vulkan presentation path only. It does not yet render Geometry Dash. After it passes, the retail Cocos host integration must be modified so the actual game uses this Vulkan-owned surface, and only then can a GLES-to-Vulkan Cocos compatibility renderer be integrated.

## Safety / compatibility

- Keep ANGLE experiments unchanged as fallback and reference.
- Do not call EGL destruction from a foreign thread.
- Do not attempt Vulkan surface creation while EGL still owns the same native window.
- Do not disable the original EGL renderer until the Vulkan path can render the actual game menu and gameplay.
- Keep Vulkan 1.1 as the required API baseline; optional device features must be queried before use.
