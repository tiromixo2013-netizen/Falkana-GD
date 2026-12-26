# Android64 Ghidra run 48 — gameplay priority triage

## Source artifact

- Workflow run: https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51981815514
- Artifact: `falkana-gd-apk-analysis-51981815514`
- Artifact ID: `17926064741`
- Original library: `libcocos2dcpp.so`, 19,077,352 bytes
- SHA-256: `dda3752ab3a912fd2293561e157ecc98eca799056abd9223a331c1c514175df7`
- Ghidra inventory: 26,587 functions; 26,433 decompiled successfully; 154 decompilation failures.
- Raw disassembly files: 28.

## Priority class coverage

| Class | Indexed functions | Decompiled | Failed |
|---|---:|---:|---:|
| PlayerObject | 229 | 211 | 18 |
| GJBaseGameLayer | 436 | 432 | 4 |
| GameObject | 258 | 258 | 0 |
| PlayLayer | 133 | 130 | 3 |
| GameManager | 161 | 160 | 1 |
| EffectGameObject | 34 | 34 | 0 |
| RingObject | 14 | 14 | 0 |
| **Total** | **1,265** | **1,239** | **26** |

No functions were indexed under the exact namespaces `EffectObject` or `MovingObject` in this inventory.

## Failed priority functions, ranked by body size

| Priority | Class | Method | Ghidra entry | Body bytes | Raw assembly |
|---:|---|---|---:|---:|---|
| 1 | GameManager | setupGameAnimations | 0x00AB3F54 | 32,780 | not exported |
| 2 | PlayerObject | updateMove | 0x0072B290 | 5,224 | yes |
| 3 | PlayerObject | updateJump | 0x00734C40 | 4,224 | yes |
| 4 | PlayLayer | updateVisibility | 0x006CE0A0 | 3,664 | yes |
| 5 | PlayerObject | ringJump | 0x0073BC08 | 2,924 | yes |
| 6 | PlayerObject | spiderTestJumpY | 0x00735D68 | 2,756 | yes |
| 7 | PlayerObject | spiderTestJumpX | 0x00736864 | 2,756 | yes |
| 8 | PlayerObject | startDashing | 0x0072A718 | 1,600 | yes |
| 9 | GJBaseGameLayer | teleportPlayer | 0x00989B64 | 1,524 | yes |
| 10 | PlayerObject | playSpiderDashEffect | 0x00726D9C | 1,468 | yes |
| 11 | PlayLayer | applyEnterEffect | 0x006CDAD8 | 1,324 | yes |
| 12 | PlayerObject | toggleRobotMode | 0x00731898 | 928 | yes |
| 13 | PlayLayer | playEndAnimationToPos | 0x006CC088 | 896 | yes |
| 14 | PlayerObject | togglePlayerScale | 0x0072DCC4 | 884 | yes |
| 15 | PlayerObject | toggleSpiderMode | 0x00730BB4 | 840 | yes |
| 16 | PlayerObject | toggleFlyMode | 0x00730F50 | 696 | yes |
| 17 | PlayerObject | toggleBirdMode | 0x00731214 | 648 | yes |
| 18 | GJBaseGameLayer | toggleDualMode | 0x0098A348 | 648 | yes |
| 19 | PlayerObject | toggleDartMode | 0x007314A8 | 644 | yes |
| 20 | PlayerObject | toggleSwingMode | 0x00730828 | 568 | yes |
| 21 | PlayerObject | flipGravity | 0x0072E7D8 | 520 | yes |
| 22 | GJBaseGameLayer | animateInDualGroundNew | 0x0097FC88 | 508 | not exported |
| 23 | PlayerObject | boostPlayer | 0x007293D4 | 420 | yes |
| 24 | GJBaseGameLayer | toggleFlipped | 0x0097D4AC | 400 | yes |
| 25 | PlayerObject | toggleRollMode | 0x0073173C | 340 | yes |
| 26 | PlayerObject | playingEndEffect | 0x00728DB0 | 216 | yes |

## Recovery strategy

1. **Keep the existing high-value typed work.** The fresh Ghidra output confirms successful bodies for `updatePlayerForce`, `updateStaticForce`, `updateStateVariables`, `resetStateVariables`, `GJBaseGameLayer::update`, `processMoveActionsStep`, `updateTimeWarp`, and the `GameObject::slopeYPos` overloads.
2. **Do not repeat decompilation that already succeeded.** Import the new run's successful C bodies and compare them with existing Falkana code.
3. **Recover the two core failed functions from instruction streams.** `updateMove` and `updateJump` have raw disassembly and prior detailed instruction-level notes; preserve their CFG and exact float/double operations.
4. **Use the remaining 22 failed priority methods as secondary queues.** Prefer PlayerObject transitions and GJBaseGameLayer teleport/dual-mode functions before presentation-only PlayLayer/GameManager routines.
5. **Do not infer a body from a Geode declaration.** Geode fixes the signature and class contract; ARM64 disassembly establishes the implementation and offsets.

