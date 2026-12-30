# PlayerObject Movement Recovery — Targeted Ghidra Run 50

Date: 2026-12-30  
Source: Android64 `libcocos2dcpp.so`, Ghidra targeted-recovery artifact from Actions run `52820257561`.  
Commit analyzed: `8bcb46120d6035fc0a0d16f13a8890712b1694141c3b3cfe88b66544787d623e`.

## Artifact and execution

- Workflow: [Targeted Ghidra Gameplay Recovery run 50](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/52820257561)
- Artifact ID: `18270312944`
- Artifact SHA-256: `b044c5a498d4d426eb8ee2d36dcf6d697fb84ac85b77641cb6929f2eb00c8856`
- Artifact contains 1,221 files: 644 TXT, 314 CSV, 263 C.
- All 9 workflow steps completed successfully.

## Confirmed C decompilations

| Method | Entry | Body bytes | Result |
|---|---:|---:|---|
| `PlayerObject::updateTimeMod(float,bool)` | `0x0072e048` | 364 | C |
| `GJBaseGameLayer::updateTimeMod(float,bool,bool)` | `0x0095b220` | 120 | C |
| `PlayerObject::updateRotation(float,float)` | `0x00725a28` | 344 | C |
| `PlayerObject::updateRotation(float)` | `0x00725c20` | 412 | C |
| `PlayerObject::updateShipRotation(float)` | `0x00725660` | 908 | C |
| `PlayerObject::updateSlopeRotation(float)` | `0x00725b90` | 124 | C |

The two `updateTimeMod` entries are different class methods, not overloads of one PlayerObject method. The GJBaseGameLayer version forwards the speed change to the primary player and, when dual mode is active, the secondary player.

### Behavior confirmed from the Android C output

- PlayerObject time-mod stores the selected speed at `+0x9CC`, updates speed-dependent state fields at `+0x798`, `+0x7A0`, and `+0x7A8`, and coordinates speed particles, robot animation speed, ball rotation action, and ship streak settings.
- The one-argument rotation update dispatches to slope or ship rotation when applicable, handles grounded/robot/fall/rotation-lock branches, and applies the accumulated rotation-speed term.
- The two-argument rotation overload smooths toward a target through `Slerp2D`; its rate depends on player mode and speed.
- Ship rotation derives an angle from player movement deltas, with separate branches for bird/ship/swing/dart, reverse direction, platformer state, and slope handling.
- Slope rotation converts the stored slope angle to the closest rotation, applies platformer/steep-slope overrides, then calls the two-argument rotation overload.

These are source-derived control-flow observations; they are not yet a port or proof of runtime parity.

## updateMove and updateJump: preserved low-level recovery

Ghidra still could not produce C for the two largest routines, but the run successfully preserved their complete ARM64 disassembly, normalized p-code, xrefs, and variable inventories:

| Method | Entry | Body bytes | ARM64 instructions | Normalized p-code |
|---|---:|---:|---:|---:|
| `PlayerObject::updateMove(float)` | `0x0072b290` | 5,224 | 1,306 | 667,995 bytes / 7,938 lines |
| `PlayerObject::updateJump(float)` | `0x00734c40` | 4,224 | 1,056 | 483,078 bytes / 5,702 lines |

Both are marked `FINAL_STATUS PCODE` in `TARGETED_RECOVERY_SUMMARY.txt`. They must not be described as successful C decompilations. The normalized p-code and ARM64 are sufficient inputs for a structured manual reconstruction pass.

### Direct call targets retained for reconstruction

`updateMove` calls:
- `0x0072a2c4` doReversePlayer
- `0x00722d14` exitPlatformerAnimateJump
- `0x00671608` tweenToAnimation
- `0x006712e0` runAnimation
- `0x0072adf8` playDynamicSpiderRun
- `0x00723f90` flipMod
- `0x005d97a0` rand
- `0x00725a28` updateRotation(float,float)
- `0x007253e0` convertToClosestRotation
- `0x00726638` isInNormalMode
- plus the additional callees in the artifact's `0x0072b290_updateMove.xrefs.txt`.

`updateJump` calls:
- `0x0072537c` playerIsMovingUp
- `0x006ef480` sharedState
- `0x00726598` playBurstEffect
- `0x00725304` playerIsFallingBugged
- `0x00723f90` flipMod
- `0x005d97a0` rand
- `0x007253bc` isFlying
- `0x00726688` animatePlatformerJump
- `0x007252d0` playerIsFalling
- `0x007255f8` runRotateAction
- `0x00722ad0` setYVelocity
- `0x00723f78` gameEventTriggered
- `0x00726638` isInNormalMode
- plus the additional callees in the artifact's `0x00734c40_updateJump.xrefs.txt`.

The RNG call is present in both routines. Its call order and state effects must remain deterministic; do not parallelize these stateful paths independently.

## Next implementation sequence

1. Build a typed offset map for the fields touched by `updateMove`, `updateJump`, and the newly decompiled rotation/time-mod methods. Keep byte offsets and inferred semantic names separate until cross-validated.
2. Reconstruct `updateMove` and `updateJump` from the saved ARM64 + normalized p-code, basic block by basic block. Use the C output from run 50 for the rotation/time-mod callees.
3. Resolve high-impact callees and field aliases before implementing behavior. Compare with iArtie/GDP only as secondary behavioral references; the Android binary remains authoritative.
4. Implement Falkana-owned state and adapters without copying third-party source or importing Cocos-specific headers into the modular gameplay core.
5. Add deterministic trace tests for input arbitration, gravity/mode branches, RNG order, slope/ice/platformer movement, and rotation handoff. Then run native tests and Android ARM64 builds.

## Completion boundary

Run 50 materially improves the evidence set: the time-mod and rotation routines now have Android C output, while updateMove/updateJump retain complete low-level representations. No claim is made that the four core routines have been ported, integrated, or validated in-game.
