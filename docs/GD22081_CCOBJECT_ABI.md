# Geometry Dash 2.2081 CCObject ABI slice

Source: ARM64 disassembly and relocation records from the verified
`libcocos2dcpp.so`.

## Verified facts

- `CCObject` constructor: ELF VA `0x00ad2a4c`, symbol size `0x58`.
- `CCObject::release()`: ELF VA `0x00ad2ac4`, symbol size `0x2c`.
- `CCObject::retain()`: ELF VA `0x00ad2af0`, symbol size `0x10`.
- `CCObject::autorelease()`: ELF VA `0x00ad2b00`, symbol size `0x2c`.
- `CCObject::retainCount() const`: ELF VA `0x00ad2b3c`, symbol size `0x08`.
- `CCObject::isSingleReference() const`: ELF VA `0x00ad2b2c`, symbol size `0x10`.
- `CCObject` vtable symbol: ELF VA `0x01200a60`, size `0x60`; the object vptr
  is an ABI address point, not the beginning of the vtable symbol.

## Field and dispatch evidence

The constructor writes the initial reference count `1` at object offset
`+0x14`. `retain()`, `release()`, `retainCount()`, and
`isSingleReference()` all access the same 32-bit field at `+0x14`.

The release disassembly performs this exact sequence:

1. Load the 32-bit count from `[this + 0x14]`.
2. Subtract one and store it back to `[this + 0x14]`.
3. If the new count is nonzero, return.
4. If the new count is zero, load the object's vptr and call the function pointer
   at `[vptr + 0x10]`.

The vtable relocation entries identify the function at that address as
`CCObject::~CCObject()` deleting-destructor entry (D0, ELF VA
`0x00ad2a28`). The complete destructor is at `0x00ad2970`. Calling the
deleting-destructor entry preserves the original destructor and original
`operator delete` path.

The constructor also writes other fields at offsets `+0x08`, `+0x0c`,
`+0x10`, `+0x18`, `+0x20`, `+0x24`, `+0x2c`, `+0x30`, and `+0x34`.
They remain opaque in the compatibility prefix; no semantics are assigned to
those values.

## Falkana implementation slice

`EngineAdapter/Gd22081CocosObjectAbi.h` records the verified 0x38-byte
`CCObject` prefix, compile-time offsets, and narrow retain/release/count
adapters. The release adapter dispatches through vtable slot 2 at the object's
vtable address point, matching the native `[vptr + 0x10]` call.

The regression test uses a fake deleting-destructor callback to verify:
- reference count starts from the supplied native state;
- retain increments the 32-bit count;
- release decrements without destroying while the count is nonzero;
- release dispatches the deleting destructor exactly when the count reaches 0.

## Deliberate boundary

This does not yet patch the original ELF, intercept live `CCObject` calls, or
replace `CCPoolManager`. `autorelease()` remains on the original implementation
because it enters `CCPoolManager::sharedPoolManager()->addObject()`; pool
ownership, pool drain order, and destructor timing must be mapped before that
path is replaced. The prefix also does not claim a complete derived-class
layout.


## Autorelease-pool ABI evidence (2026-12-06)

Exact ARM64 symbol ranges and disassembly were exported from the hash-verified
2.2081 APK in workflow run `47587001468`, artifact
`cocos-runtime-abi-disassembly` (SHA-256
`d66c1eeb19b1ed90ad84633324946923b7e1079f5e311884a8fbddf6f164f7c5`).

Verified field and behavior findings:

- `CCObject` constructor initializes the 32-bit field at `+0x18` to zero.
- `CCObject::~CCObject` checks `[this + 0x18]`; when nonzero it calls
  `CCPoolManager::sharedPoolManager()->removeObject(this)`.
- `CCAutoreleasePool` stores its `CCArray*` at `+0x38`; the pool object is
  0x40 bytes in this ABI slice.
- `CCPoolManager` stores its pool array at `+0x00` and current pool at
  `+0x08`; the manager object is 0x10 bytes in this ABI slice.
- Pool `addObject` first adds the object to the array, increments the object's
  `+0x18` autorelease-pool counter, then calls `CCObject::release()`.
- Pool `clear` decrements each stored object's `+0x18` counter before the
  array releases its retained entries.
- `push` creates and appends a pool; `pop` clears the current pool and
  removes it only when the stack contains more than the root pool.
- `getCurReleasePool` lazily pushes a pool if no current pool exists.
- The manager's destructor finalizes all pools and releases the root pool.

Falkana now records the verified `+0x18` field as
`CCObjectPrefix::autoreleasePoolCount` and implements
`Gd22081AutoreleasePoolAdapter` with nested-pool, duplicate-entry, and
retain/release regression tests. This adapter reproduces the observed lifetime
semantics with Falkana-owned storage; it is **not** a claim that the native
`CCArray` binary layout or complete Cocos vtables have been implemented.
