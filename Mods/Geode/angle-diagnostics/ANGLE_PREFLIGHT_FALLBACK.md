# Falkana ANGLE v1.0.2 — safe EGL fallback

The v1.0.1 device log showed that Cocos GLES relocation patching can fail because the target memory page cannot be made writable.

v1.0.2 performs the Cocos GLES relocation patch before creating/routing the game's EGL display to ANGLE. If the patch fails, the router disables ANGLE handoff and returns the system EGL display, preserving a consistent system-EGL/system-GLES path. If ANGLE display creation fails after a successful GLES patch, the GLES relocation patches are rolled back before falling back to system EGL.

This prevents the previous mixed state (ANGLE EGL handles with system GLES dispatch). It does not claim that ANGLE rendering is active when the safety fallback is taken. On-device validation is still required.


Build trigger refresh: v1.0.2 workflow watches this branch and this mod directory; this documentation commit is intentionally used to trigger the Android64 CI build after the workflow trigger correction.


## Native pause null-state guard

The v1.0.2 source now hooks the exact JNI export named in the device crash (`Java_org_cocos2dx_lib_Cocos2dxRenderer_nativeOnPause`). It checks the JNI environment, receiver, and `CCDirector::sharedDirector()` before calling the original native pause function. If any is null, it logs `FALKANA_PAUSE_GUARD action=SKIP_NATIVE_PAUSE` and returns instead of entering the crashing Cocos path. The hook is installed only if `dlsym` resolves that exact symbol from `libcocos2dcpp.so`. This is a defensive mitigation based on the tombstone, not yet an on-device verified fix; a build and pause/resume test are still required.
