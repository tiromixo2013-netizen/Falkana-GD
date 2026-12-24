# GD 2.2081 Native Collision Response Recovery

This note records additional behavior recovered directly from the Android ARM64 ELF:

- SHA-256: `0926fc6ea6802128f057008b7840708c46765acb8df57d1968c966e41d72089d`
- ELF build ID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
- Architecture: AArch64, little-endian
- All addresses below are ELF virtual addresses, not file offsets.

This is native-binary evidence, not a claim that these routines have already been ported or linked into Falkana.

## Collision accumulator routines

### `PlayerObject::resetCollisionValues()` — `0x006232e4`

A 20-byte function that writes double-precision zero to four fields:

| Field | Meaning supported by caller names | Type |
|---|---|---|
| `+0x930` | top collision boundary accumulator | double |
| `+0x938` | bottom collision boundary accumulator | double |
| `+0x940` | left collision boundary accumulator | double |
| `+0x948` | right collision boundary accumulator | double |

No other state is reset by this function.

### `PlayerObject::updateCollideBottom(float, GameObject*)` — `0x0062332c`

- Reads `GameObject +0x384` as a 32-bit object/collision classification value when the object pointer is non-null; null is treated as classification zero.
- Maintains the minimum of the incoming float and the existing double at `PlayerObject +0x938`, with zero acting as the uninitialized sentinel.
- The comparison direction depends on the player gravity-flipped byte at `+0x997`: normal gravity retains the smaller value; flipped gravity retains the larger value.
- If the object's `+0x384` value is nonzero, calls `storeCollision(PlayerCollisionDirection::Bottom, value)` with direction argument `1`.
- It does not assign a ground-object pointer itself.

### `PlayerObject::updateCollideTop(float, GameObject*)` — `0x0062338c`

- Reads `GameObject +0x384`, or zero for a null object.
- Maintains the top accumulator at `PlayerObject +0x930`.
- Normal gravity retains the larger incoming value; flipped gravity retains the smaller value.
- For a nonzero object classification, calls `storeCollision(...)` with direction argument `0`.

### `PlayerObject::updateCollideLeft(float, GameObject*)` — `0x006233ec`

- Maintains the minimum incoming value in the double at `+0x940`.
- For nonzero `GameObject +0x384`, calls `storeCollision(...)` with direction argument `2`, then stores the object pointer at `PlayerObject +0x5f8` and clears `+0x600`.
- A null object is treated as classification zero and does not update the directional object pointers.

### `PlayerObject::updateCollideRight(float, GameObject*)` — `0x00623454`

- Maintains the maximum incoming value in the double at `+0x948`.
- For nonzero `GameObject +0x384`, calls `storeCollision(...)` with direction argument `3`, then stores the object pointer at `PlayerObject +0x600` and clears `+0x5f8`.

The left/right routines do not consult the gravity-flipped byte in their accumulator comparison. Do not normalize all four directions into one guessed min/max rule.

## Collision event storage

### `PlayerObject::storeCollision(PlayerCollisionDirection, int)` — `0x00622f6c`

The direction argument is range-checked to 0..3 and dispatches to four separate slots:

| Direction | Previous value field | Dictionary pointer field |
|---:|---:|---:|
| 0 | `+0x5b8` | `+0x5a0` |
| 1 | `+0x5bc` | `+0x598` |
| 2 | `+0x5c0` | `+0x5a8` |
| 3 | `+0x5c4` | `+0x5b0` |

For each direction, it returns early when the stored integer already equals the new value. Otherwise it updates that direction's integer. If that direction's dictionary pointer is non-null, it inserts the object referenced by `PlayerObject +0x590` into the dictionary using the new integer as the key. This is not simply a bitmask or a boolean collision flag.

The callsites above establish the direction mapping: top=0, bottom=1, left=2, right=3.

## Ground-object state

### `PlayerObject::updateLastGroundObject(GameObject*)` — `0x006232fc`

- For a non-null object, stores it at `PlayerObject +0x5f0`.
- If object byte `+0x505` is set, writes integer 2 to player `+0xab4`.
- Otherwise, if object byte `+0x506` is set, writes integer 2 to player `+0xab8`.
- Null input returns without clearing the previous pointer or either integer.

### `PlayerObject::hitGroundNoJump(GameObject*, bool)` — `0x0062d670`

This is a wrapper around `hitGround(object, false)`. It saves and restores three fields around that call:

- byte `+0x999`
- byte `+0x9e4`
- pointer `+0x9e8`

The wrapper's second argument is not forwarded; the native code explicitly sets the second argument to zero before calling `hitGround`.

## Moving-object probe

### `PlayerObject::testForMoving(float, GameObject*)` — `0x00623000`

- Copies the object's last position using `GameObject::getLastPosition()`.
- Gets its current position through the object's vtable slot `0x540`.
- Compares old/current coordinates, with the vertical comparison direction depending on player gravity flip `+0x997`.
- For the qualifying vertical-motion direction, expands a copied object rectangle by `5 * inputFloat` on its vertical edge; the side adjusted depends on gravity flip.
- Intersects that expanded rectangle with the player's current rectangle (vtable slot `0x520`).
- On intersection, stores the object pointer at `PlayerObject +0x5e8`.

This confirms a distinct moving-object probe and a dedicated pointer slot; it is not equivalent to testing only the object's current AABB.

## Integration constraints

1. These functions mutate the original RobTop `PlayerObject` layout and may call original Cocos dictionary/geometry routines. They cannot safely be redirected to an Axmol shadow object by copying offsets.
2. The `+0x384` word is used as a classification gate by the four directional accumulators. Its full semantic mapping has not yet been established; do not rename it to a guessed gameplay property.
3. `storeCollision` has side effects through four optional `CCDictionary` pointers. A port must preserve the dictionary insertion and duplicate suppression behavior or route to the native routine.
4. This evidence covers accumulation and bookkeeping, not the full geometry decision, player response, slope handling, or trigger sequencing.
5. No gameplay code was ported, compiled, or executed as part of this recovery step. Falkana remains not verified playable.