The 26 failed priority functions total 69,400 bytes of machine code. This is the bounded priority queue, not the total amount of C/C++ source remaining in the project.


## Recovery work added from the successful Ghidra bodies

The following implementation batches have been added to the Falkana branch after run 48:

- **Batch 09 — PlayerObject state/force:** `updatePlayerForce`, `updateStaticForce`, `updateStateVariables`, and `resetStateVariables`; mapped against the exact ARM64 offsets and `std::map<int,bool>` clear.
- **Batch 10 — move-action gate:** corrected the changed-object quick-update condition to editor mode (+0x310C) and positive changed-object count (+0xF2C).
- **Batch 11 — GameObject slope geometry:** `slopeWallLeft`, `slopeFloorTop`, `slopeYPos(float)`, and the rectangle-edge overload; uses float division, ARM64 fused arithmetic, and signed CCRect geometry.
- **Batch 12 — GameObject rectangle:** `getObjectRect(float,float)` calculation, including absolute-vs-signed scale, per-axis multipliers, box offset, dimension swap, and signed CCRect output.
- **Batch 13 — time warp:** exact 0.1–2.0 clamp and the exact-1.0 apply callback.
- **Batch 14 — frame coordinator:** corrected dual-player internal-action ordering, secondary-player state copy, half-tick collision-block order, and post-collision branch gating from `GJBaseGameLayer::update`.

These are ports of successfully decompiled methods or corrections to already-existing coordinators. They do not reduce the 26 failed decompilation entries listed above; the main remaining blockers are still `PlayerObject::updateMove` and `updateJump`, followed by the transition and teleport routines.

## Validation status

- Standalone gameplay C++ core: **36/36 tests passed**, Clang-Tidy and build passed for the pre-Batch-14 commit.
- Android ARM64 gameplay core cross-build: passed for the pre-Batch-14 commit.
- Full Axmol/Vulkan `libfalkana.so` link gate: ABI and Axmol symbol verification passed for the pre-Batch-14 commit.
- The final Batch-14 coordinator revision is undergoing a fresh standalone and Android/Axmol CI run; its result must be checked before treating that revision as accepted.


## Run 49 refresh and targeted P-code recovery (2026-12-26)

The newer full Ghidra workflow completed successfully:

- Workflow run: https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51989457986
- Artifact: `falkana-gd-apk-analysis-51989457986` (artifact ID 17929583291)
- Original `libcocos2dcpp.so` SHA-256 remains `dda3752ab3a912fd2293561e157ecc98eca799056abd9223a331c1c514175df7` (19,077,352 bytes).
- Function inventory: 26,587 entries; 26,434 successful decompilations; 153 failures.
- Priority-class coverage is unchanged: PlayerObject 211/229; GJBaseGameLayer 432/436; GameObject 258/258; PlayLayer 130/133; GameManager 160/161; EffectGameObject 34/34; RingObject 14/14.
- The 26 priority failures remain the same bounded queue listed above; no priority-class failure count was reduced by the full run.

A separate targeted second-pass workflow also completed successfully:

- Workflow run: https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51990002252
- Artifact: `falkana-targeted-ghidra-recovery-51990002252` (artifact ID 17928772831).
- Eight functions were targeted: `updateMove`, `updateJump`, `ringJump`, `spiderTestJumpX`, `spiderTestJumpY`, `startDashing`, `teleportPlayer`, and `playSpiderDashEffect`.
- All eight produced normalized High P-code plus assembly, variable metadata, and xrefs. All eight report `FINAL_STATUS PCODE`; none produced C. Local-type reset count was zero for each.
- The two highest-value P-code exports are `updateMove` (667,995 bytes) and `updateJump` (483,078 bytes). Their individual reconstruction notes were updated with exact artifact evidence.

Interpretation: run 49 confirms the overall decompilation yield but does not remove the core PlayerObject failures. The targeted pass did produce complete intermediate control/data-flow evidence for the priority functions, but it did not convert them into C. Continue by translating verified basic blocks into typed C++ modules and regression tests; do not copy P-code mechanically or label these functions fully recovered.

## Android Axmol/Vulkan shared-library link gate

The latest full Android ARM64 link gate completed successfully:

- Workflow run: https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51989838201
- Artifact: `falkana-android-arm64-shared` (artifact ID 17927774037).
- Output: `libfalkana.so`, ABI `arm64-v8a`, API 26, NDK 27.2.12479018.
- Renderer: Vulkan only (`AX_RENDER_API=vk`); Axmol static engine commit `41d1979b406518176f86ac459470850dbef92e77`.
- The build info explicitly scopes this as JNI-load and Axmol-link proof, not a complete Geometry Dash replacement library or installable APK.

The standalone gameplay test result remains 36/36 passing on the prior gameplay-core run. The successful shared-library link validates integration/linkage of the current gameplay core with Axmol; it does not establish runtime parity or a finished GD 2.2081 replacement.
