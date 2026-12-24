# Geometry Dash 2.2081 Android ARM64 — PlayerObject solid-contact response dependencies

Source: `physics-candidates.c.priority.c` in native research artifact
17488589345 (workflow run 50921834686).
Function: `PlayerObject::collidedWithObjectInternal(float, GameObject*, CCRect, bool)`,
ELF VA `0x0062ea78`, size 6768 bytes. Normalized decompilation succeeded.

## What the function actually does

This is not a simple rectangle-overlap callback. The body combines:

- optional caller-supplied player/object rectangles and a fresh player rectangle via
  PlayerObject vtable slot `+0x520`;
- player previous/current position, object last position and object scale-position
  delta to derive relative motion;
- gravity orientation and mode-dependent player bounds;
- slope-platform checks against a player-local rectangle, including two adjusted
  rectangles, `GameObject::slopeYPos`, and `GameObject::slopeFloorTop`;
- vertical contact classification and platformer horizontal contact classification;
- player position correction through vtable `+0xb8`, with position reads through
  vtable `+0xc0`;
- velocity updates and collision-state side effects;
- special handling for spider/swing/ship-like modes, snap-jump objects, moving
  objects, dashing state, and destructible objects.

The routine can call several response helpers and update multiple fields before
returning. A single AABB hit result is not a substitute.

## Confirmed indirect calls used by this body

| Vtable byte offset | Observed use |
|---:|---|
| `+0x520` | Player/GameObject ordinary collision rectangle. |
| `+0x528` | Adjusted collision rectangle with two float arguments. |
| `+0x0c0` | PlayerObject/GameObject position getter, depending on receiver. |
| `+0x0b8` | PlayerObject position setter. |
| `+0x540` | GameObject receiver call writing a point-like result into caller storage; exact semantic name/signature still requires its own ABI proof. |
| `+0x6f8` | GameObject type getter. |

Do not bind the `+0x540` receiver call to a guessed named C++ method.

## Confirmed helper dependency inventory

The body calls or references these original operations:

- `flipMod`, `isFlying`, `isInNormalMode`;
- `GameObject::getLastPosition`, `GameObject::getScalePosDelta`;
- `GameObject::slopeYPos`, `GameObject::slopeFloorTop`;
- `isSafeFlip`, `isSafeSpiderFlip`;
- `gameEventTriggered`;
- `setYVelocity`;
- `checkSnapJumpToObject`;
- `hitGround`, `hitGroundNoJump`, `didHitHead`;
- `updateCollideTop`, `updateCollideBottom`, `updateCollideLeft`, `updateCollideRight`;
- `updateLastGroundObject`;
- `exitPlatformerAnimateJump`, `stopDashing`;
- `GameObject::destroyObject` or `GJBaseGameLayer::destroyObject`, selected by the
  player object's owning game-layer pointer.

The code also scans a player-owned slope/platform collection, performs rectangle
intersections against those objects, and branches on player/object identity. Its
container layout, iteration order, and lifetime must be recovered before that scan
can be ported.

## State access evidence

The decompilation directly reads/writes many original PlayerObject offsets, including
`+0x618`, `+0x620`, `+0x638`, `+0x4b8`, `+0x4bc`, `+0x578`, `+0x5f8`,
`+0x600`, `+0x618`, `+0x620`, `+0x638`, `+0x668`, `+0x6d8`, `+0x6e0`,
`+0x7c0`, `+0x7c5`, `+0x988`, `+0x989`, `+0x990`, `+0x992`, `+0x993`,
`+0x994`, `+0x996`, `+0x997`, `+0x99b`, `+0x9e4`, `+0xa70`, `+0xb0c`,
`+0xb20`, `+0xb29`, `+0xb2a`, `+0xb40`, `+0xb44`, `+0xb48`, `+0xb4c`,
`+0xb50`, `+0xac8`, `+0xc18`, and `+0xad0`–`+0xad2`.

