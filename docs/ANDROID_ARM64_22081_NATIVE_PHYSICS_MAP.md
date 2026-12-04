# Geometry Dash 2.2081 Android ARM64 native physics map

## Provenance

- Input: the public Dropbox APK already configured in the extraction workflow.
- ABI: ELF64 AArch64, Android native library `libcocos2dcpp.so`.
- APK SHA-256 verified by workflow before extraction: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`.
- Workflow run: [47440308407](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/47440308407).
- Research artifact: `geometry-dash-2.2081-native-physics-research`, artifact ID `15898316095`.
- The workflow completed successfully, including APK download, ARM64 extraction, Ghidra analysis, packaging and upload.

## Native symbols verified from the ELF symbol table

Addresses below are Android ARM64 ELF virtual addresses (not file offsets, not Windows/macOS/iOS offsets). Sizes are symbol-table sizes.

| Function | Address | Size |
|---|---:|---:|
| `PlayerObject::updateJump(float)` | `0x00634c40` | 4284 |
| `PlayerObject::updateMove(float)` | `0x0062b290` | 5512 |
| `PlayerObject::update(float)` | `0x0063f4d8` | 3324 |
| `PlayerObject::flipGravity(bool,bool)` | `0x0062e7d8` | 520 |
| `PlayerObject::hitGround(GameObject*,bool)` | `0x0062cfd0` | 1664 |
| `PlayerObject::hitGroundNoJump(GameObject*,bool)` | `0x0062d670` | 68 |
| `PlayerObject::collidedWithObjectInternal(float,GameObject*,CCRect,bool)` | `0x0062ea78` | 6768 |
| `PlayerObject::collidedWithSlopeInternal(float,GameObject*,bool)` | `0x006374a8` | 4332 |
| `PlayerObject::ringJump(RingObject*,bool)` | `0x0063bc08` | 2972 |

The `updateSlopeYVelocity(float)` symbol currently appears as a 4-byte entry at `0x006232e0`; treat it as a thunk/alias until its relocation and branch target are verified.

## Ghidra address-base correction (important)

The ELF symbol table uses the correct ELF virtual addresses listed above. The fallback disassembly text in `physics-candidates.c.priority.c` is consistently displayed with a `+0x00100000` bias (for example, symbol `updateJump` is `0x00634c40`, while the disassembly banner is `0x00734c40`; `ringJump` is `0x0063bc08` versus `0x0073bc08`). Do not copy the biased disassembly banner as a runtime address. The export pipeline must subtract `0x00100000` from these Ghidra listing addresses, or preferably configure the Ghidra image base/ELF loader so symbol and listing addresses agree, then regenerate the artifact. The function instruction bytes remain useful, but cross-references and branch destinations must be normalized consistently before CFG analysis.

## Important analysis limitation

The artifact contains Ghidra-generated candidate output. For several priority routines, including `updateJump`, `flipGravity`, `collidedWithObjectInternal`, `updateMove`, and `ringJump`, the current normalization stage reported decompilation failure and retained ARM64 disassembly as fallback. Thus the symbol addresses and instruction streams are verified evidence, but this file does **not** claim that complete readable C++ source has been recovered.

## Porting order

1. Re-run Ghidra decompilation with a corrected export/normalization stage and preserve raw HighFunction output when C rendering fails.
2. Recover `updateMove`, `updateJump`, `update`, and the three collision/landing routines as a connected call/state graph.
3. Resolve class-field offsets against the exact 2.2081 ARM64 `PlayerObject` layout before assigning semantics to structure offsets.
4. Port the update time domains, buffered input, ground/slope state, gravity transitions, ring/pad/boost behavior and all vehicle modes into isolated deterministic tests.
5. Integrate only after parity tests; keep gameplay simulation authoritative on the main thread until ordering and determinism are proven. Parallelize independent level preprocessing and rendering preparation, not shared player/collision state.
6. Motion vectors must come from previous/current object transforms; depth is a documented synthetic layer/Z value unless the game has real 3D geometry. Do not describe node-center estimates as per-pixel motion/depth.

## Current scope

This is a verified native research map, not a completed playable port. The existing Axmol scene renderer and the approximate `PlayerMotionKernel` remain incomplete until the above gameplay systems are implemented and tested.
