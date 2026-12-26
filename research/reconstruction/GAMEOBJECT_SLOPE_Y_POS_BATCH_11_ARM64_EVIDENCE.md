# GameObject slope geometry — Batch 11

## Exact Android 2.2081 evidence

Ghidra run 48 analyzed the original APK's ARM64 `libcocos2dcpp.so` (SHA-256
`dda3752ab3a912fd2293561e157ecc98eca799056abd9223a331c1c514175df7`).

Function inventory and decompilation:
- `GameObject::slopeWallLeft()`: Ghidra entry `0x007479B0`, success.
- `GameObject::slopeFloorTop()`: Ghidra entry `0x007479D0`, success.
- `GameObject::slopeYPos(float)`: Ghidra entry `0x007479F4`, success, 312 bytes.
- `GameObject::slopeYPos(CCRect)`: Ghidra entry `0x00747B2C`, success.
- `GameObject::slopeYPos(GameObject*)`: Ghidra entry `0x00747B8C`, success.

The importer uses a +0x100000 Ghidra mapping bias. Therefore the principal
function's ELF virtual address is `0x006479F4`.

## Recovered formulas

- `slopeWallLeft`: unsigned `(slopeType - 2) < 3 || slopeType == 6`.
- `slopeFloorTop`: unsigned `(slopeType - 5) < 2 || (slopeType & 0xFFFFFFFD) == 1`.
- The main slope routine gets the object's rectangle through vtable slot +0x520
  and obtains the slope offset through `getBoxOffset()`.
- It performs the slope ratio as a **float division** (`boxOffset.y / boxOffset.x`),
  then promotes that float to double. This precision order is retained.
- The branch at byte +0x428 chooses which rectangle edge is the reference edge.
  The calculations use ARM64 `FMSUB` / `FMADD`; the C++ port uses `std::fma`
  to preserve fused rounding.
- When byte +0x430 is set, it calls `slopeFloorTop()` and applies a 4-unit
  correction: subtract 4 when true, add 4 when false.
- The `CCRect` overload selects minX when the raw +0x428 orientation flag
  differs from the floorTop predicate; otherwise it selects maxX.

## C++ port

Added `GameObjectSlopePort` in `game_object_slope.hpp/.cpp` with:
- both exact unsigned slope-type predicates;
- `slopeYPos` using the recovered rectangle, box offset, raw orientation flag,
  floor-top flag, float division, double fused arithmetic and optional 4-unit
  correction;
- the `CCRect` edge-selection overload.

Tests cover slope-type classification, both orientation branches, points on
and beyond both rectangle edges, the floor-top correction, and edge selection.

## Deliberate boundary

This is a pure geometry port, not a complete GameObject/Axmol object wrapper.
The raw fields +0x428 and +0x430 remain explicit booleans until their complete
semantic names and Android class layout are confirmed. The engine-facing
`getBoxOffset` and vtable +0x520 rectangle retrieval remain adapter inputs.
The port does not claim full collision parity or device validation.
