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


## Child-tree and visit path audit (direct AArch64 disassembly)

The following are direct field-offset observations from the original binary:

- `CCNode::childrenAlloc` at `0x00acc8f8` creates a `CCArray` with
  capacity 4 and stores it at `this + 0xd0`, then retains it.
- `CCNode::addChild(child,z,tag)` at `0x00acca7c` ensures the child array
  exists, calls `insertChild`, writes the tag at `child + 0x10`, and sets
  the child's parent through its virtual slot at vtable byte offset
  `0x1e8`. It conditionally enters/runs lifecycle callbacks depending on
  the child's running-state field at `child + 0x34`.
- `CCNode::insertChild` at `0x00acca00` appends through
  `ccArrayAppendObjectWithResize` or the child-aware variant
  `ccArrayAppendObjectWithResizeChild`, selected by the parent's byte flag
  at `this + 0x138`. It then writes the child's z-order at `child + 0x2c`
  via the child vtable slot at byte offset `0x60`.
- `CCNode::detachChild` at `0x00acc920` checks parent's running flag at
  `this + 0x110`, calls child lifecycle hooks when needed, and removes from
  the parent's array using either `CCArray::removeObject` or
  `CCArray::removeObjectAtIndexChild`. The child-aware path uses the
  child's stored index at `child + 0x24`.
- `CCNode::visit` at `0x00acce40` uses the grid pointer at `this + 0xc8`,
  the child array at `this + 0xd0`, and the child's z-order at
  `child + 0x2c` to traverse negative-z children, draw the parent, then
  traverse non-negative-z children.
- The destructor at `0x00acbedc` clears each remaining child's parent
  pointer at `child + 0xd8` before releasing the retained children array.
  This confirms the parent pointer offset `+0xd8`.

### Important correction to the current implementation boundary

The object size `0x140` is proven for the `CCNode::create()` allocation
path, not yet proven as a universal allocation size for every derived class.
The base constructor touches offsets through `+0x139`; derived classes may
allocate larger objects. Treat `0x140` as the minimum/base allocation
observed for this exact factory path, not a universal size for all node
subclasses.

The vtable symbol is 896 bytes (112 64-bit entries); this is the symbol's
byte size, not proof that a compatible replacement may use only those slots.
The address point is `0x01200130` under the Itanium ABI.

These observations are sufficient to define the parent/child storage
relationships, but not yet to implement a drop-in CCNode. The virtual slot
mapping, all lifecycle state semantics, scheduler/action ownership, and
exception/failure paths still require audit.


## CCNode vtable relocation audit

The original ELF's `R_AARCH64_RELATIVE` relocation table was inspected for
`_ZTVN7cocos2d6CCNodeE`. The vtable symbol occupies 896 bytes (112
64-bit words) beginning at `0x01200120`. The Itanium address point is
`0x01200130`, after the two header words; therefore there are **110
callable vtable slots**, not 112. The header constant and regression test
were corrected accordingly.

Selected address-point slot observations (function addresses are ELF
virtual addresses after applying the RELATIVE relocation addend):

| Callable slot | Vtable entry address | Function address | Current identification |
|---:|---:|---:|---|
| 0 | `0x01200130` | `0x00ad2918` | unresolved |
| 1 | `0x01200138` | `0x00acbedc` | CCNode destructor body candidate |
| 2 | `0x01200140` | `0x00acc01c` | unresolved |
| 92 | `0x01200410` | `0x00acce40` | CCNode::visit |
| 93 | `0x01200418` | `0x00acd018` | unresolved |

The `CCNode::visit` slot is directly matched by its known disassembly
entry point. The `addChild` function at `0x00acca7c` is not assumed to
be a vtable entry merely because it is an important method; the slot
mapping must be established from relocations and function bodies.

A relocation at `0x012004a8` is outside the 896-byte vtable symbol and
must not be counted as a CCNode vtable slot. This is why the previous
112-callable-slot interpretation was wrong.

This is still a relocation/address manifest, not a complete named vtable
contract. Each remaining slot must be mapped by disassembling its target
and checking call sites before a compatible vtable can be implemented.
