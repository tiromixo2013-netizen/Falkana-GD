# PlayerObject::updateSpecial(float) exact port

Native source: Geometry Dash 2.2081 ARM64 `libcocos2dcpp.so`.
- ELF VA: `0x00622b40`
- Symbol extent: 132 bytes (`0x84`)
- Literal interval at ELF VA `0x00622bc4`: IEEE-754 `0.01f`
- Native history capacity: 200 entries

## Verified instruction behavior

The 33-instruction body:
1. Loads the float accumulator from `PlayerObject +0xaa8` and signed history index from `+0xa8c`.
2. Adds the incoming `dt` to the accumulator and compares against the literal `0.01f`.
3. If the comparison is greater-or-equal, increments the index exactly once and subtracts `0.01f` exactly once. This is not a catch-up loop, even when `dt` exceeds multiple intervals.
4. Loads the history-buffer pointer from `+0xa90`.
5. Loads the 32-bit word at `PlayerObject +0x50` and stores that word unchanged at signed `index % 200`.

The modulo is implemented by the native signed multiply/shift sequence using magic constant `0x51eb851f`; the C++ port uses signed remainder by 200, which has the same result for valid nonnegative history indices.

## Port boundary

`Gd22UpdateSpecial` reproduces accumulator, one-step index advance, signed ring slot, and raw 32-bit history-word write. The adapter receives the raw `+0x50` word from its caller; it does not reinterpret that word as a float or assert a semantic field name. Its fixed `std::array` is a typed backing store for the native pointer at `+0xa90`, not a claim about the original object allocation layout.

Dedicated tests cover below-threshold, threshold-crossing, large-dt single-advance behavior, ring wrap at 200, raw-word preservation, and the typed adapter. This does not yet wire the routine into the production player update or install simulation phase callbacks.
