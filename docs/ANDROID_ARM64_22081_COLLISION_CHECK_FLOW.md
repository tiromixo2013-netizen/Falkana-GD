# Geometry Dash 2.2081 Android ARM64 — collisionCheckObjects flow

Evidence source: the project's native-inspection artifact for the user's verified Android ARM64
`libcocos2dcpp.so`, Ghidra normalized decompilation, function
`GJBaseGameLayer::collisionCheckObjects` at ELF VA `0x0088b734`.
The extraction README explicitly classifies the candidate set as a candidate reconstruction,
so this document records only control-flow facts visible in that function. It does not
claim that the entire collision response or every callee has been reconstructed.

## Exact per-object order

1. Read the player's current collision rectangle through PlayerObject vtable slot
   `+0x520`, then cache min/max X/Y.
2. Iterate the supplied GameObject pointer vector in its existing order.
3. Skip object type `7`, GameObject byte flag `+0x28a`, or byte flag `+0x3ba`.
4. Types `0` and `0x15` are appended to their dedicated per-frame object vector
   immediately. They bypass the activated-by-player check, geometry tests, OBB tests,
   and `canTouchObject` in this pass.
5. Other types call GameObject vtable slot `+0x5f8`; a true result skips the object.
6. Build the object rectangle. Type `0x19` (slope) first uses vtable slot `+0x528`
   with `(2.0f, 2.0f)`; other types use `+0x520`.
7. If GameObject radius at byte offset `+0x374` is <= 0, perform inclusive AABB
   overlap against the player's cached bounds. If radius is positive, use
   `playerCircleCollision(layer, player, object)` instead.
8. If the object's OBB flag at `+0x2e8` is set, and
   `(!layerFlagAt(+0x1b7) || radius <= 0)`, update the player's OBB using vtable
   slot `+0x610`, obtain both OBBs through `+0x608`, and require
   `overlaps1Way(object, player)` AND `overlaps1Way(player, object)`.
   If the OBB test fails, the object is rejected. For type `0x19`, the local
   rectangle is refreshed from the ordinary `+0x520` rectangle on this path.
9. Refresh the ordinary rectangle for type `0x19`, then call
   `canTouchObject(layer, object)`. Only objects passing this gate enter the
   object-type response switch.
10. Response switch:
    - Type `0x19`: call `PlayerObject::collidedWithSlope(player, rect, object, false)`,
      then refresh the player's collision bounds for the remainder of the scan.
    - Types `2` and `0x2f`: append to a separate secondary per-frame object vector.
    - Type `0x27`: no response in this switch.
    - Other recognized types dispatch their corresponding portal, ring, trigger,
      pickup, gravity, mode, or touch behavior. Their individual side effects must
      remain in source order and are not interchangeable with a generic trigger.
11. Continue scanning the same input vector; the player bounds can be refreshed after
    specific responses (notably slope, ring, and teleport-related paths), so a future
    runtime must not precompute one static player rectangle for the whole pass.

## Verified GameObject query slot identities

The original `_ZTV10GameObject` primary address point is `0x011534b0`.
Its relocation entries confirm:

- `+0x520` at `0x011539d0` resolves to
  `GameObject::getObjectRect()` at `0x006402e0`.
- `+0x6f8` at `0x01153ba8` resolves to
  `GameObject::getType()` at `0x00620894`.

The collision routine uses these slots on original GameObject receivers.
This establishes their base-class identities, not safe dispatch on Axmol
objects or proof of derived overrides.

## Receiver typing for gravity-effect dispatch

The three virtual calls at `0x88bc44`, `0x88c66c`, and `0x88c748`
are issued through the `GJBaseGameLayer* this` receiver, not through a
`GameObject*`. Their receiver vtable is `_ZTV15GJBaseGameLayer`; slot
`+0x598` resolves to `GJBaseGameLayer::playGravityEffect(bool)` at
ELF VA `0x0065b1f8`. They are therefore tracked in a distinct
`LayerDispatchSite` table. The 38 GameObject-receiver calls remain in the
GameObject table, for 41 total indirect calls in this function.

This distinction is required: the identical numeric byte offset belongs to
different class vtables and must never be represented as a GameObject slot.

## Integration constraints

- Spatial/chunk lookup may narrow the input set, but it must return candidates in the
  original level-object order. It must not reorder by distance, section, type, or worker.
- The local spatial index is only a broad phase. It cannot replace steps 3–10.
- Types `0`/`0x15` are an early deferred bucket; types `2`/`0x2f` are deferred
  only after all candidate gates pass. They are different stages.
- Trigger decoding/dispatch must happen only after the candidate has passed the
  geometry and `canTouchObject` gates. The spatial adapter now enforces this for
  its trigger callback; it still does not implement the game's complete type switch.
- The real slope response path is `PlayerObject::collidedWithSlope`; the separately
  named `collidedWithSlopeInternal` is a lower-level routine and must not be
  substituted without verifying its call contract and state effects.
- Do not treat this control-flow record as a complete collision engine. Remaining
  work includes native-compatible object state access, exact virtual-call bindings,
  the complete response switch, `checkCollisions`/secondary passes, and live
  BaseGameLayer integration.

## Related native identities

- `GJBaseGameLayer::collisionCheckObjects`: ELF VA `0x0088b734`
- `PlayerObject::collidedWithObjectInternal`: ELF VA `0x0062ea78`
- `PlayerObject::collidedWithSlopeInternal`: ELF VA `0x006374a8`
- `PlayerObject::updateJump`: ELF VA `0x00634c40`
- `PlayerObject::update(float)`: ELF VA `0x0063f4d8`

The addresses above are Android ARM64 ELF virtual addresses, not Windows/macOS offsets.
