# GD 2.2081 direct-port batch 04 — powerOnObject

Source APK SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`

Exact disassembly artifact: workflow run `47502707664`, artifact `15925511829`.

## Exact bodies

- `EnhancedGameObject::powerOnObject(int)`: ELF VA `0x640b3c`, size `0x14`.
  - Stores the integer argument at object +`0x534`.
  - Stores byte 1 at +`0x533`.
  - Stores byte 1 at +`0x2f8`.
- `RingObject::powerOnObject(int)`: ELF VA `0x755e5c`, size `0x58`.
  - Reads the old byte at +`0x2f8` before invoking the EnhancedGameObject implementation.
  - If the old byte was nonzero, returns after the base implementation.
  - Otherwise reads GameManager shared-state bytes +`0x335` and +`0x25a`; if either is nonzero, returns.
  - Reads RingObject byte +`0x404`; if nonzero, returns.
  - Otherwise tail-branches to `RingObject::spawnCircle()`.

## Falkana port

`Gd22PowerOnObject.h` models only the observed fields and exact branch order. The callback represents the request to execute `spawnCircle()`; it does not claim the spawn-circle body itself has been ported. The raw offset names are deliberately retained where the meaning is not independently proven.

Tests cover base stores, the pre-call powered snapshot, each suppression guard, and the spawn request. This is a standalone Core port, not yet wired to live RingObject/EffectGameObject instances or the 15-phase runtime.

## RingObject::spawnCircle exact subroutine

A follow-up exact-body extraction captured `RingObject::spawnCircle()` at ELF `0x755d68`, size 240 bytes. It returns without creating a wave when the PlayLayer pointer at GameManager shared-state +`0x1d8` is null, RingObject +`0x404` is set, or RingObject +`0x3f4` equals `0xE3B`.

Otherwise it calls `CCCircleWave::create(5.0f, 55.0f, 0.25f, false)`. The 55.0f value is read from literal-pool address `0x755e58`; bytes are `00 00 5c 42` (little-endian IEEE-754 float).

Falkana now models these guards and exact create arguments in `Gd22PowerOnObject.h`. The callback still owns engine-specific position transfer, `followObject(ring,false)`, layer attachment, wave state fields, and `PlayLayer::addCircle`; those side effects are not yet migrated.
