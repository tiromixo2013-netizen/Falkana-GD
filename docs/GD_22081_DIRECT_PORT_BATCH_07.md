# GD 2.2081 direct-port batch 07 — ring touch dispatch order

Source APK SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`

Exact source: `GJBaseGameLayer::playerTouchedRing(PlayerObject*, RingObject*)`, ELF `0x88b68c`, 168 bytes.

The standalone dispatcher preserves the observed order:
1. If ring byte +760 is clear: register state object, then emit game event (7,0,0).
2. Add ring to player's touched-ring collection.
3. Invoke the shared virtual slot +0x710 through an opaque callback. Its semantic method identity is not guessed.
4. Query player flying state; if flying, return.
5. Check ring byte +1820; if set, return.
6. Otherwise invoke ringJump with the original false argument represented by the callback contract.

All callbacks are validated before any side effect. This is an orchestration port, not a replacement for engine-specific registration, event storage, touched-ring ownership, or ringJump implementation. Tests assert exact callback order and both early-return branches.
