# Geometry Dash 2.2081 — method-level Android host audit

## Provenance
- APK SHA-256 verified by CI: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`
- Source representation: apktool Smali decoded from the verified APK
- Workflow: `47892852940`
- Artifact: `gd2081-method-level-host-audit` (artifact ID `16091144045`)
- This audit documents Android Java/Smali behavior only. It does not prove the native renderer's runtime EGL implementation or a successful ANGLE frame.

## Exact host facts

### Library load and Activity order
- `GeometryJump.<clinit>()` loads `fmod` first, then `cocos2dcpp`.
- `GeometryJump.onCreate()` calls `FMOD.init(context)` before `Cocos2dxActivity.onCreate()`.
- `GeometryJump.onDestroy()` calls the superclass and then `FMOD.close()`.
- Preserve this order and the original native libraries; do not substitute Axmol or rebuild/replace `libcocos2dcpp.so`.

### Surface creation and EGL configuration
- `GeometryJump.onCreateView()` constructs the original `Cocos2dxGLSurfaceView`.
- It selects EGL config attributes RGB=5/6/5, alpha=0, depth=16, stencil=8.
- `Cocos2dxGLSurfaceView.initView()` calls `setEGLContextClientVersion(2)`: the Java host explicitly requests an OpenGL ES 2 context.
- The same method calls `setPreserveEGLContextOnPause(true)`.
- `Cocos2dxActivity.init()` inserts this view into a FrameLayout and calls `setCocos2dxRenderer(new Cocos2dxRenderer())`; that method stores the renderer and calls Android `GLSurfaceView.setRenderer()`.
- No custom `EGLContextFactory`, `EGLWindowSurfaceFactory`, or custom `EGLConfigChooser` implementation appears in the selected host classes. The config chooser is the standard six-integer GLSurfaceView chooser.

### Renderer callbacks and native entry points
- `Cocos2dxRenderer` implements `GLSurfaceView.Renderer`.
- `onSurfaceCreated(GL10,EGLConfig)` calls `nativeInit(screenWidth, screenHeight)`, then initializes its nanosecond tick field.
- `onDrawFrame(GL10)` calls `nativeRender()` directly.
- `onSurfaceChanged(GL10,int,int)` is empty in this class.
- Native pause/resume methods are called from renderer-thread runnables; touch/key/text methods are also forwarded to native entry points.
- This confirms Java's frame callback boundary, not the exact native EGL calls or whether a Vulkan queue submission/present happens.

### Lifecycle and thread handoff
- `Cocos2dxActivity.pauseGame()` calls `Cocos2dxHelper.onPause()` then `GLSurfaceView.onPause()`.
- `resumeGame()` calls `Cocos2dxHelper.onResume()` then `GLSurfaceView.onResume()`.
- `Cocos2dxGLSurfaceView.onPause()` queues a GL-thread runnable and sets render mode to 0; `onResume()` calls the superclass, sets render mode to 1, then queues a GL-thread runnable.
- Activity `runOnGLThread()` uses `GLSurfaceView.queueEvent()`.
- Preserve this thread ownership and lifecycle sequencing.

## Integration implications

1. The retail host is a Java `GLSurfaceView` GLES2 application. A Vulkan test harness cannot replace it.
2. ANGLE integration must own a consistent EGL display/config/context/window-surface path and the GLES dispatch used by the original native library. Mixing system-EGL objects with ANGLE-owned objects is unsafe.
3. The existing Java classes do not expose a custom EGL factory seam in the audited code. Therefore, merely adding ANGLE shared libraries to the APK or changing a native library load name is not a proven integration.
4. Before building a retail integration APK, inspect native `JNI_OnLoad`, dynamic imports/relocations, runtime `eglGetDisplay/eglCreateContext/eglMakeCurrent` and GL symbol resolution, plus Android linker namespace and SONAME behavior. Then implement the narrowest host bridge that leaves `GeometryJump`, Cocos lifecycle, input, FMOD, assets, saves, and `libcocos2dcpp.so` unchanged.
5. Acceptance requires on-device evidence from the retail game: ANGLE EGL vendor/version, selected Vulkan physical device, successful GLES calls, and actual frame submit/present counters. A separate Axmol Vulkan test app is not acceptance evidence.

## Explicit non-claims
- This report does not claim ANGLE is currently loaded by retail Geometry Dash.
- It does not claim a retail-GD Vulkan frame has been submitted or presented.
- It does not claim a modified retail APK is ready.
- It does not reconstruct or replace physics, collision, update order, audio, or native game logic.
