# GD 2.2081 stopRotation direct port

Source: `PlayerObject::stopRotation(bool)`  
Android ARM64 ELF: `0x00622ecc`  
Ghidra VA: `0x00722ecc`  
Native body size: 20 bytes.

The verified ARM64 body performs four stores and returns:
- byte zero at `PlayerObject + 0x708`
- byte zero at `PlayerObject + 0x709`
- byte zero at `PlayerObject + 0x658`
- float zero at `PlayerObject + 0x700`

The boolean argument is not read by the native body. The typed port
`Gd22StopRotation` applies exactly those four state writes and has no
render-node, action-manager, or animation side effects beyond them.

Boundary: this is an exact isolated state-write port. It is not a raw
`PlayerObject` memory binding and is not yet called from a live gameplay
callback. The caller must map the four verified fields into the typed state.
