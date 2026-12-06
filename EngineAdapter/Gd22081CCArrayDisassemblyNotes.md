# Geometry Dash 2.2081 ARM64 CCArray reverse-engineering notes

Source binary: uploaded `libcocos2dcpp.so`
ELF Build ID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
Architecture: ELF64, little-endian, AArch64.

These notes record facts observed in the original binary's AArch64 instructions.
They are not a claim that Falkana's current adapter is a drop-in replacement.

## CCArray object

The constructor at `0x00ad3ed0` calls `CCObject::CCObject()`, writes the
CCArray vptr, clears the pointer at `this + 0x38`, and branches to
`initWithCapacity`. The default constructor at `0x00ad3f18` similarly
clears `this + 0x38` and calls `init()`.

Allocation paths `create()` and `createWithCapacity()` request exactly
`0x40` bytes from operator new. The destructor at `0x00ad3d08` calls
`ccArrayFree(&this->arrayStorage)`, then the CCObject destructor.

Verified object layout:

| Offset | Size | Meaning |
|---|---:|---|
| +0x00 | 0x38 | CCObject base prefix |
| +0x38 | 8 | pointer to `_ccArray` storage |
| total | 0x40 | allocation size |

## _ccArray backing structure

`ccArrayNew` at `0x00b20e10` calls `malloc(0x18)`, sets count to zero,
allocates the object pointer array with `calloc(capacity, 8)`, stores
capacity at +0x04, initializes childIndex at +0x08 to -1, and stores the
object pointer array at +0x10. A requested capacity of zero is normalized
to one.

| Offset | Size | Meaning |
|---|---:|---|
| +0x00 | 4 | count |
| +0x04 | 4 | capacity |
| +0x08 | 4 | childIndex; -1 disables child-index tracking |
| +0x0c | 4 | not accessed by the inspected helpers |
| +0x10 | 8 | CCObject pointer-array address |
| total | 0x18 | allocation size |

## Verified operation semantics

- `ccArrayEnsureExtraCapacity` compares count + requested extra capacity
  against capacity and repeatedly doubles capacity when necessary.
- `ccArrayAppendObject` calls `CCObject::retain()`, writes the pointer at
  objects[count], then increments count.
- `ccArrayRemoveObjectAtIndex(array, index, releaseObj)` calls release only
  when the flag is true and the selected pointer is non-null; it decrements
  count and memmoves following pointers down.
- `ccArrayRemoveAllObjects` repeatedly decrements count and releases the
  former last element until count reaches zero.
- `ccArrayFree` calls remove-all, frees the pointer array, frees the
  `_ccArray` allocation, and nulls the caller's storage pointer.
- Child-aware append first updates existing child indexes, retains the new
  object, stores it, writes its child index at object +0x24, and increments
  count.
- Child-aware removal sets the removed object's child index at +0x24 to -1,
  optionally releases it, updates the container childIndex state, decrements
  count, and clears the vacated pointer slot.

## Compatibility boundary

The object and backing-storage layouts above are directly supported by
constructor/helper instructions. The +0x0c backing word was not accessed in
the inspected helper range and remains explicitly opaque. Do not infer a
meaning for it. Do not claim complete CCArray ABI compatibility until all
public methods, virtual slots, object ownership paths, and call sites are
covered by implementation and tests.
