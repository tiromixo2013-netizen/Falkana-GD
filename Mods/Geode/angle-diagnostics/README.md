# Falkana ANGLE Runtime Loader v0.6.4

Android ARM64 Geode mod for the original Geometry Dash 2.2081 / Geode 5.11.2.

## What v0.6.4 does

- Embeds the exact four-library ANGLE Android ARM64 Vulkan runtime previously validated by the standalone A05 probe.
- CI verifies the four pinned SHA-256 hashes before adding the libraries to the Geode resource directory.
- At mod load, copies the four libraries from mod resources into the mod's app-private runtime directory.
- Validates file sizes and ARM64 ELF headers, then attempts dlopen(RTLD_NOW | RTLD_LOCAL) in dependency-aware order.
- Logs selected EGL/GLES symbol addresses and their actual owners.
- Retains the read-only Cocos GOT/EGL context audit.

## What v0.6.4 deliberately does not do

- Does not modify, repackage, or resign the Geometry Dash APK.
- Does not modify libcocos2dcpp.so on disk.
- Does not rewrite Cocos GOT/PLT relocation slots.
- Does not install inline EGL/GLES hooks.
- Does not create or switch an EGL context.
- Does not claim that Cocos rendering is using ANGLE or Vulkan.

Loading ANGLE DSOs into the process is only a runtime-loader milestone. The original Cocos GLES relocations and current EGL context may remain owned by the Android system driver. The runtime log explicitly reports cocos_dispatch=UNCHANGED until a separately validated in-memory dispatch/context handoff exists.

## Runtime log markers

- FALKANA_ANGLE_RUNTIME staged — a pinned library was copied into the mod's app-private runtime directory.
- FALKANA_ANGLE_RUNTIME load=PASS — Android's linker loaded that ANGLE DSO.
- FALKANA_ANGLE_RUNTIME_SYMBOL — selected exports and their resolved owners.
- FALKANA_ANGLE_RUNTIME status=LIBRARIES_LOADED_ONLY — libraries loaded; no EGL context or Cocos dispatch change was attempted.
- FALKANA_GOT SUMMARY — read-only Cocos GLES relocation ownership.
- FALKANA_GLTHREAD / FALKANA_PROBE — current render-thread EGL/GLES identity.

## Device test

Install the .geode artifact, fully restart Geometry Dash, reach the main menu, and share all FALKANA_ANGLE_RUNTIME, FALKANA_ANGLE_RUNTIME_SYMBOL, FALKANA_GOT SUMMARY, FALKANA_GLTHREAD, and FALKANA_PROBE lines. A successful dlopen is not yet proof of ANGLE-rendered game frames.
