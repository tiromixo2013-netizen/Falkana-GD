# GD 2.2081 direct-port batch 08 — group-trigger base dispatch

Source: verified Geometry Dash Android 2.2081 ARM64 ELF.

Exact routine: `GJBaseGameLayer::toggleGroupTriggered(int, bool, vector<int> const&, int, int)`
- ELF VA: `0x0085d5a4`
- Symbol size: 108 bytes
- Base implementation calls `toggleGroup(int, bool)`.
- When the boolean argument is true, it redispatches through the same virtual slot.

Falkana now models this exact base-call ordering in `Core/Gd22ToggleGroupTriggered.h`.
The concrete virtual redispatch is a required callback and is not mapped to an Axmol
node or guessed vtable target. Missing callbacks reject before side effects.

Tests cover enabled ordering, disabled no-redispatch, argument preservation, and
missing-redispatch rejection. This is a routine-level orchestration port only; the
original group storage, concrete subclass override, and live game-layer integration
remain separate work.
