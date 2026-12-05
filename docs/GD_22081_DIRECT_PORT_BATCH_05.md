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
