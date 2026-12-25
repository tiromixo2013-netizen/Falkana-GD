# TPS Bypass and Fixed-Tick Scheduling

## Evidence from device testing

The reported Samsung Galaxy A05 test changed TPS Bypass from 240 to 60 and observed FPS rise from about 5 to about 65. This is strong evidence that the higher setting increases per-frame simulation/update work on that test case. It is not yet proof that every game subsystem performs exactly 240 complete physics steps per rendered frame.

## Safe implementation boundary

- Keep the recovered `GameLayerSubstepPlanner` and `GameLayerFrameStep` as the legacy path until their relationship to the original TPS Bypass control is confirmed from callsites and runtime traces.
- The new `SimulationTickScheduler` is an opt-in fixed-tick utility. The host must explicitly route elapsed wall time through it.
- Rendering cadence is independent: render once when a frame is available, and execute zero or more fixed simulation ticks as scheduled.
- Each simulation tick must preserve the recovered order of player updates, collision response, state objects, and trigger dispatch.
- Never multiply movement, gravity, or trigger deltas by both the tick duration and an existing bypass multiplier. Establish one authoritative delta source first.

## Overload policy

The scheduler uses a bounded accumulator and a configurable maximum catch-up count. Excessive backlog is reported as dropped time instead of causing an unbounded spiral of death. This is a stability policy for experimentation, not a claim of original Geometry Dash behavior. For gameplay correctness, dropped simulation time must be monitored and the policy revisited if it occurs during normal play.

## Experiment matrix

Compare TPS targets 60, 120, 180, and 240 on the same level/device/build. Record:
- rendered FPS and frame-time percentiles;
- simulation tick count per rendered frame;
- average and p95 simulation time per tick;
- dropped/backlogged simulation time;
- player position/velocity and collision/trigger event traces;
- CPU/GPU utilization, memory, and thermal state.

A 60-TPS result is accepted only if gameplay speed, jump arcs, collision outcomes, and trigger timing remain equivalent for the tested level. Do not infer 60-TPS equivalence from FPS alone.

## Current scope

This change adds a tested scheduler primitive only. It does not yet modify the live Android TPS Bypass control or wire the scheduler into the original game loop. Device testing is still required.


## QOLMod source audit (2026-12-25)

The public QOLMod implementation was inspected directly:

- `src/Hacks/TPSBypass.cpp` parses the configured TPS as a float (default 240), then patches the `PhysicsBypass` site with the reciprocal `1.0f / tps` on Windows or `1.0 / tps` as a double on non-Windows platforms.
- `src/Utils/OffsetManager.cpp` labels that site explicitly as being inside `GJBaseGameLayer::getModifiedDelta`. For Android 64-bit GD 2.2074 it supplies VA `0x9473c0 - 0x100000` (ELF-relative `0x8473c0`). This is a version-specific patch location, not a valid 2.2081 offset.
- The implementation therefore changes a time/delta constant consumed by `getModifiedDelta`; the source does not show a separate render-FPS limiter or a loop that simply skips three of every four rendered frames. It is more accurate to describe the control as changing the physics/update delta than as directly setting display FPS.
- QOLMod's current `mod.json` identifies GD 2.2074. Its patch address and binary patch must not be copied into Falkana's GD 2.2081 runtime without re-deriving and validating the corresponding 2.2081 instruction/data location and call behavior.
- QOLMod's Frame Stepper calls `GJBaseGameLayer::update(1.0f / configuredTPS)` for an explicit single step. This is separate from the normal TPS patch path and is useful corroboration of the reciprocal-delta convention, not proof that the two paths have identical scheduling behavior.

### Consequence for Falkana

The user's A05 observation (TPS 240 -> 60, rendered FPS about 5 -> 65) is consistent with a much larger physics delta reducing update work per wall-clock second. It does **not** prove that the engine is skipping rendered frames, nor that every subsystem executes exactly one update per tick. The fixed-tick scheduler remains an experiment utility; do not wire it into the live loop until the 2.2081 `getModifiedDelta` dataflow, substep calculation, and all delta consumers are traced.

### Required 2.2081 verification

1. Locate the 2.2081 Android64 `GJBaseGameLayer::getModifiedDelta` function and identify the exact constant load/use corresponding to the 2.2074 QOLMod patch site.
2. Trace the returned delta into `GameLayerSubstepPlanner` inputs and establish whether the changed value affects substep count, per-step delta, or both.
3. Instrument one render frame with counters for `getModifiedDelta` calls, substep count, actual `GJBaseGameLayer::update` calls, and accumulated simulated time.
4. Compare 60/120/240 settings for equal wall-clock duration and verify player displacement, jump arc, collision ordering, and trigger timing before accepting any implementation.

## Exact GD 2.2081 target located

The committed ARM64 function inventory identifies:

- `GJBaseGameLayer::getModifiedDelta`
- Ghidra address: `0x00966168`
- ELF virtual address: `0x00866168` (Ghidra address minus the established `0x100000` image base)
- Body size: 172 bytes / 43 ARM64 instructions
- Direct this-relative accesses: 6

A targeted Ghidra exporter was added at `tools/ghidra/ExportTargetedTimingFunction.java`. It emits three separate evidence files: decompiled C, raw ARM64 instructions, and caller/callee references. The reverse-engineering workflow now runs this exporter only for `libcocos2dcpp.so`, and defaults to inventory-only rather than decompiling every function; full-library decompilation remains an explicit manual option.

Important: the address above is the 2.2081 function entry, not yet the exact QOLMod patch site. The next result must inspect the function body and identify the load/use of the modified-delta constant before any runtime patch is proposed.
