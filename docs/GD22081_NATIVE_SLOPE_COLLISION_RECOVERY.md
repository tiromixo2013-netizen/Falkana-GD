# GD 2.2081 Native Slope Collision Recovery

Source binary: Android ARM64 `libcocos2dcpp.so`, SHA-256
`0926fc6ea6802128f057008b7840708c46765acb8df57d1968c966e41d72089d`,
ELF build ID `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`.

Function: `PlayerObject::collidedWithSlopeInternal(float, GameObject*, bool)`
- ELF VA: `0x006374a8`
- Size: 4332 bytes
- This note is a disassembly recovery record. It is not a port or a claim of playable integration.

## Entry conditions and geometric inputs

1. The final boolean argument is normalized to a byte. When false, control branches to `PlayerObject::preSlopeCollision(float, GameObject*)` at `0x00633270`; the slope-specific path below is gated by true.
2. The routine obtains copies of the player's rectangle through player vtable slot `0x520` and the slope object's rectangle through object vtable slot `0x520`.
3. It reads slope object byte `GameObject +0x428`, player byte `PlayerObject +0xb40`, and player double `+0xac8`. The latter participates in a sign test that can invert the local slope orientation decision.
4. It calls `GameObject::slopeFloorTop()` at `0x006479d0`, obtains current object position through vtable slot `0x540`, and subtracts the object's last position. Thus slope handling explicitly considers object movement.
5. Player sideways state `+0x99b`, gravity-flipped state `+0x997`, speed-like float `+0x9cc`, scale-like double `+0x798`, and the input float are used in the initial direction/velocity tests.
6. When the ordinary slope route is active, it normalizes the slope object's movement components against the computed scale/speed term, then obtains the current and last object positions again for the subsequent relative-motion calculation.

## Slope surface and player overlap

- The routine uses `cosf` on the player's rotation field at `+0x908` to derive a half-height/extent term.
- It constructs a temporary rectangle with `CCRect(float,float,float,float)` and tests it against the player's rectangle with `CCRect::intersectsRect`.
- It reads the slope angle through `GameObject::getSlopeAngle()` at `0x00645eb4`, then uses `cosf` again to scale the relevant half-extent.
- It evaluates the surface height using `GameObject::slopeYPos(float)` at `0x006479f4`; additional branches use `slopeFloorTop()`, and slope rectangle min/max Y.
- The routine has separate branches for `PlayerObject +0x989`, `+0x988`, `+0xb40`, `+0x997`, `+0x99b`, `+0x95d`, `+0x991`, `+0x992`, `+0x994`, and `+0x9f4`. These are not interchangeable booleans: the code uses them in distinct gates and mode-specific branches.
- A player-side integer at `+0x678` is compared with the slope object's word at `+0x384` in a special route. The object word's full semantic meaning is still unresolved.

## Confirmed response/helper calls

The slope routine directly calls the following original methods in its response branches:

| Native helper | ELF VA | Role established by symbol/callsite |
|---|---:|---|
| `preSlopeCollision(float, GameObject*)` | `0x00633270` | Entry path when final boolean is false |
| `flipMod()` | `0x00623f90` | Gravity/direction modifier in slope response |
| `setYVelocity(double, int)` | `0x00622ad0` | Applies a selected vertical velocity and reason code |
| `updateCollide(PlayerCollisionDirection, GameObject*)` | `0x00624310` | Updates collision-direction bookkeeping |
| `isFlying()` | `0x006253bc` | Mode gate |
| `isSafeFlip(float)` | `0x00629aa0` | Safe-flip gate |
| `isSafeMode(float)` | `0x00629af8` | Safe-mode gate |
| `stopRotation(bool, int)` | `0x00622ecc` | Rotation response |
| `runBallRotation(float)` | `0x00624490` | Ball-mode rotation response |
| `hitGround(GameObject*, bool)` | `0x0062cfd0` | Ground response |
| `updateSlopeRotation(float)` | `0x00625b90` | Slope rotation update |

It also indexes a native map keyed by integer values at `0x00633060` and `0x00633bd8`; the former stores `GameObject*` values and the latter stores `GJPointDouble` values. These map operations are part of native slope behavior and must not be dropped in a simplified port.

## Important implementation conclusions

- Slope collision is not a single line-vs-AABB check. It uses object floor-top classification, moving-object delta, player orientation, gravity/sideways modes, slope angle, slopeYPos, surface bounds, map-backed per-object state, and multiple response helpers.
- The boolean argument selects a materially different entry path.
- `GameObject::slopeYPos(float)` and `getSlopeAngle()` must be recovered with their exact receiver ABI and field dependencies before reimplementation.
- The response calls mutate the original `PlayerObject`; invoking them against an Axmol presentation object would be invalid.
- The native code calls original Cocos rectangle/point constructors, intersection helpers, and player position virtuals. A replacement must route these through a verified compatibility facade or implement ABI-correct equivalents.
- No slope logic has yet been ported, compiled, or run in Falkana. This recovery does not establish that gameplay is playable.
