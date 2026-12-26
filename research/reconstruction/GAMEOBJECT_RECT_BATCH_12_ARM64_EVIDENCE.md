# GameObject rectangle calculation — Batch 12

## Android ARM64 evidence

Ghidra run 48 analyzed the original 2.2081 APK's `libcocos2dcpp.so`.

- `GameObject::getObjectRect(float,float)`: Ghidra entry `0x00747E88`, 340 bytes, successful decompilation.
- ELF virtual address: `0x00647E88` after subtracting the Ghidra +0x100000 import bias.
- Related wrappers:
  - `GameObject::getObjectRect()`: Ghidra `0x007402E0`, calls the virtual rectangle updater with the stored +0x37c/+0x380 multipliers.
  - `GameObject::getObjectRectPointer()`: Ghidra `0x00744080`, refreshes the rect when dirty and returns the cached rect at +0x340.
  - `GameObject::getObjectRect2(float,float)`: Ghidra `0x007481D0`, handles the cached/outer rectangle path.

## Recovered calculation

The successful Ghidra body establishes this operation order:

1. If byte +0x355 is clear, compute width = baseWidth(+0x2fc) * scaleX(+0x470), height = baseHeight(+0x300) * scaleY(+0x474).
2. If byte +0x355 is set, compute width = abs(scaleX) * baseWidth and height = abs(scaleY) * baseHeight.
3. Multiply width and height by the two method parameters.
4. Obtain `getBoxOffset()`.
5. If byte +0x378 is set, swap the calculated width and height.
6. Obtain the object's position through the virtual getter at vtable slot +0x540, add the box offset, and construct the rectangle centered on that point.

The pure C++ port returns CCRect-style `origin` and **signed** `size` rather than forcing the result into a normalized AABB. This preserves negative dimensions when byte +0x355 is clear and a scale is negative. A separate `normalizedBounds()` helper is provided only for callers that explicitly need an AABB. The port accepts engine-derived position and box offset explicitly and preserves the raw flags as named gates rather than assigning unverified semantic field names.

## Tests and boundary

Tests cover signed-scale mode, absolute-scale mode, per-axis multipliers, center offset, and dimension swapping. This does not implement `getBoxOffset`, the virtual position getter, or the cached/outer rectangle wrappers. Those remain Axmol adapter work; no complete GameObject class layout or collision parity is claimed.
