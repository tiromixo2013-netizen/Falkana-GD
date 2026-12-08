# ANGLE GLES proxy-shim spike

## Why the first dispatch experiment failed

The Galaxy A05 runtime probe proved that loading `libGLESv2_angle.so` with `RTLD_GLOBAL` does not interpose the original application's `DT_NEEDED: libGLESv2.so` imports. The dynamic linker resolved the helper's `glGetString` to `/system/lib64/libGLESv2.so`. Do not retry global-preload interposition.

## Candidate design: APK-local SONAME proxy

The next isolated experiment is an app-packaged proxy DSO whose ELF SONAME is exactly `libGLESv2.so`. Its purpose is to satisfy the original Cocos library's existing `DT_NEEDED: libGLESv2.so` dependency from the app's native-library directory, and forward each imported GLES entry point to the pinned ANGLE GLES implementation.

- Keep the four pinned ANGLE binaries byte-identical; do not rebuild or substitute them.
- Keep the original `libcocos2dcpp.so` byte-identical; do not patch its imports or dynamic section.
- The proxy must export every GLES symbol imported by the original Cocos DSO (the prior ELF audit counted 84 undefined GLES imports).
- The proxy must not call GLES through its own `DT_NEEDED: libGLESv2.so` (that would recurse). It must resolve ANGLE entry points from the pinned `libGLESv2_angle.so` / ANGLE `eglGetProcAddress` after the ANGLE context is current.
- Resolve and cache function pointers safely; report missing symbols as hard failures rather than falling back silently to the system GLES driver.
- Confirm with `readelf -d` that the proxy SONAME is `libGLESv2.so`, and confirm the APK packages the proxy at `lib/arm64-v8a/libGLESv2.so`.
- At runtime, use `dladdr` on representative forwarded function pointers and verify `GL_VENDOR`, `GL_RENDERER`, and `GL_VERSION` all come from ANGLE/Vulkan.

## Critical linker validation before any retail host work

A minimal test APK must load the proxy and ANGLE, create an ANGLE Vulkan context, and call representative GLES2 functions through the proxy. Then load a separate test DSO linked against the NDK GLES stub (therefore retaining `DT_NEEDED: libGLESv2.so`) and verify its imports bind to the APK-local proxy. Only after this succeeds should the exact original `libcocos2dcpp.so` be added to the test package and its relocations inspected at runtime.

Android linker namespace behavior and duplicate SONAME handling can vary by load order. Therefore, packaging the proxy is a hypothesis to test, not a proven solution. If Android resolves the dependency to the system library anyway, stop and evaluate a controlled native-loader/ELF relocation strategy; do not proceed to a full game host.

## Acceptance gates

1. Pinned ANGLE binary hashes match the successful A05 artifact.
2. Proxy SONAME and APK placement are verified.
3. All 84 original Cocos GLES imports are accounted for and exported by the proxy.
4. No silent system GLES fallback occurs.
5. The original Cocos library SHA-256 and Build ID remain unchanged.
6. Device logs prove the original Cocos GLES calls reach ANGLE and actual frames swap through ANGLE's Vulkan backend.

A probe APK build or a standalone ANGLE context is not proof that retail Geometry Dash is integrated.
