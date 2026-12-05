# GD 2.2081 direct-port batch 06 — SpawnTriggerAction scalar step

Source APK SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`

Exact disassembly: artifact `15925958821`, function ranges:
- `SpawnTriggerAction::step(float)`: ELF `0x008a39c8`, 52 bytes.
- `SpawnTriggerAction::isFinished()`: ELF `0x008a39fc`, 8 bytes.

## Exact behavior ported

- Return immediately if byte +0 or byte +1 is nonzero.
- Convert incoming float delta-time to double.
- Add it to double at +16 and store the updated value.
- Compare updated elapsed against double at +8 using `>=`.
- Store the comparison result into byte +0.
- `isFinished()` returns byte +0.

The names of the two bytes are intentionally offset-based; only their observed behavior is asserted. The port does not yet include SpawnTriggerAction initialization, ownership, queue compaction, or manager callbacks. Tests cover normal accumulation, overshoot, finished/skip gates, zero duration, and NaN delta.
