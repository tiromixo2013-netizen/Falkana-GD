# GD 2.2081 direct-port batch 02 — jump-variable byte transfer

## Source evidence

Original function: `PlayerObject::updateJumpVariables()`  
ELF VA: `0x0062e528`  
ELF size: `36 bytes`

Exact instructions:

- `ldrb w2, [x0, #2397]`
- `ldrb w1, [x0, #2398]`
- `strb w2, [x0, #2401]`
- `strb w1, [x0, #2402]`
- zero byte offsets `2403`, `2404`, `2405`, and `2406`
- return

## Falkana implementation

`Core/Gd22JumpVariableSnapshot.h` ports only these byte reads/writes through an explicit typed view. The field labels remain numeric offsets; no semantic member names or complete PlayerObject layout are inferred.

## Tests

`Core/tests/gd22_jump_variable_snapshot_tests.cpp` checks exact copy behavior, zeroing, source preservation, and repeat-call determinism.

## Boundary

This does not implement `updateJump`, jump eligibility, player physics, or the full PlayerObject state. The adapter is not wired to a live RobTop-compatible player object.
