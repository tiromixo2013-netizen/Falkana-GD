# Geometry Dash 2.2081 DEX host inventory for the ANGLE integration spike

## Immutable input

- Target package: `com.robtopx.geometryjump`
- Target game: Geometry Dash 2.2081, versionCode 41
- Original APK SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`
- Original ARM64 `libcocos2dcpp.so` BuildID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
- The native library must remain byte-identical in every integration experiment.

## DEX class and symbol inventory

A direct string-table scan of the original `classes.dex` confirms these host classes and lifecycle symbols:

- `com.robtopx.geometryjump.GeometryJump`
- `org.cocos2dx.lib.Cocos2dxActivity`
- `org.cocos2dx.lib.Cocos2dxGLSurfaceView`
- `org.cocos2dx.lib.Cocos2dxRenderer`
- `org.cocos2dx.lib.Cocos2dxHelper`
- `org.fmod.FMOD`

Observed lifecycle/native names include:

- Activity: `onCreate`, `onStart`, `onResume`, `onPause`, `onStop`
- GLSurfaceView: `setEGLConfigChooser`, `setEGLContextClientVersion`, `setPreserveEGLContextOnPause`, `setRenderer`
- Renderer: `onSurfaceCreated`, `onSurfaceChanged), `nativeInit`, `nativeRender`
- Native lifecycle: `nativeOnPause`, `nativeOnResume`
- Input dispatch: `nativeTouchesBegin`, `nativeTouchesMove`, `nativeTouchesEnd`, `nativeTouchesCancel`, `nativeKeyDown`
- FMOD classes and audio pause/resume symbols are present.

This is a DEX string-table inventory only. It does not prove method bodies, call order, exact EGL factory implementation, or that a proposed hook owns every EGL/GLES symbol. Do not use it alone to patch or ship the APK.

## Integration constraints

1. Keep the original `GeometryJump` activity and Cocos2d-x view/renderer lifecycle.
2. Keep FMOD load/initialization order, input routing, pause/resume, assets, and writable/save paths unchanged.
3. Do not mix system EGL objects with ANGLE EGL objects. Display, config, context, and window surface must have one consistent owner.
4. The native game's GLES imports must resolve to the same ANGLE runtime that owns the EGL context.
5. Preserve the original `libcocos2dcpp.so` hash and BuildID; no physics, collision, update-loop, or gameplay modifications are allowed in this spike.
6. Keep the standalone Axmol/Vulkan test application separate from the retail-GD integration APK.

## Required implementation gates

- Obtain a full DEX disassembly (smali or equivalent) and inspect the exact `GeometryJump`, `Cocos2dxGLSurfaceView`, and `Cocos2dxRenderer` method bodies before changing host code.
- Trace the actual EGL chooser/context/surface creation path and determine whether Java-side EGL factory hooks can redirect it safely on Android 15.
- If Java-side routing cannot consistently own EGL and GLES, prototype a controlled native EGL/GLES dispatch layer instead; do not partially redirect calls.
- Package only the ANGLE ARM64 runtime and its verified transitive dependencies. Check SONAMEs, linker namespace visibility, symbol versions, and load order.
- Runtime proof must identify ANGLE as the EGL/GLES provider, confirm its Vulkan backend/device, and show real retail-GD frame submissions/presents. A standalone Vulkan probe is not sufficient.
- If ANGLE initialization fails, return to the system GLES path without changing gameplay behavior.

## Current result

No retail-GD ANGLE patch or APK is produced by this inventory commit. The next build must wait for method-level DEX inspection and a minimal EGL ownership proof. The existing successful Falkana APK remains a standalone Axmol Vulkan test app, not a modified Geometry Dash APK.
