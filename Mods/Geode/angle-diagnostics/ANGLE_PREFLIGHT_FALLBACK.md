# Falkana ANGLE v1.0.2 — safe EGL fallback

The v1.0.1 device log showed that Cocos GLES relocation patching can fail because the target memory page cannot be made writable.

v1.0.2 performs the Cocos GLES relocation patch before creating/routing the game's EGL display to ANGLE. If the patch fails, the router disables ANGLE handoff and returns the system EGL display, preserving a consistent system-EGL/system-GLES path. If ANGLE display creation fails after a successful GLES patch, the GLES relocation patches are rolled back before falling back to system EGL.

This prevents the previous mixed state (ANGLE EGL handles with system GLES dispatch). It does not claim that ANGLE rendering is active when the safety fallback is taken. On-device validation is still required.


Build trigger refresh: v1.0.2 workflow watches this branch and this mod directory; this documentation commit is intentionally used to trigger the Android64 CI build after the workflow trigger correction.
