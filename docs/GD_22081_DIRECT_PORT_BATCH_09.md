# GD 2.2081 direct-port batch 09 — receiver-specific collision and trigger dispatch

Source APK SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`

## Slot 0x710 resolution

- `playerTouchedTrigger` callsite `0x88775c`, receiver `EffectGameObject*`, resolves to `EnhancedGameObject::powerOnObject(int)` at `0x640b3c`.
- `playerTouchedRing` callsite `0x88b6cc`, receiver `RingObject*`, resolves to `RingObject::powerOnObject(int)` at `0x755e5c`.
- Both calls load their integer argument from `GJBaseGameLayer +976`. The receiver-specific targets are distinct; do not collapse them into a single generic slot handler.
- The corresponding vtable relocations are recorded in `Core/Gd22CollisionVTableContract.h`.

## Trigger callsite manifest

`Core/Gd22PlayerTouchedTriggerManifest.h` records seven exact calls in `GJBaseGameLayer::playerTouchedTrigger` (ELF `0x887514`, 716 bytes): power-on, manager lookup/store/remove, object trigger, trigger activation, and spawn-trigger remapping. The manifest preserves the call instruction addresses and observed argument flow.

This is an evidence manifest, not a full trigger port. The ordered-tree operations, branch predicates, effect-manager registry semantics, spawn remap vector lifecycle, and manager side effects remain separate implementation work. The manifest deliberately does not replace them with a guessed generic callback.
