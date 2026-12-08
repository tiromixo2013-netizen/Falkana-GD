# GD 2.2081 live player-state adapter boundary

Core/Gd22LivePlayerStateAdapter.h adds a typed state boundary for the subset of the original PlayerObject whose raw offsets and predicate behavior are already verified.

Included native state inputs:
- gravity +0x7a8, Y velocity +0x978
- reference/current heights +0x7e0 / +0xa70
- upside-down / gravity-flipped flags +0xa69 / +0x997
- flying-mode flags +0x991, +0x992, +0x994, +0x99c

The adapter delegates to Gd22VerifiedPhysics; it does not duplicate predicate logic. The predicate snapshot also exposes the verified safe-flip height test using the captured reference/current heights and caller-supplied threshold. Its collision-log reset delegates to the verified four-dictionary / six-slot port and preserves both native branches.

## Touch-trigger wiring

The adapter now reuses the existing CollisionPass::touchTriggerContact and TriggerDispatcher::orderEligible implementations through two entry points:
- touchTriggerContact applies the existing overlap + trigger-flag + touch-enabled gate.
- orderTouchTriggerBatch filters inactive touch candidates and duplicate one-shot activations, then returns the existing stable collision-stage order.

The direct-port batch header exports these existing APIs together; no second dispatcher or duplicate trigger implementation was created. Regression coverage checks the contact gate, inactive-touch filtering, TouchTrigger-before-solid ordering, and one-shot deduplication.

## Scope

This is a testable integration boundary, not a live memory binding or a complete production callback installation. The caller still must provide candidates from the real PlayerObject/GJBaseGameLayer collision pass and invoke the returned native trigger callbacks. No raw pointer arithmetic, guessed ABI layout, fabricated field names, or invented collision semantics are introduced. The 15-phase runtime remains gated until all original phase callbacks and parity traces exist.
