# Batch 10 — Physics port

Status: isolated workstream created from verified staging head. This branch is not a complete physics replacement.

## Scope
- Continue from verified scalar ports for falling predicates, slope velocity, velocity quantization, jump-variable snapshots, and countdown fields.
- Audit `PlayerObject::updateJump`, `updateMove`, and `flipGravity` from exact ARM64 instruction ranges.
- Port independent scalar helpers first; preserve AArch64 float/double conversion and rounding behavior.
- Do not substitute approximate movement or gravity formulas for unported bodies.

## Exit gate
Each helper has source address/size, field offsets, edge-case tests, and a recorded parity boundary. Player update hookup stays gated until the full state transition is covered.
