# GD 2.2081 GameObject Slope Geometry Helpers

Recovered from the same Android ARM64 ELF and build ID recorded in `GD22081_NATIVE_SLOPE_COLLISION_RECOVERY.md`.

## Classification helpers

### `GameObject::slopeWallLeft()` — `0x006479b0`

Reads the 32-bit value at `GameObject +0x42c`. Returns true when the value is in the inclusive range 2..4 or equals 6.

Equivalent predicate, preserving the observed unsigned range check:
```cpp
bool slopeWallLeftKind(uint32_t kind) {
    return (kind >= 2 && kind <= 4) || kind == 6;
}
```

### `GameObject::slopeFloorTop()` — `0x006479d0`

Reads the same `+0x42c` word. Returns true for values 1, 3, 5, or 6.

Equivalent predicate:
```cpp
bool slopeFloorTopKind(uint32_t kind) {
    return kind == 1 || kind == 3 || kind == 5 || kind == 6;
}
```

These are independent classifications; a kind may satisfy both (3 and 6).

## Slope angle

### `GameObject::getSlopeAngle()` — `0x00645eb4`

- Calls the object's `getObjectRect()` virtual at vtable byte offset `0x520`.
- Copies the rectangle and reads its height and width through `CCRect::getMaxY()` / `getMinY()` and corresponding horizontal values.
- Returns `atanf(rect.height / rect.width)`.

This is the angle magnitude derived from the rectangle aspect ratio. It does not inspect the slope orientation flags in this helper.

## Slope surface Y at an X coordinate

### `GameObject::slopeYPos(float x)` — `0x006479f4`

This routine obtains the object's rectangle through vtable slot `0x520`, then uses:

- `minX`, `maxX`, `minY`, `maxY` from that rectangle.
- `slope = rect.height / rect.width`.
- byte `GameObject +0x428` as the slope orientation selector.
- byte `GameObject +0x430` as a secondary surface-offset gate.
- `slopeFloorTop()` when the secondary gate is set.

Observed piecewise arithmetic (expressed mathematically; native code uses mixed single- and double-precision conversions):

For `x >= minX`:
- if `+0x428 == 0`: `y = maxY + (minX - x) * slope`
- otherwise: `y = minY - (minX - x) * slope`

For `x < minX`:
- if `+0x428 == 0`: `y = minY - (x - maxX) * slope`
- otherwise: `y = maxY + (x - maxX) * slope`

The Falkana `ObjectCollision::slopeY` helper already expresses this same piecewise line using an `uphill` boolean, where `uphill=true` corresponds to native byte `+0x428 != 0`. The equivalence follows by substituting `maxY = minY + height` and `slope = height / width`; do not change the existing formula based on a superficial difference in the chosen rectangle edge.

When `+0x430` is set, the result is adjusted by 4 units:
- subtract 4 when `slopeFloorTop()` is true;
- add 4 when it is false.

The routine does not clamp x to the rectangle. Its extrapolation behavior outside the horizontal bounds is part of the observed native arithmetic.

## Slope Y at a rectangle

### `GameObject::slopeYPos(CCRect)` — `0x00647b2c`

Selects one X edge from the supplied rectangle, then tail-calls `slopeYPos(float)`:

| `+0x428` | `slopeFloorTop()` | X supplied |
|---|---|---|
| false | false | `rect.maxX` |
| false | true | `rect.minX` |
| true | false | `rect.minX` |
| true | true | `rect.maxX` |

This overload therefore chooses the relevant edge according to both orientation flags; it is not the rectangle center or a generic closest-point calculation.

## Porting notes

- `+0x42c` is a 32-bit slope-kind discriminator. The two predicates above are verified from machine instructions, but the human-readable enum names for every numeric kind are not established here.
- `+0x428` and `+0x430` are byte flags with separate effects; do not merge them.
- Keep the native floating-point behavior and edge selection when porting. Do not clamp, normalize, or replace the extrapolation with a generic line segment unless a later caller audit proves that behavior equivalent.
- These helpers depend on the original `GameObject::getObjectRect()` ABI and Cocos rectangle accessors. They are not yet integrated into the Axmol adapter.
