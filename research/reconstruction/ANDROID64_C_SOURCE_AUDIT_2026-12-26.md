# Android ARM64 Ghidra C-source audit — 2026-12-26

## Scope and source artifacts

This audit inspected all exported C files and function inventory rows in the completed Ghidra artifact `older-ghidra-decomp` (Actions run `51678545484`, artifact `17808611257`). It also incorporates the targeted Android ARM64 batch from Actions run `51866024590`, artifact `17880302024`.

This is a static source-quality audit. It does not claim that any decompiler output is original source, compiler-clean C, or buildable C++.

## Full decompilation inventory

| Library | Function rows | Exported C files | Failed / no source |
|---|---:|---:|---:|
| `libcocos2dcpp.so` | 26,581 | 26,428 | 153 |
| `libfmod.so` | 6,249 | 6,249 | 0 |
| **Total** | **32,830** | **32,677** | **153** |

## Static markers in game-library C files

Counts below are files containing each marker; categories overlap.

| Issue marker | Files | Meaning |
|---|---:|---|
| Ghidra `undefined*` types | 13,877 | Recover concrete scalar, pointer, class and return types |
| `DAT_` / `PTR_` / `UNK_` / `LAB_` globals | 6,536 | Resolve globals, vtables, constants and imports |
| Raw `this + offset` member access | 8,370 | Recover verified class layouts and typed fields |
| Calling-convention / function-pointer artifacts | 15,534 | Repair function pointers and ARM64 ABI declarations |
| `FUN_` address-named references | 6,401 | Map callees and provide correct declarations/linkage |
| Ghidra warning comments | 6,446 | Review decompiler warnings and type-propagation issues |

A further 13,406 game C outputs are shorter than 500 bytes; this includes trivial methods, thunks and small functions and is not itself proof of failure.

## Targeted recovery run 51866024590

The workflow completed successfully and exported a bounded batch of 300 functions:
- 282 decompiled successfully.
- 18 failed decompilation.
- 229 selected methods belong to PlayerObject and 71 to GJBaseGameLayer.
- Body-size distribution: 157 at or below 100 bytes; 83 from 101–500; 45 from 501–2,000; only 15 above 2,000 bytes.

The current selection is too accessor-heavy for recovering gameplay logic. Candidate ranking should prioritize core update, physics, collision, jump, and level lifecycle methods, not just small declaration matches.

### Critical results

| Method | Ghidra entry | Body bytes | Result |
|---|---:|---:|---|
| PlayerObject::updateMove | 0x0072B290 | 5,224 | **failed again** |
| PlayerObject::updateJump | 0x00734C40 | 4,224 | failed |
| PlayerObject::ringJump | 0x0073BC08 | 2,924 | failed |
| PlayerObject::spiderTestJumpX | 0x00736864 | 2,756 | failed |
| PlayerObject::spiderTestJumpY | 0x00735D68 | 2,756 | failed |
| PlayerObject::collidedWithObjectInternal | 0x0072EA78 | 6,728 | decompiled |
| PlayerObject::postCollision | 0x007389B0 | 5,716 | decompiled |
| PlayerObject::collidedWithSlopeInternal | 0x007374A8 | 4,328 | decompiled |
| PlayerObject::update | 0x0073F4D8 | 3,280 | decompiled |
| PlayerObject::playDeathEffect | 0x00B27A50 | 21,768 | decompiled |

The selected batch did not include the required `GJBaseGameLayer::collisionCheckObjects`, `checkCollisions`, `GJBaseGameLayer::update`, `PlayLayer::resetLevel`, or `PlayLayer::levelComplete`; these must be explicit targets in the next recovery batch.

## Build-readiness interpretation

- A successful Ghidra decompilation means a C-like representation was emitted, not that it compiles.
- `undefined*`, address-named symbols, raw byte offsets, and ABI artifacts must be resolved before a real C++ conversion.
- iArtie and Geode/Broma declarations are useful for names and candidate signatures, but are not Android binary proof and do not establish Android class member offsets.
- Do not treat renaming `.c` to `.cpp` as conversion.
- No class fields, ABI types or missing function bodies were fabricated in this audit.

## Recommended next engineering batch

1. Change ranking to explicit gameplay priorities and larger body sizes.
2. Force-include the missing collision/update/level lifecycle methods above.
3. Investigate why `updateMove` and the other large jump functions fail: compare their assembly, function boundaries, register usage, called functions and Ghidra decompiler diagnostics; split/repair function boundaries only with evidence.
4. Build verified class-layout and symbol maps from ARM64 access evidence and constructors/destructors.
5. Repair a bounded set of real function bodies and run Clang compile gates against the actual Android/Axmol headers and ABI.
6. Only then batch-convert validated C sources to C++.

## Full downloadable audit bundle

The companion bundle contains the per-function CSV audit, namespace summary, JSON summary, and all 300 targeted C/assembly/xref outputs:
`geometry-dash-c-source-audit.zip`.
