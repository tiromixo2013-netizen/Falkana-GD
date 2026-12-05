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

| ID | Work package | Hard limit | Completion gate | Dependency |
|---|---|---:|---|---|
| A | Trace OBB cached-field +424 and all writers/initializers | 45 min | exact receiver-relative write/read map, or BLOCKED with missing writer evidence | OBB exact artifact |
| B | Implement isolated `Gd22OBB2D` data layout and arithmetic | 120 min | layout assertions + tests for corner order, axes, NaN/touching edges; only after A resolves layout | A |
| C | Wire OBB candidate generation into spatial-index adapter without changing live collision behavior | 90 min | deterministic candidate order tests; feature remains gated | B |
| D | Reconstruct `collisionCheckObjects` / `checkCollisions` dispatch and filters | 180 min | per-dispatch table + regression fixtures; unresolved virtual targets explicitly blocked | exact caller disassembly |
| E | Port player movement / jump / gravity routines | 240 min | field map, float-precision notes, differential vectors from original disassembly; no approximate fallback | player function artifacts |
| F | Port ring, portal, touch-trigger and spawn-trigger side effects | 180 min | event/state/order tests and exact action semantics | manager and object bodies |
| G | Connect 15 simulation phases to real game adapters | 180 min | all callbacks map to implemented routines; callback coverage report; no placeholder callbacks | D/E/F |
| H | Integrate runtime with level scene and player/object lifecycle | 120 min | gameplay scene runs real update path; no fake-success frame counters | G |
| I | Final parity and Android Vulkan validation | 120 min | device smoke tests, collision/jump/replay comparisons, installable APK | H |

Estimated serial budget: 18 h 15 min. Independent source extraction and documentation can run in parallel; dependent packages must not bypass their gates.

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
