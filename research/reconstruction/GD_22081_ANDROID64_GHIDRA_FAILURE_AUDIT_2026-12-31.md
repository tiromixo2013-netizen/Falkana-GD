# GD 2.2081 Android64 Ghidra Decompilation Failure Audit

Source: workflow run `52165604551`, artifact `17999572479`, file `Ghidra-Decompilation/libcocos2dcpp/functions.csv`.

## Verified totals
- `libcocos2dcpp.so` function inventory: **26,581** entries.
- Decompilation success: **26,428**.
- Decompilation failed: **153**.
- `libfmod` inventory: **6,249**, all successful.

The earlier figure of 16 was not the total failure count for this Android artifact. The 153 entries are decompiler failures, not missing machine code. Each row retains its entry address, namespace, function name/signature, and body size.

## Gameplay-critical failures

There are **25** failed functions in `PlayerObject`, `PlayLayer`, and `GJBaseGameLayer`. These are the first manual-recovery targets because they cover movement, jumps, mode changes, visibility, portals, dual mode, and end effects.

| ELF VA | Class | Function | Body bytes |
|---|---|---|---:|
| `0x006cc088` | `PlayLayer` | `playEndAnimationToPos` | 896 |
| `0x006cdad8` | `PlayLayer` | `applyEnterEffect` | 1324 |
| `0x006ce0a0` | `PlayLayer` | `updateVisibility` | 3664 |
| `0x00726d9c` | `PlayerObject` | `playSpiderDashEffect` | 1468 |
| `0x00728db0` | `PlayerObject` | `playingEndEffect` | 216 |
| `0x007293d4` | `PlayerObject` | `boostPlayer` | 420 |
| `0x0072a718` | `PlayerObject` | `startDashing` | 1600 |
| `0x0072b290` | `PlayerObject` | `updateMove` | 5224 |
| `0x0072dcc4` | `PlayerObject` | `togglePlayerScale` | 884 |
| `0x0072e7d8` | `PlayerObject` | `flipGravity` | 520 |
| `0x00730828` | `PlayerObject` | `toggleSwingMode` | 568 |
| `0x00730bb4` | `PlayerObject` | `toggleSpiderMode` | 840 |
| `0x00730f50` | `PlayerObject` | `toggleFlyMode` | 696 |
| `0x00731214` | `PlayerObject` | `toggleBirdMode` | 648 |
| `0x007314a8` | `PlayerObject` | `toggleDartMode` | 644 |
| `0x0073173c` | `PlayerObject` | `toggleRollMode` | 340 |
| `0x00731898` | `PlayerObject` | `toggleRobotMode` | 928 |
| `0x00734c40` | `PlayerObject` | `updateJump` | 4224 |
| `0x00735d68` | `PlayerObject` | `spiderTestJumpY` | 2756 |
| `0x00736864` | `PlayerObject` | `spiderTestJumpX` | 2756 |
| `0x0073bc08` | `PlayerObject` | `ringJump` | 2924 |
| `0x0097d4ac` | `GJBaseGameLayer` | `toggleFlipped` | 400 |
| `0x0097fc88` | `GJBaseGameLayer` | `animateInDualGroundNew` | 508 |
| `0x00989b64` | `GJBaseGameLayer` | `teleportPlayer` | 1524 |
| `0x0098a348` | `GJBaseGameLayer` | `toggleDualMode` | 648 |

## Recovery approach
- Preserve the original ELF VA and signature from this inventory.
- Disassemble each function from the original ARM64 ELF; do not infer behavior from its name alone.
- Use the matching HPP declaration and field layout to label arguments and object offsets.
- Reconstruct C++ in small, testable units; distinguish verified semantics from unresolved register/field meanings.
- Cross-check Windows implementation where the corresponding function exists, while treating Android64 as the target ABI.

## Scope warning
This is a Ghidra decompiler-status inventory, not a claim that all 153 functions are gameplay logic. Many failures belong to editor setup popups and UI construction. The full machine-code bodies remain in the original shared library; a failed decompile means Ghidra did not emit C for that entry.
