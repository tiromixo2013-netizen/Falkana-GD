# Geometry Dash 2.2081 Android ARM64 — collidedWithSlopeInternal evidence

Evidence source: disassembly of the verified Android ARM64 `libcocos2dcpp.so`,
function `PlayerObject::collidedWithSlopeInternal(float, GameObject*, bool)`,
ELF VA `0x006374a8`, size `0x10ec`. This is an instruction-level inventory,
not a guessed C++ reconstruction. The extraction artifact does not provide a
validated source-level reconstruction of this function.

## ABI and entry conditions

- AArch64 entry arguments are consumed as `x0=this`, `s0=float`,
  `x1=GameObject*`, and `w2=bool`; the boolean is normalized with `uxtb`.
- A false normalized boolean branches to the common return path at
  `0x637bd4`. Do not assume this is the only early exit.
- The function obtains collision rectangles for the player and GameObject
  through each object's vtable byte offset `+0x520` (instruction offset
  `0x637508` / `0x63751c`) and constructs local `CCRect` copies.
- It reads multiple PlayerObject state bytes and numeric fields before making
  slope-specific decisions. Those fields are not a stable public ABI.

## Confirmed slope-specific operations

The disassembly contains direct calls to these native methods:

- `GameObject::slopeFloorTop()` at `0x6479d0`.
- `GameObject::getLastPosition()` at `0x64ac60` (called more than once).
- `GameObject::getSlopeAngle()` at `0x645eb4`.
- `GameObject::slopeYPos(float)` at `0x6479f4`.
- `PlayerObject::flipMod()` at `0x623f90`.
- `PlayerObject::setYVelocity(double, int)` at `0x622ad0`.
- `PlayerObject::updateCollide(PlayerCollisionDirection, GameObject*)`
  at `0x624310`.

The body also:
- Computes a movement delta from the slope's current and last positions.
- Uses the slope angle with `cosf` and performs rectangle intersection
  checks against player/slope geometry.
- Evaluates slope surface height through `slopeYPos(float)`.
- Updates several PlayerObject state fields, including stored slope/object
  references and numeric/byte state around offsets `+0x660` through
  `+0x688`, `+0x918) through `+0x928`, and `+0x988) through
  `+0x99c` (offsets are byte offsets from the PlayerObject base).
- Calls `flipMod()` and later may set vertical velocity and invoke
  `updateCollide(...)`; these operations are conditional, not unconditional.

## Important boundary

- This is the internal routine, not the public
  `PlayerObject::collidedWithSlope` entry invoked by
  `GJBaseGameLayer::collisionCheckObjects`.
- The public wrapper's exact argument preparation and surrounding state
  contract must be recovered before this routine is called directly from
  Falkana.
- Do not translate raw offsets into named C++ members without independent
  layout evidence.
- Do not guess the meaning/signature of virtual calls merely from their
  vtable byte offsets.
- This document does not implement slope collision, prove parity, or authorize
  replacing the existing collision pipeline.

## Porting requirements

A safe port needs the public wrapper and its full call chain, exact
PlayerObject/GameObject layouts, all helper semantics, and tests for both slope
orientations, floor/ceiling modes, moving slopes, flip/gravity states, and
collision-direction side effects. Preserve the original object iteration order
and refresh player bounds at the same points as the native outer collision pass.
