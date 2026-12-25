# PlayerObject::storeCollision reconstruction

## Binary evidence

Android ARM64 Geometry Dash 2.2081, ELF VA `0x00622F6C`, Ghidra address `0x00722F6C`.

The Broma declaration is:

```cpp
void storeCollision(PlayerCollisionDirection direction, int id);
```

Raw AArch64 disassembly confirms that the helper receives:
- `x0`: PlayerObject
- `w1`: direction (0 top, 1 bottom, 2 left, 3 right)
- `w2`: collision id

The helper rejects directions above 3, compares the supplied id with the direction-specific stored id, returns immediately when unchanged, otherwise updates the stored id and—if the corresponding dictionary pointer is non-null—calls `CCDictionary::setObject(collisionObject, id)`.

| Direction | Stored id | Dictionary pointer |
|---|---:|---:|
| Top (0) | +0x5BC | +0x598 |
| Bottom (1) | +0x5B8 | +0x5A0 |
| Left (2) | +0x5C0 | +0x5A8 |
| Right (3) | +0x5C4 | +0x5B0 |

The collision object passed to `setObject` is loaded from PlayerObject +0x590.

The four `updateCollide*` callers load the collision key from `GameObject +0x384` into `w2`, set `w1` to the direction, and branch/call into this helper. This verifies that the second `storeCollision` argument is the GameObject collision key, not merely a non-null test.

## C++ port

- `PlayerCollisionStore` models the four id slots and dictionary handles explicitly and invokes a callback corresponding to `CCDictionary::setObject`.
- `PlayerCollisionContacts` now forwards the recovered collision id through its `storeCollision(direction, id)` callback.
- The legacy dispatcher still derives its collision flag from nonzero `objectId`; callers needing exact fidelity must provide the actual value read from `GameObject +0x384` and its corresponding boolean.

## Limits

This is a narrow source-level port. It does not claim that `PlayerCollisionStoreState` is a complete or ABI-compatible PlayerObject. Axmol's dictionary adapter and actual game-object lifetime ownership still need to be wired at the recovered call sites.


## Actual horizontal collision object references

Raw decompilation of `PlayerObject::updateCollideLeft` and `updateCollideRight` confirms these are real `GameObject*` writes, not integer IDs:
- Left contact: when `GameObject +0x384` is nonzero, call `storeCollision(2, id)`, write the incoming `GameObject*` to `PlayerObject +0x5F8`, and clear `+0x600`.
- Right contact: when `GameObject +0x384` is nonzero, call `storeCollision(3, id)`, write the incoming `GameObject*` to `PlayerObject +0x600`, and clear `+0x5F8`.

The source model now carries `objectPointer` separately from the collision ID and mirrors the mutually exclusive pointer slots. The pointer is represented as `uintptr_t` only to keep the gameplay core independent of the original Cocos class definition; the Android adapter must pass the real live `GameObject*` address and preserve its lifetime. The old `leftObjectId/rightObjectId` fields remain diagnostic conveniences, not substitutes for the pointer slots.


## Raw ARM64 confirmation of pointer slots

The original methods were disassembled directly from the Android64 ELF (not inferred only from decompiler output):
- `PlayerObject::updateCollideLeft` ELF VA `0x006233EC` (Ghidra `0x007233EC`). It loads `GameObject +0x384` into `w2`, calls `storeCollision` with direction `2`, then executes `STR x20, [x19, #0x5F8]` and `STR xzr, [x19, #0x600]`.
- `PlayerObject::updateCollideRight` ELF VA `0x00623454` (Ghidra `0x00723454`). It loads the same key, calls direction `3`, then executes `STR x20, [x19, #0x600]` and `STR xzr, [x19, #0x5F8]`.

This directly verifies the source model's pointer slot semantics and confirms that the incoming `GameObject*` is preserved, not reconstructed from its integer collision key.
