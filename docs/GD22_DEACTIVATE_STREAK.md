# GD 2.2081 deactivateStreak control-flow port

Native function: `PlayerObject::deactivateStreak(bool)`  
ELF VA: `0x006299a0` (Ghidra VA `0x007299a0`).

The normalized decompilation and ARM64 fallback agree on this sequence:

1. Compare byte `PlayerObject + 0x901` with the boolean argument. If the byte is less than or equal to the argument, call `CCMotionStreak::stopStroke` on the object at `+0x780`.
2. If byte `+0x950` is zero, return.
3. Otherwise clear byte `+0x950`.
4. If byte `+0x7c4` is zero, tail-call `fadeOutStreak2` with the constant at `0x00729a10`; otherwise use the constant at `0x00729a0c`.

`Gd22DeactivateStreak::apply` ports the branch ordering and the `+0x950` state write.
It returns an effect plan so the engine adapter can issue the native streak calls
in order. The two fade constants are intentionally identified by address only;
their numeric values and timing interpretation are not inferred here.

Boundary: this does not yet invoke Axmol/Cocos streak objects, `stopStroke`, or
`fadeOutStreak2`. It is a tested typed control-flow/state port, not live
render-effect integration or a raw PlayerObject memory binding.
