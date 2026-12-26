# GD Web Decomp Android ARM64 Cross-Reference Corroboration — Batch 21

Date: 2026-12-26

## Purpose

Record address-level checks between the Android ARM64 namespace exposed by GD Web Decomp and the local Ghidra analysis of the Geometry Dash 2.2081 Android library. This is corroborating evidence only; it is not a substitute for comparing the exact ELF bytes or importing a web pseudocode body.

## Address normalization

The local Ghidra database uses an image base that is 0x100000 above the ELF virtual addresses recorded in the Android ARM64 Web Decomp pages. For these comparisons:

`ELF VA = Ghidra VA - 0x100000`

The Android ARM64 pages are under:

`https://gd-src.undefined0.dev/2.2081/libcocos2dcpp-64.so/`

Do not confuse them with the Mac/Intel `Geometry Dash` pages or Windows `GeometryDash.exe` pages.

## collisionCheckObjects

Local Ghidra evidence identifies:

- Function: `GJBaseGameLayer::collisionCheckObjects`
- Ghidra VA: `0x98B734`
- Normalized ELF VA: `0x88B734`
- Recovered local body size: 4,104 bytes (`0x1008`)

The Android ARM64 Web Decomp page for `cocos2d::CCRect::getMaxY` reports xrefs into `GJBaseGameLayer::collisionCheckObjects` at:

- `0x88B7AC` = `0x88B734 + 0x78`
- `0x88BB30` = `0x88B734 + 0x3FC`
- `0x88BBF0` = `0x88B734 + 0x4BC`

All three call sites fall inside the locally recovered function range. The referenced ARM64 helper is reported at `0xACECF0` and its body is the expected four-instruction implementation returning `origin.y + size.height`.

Source page:
https://gd-src.undefined0.dev/2.2081/libcocos2dcpp-64.so/cocos2d__CCRect__getMaxY

This independently corroborates the normalized function start and several internal call-site offsets. It does **not** provide the Android Web Decomp pseudocode for `collisionCheckObjects` itself.

## teleportPlayer

Local Ghidra evidence identifies:

- Function: `GJBaseGameLayer::teleportPlayer`
- Ghidra VA: `0x989B64`
- Normalized ELF VA: `0x889B64`

The Android ARM64 `checkCameraLimitAfterTeleport` page reports a call from `GJBaseGameLayer::teleportPlayer` at `0x889EB0`, which is `0x34C` bytes from the normalized local start.

Source page:
https://gd-src.undefined0.dev/2.2081/libcocos2dcpp-64.so/GJBaseGameLayer__checkCameraLimitAfterTeleport

Again, this is an xref/address check, not a full function-body match.

## Rules before porting

1. Keep Android ARM64 evidence separate from Mac/Intel and Windows pages.
2. A matching xref offset is useful corroboration, but does not prove byte-for-byte identity.
3. Before porting a function, compare the exact local ELF hash/build ID, function start/end, instruction families, multiple xrefs/call sites, and Geode 2.2081 declarations.
4. The existing collision pipeline remains an engine-independent reconstruction. Its callback metadata is not a live GD runtime dispatcher.
5. Do not replace missing Android evidence with a similarly named desktop pseudocode body.

## Current next recovery targets

- Recover the exact Android ARM64 body and all case-local side effects for `GJBaseGameLayer::collisionCheckObjects`.
- Recover `GJBaseGameLayer::teleportPlayer` from local ARM64 disassembly and compare its call graph with the Android helper page above.
- Recover `PlayerObject::flipGravity` and `GJBaseGameLayer::toggleDualMode` from local ARM64 evidence before implementing their engine-facing behavior.
