# Player collision proxies and section membership — Run 52

Source: Android ARM64 `libcocos2dcpp.so`, Ghidra run `52831739957`, artifact SHA-256 `13c929cb97528b828705371b0e5a927d86d2232ed03798fa01ce1776d64700e5`.

## updatePlayerCollisionBlocks

Recovered at `0x00960d40`, 268 bytes, C output.

The function updates two player collision proxy objects:
- layer pointer `+0x3110` paired with player pointer `+0xDF8`;
- layer pointer `+0x3118` paired with player pointer `+0xE00`.

For each pair it:
1. Calls player virtual functions to obtain collision bounds/shape values.
2. Copies returned values into the proxy object's fields around `+0x3BC`, `+0x3C0`, `+0x474`, `+0x37C`, `+0x470`, and `+0x380`.
3. Marks proxy flag `+0x351`.
4. Calls `GameObject::calculateOrientedBox`.
5. Calls `GJBaseGameLayer::reorderObjectSection` so the proxy is registered in the correct section buckets.

The loop processes exactly two player/proxy pairs; it is not an all-level-object scan.

## updateExtendedCollision

Recovered at `0x00961610`, 84 bytes, C output.

When a GameObject's extended-collision byte at `+0x27C` changes:
1. Remove the object from its current section via `removeObjectFromSection`.
2. Update the byte at `+0x27C`.
3. Call the layer's virtual section-insertion routine at vtable offset `+0x510`.

Thus the flag change is coupled to section membership. A port must not toggle the byte without rebuilding the relevant bucket membership.

## Connection to updateCollisionBlocks

`updateCollisionBlocks` first calls `updatePlayerCollisionBlocks`, then traverses nearby section buckets to run `checkCollisionBlocks`. This establishes the sequence: refresh player proxy bounds/oriented boxes and section placement before querying candidate block buckets.

## Evidence limits

The exact semantic identities of all copied proxy fields are not yet established. Their offsets and dataflow are retained as evidence. This does not yet establish that Falkana's current proxy objects are layout-compatible or behaviorally equivalent.
