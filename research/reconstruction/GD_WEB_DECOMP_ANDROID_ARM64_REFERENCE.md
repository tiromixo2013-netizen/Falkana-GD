# GD Web Decomp — Android ARM64 reference workflow

## Why this source is useful

The public `undefined06855/gd-web-decomp` generator combines IDA/Hex-Rays pseudocode and assembly with BromaIDA-imported Geode binding types. Its output includes function byte ranges, xrefs, pseudocode, and assembly. This is a valuable independent cross-check for our Ghidra reconstruction and a way to identify callers/callees and named fields.

Project:
- https://github.com/undefined06855/gd-web-decomp
- Web UI: https://gd-src.undefined0.dev/
- Android 2.2081 library namespace: https://gd-src.undefined0.dev/2.2081/libcocos2dcpp-64.so/

## Platform selection is mandatory

The site hosts multiple binaries under the same game version. Do not treat a page under `/Geometry%20Dash/` as Android evidence without verifying its binary identity. For example, the 2.2081 `GJBaseGameLayer::teleportPlayer` result under `/Geometry%20Dash/` has addresses beginning `0x100...` and x86-64 register conventions. It is not the Android ARM64 ELF function body.

Use the `libcocos2dcpp-64.so` namespace for Android ARM64 evidence. Its pages show AArch64 registers/instructions and ELF-like addresses, e.g. `GJBaseGameLayer::checkCameraLimitAfterTeleport` at `0x87f874`, with a cross-reference to `GJBaseGameLayer::teleportPlayer` at `0x889eb0`.

## Cross-check against our Ghidra run

Our Android Ghidra recovery records `GJBaseGameLayer::teleportPlayer` at Ghidra VA `0x989b64`. Under the documented Ghidra image-base adjustment of `+0x100000`, this corresponds to ELF VA `0x889b64`. The Android web-decomp xref at `0x889eb0` is therefore at offset `0x34c` inside that same expected function range. This is a useful address-level corroboration that the Android library namespace is aligned with our target; it is not, by itself, proof that every web pseudocode byte matches our exact local binary build.

The Android page for `checkCameraLimitAfterTeleport` also gives us its caller relationship and ARM64 implementation, useful for recovering teleport camera-bound behavior independently of the main teleport function.

## Required validation before porting a function

For every candidate function:
1. Select the exact Android 2.2081 `libcocos2dcpp-64.so` binary namespace.
2. Record function start/end, size, xrefs, and any hookability note.
3. Compare the start address and at least two internal call-site addresses against our local Ghidra ELF VA/disassembly.
4. Compare instruction families and call targets, not just the demangled function name.
5. Check the signature and class/member types against the pinned Geode 2.2081 Broma bindings.
6. Compare the web pseudocode against local Ghidra and iArtie; document discrepancies.
7. Only then port semantics into Falkana's engine-independent core and add tests. Keep unresolved virtual calls and object-layout assumptions behind explicit adapter callbacks.

## Current priority queue

- `GJBaseGameLayer::collisionCheckObjects`: compare type-dispatch branch order and all call targets.
- `GJBaseGameLayer::teleportPlayer`: recover paired-portal selection, position/offset rules, gravity mode, force redirection, dash redirection, snap-ground, camera handling, and Teleported event.
- `PlayerObject::flipGravity` and `GJBaseGameLayer::toggleDualMode`: signatures are known to be difficult in our Ghidra run; recover exact bodies from matching Android evidence if indexed.
- Follow xrefs from these functions to build the smallest dependency closure before porting.

## Scope and licensing note

The generator is an analysis tool, not a drop-in source replacement or an Android build system. The web output is decompiler pseudocode, not original source. Use it to understand behavior and validate our own reconstruction; do not bulk-copy generated output into Falkana or assume its types are compile-ready. Check the source repository's current license/terms before redistributing any generated material.
