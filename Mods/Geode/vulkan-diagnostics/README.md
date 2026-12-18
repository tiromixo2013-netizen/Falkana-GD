# Falkana Vulkan Safe Runtime Loader v0.9.2

Android ARM64 Geode diagnostic package for Geometry Dash 2.2081 / Geode 5.11.2.

## Current behavior

- Packages the pinned Vulkan Android ARM64 runtime libraries.
- Emits a consolidated Vulkan capability / private Vulkan Pbuffer probe report.
- Observes the system EGL lifecycle using pass-through hooks: display, initialize, context creation/destruction, make-current, window-surface creation, and buffer swaps.
- Correlates Cocos EGL activity by native thread ID, context, and surface handles, including cases where Android changes the thread name.
- Leaves the original system EGL calls and Cocos GLES dispatch unchanged.

## Important limitation

**This build does not redirect Geometry Dash rendering to Vulkan.** The private Vulkan Pbuffer probe is only a runtime capability test; it is not proof that Cocos is rendering through Vulkan. No Cocos GLES relocation slots are patched and no Vulkan EGL handoff is enabled in this version.

The diagnostic hooks are pass-through observers. They record the original EGL call results and preserve system EGL behavior.

## Test procedure

1. Install this `.geode` package with Geode 5.11.2.
2. Launch Geometry Dash and reach the main menu.
3. Close the game normally.
4. Upload the complete Geode log for inspection.

The key evidence is the FALKANA_EGL_SWAP_OBSERVER output: compare the Cocos candidate TID, current swap TID, display, context, and surface. A matching TID is more reliable than thread-name text because Android may rename a thread.

## Success criteria for a future Vulkan handoff

A future build must prove that the actual Cocos renderer context is Vulkan-backed, that Cocos GLES dispatch is selectively routed to the matching Vulkan context, and that real frame swaps succeed through Vulkan. Gameplay, audio, touch, pause/resume, and surface recreation must also remain functional.

Until those checks pass on-device, this package is diagnostics only—not an Vulkan/Vulkan rendering conversion.

## v1.0.3 RELRO transaction

The GLES GOT handoff now validates every relocation slot and containing page, temporarily changes only the required non-executable RELRO pages to read/write, commits all pointer updates as one bounded transaction, and restores each page's original protection before enabling Vulkan routing. If page opening or protection restoration fails, the handoff aborts and retains the system EGL fallback. This path requires an Android device test; CI success alone does not prove that the A05 kernel permits the temporary protection transition or that Geometry Dash renders through Vulkan.

Build workflow: `.github/workflows/build-falkana-angle-geode-v1.0.3.yml`.

Workflow branch filter corrected for `angle-geode-v1.0.3-relro-transaction-probe`.
