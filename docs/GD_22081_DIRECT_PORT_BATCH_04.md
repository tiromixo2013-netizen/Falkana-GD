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
