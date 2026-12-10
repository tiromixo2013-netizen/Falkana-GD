# Falkana ANGLE EGL/GLES Probe v0.5.0

Diagnostic-only `.geode` mod for original Geometry Dash Android 2.2081 / Geode 5.11.2 / ARM64. It does not replace or modify the game APK.

## Instrumented exports
At the Geode `Loaded` callback, it attempts TulipHook inline hooks on exported symbols resolved with `dlsym(RTLD_DEFAULT,...)`:
- EGL: `eglGetDisplay`, `eglInitialize`, `eglCreateContext`, `eglMakeCurrent`, `eglCreateWindowSurface`, `eglSwapBuffers`, `eglGetProcAddress`.
- GLES: `glGetString`, `glDrawArrays`, `glDrawElements`, `glClear`.

For each symbol, it first creates an original-function wrapper with `geode::hook::createWrapper`, then registers the detour using `Mod::hook`. Detours forward to the original wrapper and log first-hit monotonic timestamps. Draw hooks report the first caller module when available. EGL/GL identity is queried after a successful `eglMakeCurrent` observation and at first Cocos draw.

## Measurement limits
- Hooks are installed at Geode mod load. Calls before that point cannot be observed; this is why the earlier timing probe is retained as a separate baseline.
- `dlsym(RTLD_DEFAULT)` finds exported symbols visible to this process, not necessarily every Cocos GOT/PLT relocation or function pointer returned by `eglGetProcAddress`.
- A hook hit proves only that the exported entry point was reached. It does not prove all Cocos GLES imports dispatch through ANGLE.
- Draw-call hooks add overhead to hot GL APIs. Use this build for controlled diagnostics, not performance benchmarking.
- ANGLE-looking EGL/GL strings are identity evidence only; Vulkan submission and frame presentation remain separate verification steps.
- No EGL display/context/surface replacement, GOT/PLT rewrite, or live renderer switch is attempted.

## Test
Install the `.geode` in the original game, fully restart, capture the Geode log from launch through the main menu, and share all `FALKANA_PROBE` lines including missing-hook messages and first-hit events. A zero count means only that no hit was observed after hook installation.
