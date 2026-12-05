# GD 2.2081 direct-port batch 05 — OBB projection axes

Source APK SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`

Exact body: `OBB2D::computeAxes()`, ELF VA `0x0058d340`, size 268 bytes, from exact-range artifact `15920117930`.

## Verified operations

- Axis 0 = corner[1] - corner[0]; axis 1 = corner[3] - corner[0].
- Each edge is scaled by reciprocal squared length, not reciprocal length.
- Squared length uses the original float multiply plus AArch64 single-precision FMA.
- Projection base is the single-precision FMA dot product of the first corner and axis, converted to double.
- The loop increments its axis pointer before storing the double. Therefore projection bases land at OBB offsets +416 and +424.

Falkana port: `Core/Gd22ObbProjection.h`. Tests cover axis construction, projection bases, and degenerate zero-length edges. This is only the exact axis/projection subroutine. Corner generation/order, `overlaps1Way`, the reverse-direction SAT pass, collision filters, and live engine integration remain unported.

## Added overlap stage

The port now includes `gd22ObbOverlapsOneWay()` and the bidirectional wrapper `gd22ObbOverlaps()`. The one-way test projects all four raw corners of the other OBB onto the receiver's two cached axes, compares against each receiver interval `[projectionBase, projectionBase + 1.0]`, and treats touching edges as overlap. The wrapper preserves the original two-direction requirement.

Tests cover overlapping rectangles, separated rectangles, and exact edge-touching. This remains a finite-coordinate scalar port; NaN/unordered condition-code parity, corner construction/order, and original caller filtering/order remain open.

## Added exact OBB2D::orderCorners subroutine

The exact body at ELF `0x0058d44c` (548 bytes) has now been translated into `gd22ObbOrderCorners()`. It preserves the original two-pass selection of the two highest-Y and two lowest-Y corners, the X tie-breaks, and clockwise output order: top-left, top-right, bottom-right, bottom-left.

Important precondition: the input must be the four points produced by `calculateWithCenter` in their original winding (bottom-left, bottom-right, top-right, top-left for zero rotation). The function is not a generic sorter for arbitrarily permuted points. Tests use this source winding and equal-height pairs. NaN/unordered condition-code equivalence is still not claimed.

## Integrated OBB geometry sequence

`gd22ObbBuildGeometry(center,width,height,angle)` now composes the exact scalar stages in original order: `calculateWithCenter` corner construction, `computeAxes` projection cache, and `orderCorners` output. It retains both raw and ordered corners because the original routines access both layouts. This is still a standalone math port: `OBB2D::create/init`, `GameObject::updateOrientedBox`, dirty-state handling, and collision caller filters are not integrated.

## Added OBB2D::getBoundingRect

The exact body at ELF `0x58dc94` (256 bytes) is now represented by `gd22ObbGetBoundingRect()`. It scans the four raw corners and preserves the original zero-initialized extrema and zero-sentinel minimum updates rather than replacing them with generic min/max. A negative-coordinate regression test confirms the original zero top/right bound behavior. NaN condition-code parity is still excluded.
