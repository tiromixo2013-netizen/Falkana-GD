# Collision motion setup — batch 05

Date: 2026-12-26  
Function: `PlayerObject::collidedWithObjectInternal(float, GameObject*, CCRect, bool)`  
Ghidra VA: `0x0072EA78`; ELF VA: `0x0062EA78`.

This batch isolates the deterministic setup logic at the start of the 6,728-byte collision routine. It does not claim to port the later contact-resolution state machine.

## 1. Vertical tolerance selection

The ARM64 decompilation establishes this ordered calculation:

1. Base tolerance is 10.0 when any of these is true: platformer flag `+0xB40` is false, `+0x989` is true, or `+0x988` is true.
2. Otherwise base tolerance is 5.0.
3. If signed counter `+0xAC0 > 0`, replace the base with 15.0.
4. Multiply by `flipMod()`.
5. If `isFlying()` and not platformer mode, replace the signed tolerance with `flipMod() * 6.0`.
6. If `+0x989` is true, add `flipMod() * double(+0x670)`.

The order matters: the flying override happens after the 5/10/15 selection, while the +0x670 term is added after the flying override.

The new `PlayerCollisionMotion::verticalTolerance` ports this formula with explicitly named inputs for the observed flags and values. It does not invent names for +0x988/+0x989 or +0x670.

## 2. Moving object previous-position adjustment

When a non-null object is passed and frame delta is positive, the original obtains:
- object previous position through `GameObject::getLastPosition()`;
- object current position through virtual slot `+0x540`;
- object scale-position delta through `GameObject::getScalePosDelta()`;
- the player's current coordinate through virtual slot `+0xC0`.

The orientation byte `PlayerObject +0x99B` selects the coordinate axis:
- false: use Y (vertical);
- true: use X (horizontal).

For the selected axis, let object previous coordinate be P, current coordinate C, player coordinate U, and scale-position delta S. The original adjusts P as follows:
- if `C <= U`, adjusted previous = `P - S`;
- otherwise adjusted previous = `P + S`.

When C differs from the adjusted previous coordinate, relative object velocity is `(C - adjustedPrevious) / dt`. The later branch uses gravity direction and mode flags to decide how that relative motion changes contact handling; this helper intentionally stops before that state machine.

The new `PlayerCollisionMotion::movingObjectAxisMotion` implements this exact prefix, including the axis choice, conditional scale-delta sign, and dt guard.

## 3. Code and regression coverage

Added:
- `include/falkana/gameplay/player_collision_motion.hpp`
- `src/gameplay/player_collision_motion.cpp`
- `tests/gameplay/player_collision_motion_tests.cpp`

Tests cover base tolerances 5/10/15, flying override, +0x670 addition, both scale-delta directions, stationary objects, and zero-delta velocity suppression. CMake includes the module and test target.

## 4. What remains in collidedWithObjectInternal

Still not ported as a complete source-equivalent state machine:
- support-list traversal rooted at +0x6D8 and the exact two-rectangle slope probe;
- gravity/orientation-specific vertical landing and head-hit branches;
- hitGround vs hitGroundNoJump selection and velocity caps;
- special type 0x15 destruction rules;
- platformer horizontal side placement, dash cancellation and side counters;
- safe gravity flip, safe spider flip, death and trigger paths.

The next implementation must consume this motion setup as input, preserve the original branch order, and keep engine/game-layer side effects behind callbacks. No full collision parity is claimed.
