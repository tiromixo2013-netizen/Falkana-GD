# GD 2.2081 live player-state adapter boundary

Core/Gd22LivePlayerStateAdapter.h adds a typed state boundary for the subset of the original PlayerObject whose raw offsets and predicate behavior are already verified.

Included native state inputs:
- gravity +0x7a8, Y velocity +0x978
- reference/current heights +0x7e0 / +0xa70
- upside-down / gravity-flipped flags +0xa69 / +0x997
- flying-mode flags +0x991, +0x992, +0x994, +0x99c
- bugged-falling selector flags +0x99b, +0xb40, +0x549

The adapter delegates to Gd22VerifiedPhysics; it does not duplicate predicate logic. The predicate snapshot also exposes the verified safe-flip height test using the captured reference/current heights and caller-supplied threshold. Its collision-log reset delegates to the verified four-dictionary / six-slot port and preserves both native branches.

## Scope

This is a testable integration boundary, not a live memory binding. No raw pointer arithmetic, ABI layout assumptions, fabricated field names, Axmol callback installation, or guessed collision semantics are introduced. A real PlayerObject owner must populate these values from a verified ABI/layout bridge before this adapter can be used in production gameplay. The 15-phase runtime therefore remains gated.