This list is an access inventory only. It does not assign field names or widths to
unmapped offsets. Recover each field from constructor/init and all writers before
adding it to the typed ABI reader.

## Porting boundary

**Extracted/decompiled: yes. Complete portable port: no. Live integration: no.**

The current bounded PlayerObject reader covers only the already verified physics
snapshot fields; the GameObject collision reader covers only five scalar fields.
Neither proves the complete layout or implements these method calls.

The next safe implementation sequence is:
1. recover the `+0x540` call signature and the slope/platform collection ABI;
2. recover constructor/init writers for the state offsets above;
3. port the small helper dependencies individually with ARM64 reference tests;
4. port the response body while preserving floating-point order, branch conditions,
   state-write order, and object lifetime;
5. connect it only after the verified GameObject and GJBaseGameLayer operation tables
   are complete.

Do not route this method to Axmol shadow nodes or invoke the original method by raw
function pointer against a non-original receiver.


## Newly resolved GameObject virtual slot +0x540

The native call in `PlayerObject::collidedWithObjectInternal` that was previously
left as an unresolved point-returning operation is now identified from the exact
2.2081 ARM64 ELF vtable:

- The primary `GameObject` vtable symbol is `_ZTV10GameObject` at ELF VA
  `0x011534a0`; its Itanium primary address point is `0x011534b0`.
- The relocation at address point + `0x540` (ELF VA `0x011539f0`) resolves
  to `GameObject::getRealPosition()`, ELF VA `0x00640c3c`, size 56 bytes.
- The decompiled collision body invokes this slot with an output `CCPoint`
  buffer and the `GameObject*` receiver, consistent with the aggregate-return
  ABI for the returned point.

The compatibility contract now names this slot `GetRealPosition = 0x540`.
This resolves the base GameObject slot identity only. Derived overrides,
receiver lifetime, and a safe portable implementation remain separate work;
do not call the slot on Axmol nodes or infer a universal object adapter from
this single resolution.


## Newly resolved GameObject adjusted-rectangle slot +0x528

The adjusted-rectangle calls in `PlayerObject::collidedWithObjectInternal` pass
an output `CCRect` buffer, two float arguments, and the GameObject receiver
through vtable byte offset `+0x528`. The original ARM64 ELF resolves this slot:

- Primary `GameObject` vtable symbol: `_ZTV10GameObject` at ELF VA
  `0x011534a0`; primary address point: `0x011534b0`.
- Address point + `0x528` is ELF VA `0x011539d8`; its relocation resolves
  to `0x00647e88`.
- Symbol `_ZN10GameObject13getObjectRectEff` identifies
  `GameObject::getObjectRect(float, float)`, ELF VA `0x00647e88`, size
  340 bytes.
- This matches the decompiled call ABI: caller-provided rectangle output,
  two float parameters, and the GameObject receiver.

The existing contract name `GameObjectVSlot::GetObjectRectAdjusted = 0x528`
is therefore grounded in the base GameObject vtable. This does not establish
all derived overrides or permit dispatch on Axmol nodes; Falkana must provide
a typed equivalent using its own verified object data.


## Exact GameObject vtable evidence for rectangle and type queries

The same original ELF resolves the two collision-query slots used by the
decompiled body above:

| Primary address-point offset | Vtable entry ELF VA | Relocation target | Resolved symbol |
|---:|---:|---:|---|
| `+0x520` | `0x011539d0` | `0x006402e0` | `GameObject::getObjectRect()`, size 36 |
| `+0x540` | `0x011539f0` | `0x00640c3c` | `GameObject::getRealPosition()`, size 56 |
| `+0x6f8` | `0x01153ba8` | `0x00620894` | `GameObject::getType()`, weak symbol, size 8 |

