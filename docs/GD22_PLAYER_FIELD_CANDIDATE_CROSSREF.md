# Player field cross-reference — conservative x19 pass

This document supersedes the earlier broad candidate table. That table did not correctly invalidate register aliases after reuse and could over-count candidate offsets.

The updated analyzer, `tools/gd22_x19_field_crossref.py`, tracks only explicit `mov x19, x0` aliases, records explicit `[x19, #offset]` memory accesses, and invalidates the alias on later writes to `x19/w19`. It then intersects gameplay accesses with writes in `PlayerObject::resetObject()`.

Machine-readable result: `docs/gd22-x19-field-crossref.json`.

## Verified raw instruction evidence

| Gameplay routine | Explicit x19 accesses | Unique offsets | Intersections with resetObject writes |
|---|---:|---:|---|
| updateJump | 105 | 48 | `0x648, 0x668, 0x92a, 0x988, 0x989, 0x98c, 0x999, 0x9c8, 0x9e4, 0x9e8, 0x9f4, 0xa70, 0xb0c, 0xb29, 0xb2a, 0xb54` |
| updateMove | 80 | 43 | `0x668, 0x880, 0x908, 0x988, 0x989, 0x990, 0x9e4, 0x9f0, 0xa70, 0xac8, 0xae0, 0xae8, 0xaf8, 0xb0c, 0xb29, 0xb2a, 0xb64` |
| update | 7 | 5 | `0x998, 0xac8` |
| flipGravity | 17 | 14 | `0x7c1, 0x989, 0x999, 0xa70` |
| hitGround | 25 | 22 | `0x7c3, 0x988, 0x999, 0x9e4, 0x9e8, 0xa70, 0xaf8` |
| preSlopeCollision | 14 | 9 | `0x659, 0x678, 0x988` |

## flipGravity control-flow evidence

The exact routine is `0x0062e7d8..0x0062e9e0` (520 bytes). Its x19-based memory operations and instruction addresses are recorded in the JSON report. Among the visible effects, the routine:
- compares the requested gravity state with byte offset `0x997` and writes the requested state only on the changed-state path;
- dispatches game events 10 or 11 through `gameEventTriggered` depending on the requested state;
- clears and updates raw state at offsets `0xa01`, `0x7e0`, `0x938`, and `0x930`;
- conditionally toggles the byte at `0x67c`, resets the collision log, may scale a stored double at `0x978`, and calls player scale/art update routines;
- has additional streak, portal-circle, rotation, and swing-fire branches.

This is why a boolean gravity flip is not a valid port. The routine is not yet enabled in the replacement runtime.

## Limits

This is a conservative linear scan, not full control-flow/register-liveness analysis. It can miss accesses made through other aliases and does not merge branch states. Offsets remain raw byte offsets; a reset write is not a semantic field definition. The report does not authorize typed player-state accessors or claim gameplay parity.
