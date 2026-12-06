# Geometry Dash 2.2081 ARM64 CCNode layout evidence

Source: original uploaded `libcocos2dcpp.so`
ELF Build ID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
Architecture: AArch64 / ELF64.

## Allocation size

`cocos2d::CCNode::create()` at `0x00acc868` loads `0x140` into x0
immediately before calling operator new. It then calls the constructor at
`0x00acc664`. This establishes a 0x140-byte allocation for this class.

The constructor's last byte store is at `this + 0x139`; its observed stores
also cover the base `CCObject` at +0x00, transform/point/size regions from
+0x38, pointer slots beginning +0xc0, and a component-container pointer at
+0x130. The complete meaning of every field has not yet been recovered.

## Destructor evidence

The complete destructor body begins at `0x00acbedc`. It reads/releases
several pointer slots, invokes the component-container virtual operation
through the pointer at +0x130, and inspects the child array pointer at +0xd0.
During child teardown it clears a 64-bit field at child +0xd8. These are
offset observations, not a complete ownership specification.

## Vtable

ELF symbol table:
- `_ZTVN7cocos2d6CCNodeE` (vtable for cocos2d::CCNode): address
  `0x01200120`, size `896` bytes.
- `_ZTIN7cocos2d6CCNodeE` (typeinfo): address `0x012000d0`, size
  `24` bytes.

The Itanium ABI address point is +0x10 from the vtable symbol start:
`0x01200130`. The 896-byte symbol occupies 112 pointer-sized slots.

## Compatibility boundary

The ABI envelope in `Gd22081CCNodeAbi.h` deliberately keeps all bytes after
the verified 0x38-byte CCObject base opaque. Do not instantiate this as a
drop-in CCNode, call its virtual methods, or claim full compatibility yet.
Before implementation, audit the vtable slot order, every constructor /
destructor access, child ownership, scheduler/action lifecycle, and the
original call sites. The 0x140 size is directly confirmed by CCNode::create.
