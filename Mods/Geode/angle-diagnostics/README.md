# Falkana ANGLE Passive Context Probe v0.5.1

Diagnostic-only `.geode` mod for original Geometry Dash Android 2.2081 / Geode 5.11.2 / ARM64.

## Crash fix
The v0.5.0 build installed inline TulipHook detours and generated original-function wrappers for exported EGL/GLES functions. The supplied crash log shows SIGSEGV in `dClear(unsigned int)` while the Cocos render loop was executing. v0.5.1 removes that entire inline EGL/GLES hook layer: no `glClear`, `glDrawArrays`, `glDrawElements`, `glGetString`, or EGL detours are installed, and no wrapper trampolines are created.

## What remains
- Records Geode mod-load time.
- Observes the first `CCDirector::drawScene()` call.
- On the Cocos render thread, passively queries the current EGL display/context and EGL/GL identity strings using exported query functions.
- Logs whether a current context is available and the reported vendor, renderer, and version.

## Measurement limits
- This build does not intercept EGL/GLES calls and cannot report their call counts or exact first-call timestamps.
- EGL/GL identity strings are context identity evidence only. They do not prove every Cocos GLES call is routed through ANGLE, nor do they prove Vulkan queue submission or frame presentation.
- No APK changes, EGL replacement, GOT/PLT rewrite, renderer switch, or live switching is performed.
- The Cocos draw hook is retained as the single observation point; the renderer and dispatch path are not changed.

## Test
Remove/disable v0.5.0, install v0.5.1, fully restart Geometry Dash, and capture all `FALKANA_PROBE` lines through the main menu. First confirm that the game no longer crashes; then share the log to inspect the passive EGL/GL context report.
