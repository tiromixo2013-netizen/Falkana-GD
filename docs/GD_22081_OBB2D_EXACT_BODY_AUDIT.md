# Geometry Dash 2.2081 — OBB2D::overlaps1Way exact-body audit

Date: 2026-12-05

## Source confirmation

The exact-range ARM64 artifact already contains the complete symbol-bounded body:

- Function: `OBB2D::overlaps1Way(OBB2D*)`
- ELF VA: `0x0058da54`
- ELF size: `508` bytes
- Stop: `0x0058dc50`
- Artifact: `gd2081-exact-gameplay-ranges`
- Artifact ID: `15916480982`
- Source APK SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`

This proves the function body was already extracted. Do not schedule another extraction for this symbol unless the stored artifact is found to be corrupt or incomplete.

## Exact instruction-level data access

Receiver is `x0`; argument `OBB2D*` is `x1`.

### Receiver loads

| Offset from x0 | Instruction type | Register |
|---:|---|---|
| +380 | float | s0 |
| +384 | float | s7 |
| +388 | float | s0 (second projection phase) |
| +392 | float | s5 |
| +416 | double | d6 |
| +424 | double | d3 |

### Argument loads

| Offset from x1 | Instruction type | Register / use |
|---:|---|---|
| +316 | float | s1 |
| +320 | float | s18 |
| +324 | float | s4 |
| +328 | float | s17 |
| +332 | float | s2 |
| +336 | float | s16 |
| +340 | float | s19 |
| +344 | float | s20 |

The function forms four dot-product-like scalar values per projection phase using AArch64 `FMUL` and `FMADD`, then converts each result from single precision to double precision before ordered comparisons. The body contains two projection phases, corresponding to the two receiver-side axis pairs loaded from offsets +380/+384 and +388/+392.

## Control-flow facts to preserve

- The function uses `FCMPE` comparisons and condition-code branches; do not replace them with an unordered/epsilon-based generic comparison.
- The first projection phase uses `d6` and `d3` as comparison bounds and includes explicit `+1.0` operations in double precision on selected paths.
- The second projection phase repeats the four-corner projection pattern using the second receiver axis pair.
- The function has multiple early `false` returns (`w0=0`) and a final condition-code-derived boolean return.
- NaN/unordered comparison behavior is observable through the ARM64 condition flags; a C++ translation must account for it deliberately.
- Keep single-precision multiplication/FMA behavior and the explicit float-to-double conversions in the same sequence. Do not silently promote all inputs to double or replace FMA with separate multiply/add operations if bit-level parity is required.


## Related original OBB entry point found in the same exact-range artifact

The same artifact also contains:

- `GameObject::calculateOrientedBox()`
- ELF VA: `0x00647c00`
- ELF size: `64` bytes

Its complete body is:

```asm
0x647c00  stp x29, x30, [sp, #-32]!
0x647c04  mov w2, #1
0x647c08  mov x29, sp
0x647c0c  ldr x1, [x0]
0x647c10  str x19, [sp, #16]
0x647c14  mov x19, x0
0x647c18  strb w2, [x0, #744]
0x647c1c  ldr x1, [x1, #1552]   // vptr-relative slot 0x610
0x647c20  blr x1               // updateOrientedBox()
0x647c24  ldr x1, [x19]
0x647c28  mov x0, x19
0x647c2c  ldr x1, [x1, #1312]  // vptr-relative slot 0x520
0x647c30  blr x1               // getObjectRect()
0x647c34  ldr x19, [sp, #16]
0x647c38  ldp x29, x30, [sp], #32
0x647c3c  ret
```

This proves the wrapper sets the dirty/needs-recalculation byte at `this + 744`, dispatches virtual `updateOrientedBox()`, then dispatches virtual `getObjectRect()`. It does **not** expose the body that writes the OBB fields consumed by `overlaps1Way`; those virtual implementations and their field writers remain to be recovered from the existing symbol/vtable and disassembly artifacts.

## Full OBB function family confirmed in ELF symbols

The existing physics symbol inventory also confirms these exact original ELF bodies. Their ranges have now been added to the narrow exact-range export workflow in Falkana-GD-Assets commit `b9021f19d12a96904c69d914e3901fcc8746d1bf957fd98ec53a111c0538bf34` (run `47490717855`):

| Function | ELF VA | Size |
|---|---:|---:|
| `OBB2D::orderCorners()` | `0x0058d44c` | 548 |
| `OBB2D::init(CCPoint,float,float,float)` | `0x0058d83c` | 168 |
| `OBB2D::computeAxes()` | `0x0058d340` | 268 |
| `OBB2D::getBoundingRect()` | `0x0058dc94` | 256 |
| `OBB2D::overlaps(OBB2D*)` | `0x0058dc50` | 68 |
| `OBB2D::create(CCPoint,float,float,float)` | `0x0058d8e4` | 368 |
| `OBB2D::calculateWithCenter(CCPoint,float,float,float)` | `0x0058d670` | 460 |
| `OBB2D::overlaps1Way(OBB2D*)` | `0x0058da54` | 508 |
| `GameObject::updateOrientedBox()` | `0x00647fdc` | 428 |
| `GameObject::getOrientedBox()` | `0x00647c40` | 56 |
| `PlayerObject::getOrientedBox()` | `0x006208a4` | 44 |

The addresses and sizes above are verified against the original ELF dynamic symbol table. The new workflow run must complete before claiming the instruction bodies are present in a newly generated exact-range artifact. No OBB routine has yet been ported into Falkana.

## Exact-range export completed for the full OBB family

The narrow export workflow completed successfully:

- Workflow run: `47490717855`
- Artifact ID: `15920117930`
- Artifact digest: `sha256:641004fe0954864d1b7217a2709e4253ce9bb4c1363e7b41e6884e1a5397ceb8`
- The artifact contains exact symbol-bounded ARM64 disassembly for all 11 functions in the table above, including `GameObject::updateOrientedBox`, both `getOrientedBox` accessors, and the full OBB helper family.

### Additional layout evidence from the extracted bodies

- `OBB2D::calculateWithCenter` writes four `CCPoint` corner values at receiver offsets `+0x13c`, `+0x144`, `+0x14c`, and `+0x154`, then calls `computeAxes()` and `orderCorners()`.
- `OBB2D::computeAxes` constructs two receiver-side axis vectors beginning at `+0x17c` and `+0x184). It iterates over those two 8-byte vector entries, computes their squared lengths, forms a reciprocal scalar, scales the vector, and stores a double-precision projection-related value at an additional offset from each vector entry. Keep the exact instruction order and float/double conversions when porting.
- `GameObject::updateOrientedBox` reads the cached OBB pointer at `GameObject + 0x2e0` (decimal +736), uses a dirty byte at `+0x351` (decimal +849), obtains the object's box offset, computes its center and dimensions/angle inputs from the object's fields, then either updates the existing OBB via `calculateWithCenter` or creates and retains a new OBB via `OBB2D::create`.
- `GameObject::calculateOrientedBox` sets byte `+0x2e8` (decimal +744), dispatches `updateOrientedBox` through vptr-relative slot `0x610`, then dispatches `getObjectRect` through slot `0x520`.

The above are raw offset/control-flow facts. Do not rename the OBB axis/projection fields or infer a complete `GameObject` layout from these isolated accesses. In particular, correlate every projection-related read/write across `computeAxes`, `overlaps1Way`, constructors, and object update paths before writing the final typed struct.

## Correction from direct instruction re-audit — +424 is resolved

The earlier interpretation of the `computeAxes()` loop omitted that the loop increments its axis pointer **before** the projection value is stored. The exact sequence is:

- Axis records begin at receiver offsets `+0x17c` (380) and `+0x184` (388).
- The pointer is incremented by 8 before `stur d0, [x19, #28]`.
- Iteration one therefore stores the first double at receiver `+416`.
- Iteration two stores the second double at receiver `+424`.
- The loop exits after the second store when the incremented pointer reaches `+0x18c` (396).

This exactly accounts for both loads in `overlaps1Way()`: the two projection bounds are the doubles at +416 and +424. They are not an unexplained/uninitialized field pair.

Constructor evidence is consistent: `create()` allocates 440 bytes and zeroes the full object, initializes the two axis records, then `init()` calls `calculateWithCenter()`; that calls `computeAxes()` and `orderCorners()`. Every normal created/updated OBB therefore receives both projection-cache writes before collision testing.

The earlier +424 blocker is closed. OBB2D's field layout is sufficiently resolved to begin a typed port, but the SAT branch graph, corner ordering, floating-point edge cases, and integration are still not ported or parity-tested.

## Porting status and boundary

**Extracted: yes. Decompiled to portable source: no. Ported into Falkana: no.**

The offsets above are raw object-layout evidence, not yet a fully typed `OBB2D` structure definition. Before a direct C++ port:
1. Correlate the receiver fields with the OBB constructor/update code and every writer to offsets +380, +384, +388, +392, +416, and +424.
2. Correlate the eight argument floats with the OBB corner/axis generation code.
3. Translate the exact branch graph, preserving NaN and inclusive/exclusive boundary behavior.
4. Add reference tests for separated boxes, overlap, containment, touching edges, rotated boxes, reversed receiver order, degenerate axes, and non-finite inputs.
5. Confirm both directional calls in `collisionCheckObjects` are retained. This method is one-way; the caller performs the opposite direction separately.

Do not substitute Falkana's current AABB `ObjectCollision` or `CollisionPass` helpers and call them OBB parity.

## Caller evidence

In `GJBaseGameLayer::collisionCheckObjects` (ELF `0x0088b734`, size 4132), the extracted call path invokes the two directional `OBB2D::overlaps1Way` tests at callsites `0x88ba18` and `0x88ba70`. Both directions matter and must remain in the same control-flow position relative to object filters, activation checks, OBB updates, and type-specific rectangle handling.

## Next action

Do not re-extract the function. Inspect the original OBB constructor/update routines and field writers from the already exported exact-range and symbol/relocation artifacts, then create a typed adapter and differential tests before adding the function to `Gd22VerifiedPhysics`.

## Direct port update — OBB2D::orderCorners

The exact `orderCorners()` body at `0x58d44c` (548 bytes) is now represented by `gd22ObbOrderCorners()` in `Core/Gd22ObbProjection.h`. It selects the upper and lower corner pairs and emits clockwise order. It assumes the exact winding produced by `calculateWithCenter`; it is not a generic point-cloud sorter. Tests cover axis-aligned and equal-height pairs. Non-finite/NaN branch parity and live GameObject integration remain open.

## Direct port update — calculateWithCenter and orderCorners

The exact `calculateWithCenter` body at `0x58d670` (460 bytes) is now translated to `gd22ObbCalculateCorners()`: it computes `cosf/sinf`, scales the two perpendicular axes by half-width/half-height, and constructs the four raw corners in the original winding. `gd22ObbBuildGeometry()` then calls `gd22ObbComputeAxes()` followed by `gd22ObbOrderCorners()`, matching the original call order. Both raw and ordered corners are retained. This does not yet implement object allocation/init or the GameObject dirty/cache update path.

## Direct port update — getBoundingRect

`OBB2D::getBoundingRect()` at `0x58dc94` (256 bytes) is now ported as `gd22ObbGetBoundingRect()`. The source initializes all four extrema to 0.0 and updates minima when the current minimum is zero, so all-negative inputs retain zero as the max X/max Y bound. Falkana deliberately preserves this behavior rather than substituting conventional min/max. Tests cover positive and all-negative corner sets.
