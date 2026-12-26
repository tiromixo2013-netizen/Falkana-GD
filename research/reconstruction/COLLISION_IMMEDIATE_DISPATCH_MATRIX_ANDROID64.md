# Android ARM64 collisionCheckObjects — Immediate Dispatch Matrix

Source: targeted Ghidra run 7, exact Android64 2.2081 binary, function
`GJBaseGameLayer::collisionCheckObjects`, Ghidra VA `0x0098b734`,
ELF VA `0x0088b734`, body size 4,104 bytes.

This matrix is transcribed from the emitted decompiler C at
`0x0098b734_collisionCheckObjects_decompile.c`. It is an implementation
checklist, not a claim that the current C++ metadata table executes these
effects. The original switch is reached only after the candidate survives
eligibility, rectangle/circle, optional two-way OBB, and `canTouchObject`.

## Exact immediate type cases

| Type(s) | Guard / behavior | Ordered side effects |
|---|---|---|
| 3 | `canBeActivatedByPlayer` | If primary-player and portal flag +0x404 is clear, layer vtable +0x598(true); capture portal position; set player's last portal; `flipGravity(true, portal +0x4FE when flag clear)`; shine; object vtable +0x5F0(player); event 0x32. |
| 4 | `canBeActivatedByPlayer` | If secondary-player and portal flag +0x404 clear, layer vtable +0x598(false); capture portal position; set last portal; `flipGravity(false, portal +0x4FE when flag clear)`; shine; activate +0x5F0; event 0x33. |
| 5 | can activate | playerWillSwitchMode; switchToFlyMode(mode 5, false); shine; activate +0x5F0. |
| 6 | can activate | playerWillSwitchMode; capture portal position; set last portal; switchedToMode(6); modeDidChange; shine; activate +0x5F0. |
| 8, 9, 0x22, 0x2C | unconditional after canTouch | bumpPlayer. |
| 10 | unconditional after canTouch | gravBumpPlayer. |
| 0x0B, 0x0C, 0x0D, 0x1D, 0x20, 0x23–0x26, 0x2B | unconditional after canTouch | playerTouchedRing. |
| 0x0E | editor flag `this+0x310C == 0` and can activate | capture portal position; set last portal; toggleFlipped(true, object +0x404); shine; object vtable +0x5C0(0); event 0x35. |
| 0x0F | same editor and activation guards | same as 0x0E, but toggleFlipped(false), event 0x36. |
| 0x10 | can activate | playerWillSwitchMode; switchToRollMode(player, object flag); shine; activate +0x5F0. |
| 0x11 | can activate | capture portal position; set last portal; togglePlayerScale(false, object +0x404); shine; activate +0x5F0; event 0x37. |
| 0x12 | can activate | same as 0x11, but togglePlayerScale(true); event 0x38. |
| 0x13 | can activate | playerWillSwitchMode; switchToFlyMode(mode 0x13, false); shine; activate +0x5F0. |
| 0x14, 0x2D | unconditional after canTouch | playerTouchedTrigger. |
| 0x16 | editor flag `this+0x3250 == 0` | object vtable +0x500(layer, player +900, 0); object +0x5C0(0); destroyObject; if !hasUniqueCoin then pickupItem; event 0x3E. |
| 0x17 | can activate | capture portal position; set last portal; set transient dual flag at manager +0xA78 to 1; toggleDualMode(object,true,player,false); reset transient flag to 0; shine; object +0x5C0(0); event 0x39. |
| 0x18 | can activate | capture portal position; set last portal; toggleDualMode(object,false,player,false); shine; object +0x5C0(0); event 0x3A. |
| 0x19 | unconditional after canTouch | collidedWithSlope(player, delta, object, false); refresh player rect and cached edges. |
| 0x1A | `this+0x310E == 0` and can activate | playerWillSwitchMode; switchToFlyMode(mode 0x1A,false); shine; activate +0x5F0. |
| 0x1B | can activate | playerWillSwitchMode; switchToRobotMode(player, object flag); shine; activate +0x5F0. |
| 0x1C | can activate | event 0x3B; teleportPlayer; refresh player rect and cached edges. |
| 0x1E | effect-manager trigger ID not already stored | store trigger ID; if object +0x3F4 == 0x4F4 call SpawnTriggerGameObject::updateRemapKeys; object +0x500(layer, player +900,0); event 0x3F if newly triggered; always object +0x5C0(0) and destroyObject. |
| 0x1F | editor flag `this+0x3250 == 0`; effect-manager trigger ID not already stored for activation | store ID; object +0x500(layer, player +900,0); if !hasUniqueCoin then pickupItem; event 0x3E; then object +0x5C0(0) and destroyObject. If already triggered, still performs +0x5C0 and destroyObject. |
| 0x21 | can activate | playerWillSwitchMode; switchToSpiderMode(player, object flag); shine; activate +0x5F0. |
| 0x28 | unconditional after canTouch | PlayerObject::touchedObject. |
| 0x29 | `this+0x310E == 0` and can activate | playerWillSwitchMode; switchToFlyMode(mode 0x29,false); shine; activate +0x5F0. |
| 0x2A | can activate | if object +0x404 clear, layer vtable +0x598(player gravity XOR 1); capture portal position; set last portal; flipGravity(player gravity XOR 1, portal +0x4FE when flag clear); shine; activate +0x5F0; event 0x34. |
| 0x2E | unconditional after canTouch | playerTouchedRing; refresh player rect and cached edges. |

## Important shared details

- Portal position capture uses object vtable slot `+0xC0`; the player stores it at
  `+0x9D8`, and last portal object pointer at `+0xA50`.
- Mode-transition helper order is `playerWillSwitchMode` before the mode change;
  shine and object activation follow the mode-specific call.
- The `+0x5F0` and `+0x5C0` virtual calls are distinct. Do not collapse them
  into one generic activation callback.
- Type `0x1E` destroys the spawn object even when its trigger ID was already
  triggered; only the remap/update/event portion is conditional.
- Type `0x1F` also consumes/destroys when its trigger ID is already stored,
  provided the editor gate passes.
- Type `0x19` and `0x2E` refresh the cached player rectangle/edges before the
  source loop continues. Type `0x1C` reaches the same refresh label after
  teleport.
- Types 0, `0x15`, 2 and `0x2F` are queue cases and do not enter this immediate
  switch. Type `0x27` is an explicit no-op.

## C++ port order

1. Add typed callback seams for portal capture, gravity, mode transitions,
   object activation/consumption, event dispatch, trigger-ID storage and player
   bounds refresh.
2. Implement the straightforward unconditional families (bump, gravity bump,
   ring, trigger, touch).
3. Implement portal/mode cases with exact guards and ordering.
4. Implement coin/spawn-trigger cases last because their consume/destroy and
   unique-ID semantics differ.
5. Add per-type order/guard regression tests before Axmol wiring.

Do not infer missing field names from raw offsets; retain offset annotations in
evidence until the Android ABI/member map is independently corroborated.
