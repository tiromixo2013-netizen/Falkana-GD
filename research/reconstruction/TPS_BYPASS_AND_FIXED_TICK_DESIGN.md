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
