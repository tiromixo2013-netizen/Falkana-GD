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
