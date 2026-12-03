# Android ARM64 engine build

Falkana fetches Axmol from the official repository at the immutable commit
`e0e8181770ff914e54ae33be61dab2595430303c`. CMake recursively fetches Axmol's
submodules; no Cocos2d-x engine is fetched or linked.

## Local configure

Use Android NDK 27.2.12479018 and CMake 3.22.1 or newer.

OpenGL ES 3.x:
```sh
cmake -S . -B build/android-gl \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 \
  -DCMAKE_BUILD_TYPE=Release -DAX_RENDER_API=gl
cmake --build build/android-gl --target axmol falkana_core --parallel 2
```

Vulkan:
```sh
cmake -S . -B build/android-vk \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 \
  -DCMAKE_BUILD_TYPE=Release -DAX_RENDER_API=vk
cmake --build build/android-vk --target axmol falkana_core --parallel 2
```

The CI matrix compiles both Android ARM64 renderer variants. This is an engine
library build, not yet a Falkana APK: application startup, JNI activity glue,
resources, and the playable game layer are separate integration work.

## Native application target validation

The Android CI workflow also compiles the `Falkana` shared native application target for `arm64-v8a` with both `AX_RENDER_API=gl` (OpenGL ES) and `AX_RENDER_API=vk` (Vulkan). This validates native compilation only; it does not produce an installable APK until the Android Gradle application module, manifest, Activity, and packaging tasks are added.
