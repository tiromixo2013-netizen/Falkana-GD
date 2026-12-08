# GD 2.2081 activateStreak control-flow port

Native function: `PlayerObject::activateStreak()`  
ELF VA: `0x006295b0` (Ghidra VA `0x007295b0`), exact ELF symbol size: 224 bytes.

The normalized Ghidra decompilation and ARM64 fallback agree on the activation gate and ordered effects:

1. Call `levelFlipping(this)`; activation proceeds only when it returns false.
2. Require `GameManager::sharedState()[+0x25a] == 0`.
3. Require `PlayerObject[+0x70b] == 0`.
4. Set `PlayerObject[+0x950] = 1`, then call `CCMotionStreak::resumeStroke` on `this[+0x780]`.
5. If `this[+0x994] != 0`, copy the player's virtual position result (vtable slot offset `+0xc0`) into the point at `HardStreak[+0x1a8]`, stop all actions on `this[+0x790]`, invoke its virtual slot at vtable offset `+0x380` with `-1`, then call `HardStreak::resumeStroke`.

`Gd22ActivateStreak::apply` ports the branch gate, `+0x950` state write, and ordered side-effect plan. The vtable slot at `+0x380` is intentionally kept opaque; no guessed method name is assigned to it.

Boundary: this is a tested typed control-flow/state port. It does not bind raw PlayerObject memory or execute Cocos/Axmol streak operations. Live effect integration remains separate.
