# Falkana ANGLE: Cocos GLThread-scoped EGL handoff

Status: architecture proposal; NOT implemented or device-validated.

## Evidence from the retail Geometry Dash 2.2081 audit

- libcocos2dcpp.so has GLES imports but no undefined EGL imports.
- The GL context, window surface, and buffer swap are owned by Android's Java GLSurfaceView EGL helper on its dedicated GLThread.
- The v0.6.4 runtime log showed the actual Cocos render thread with a current Android EGL context and all Cocos GLES slots resolving to system GLES.
- v0.6.5 installed process-wide EGL detours and the user's crash report showed Android libhwui.so aborting during surface teardown with EGL_BAD_DISPLAY.
- v0.6.6 therefore hard-disables the process-wide handoff.

## Candidate route: process-wide detours with strict per-thread dispatch

This is NOT the old policy of forwarding every EGL call to ANGLE. Detours may exist at shared system EGL entry points, but each detour must call the original Android EGL implementation for every non-game thread. Only the positively identified Geometry Dash GLSurfaceView GLThread may be routed to ANGLE.

1. Identify the game GLThread before its first EGL call.
   - In eglGetDisplay detour, inspect current pthread name and TID.
   - Candidate identification is a thread name matching Android GLSurfaceView's GLThread naming convention, corroborated with the first Cocos2dxRenderer.nativeRender callback and captured TID.
   - Do not select a thread based only on a generic EGL call. If identification is ambiguous, stay on system EGL.
   - Revalidate thread identity after GLThread recreation; never persist a stale TID across pause/resume.

2. Per-thread EGL routing.
   - For selected game GLThread, route the complete EGL lifecycle to ANGLE: display acquisition, initialize, config enumeration/selection, window-surface creation, context creation, make-current, current-object queries, swap interval, swap buffers, teardown, errors, and proc-address lookup.
   - For HWUI RenderThread, UI thread, Geode loader thread, audio threads, and every other thread, call original system EGL trampoline unchanged.
   - Never pass a system EGLDisplay/EGLSurface/EGLContext to ANGLE or an ANGLE handle to system EGL.
   - Preserve the same ANativeWindow passed by GLSurfaceView to eglCreateWindowSurface; do not create a second Surface or a private rendering thread.

3. GLES dispatch only after ANGLE context is current on the game GLThread.
   - After ANGLE eglMakeCurrent succeeds on selected GLThread, preflight all 85 Cocos GLES relocation slots.
   - Verify every replacement symbol resolves to packaged ANGLE GLES DSO.
   - Apply Cocos-only GOT changes as one transaction; rollback all changed slots if any write fails.
   - Do not patch GLES imports for any other DSO and do not patch before ANGLE context is current.

4. Swap and lifecycle.
   - Existing GLSurfaceView EGL helper's eglSwapBuffers call on selected GLThread must route to ANGLE, so Cocos renders into same window surface Android expects.
   - On pause, surface destruction, context loss, or GLThread replacement, keep dispatch thread-scoped, destroy only ANGLE-owned objects through ANGLE, and restore Cocos GOT slots before returning thread to system GLES.
   - Never call system EGL teardown on ANGLE handles or vice versa.

5. Fail-closed rules.
   - Any unknown thread, unexpected EGL handle owner, missing ANGLE symbol/extension, unsupported config, failed ANGLE context creation, or partial GOT patch must leave/restore system path.
   - Do not return EGL success when ANGLE failed.
   - Keep diagnostic-only mode default and expose experiment only behind explicit opt-in until device testing passes.

## Important feasibility gate

This candidate still needs proof that retail GLSurfaceView Java EGL helper calls hooked native EGL exports on the same GLThread, and that ANativeWindow/config/context requirements are accepted by this exact ANGLE build. The first EGL call must be intercepted before GLSurfaceView creates its system context. A hook installed after the first context is created cannot convert that context in place.

If the thread cannot be identified before initial eglGetDisplay/context creation, this route is not safe under current constraints. The fallback would require changing Java EGL host setup (or platform ANGLE selection, which retail non-debuggable/non-root devices do not permit), outside current Geode-only/no-APK-edit constraint.

## Acceptance criteria

- HWUI and all non-game threads are logged as dispatch=SYSTEM.
- Game GLThread alone is logged as dispatch=ANGLE from its first EGL call.
- ANGLE reports Vulkan backend and owns current display/context/surface on game GLThread.
- Cocos GLES relocation audit reports all expected slots owned by ANGLE.
- Swap calls succeed on game GLThread and actual Geometry Dash frames are visible.
- Pause/resume, surface recreation, menu navigation, and gameplay complete without EGL errors or crashes.

Until every criterion is met on device, report status as experimental and do not claim Geometry Dash is rendering through ANGLE.