The table is based on `_ZTV10GameObject` at `0x011534a0` and its
primary Itanium address point at `0x011534b0`. The relocation records at
the listed entry addresses resolve to the function addresses shown; the
symbol table identifies each target. The call sites in
`PlayerObject::collidedWithObjectInternal` use `+0x520` to obtain an
ordinary GameObject rectangle and `+0x6f8` to branch on its type. The
`+0x540` call returns a point-like value through caller-provided storage.

These are base GameObject slot identities only. They do not prove derived
class overrides, object lifetime, or that an Axmol node can be used as a
receiver. The portable runtime must implement equivalent typed operations
against Falkana-owned object state rather than dispatching these slots on
Axmol objects or raw native pointers.


## Newly resolved checkCollisions GameObject slot +0x500

The final previously unresolved GameObject-receiver call in
`GJBaseGameLayer::checkCollisions` is now identified:

- Call site: ELF VA `0x008954b0` (decompiler VA `0x009854b0`).
- The receiver is the current `GameObject*` (`local_38`), and the call
  passes the owning `GJBaseGameLayer*`, the player/object ID, and a final
  zero argument.
- The primary `GameObject` address point is `0x011534b0`; slot `+0x500`
  is entry `0x011539b0`.
- The relocation at `0x011539b0` resolves to ELF VA `0x006207d4`.
- Symbol `_ZN10GameObject13triggerObjectEP15GJBaseGameLayeriPKSt6vectorIiSaIiEE`
  identifies the virtual operation as
  `GameObject::triggerObject(GJBaseGameLayer*, int, const std::vector<int>*)`.
  Its base implementation is a four-byte weak stub; concrete subclasses may
  override it, so this is a base-slot identity and not proof of every
  derived implementation.

The contract now records this call site as `GameObjectVSlot::TriggerObject`.
Consequently all 36 GameObject-receiver indirect-call sites in
`checkCollisions` have base-vtable slot identities. This closes the
previous one-site identity gap, but does not complete collision behavior:
derived overrides, trigger object lifetime, and portable implementations
remain to be recovered. No original virtual call is made on an Axmol object.


## Newly isolated slope/platform collection traversal

A closer read of the normalized `collidedWithObjectInternal` body
(`physics-candidates.c.priority.c`, Ghidra VA `0x0072ea78`, ELF VA
`0x0062ea78`) narrows the previously unresolved player-owned collection:

- The routine loads a head pointer from `PlayerObject +0x6d8`.
- It walks a singly linked chain: the next node is loaded from node word
  `[0]`, and the current `GameObject*` is loaded from node word `[2]`
  (byte offset `+0x10` on a 64-bit build).
- The object is filtered against the current last-ground object at
  `PlayerObject +0x668` on one branch; otherwise it evaluates the
  candidate's adjusted rectangles through `GameObject +0x528`, tests
  intersections, and evaluates `slopeYPos(CCRect)` plus
  `slopeFloorTop()`.
- The traversal preserves linked-list order and exits early on the
  function's platform/slope classification branches.

This establishes the traversal shape and the two node fields consumed by
this function, but **does not** establish the allocator, node ownership,
lifetime, list mutation rules, or a complete C++ container type. Do not
reinterpret it as `CCArray`, `std::vector`, or a generic Axmol collection.

The nonzero test of `PlayerObject +0x6e0` is a separate gate in the
branch that decides whether this scan is entered. The current evidence
does not identify its semantic type or writer; it is not evidence that
`+0x6e0` is the list head or list length. Likewise, `+0x668` is used
as a GameObject identity comparison here; its full lifetime contract is
still not recovered.

### Remaining evidence required

1. Find all constructors, writers, and teardown paths for the `+0x6d8`
   head and its linked nodes.
2. Resolve the meaning and writer of `+0x6e0`.
3. Verify whether `+0x668` is retained, weak, or otherwise lifetime-managed.
4. Only then define a typed Falkana-owned slope/platform collection and
   connect the equivalent ordered scan. No native list node is cast to an
   Axmol object.
