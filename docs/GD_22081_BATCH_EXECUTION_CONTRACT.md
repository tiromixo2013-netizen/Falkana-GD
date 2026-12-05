# GD 2.2081 -> Falkana batch execution contract

Snapshot: 2026-12-05
Branch: `falkana-core`
Purpose: run independent work packages without serially waiting for unrelated Android/Ghidra builds. This is a task contract and deadline budget, not a claim that the ports are already implemented.

## Execution policy

- Each work package gets the hard wall-clock budget below. On timeout, stop that package, preserve logs/artifacts, mark it BLOCKED, and continue only packages whose inputs are available.
- Do not wait for APK packaging or Ghidra decompilation before doing source-level work.
- Do not merge speculative behavior into the production runtime.
- Every package must end with: source diff, focused tests, test output, evidence links, and a status of DONE / BLOCKED / NEEDS DEVICE.
- A timeout is not permission to approximate original gameplay behavior.
- Keep `libcocos2dcpp.so` in the APK until gameplay parity is demonstrated.

## Work packages and hard limits

**Short-window rule:** each item gets only 30 seconds, 60 seconds, or 90 seconds of active execution before a checkpoint. These are rapid-attempt/checkpoint limits, not a promise that a multi-hour port can be completed in 90 seconds. At the checkpoint, save any verified change and evidence; if unfinished, mark it PARTIAL/BLOCKED and move to the next independent item. Never fake completion or replace exact game behavior with guesses.

| ID | Work package | Timebox | Checkpoint / acceptance |
|---|---|---:|---|
| A | Trace OBB cached-field +424 and writers/initializers | 90 sec | Return exact writer/read evidence, or state precisely what artifact/symbol is missing |
| B | Implement isolated `Gd22OBB2D` layout/arithmetic | 90 sec | Only implement fields proven by A; otherwise create a safe skeleton with unresolved fields explicitly blocked |
| C | Wire OBB candidates into spatial-index adapter | 60 sec | Add gated adapter and deterministic-order test; do not change live collision path |
| D | Audit `collisionCheckObjects` / `checkCollisions` dispatch and filters | 90 sec | Produce verified dispatch map for the next batch; no speculative collision implementation |
| E | Audit/port player movement, jump, gravity | 90 sec | Port only small isolated instructions/functions with exact field/precision evidence; otherwise mark partial |
| F | Audit/port rings, portals, touch/spawn triggers | 90 sec | Preserve known ordering and side effects; unresolved targets stay blocked |
| G | Connect simulation phases to real adapters | 90 sec | Connect only callbacks whose implementations exist; never install no-op placeholders |
| H | Integrate runtime with level/player lifecycle | 60 sec | Wire only implemented adapters; keep incomplete gameplay path gated |
| I | Parity/build checkpoint | 30 sec | Inspect available CI evidence and report pass/fail; do not wait for unrelated jobs |

## Rapid checkpoint procedure

1. Start the highest-priority independent item.
2. Work for its 30/60/90-second timebox.
3. Commit or save only a coherent, reviewable change.
4. Record exact evidence, errors, and remaining subtask in the ledger.
5. Continue to the next independent item; revisit blocked dependencies after new evidence arrives.

## Known hard blockers at start

1. OBB cache interpretation is unresolved: `computeAxes()` writes doubles at receiver offsets +408/+416, while `overlaps1Way()` reads +416/+424. Trace every constructor/writer before coding the cache layout.
2. The 15 phase callbacks are not connected to RobTop gameplay routines. Do not install no-op callbacks to satisfy `hasSimulationCallbacks()`.
3. `PlayerMotionKernel`, `CollisionPass`, and `TriggerDispatcher` are helpers, not exact parity implementations.
4. Original game logic is embedded in `libcocos2dcpp.so`; removing it before parity is unsafe.

## Existing asynchronous CI (do not block source work on these)

- Physics/Ghidra run: https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/47490782832
- Android Vulkan APK run: https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/47490782799

## Reporting rule

Only escalate a package immediately if it hits a hard error, exceeds its hard limit, or discovers a dependency that invalidates downstream work. Otherwise record its output in the migration ledger and continue with independent work. No completion claim is valid without source changes and passing evidence.

## First batch error and recovery (2026-12-05)

- Physics export run `47490782832` failed in the Ghidra script, not in APK extraction: the script passed `FunctionDefinitionDataType` where Ghidra's `Function.updateFunction` expects a return `Variable` and parameter `Variable[]`.
- Replaced those four signature updates with `ReturnParameterImpl` and `ParameterImpl` instances in commit `246b9673cede87ec7609e10105fd89c08d1e47eeadccadd939cb3deadb5b058f`.
- Automatic retry runs queued from that commit: physics `47491502664`; Android `47491502647`. They are asynchronous; source work does not wait on them.


## Job-level retry behavior (2026-12-05)

- Native research is now split into `prepare-native` and `decompile-physics` jobs. The first job publishes the verified ARM64 inputs as `gd2081-native-analysis-inputs`; the second consumes that artifact. A Ghidra/API/decompiler failure therefore does not repeat APK download, SHA-256 verification, ELF extraction, or OBB symbol export.
- The Android Vulkan build remains a separate workflow from native research and Core tests. A failure in one workflow must not restart the other workflows.
- Retry policy: inspect the failed job and its logs, patch the exact cause, then re-run only that job. If an upstream job had failed and downstream jobs were skipped, rerun the downstream job after the upstream artifact has been produced; do not restart successful independent workflows.
- Keep intermediate artifacts short-lived and named by stage. Final APK and research artifacts remain separate outputs.
- Current runs: native split workflow `47491810374` (`prepare-native` succeeded; `decompile-physics` is running), Android Vulkan `47491810321` (configure/build preparation in progress).
