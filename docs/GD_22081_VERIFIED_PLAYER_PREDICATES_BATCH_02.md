# Geometry Dash 2.2081 — Verified Player Predicate Batch 02

## Source evidence

Original APK SHA-256:
`51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`

Research artifact:
- Workflow run: `47455357276`
- Artifact: `15903164866`
- Artifact SHA-256: `9eb4683fe304f5a6c2a5975d50c173ca763ddb3077ce10d88e4bf6402ad1bd56`
- Source file: `physics-candidates.c.priority.c`

The artifact contains Ghidra C output where normalization succeeded and ARM64 instruction fallback for functions whose C output could not be normalized. This batch only ports the isolated scalar predicate behavior described below; it does not claim to port full movement routines.

## Exact falling helper

`PlayerObject::playerIsFalling(float)` helper:
- Ghidra VA: `0x007252d0`
- ELF VA: `0x006252d0`
- Reads gravity direction byte at `PlayerObject + 0x997`.
- Normal gravity: converts the float threshold to double and returns `yVelocity < threshold`.
- Flipped gravity: negates the float threshold and returns `yVelocity > -threshold`.

The direction comparisons are intentionally asymmetric. Do not replace them with a shared absolute-value comparison.

## Exact playerIsFallingBugged branch tree

`PlayerObject::playerIsFallingBugged()`:
- Ghidra VA: `0x00725304`
- ELF VA: `0x00625304`
- Reads gravity double at `+0x7a8), Y velocity double at `+0x978), upside-down byte at `+0xa69), gravity-flipped byte at `+0x997`.
- If any of `+0x99b`, `+0xb40`, `+0x99c`, or `+0x549` is set, it computes `float(gravity + gravity)` and delegates to the helper above.
- Otherwise, normal gravity converts gravity to float, negates that float if upside-down, doubles it in float precision, converts the result to double, and returns `yVelocity < threshold`.
- Otherwise, flipped gravity doubles the original gravity in double precision (the upside-down-adjusted float is not used) and returns `yVelocity > threshold`.

The Falkana typed port is `Gd22OriginalPredicates::playerIsFallingBugged`, exposed through `Gd22VerifiedPhysics`. Tests cover both normal/flipped branches, upside-down behavior, and fallback routing.

## Additional isolated behavior already compiled into Core

- `flipMod`: `PlayerObject + 0x997`, returns +1 normal / -1 flipped.
- `setYVelocity`: ELF VA `0x00622ad0`; truncation toward zero plus AArch64 FRINTA fractional quantization at 1000 units.
- `addToYVelocity`: ELF VA `0x00622b10`; adds to stored velocity and tail-branches to setYVelocity.
- `getModifiedSlopeYVel`: ELF VA `0x00623198`; threshold approximately 0.1 and minimum multiplier approximately 0.4, preserving float/double operations.
- `isSafeFlip`: existing isolated predicate port.
- `isFlying`: ELF VA `0x006253bc`; returns the OR of PlayerObject bytes `+0x991`, `+0x992`, `+0x994`, and `+0x99c`.
- `Gd22StepPlan`: timing subdivision helper.

## Not yet portable as isolated formulas

The following functions are present in the research artifact as ARM64 disassembly, but Ghidra C normalization failed due to type-size conflicts:
- `ringJump`: ELF VA `0x0063bc08`
- `updateJump`: ELF VA `0x00634c40`
- `flipGravity`: ELF VA `0x0062e7d8`
- `updateMove`: ELF VA `0x0062b290`

They access many PlayerObject fields, globals, virtual methods, Cocos nodes, and layer state. They must be ported against typed Falkana state plus an explicit behavior adapter. Their disassembly is evidence, not a drop-in C++ implementation. No approximate substitute is authorized.

## Integration boundary

The verified predicates compile into `falkana_core` through `Gd22VerifiedPhysics.cpp`. This does not yet connect them to a live PlayerObject equivalent or the 15-phase gameplay callback table. The original Cocos library must remain in the APK until movement, collision, triggers, and scene lifecycle parity are implemented and tested.
