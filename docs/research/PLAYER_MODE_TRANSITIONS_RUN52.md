# PlayerObject mode transition recovery — Run 52

Source
- Repository: tiromixo2013-netizen/Falkana-GD
- Workflow run: 52831739957
- Artifact: falkana-targeted-ghidra-recovery-52831739957
- Artifact SHA-256: 13c929cb97528b828705371b0e5a927d86d2232ed03798fa01ce1776d64700e5
- Binary: Android ARM64 `libcocos2dcpp.so`
- `PlayerObject::switchedToMode`: VA `0x00730a6c`, 328 bytes, Ghidra C output succeeded.

## Directly recovered behavior

`switchedToMode(this, mode)` does not directly write the mode bytes. It calls the individual toggle routines with `(false, false)` to deactivate modes that are not the requested mode. The following exact dispatch behavior is recovered from both the C output and ARM64 assembly:

| Requested numeric mode | Toggle routines called with false | Mode toggle intentionally skipped |
|---:|---|---|
| 5 | Bird, Roll, Dart, Robot, Spider, Swing | Fly |
| 0x10 | Fly, Bird, Dart, Robot, Spider, Swing | Roll |
| 0x13 | Fly, Bird, Roll, Dart, Robot, Spider, Swing | none |
| 0x1A | Fly, Bird, Roll, Robot, Spider, Swing | Dart |
| 0x1B | Fly, Bird, Roll, Dart, Spider, Swing | Robot |
| 0x21 | Fly, Bird, Roll, Dart, Robot, Swing | Spider |
| 0x29 | Fly, Bird, Roll, Dart, Robot, Spider | Swing |

The dispatch order is significant and should be preserved in a faithful port. Each toggle is invoked with both boolean arguments false. The mode-specific toggle functions own the actual state writes and their associated side effects.

## Mode-byte stores independently verified in ARM64

| Toggle function | State byte | Evidence |
|---|---:|---|
| `toggleFlyMode` | `this + 0x991` | `strb w21,[x0,#0x991]` at `0x00730f94` |
| `toggleBirdMode` | `this + 0x992` | `strb w21,[x0,#0x992]` at `0x00731258` |
| `toggleRollMode` | `this + 0x993` | `strb w20,[x0,#0x993]` at `0x00731768` |
| `toggleDartMode` | `this + 0x994` | `strb w20,[x0,#0x994]` at `0x007314d4` |
| `toggleRobotMode` | `this + 0x995` | `strb w1,[x19,#0x995]` at `0x007318dc` |
| `toggleSpiderMode` | `this + 0x996` | `strb w1,[x19,#0x996]` at `0x00730bf8` |
| `toggleSwingMode` | `this + 0x99C` | `strb w20,[x0,#0x99c]` at `0x00730858` |

The toggle routines are not simple flag setters. For example, deactivating Fly or Swing also halves the 8-byte value at `+0x978` and clears `+0x9E4`, `+0x999`, and `+0x7C3`. They invoke additional gameplay/visual callbacks. A port must preserve these side effects and call order, not replace them with direct boolean assignments.

## Reset implication

`resetObject` calls `flipGravity(false,false)` and then `switchedToMode(6)`. Mode 6 is not one of the special-preservation cases listed above, so the recovered dispatch deactivates Fly, Bird, Roll, Dart, Robot, Spider, and Swing through their own toggle routines. This explains why those bytes need not all be directly cleared inside the `resetObject` C body.

## Remaining caution

- Numeric mode values are retained as numeric values here; do not assign human-readable GameObjectType names without confirming the enum definition.
- The `+0x978` field remains semantically unresolved despite the confirmed 8-byte halving operation.
- This is binary/decompilation evidence, not yet a compiled Falkana implementation or runtime parity test.
- `updateMove`, `updateJump`, and the individual mode toggles remain PCODE in this run; the dispatch function itself is C-decompiled.

## Run 52 recovery status

- All 9 workflow steps completed successfully.
- Artifact contains 1,302 entries; the summary reports 42 targeted functions/name matches plus lifecycle exports.
- `switchedToMode` final status: C.
