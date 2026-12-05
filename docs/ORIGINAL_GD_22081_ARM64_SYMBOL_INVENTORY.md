# Geometry Dash 2.2081 ARM64 — Original Binary Symbol Inventory

Status: research inventory from a successful private GitHub Actions artifact. This is **not** an ABI-compatible runtime and does not authorize replacing the original engine yet.

## Evidence and provenance

- Private source repository: `tiromixo2013-netizen/Falkana-GD-Assets`.
- Successful extraction workflow: run 6, `47475133049`, commit `d6cad738f20e6d672ccaf3d58d9b0c1ae3b3a76c5e0c9718bdd13bc0fff2e07e`.
- Artifact: `geometry-dash-2.2081-gameplay-physics-research`, artifact ID `15914129289`.
- Artifact contents include ELF header/dynamic section/symbol table, strings, and a large Ghidra-style decompilation candidate file.
- The artifact README explicitly says decompiled functions are research candidates and must be validated against addresses/disassembly before porting.

## Binary facts

- ELF class: ELF64; endianness: little-endian; machine: AArch64.
- SONAME: `libcocos2dcpp.so`.
- The ELF dynamic dependencies include `libfmod.so`, `libGLESv2.so`, `liblog.so`, `libz.so`, `libdl.so`, `libstdc++.so`, `libm.so`, and `libc.so`.
- The binary has a direct dependency on GLESv2. A Vulkan-only replacement cannot simply omit the GLES contract. It needs a tested GLES-to-Vulkan implementation/translation layer or a compatible GLES runtime (for example, a correctly integrated ANGLE Vulkan backend), with matching context/surface/lifecycle behavior.
- The dynamic dependency list does not show a direct `libEGL.so` NEEDED entry. Do not infer that EGL lifecycle is absent; verify JNI/application and runtime loading paths separately.
- `JNI_OnLoad` is present at `0x004eb7c0` (28 bytes).

## Verified dynamic-symbol inventory

The following entries are from the ELF dynamic symbol table. Addresses and sizes are image-relative ELF virtual addresses and bytes. Names are the original mangled C++ symbols.

| Component | Address | Size | Symbol |
|---|---:|---:|---|
| PlayerObject | `0x00634c40` | 4284 | `_ZN12PlayerObject10updateJumpEf` |
| PlayerObject | `0x0063f4d8` | 3324 | `_ZN12PlayerObject6updateEf` |
| PlayerObject | `0x0062cfd0` | 1664 | `_ZN12PlayerObject9hitGroundEP10GameObjectb` |
| PlayerObject | `0x0062d670` | 68 | `_ZN12PlayerObject15hitGroundNoJumpEP10GameObjectb` |
| PlayerObject | `0x0062e7d8` | 520 | `_ZN12PlayerObject11flipGravityEbb` |
| PlayerObject | `0x00624310` | 364 | `_ZN12PlayerObject13updateCollideE24PlayerCollisionDirectionP10GameObject` |
| PlayerObject | `0x00633270` | 1252 | `_ZN12PlayerObject17preSlopeCollisionEfP10GameObject` |
| GJBaseGameLayer | `0x0089d808` | 4392 | `_ZN15GJBaseGameLayer6updateEf` |
| GJBaseGameLayer | `0x00854904` | 136 | `_ZN15GJBaseGameLayer14updateTimeWarpEf` |
| GJBaseGameLayer | `0x0088b734` | 4132 | `_ZN15GJBaseGameLayer21collisionCheckObjectsEP12PlayerObjectPSt6vectorIP10GameObjectSaIS4_EEif` |
| GJBaseGameLayer | `0x00894970` | 3956 | `_ZN15GJBaseGameLayer15checkCollisionsEP12PlayerObjectfb` |
| GJBaseGameLayer | `0x00860d40` | 268 | `_ZN15GJBaseGameLayer27updatePlayerCollisionBlocksEv` |

These symbols prove the functions exist and establish exact entry addresses/sizes in this binary. They do **not** by themselves prove call order, field meanings, or complete behavioral semantics.

## Important extraction correction

The artifact's decompiler output has function-boundary/label inconsistencies in places: some generated pseudo-C blocks at a named address contain cleanup/achievement code or a short return, while the ELF symbol table reports a much larger function extent. Therefore:

1. Treat the ELF symbol table as authoritative for symbol name, entry address, and byte size.
2. Treat generated pseudo-C as an unverified lead, not source truth.
3. Re-decode each function from its exact ELF address and bounded symbol size; verify control-flow targets, xrefs, and call sites against the original binary before recording behavior.
4. Do not infer that `checkCollisions` is empty from a truncated pseudo-C stub; its symbol-table size is 3956 bytes.
5. Do not infer the whole `GJBaseGameLayer::update` sequence from the currently supplied decompiler snippet. It needs a fresh bounded disassembly/decompilation pass.

## Compatibility work order

### Gate 1 — ABI and loader contract
- Capture the complete dynamic undefined-symbol/import list, exported symbol list, JNI registration behavior, relocation model, and exact library load order.
- Record Android ABI, C++ runtime/STL, exception/unwind, RTTI, allocator, and atomic/refcount requirements.
- Preserve original mangled names and binary layouts. Source aliases in `Cocos2dSourceCompat.h` are not a binary ABI shim.

### Gate 2 — object/runtime ABI
- Recover class sizes, base offsets, vtable slots, RTTI/typeinfo, multiple-inheritance adjustments, and lifecycle semantics for the Cocos classes actually touched by GD.
- Prioritize `CCObject`, `CCNode`, `CCScene`, `CCDirector`, `CCSprite`, `CCTexture2D`, `CCArray`, `CCDictionary`, `CCAction`, `CCScheduler`, `CCGLProgram`, and the renderer/texture interfaces used by the binary.
- Preserve ownership/autorelease/retain/release behavior and allocator pairing; do not use generic no-op stubs.

### Gate 3 — GLES/Vulkan bridge
- Inventory every undefined GLES symbol and shader source/version used by the game.
- Implement and test the GLES contract over Vulkan, including EGL/native-window surfaces, context lifecycle, resource lifetime, synchronization, shader translation, texture formats, blending, framebuffer behavior, and readback where required.
- Keep Vulkan as Falkana's rendering backend; do not claim GLES is removed until the original binary's GLES calls are handled end-to-end.

### Gate 4 — game-loop and gameplay parity
- Use the exact original methods above to reconstruct and verify update/collision call order.
- Preserve the original Geometry Dash gameplay implementation. Falkana supplies compatible engine/runtime services; it must not replace physics/collision rules with a rewritten approximation.
- Build differential tests against the original runtime for jump, gravity flip, ground hits, slope collision, collision directions, time warp, and per-frame update behavior.

### Gate 5 — replacement acceptance
- Do not remove the original Cocos runtime until the original binary loads and runs against Falkana, all required imports resolve, lifecycle and rendering are stable, and gameplay differential tests pass on target ARM64 devices.
- Keep the current draft PR unmerged until these gates pass.

## Current implementation status

- The successful artifact has been downloaded and inspected in this session.
- The ELF architecture, SONAME, direct dependencies, JNI_OnLoad, and the symbol addresses/sizes listed above are verified from artifact text.
- Full ABI compatibility, object layouts/vtables, complete GLES inventory/translation, actual original-binary loading, and device parity are **not yet implemented or verified**.
- No original gameplay code has been ported into Falkana; that remains intentional.
