# Retail Geometry Dash — direct GLES-call to native Vulkan backend

Status: design and implementation boundary. This is the retail Cocos path; Axmol is explicitly out of scope.

## Fixed project decision

- Keep the original Geometry Dash 2.2081 Cocos2d-x engine and `libcocos2dcpp.so`.
- Keep gameplay, update order, physics, collisions, FMOD, assets, saves, and Geode as the existing game owns them.
- Do not substitute Axmol, do not use ANGLE, and do not translate GLES through ANGLE.
- The target is native Vulkan 1.1 execution in the retail process.

## What the binary audit already proves

The verified retail `libcocos2dcpp.so`:
- has `DT_NEEDED: libGLESv2.so`;
- imports 84 GLESv2 `gl*` symbols;
- exports the Cocos JNI callbacks `nativeInit` and `nativeRender`;
- has no direct EGL imports. The Java `GLSurfaceView` currently owns EGL creation/current-context/presentation.

This makes a Vulkan backend a two-part change, not a Geode-only hook:
1. replace the Java EGL-owning surface host with a native-window host that drives the same Cocos JNI frame callbacks;
2. provide a process-local GLES ABI compatibility DSO with SONAME `libGLESv2.so`, whose exported GLES entry points implement the required GL state/resource/draw semantics using Vulkan 1.1.

The original Cocos binary can remain unchanged only if Android's linker resolves all its GLES imports to this DSO. That resolution must be measured on-device; APK placement or SONAME alone is not proof.

## Proposed runtime path

```
GeometryJump Activity (original FMOD/init ordering retained)
  -> SurfaceView (no GLSurfaceView / no EGL context)
  -> dedicated render thread + ANativeWindow lifecycle
  -> Vulkan 1.1 surface / device / swapchain
  -> libGLESv2.so compatibility ABI (84 imports accounted for)
  -> Vulkan resource + pipeline + command-buffer implementation
  -> original libcocos2dcpp.so nativeInit/nativeRender callbacks
```

The Cocos renderer still issues its original GLES calls. The compatibility DSO records/translates those calls into Vulkan work. There is no EGL context and no ANGLE translation in this path.

## Required implementation order

### 1. ABI and loader proof
- Extract the exact 84 undefined GLES imports from the verified retail ELF into a checked-in symbol manifest.
- Export every required symbol with the exact GLES ABI/signature from the app-local `libGLESv2.so`.
- Load the compatibility DSO before loading `libcocos2dcpp.so`.
- Load the exact retail Cocos DSO in a diagnostic host and verify every relocation owner with `dladdr`/linker diagnostics.
- Fail closed if any imported GLES symbol resolves to the system GLES driver or is missing.

### 2. Vulkan host proof
- Use the same Android `Surface` supplied to the retail Activity and acquire its `ANativeWindow` for the Vulkan host lifecycle.
- Create Vulkan 1.1 instance, Android surface, graphics+present queue, device, swapchain.
- Submit and present a visible diagnostic frame.
- Handle surface resize/destroy, Activity pause/resume, and render-thread shutdown without EGL ownership or cross-thread object destruction.

### 3. GLES compatibility core
Implement GLES2 semantics in dependency order:
- object handles and lifetime: shaders, programs, buffers, textures, framebuffers, renderbuffers;
- shader compile/link and GLSL ES to SPIR-V compilation, reflection, uniform/attribute locations;
- vertex attribute state, index buffers, texture sampling and upload formats;
- blend/depth/stencil/scissor/viewport/color-mask state;
- draw arrays/elements and the exact extensions actually imported/used;
- resource deletion, synchronization, context-loss/recreation behavior.

Do not silently stub unsupported GLES calls. Add per-symbol call counters and hard-fail diagnostics during development.

### 4. Retail frame proof
- Call original Cocos `nativeInit` and `nativeRender` on the Vulkan host render thread.
- Prove real menu and gameplay draw calls become Vulkan command buffers and successful queue presents.
- Compare screenshots and gameplay behavior against the untouched GLES build.
- Test pause/resume, touch, level transitions, audio, and Geode mods.

## Critical engineering constraints

- Vulkan 1.1 is the required baseline. Optional extensions/features are queried, never assumed.
- A Vulkan swapchain alone is not a renderer. A clear-only frame passes only the host smoke test, not the game-renderer gate.
- The 84-symbol manifest must come from the actual retail ELF, not a generic GLES header.
- The compatibility layer must implement stateful GLES semantics; forwarding to system GLES, ANGLE, or a fake EGL context is not acceptable.
- Preserve the original retail ELF hash and Build ID until there is a demonstrated reason that a binary patch is unavoidable.
- Keep Geode as the mod loader. Raw-GL mods may need compatibility review after the base game works.

## Current blockers / honest status

- The repository has the retail ELF audit and Java host method audit, but this branch does not contain the retail Android host source project or a verified APK repackaging pipeline.
- The repository's existing ANGLE host probe is a separate diagnostic app and cannot be reused as proof of native Vulkan.
- No native GLES-to-Vulkan compatibility DSO exists yet.
- No retail Cocos frame has been submitted/presented by a native Vulkan renderer yet.

## Next concrete deliverable

Create a separate `tests/native-vulkan-retail-host/` Android test target using a plain `SurfaceView` and JNI Vulkan 1.1 renderer. First pass criterion: visible frame + verified submit/present + lifecycle logs on Adreno 610. Then connect the exact Cocos library and prove all 84 GLES imports bind to the compatibility DSO before implementing the full call semantics.
