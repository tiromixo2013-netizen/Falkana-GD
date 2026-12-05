# GD 2.2081 direct-port batch 03 — PlayerObject countdown scalar subset

## Source evidence

Existing extraction report: `research/GD-2.2081-playerobject-state-countdown-fields.md`.

Original functions:
- `PlayerObject::updateStateVariables()` at ELF VA `0x00632184`
- `PlayerObject::resetStateVariables()` at ELF VA `0x00632270`

The original update routine reads each listed 32-bit field, subtracts exactly one, and stores it back. The reset routine writes zero to all ten fields.

| PlayerObject byte offset | Width | Update operation | Reset |
|---:|---:|---|---|
| 2884 | 32-bit | subtract one | zero |
| 2888 | 32-bit | subtract one | zero |
| 2896 | 32-bit | subtract one | zero |
| 2892 | 32-bit | subtract one | zero |
| 2732 | 32-bit | subtract one | zero |
| 2740 | 32-bit | subtract one | zero |
| 2744 | 32-bit | subtract one | zero |
| 2748 | 32-bit | subtract one | zero |
| 2752 | 32-bit | subtract one | zero |
| 2904 | 32-bit | subtract one | zero |

## Falkana implementation

`Core/Gd22CountdownState.h` ports only the scalar decrement and reset subset. It uses unsigned 32-bit values so decrementing zero produces the exact modulo-`2^32` bit pattern from a 32-bit subtract/store. No zero clamp is added.

## Test coverage

`Core/tests/gd22_countdown_state_tests.cpp` covers normal decrement, zero underflow behavior, and reset-to-zero.

## Boundary

The complete original update/reset routines also traverse and clear a tree-like container at offsets 2936/2944/2952. That ownership and cleanup logic is not ported by this scalar helper. Do not call this a complete `updateStateVariables` or `resetStateVariables` implementation, and do not assign gameplay names to these offsets yet.
