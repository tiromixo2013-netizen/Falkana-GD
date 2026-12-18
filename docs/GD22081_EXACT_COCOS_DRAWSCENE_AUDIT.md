# Geometry Dash 2.2081 — exact retail Cocos drawScene audit

Date: 2026-12-18

## Source identity

This audit was produced from the original ARM64 retail Geometry Dash 2.2081
`lib/arm64-v8a/libcocos2dcpp.so` recovered from the immutable APK artifact.
The APK hash recorded by the extraction workflow is:

`51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`

ELF symbol table confirms:

| Function | ELF VA | Size |
|---|---:|---:|
| `cocos2d::CCDirector::drawScene()` | `0x00ad7590` | 256 bytes |
| `cocos2d::CCDirector::calculateDeltaTime()` | `0x00ad6144` | 232 bytes |
| `cocos2d::CCDirector::setNextScene()` | `0x00ad7260` | 372 bytes |
| `cocos2d::CCNode::visit()` | `0x00acce40` | 348 bytes |
| `cocos2d::CCSprite::draw()` | `0x00b15700` | 284 bytes |

These are exact symbol ranges and AArch64 instructions from GD 2.2081, not
inferred from an older Cocos fork.

## Exact drawScene control-flow summary

The 256-byte function at `0xad7590` has this observed sequence:

1. Calls `CCDirector::calculateDeltaTime()`.
2. Reads a director byte at `this + 0xf8`.
   - If nonzero, it loads the object pointer at `this + 0xb8` and, if
     non-null, calls its vtable entry at byte offset `0xb0` with no explicit
     argument. It then calls `glClear(0x4100)`.
   - If zero, it loads the object pointer at `this + 0x68`, loads the float
     at `this + 0xa0`, and invokes vtable byte offset `0x28` with that
     delta. It then branches into the common scene-render path.
3. If `this + 0x110` is non-null, calls `CCDirector::setNextScene()`.
4. Calls `kmGLPushMatrix()`.
5. Loads the node pointer at `this + 0x108`; if non-null, invokes its vtable
   entry at byte offset `0x2e0`.
6. Loads the node pointer at `this + 0x150`; if non-null, invokes the same
   vtable byte offset `0x2e0`.
7. If the byte at `this + 0xd1` is nonzero, calls
   `CCDirector::showStats()`.
8. If the byte at `this + 0x168` is nonzero, calls
   `CCDirector::showFPSLabel()`.
9. Calls `kmGLPopMatrix()`.
10. Increments the 32-bit frame counter at `this + 0xfc`.
11. Loads the object pointer at `this + 0xb8` and, if non-null, invokes its
    vtable entry at byte offset `0x20`.
12. If the byte at `this + 0xd1` is nonzero, tail-branches to
    `CCDirector::calculateMPF()`; otherwise returns.

The getter symbols independently confirm `CCDirector::getScheduler()` reads
`this + 0x68`, `getDeltaTime()` reads the float at `this + 0xa0`, and
`getNotificationNode()` reads `this + 0x150`. Thus the `+0x68` branch is
confirmed as `CCScheduler::update(delta)`. The `+0x108` pointer is the
running-scene slot used by this function, while `+0x150` is the confirmed
notification node. The concrete object type and purpose of `this + 0xb8`,
and the meaning of the `+0xf8` flag, still require constructor/field and
vtable cross-checks; do not label them from offset intuition alone.


## Director lifecycle field cross-check (same retail ELF)

The constructor/init and lifecycle methods resolve the two previously unknown
fields in the `drawScene()` branch:

- `CCDirector::init()` at `0xad5e20` initializes
  `this + 0xb8` to null and `this + 0xf8` to false.
- `CCDirector::setOpenGLView(CCEGLView*)` at `0xad7830`
  compares the incoming view against `this + 0xb8`, releases the
  previous view through its virtual destructor when present, and stores the
  new view there. Therefore `this + 0xb8` is the
  `CCEGLView*` owned by the director.
- `CCDirector::pause()` at `0xad73d4` checks
  `this + 0xf8`, invokes a director virtual timing callback
  with `0.25`, saves the previous timing value, and sets the byte
  to true.
- `CCDirector::resume()` at `0xad7418` checks the same
  byte, restores the saved timing value, refreshes the time base, clears the
  delta-time fields and sets the byte to false.

Consequently the paused branch of `drawScene()` calls the
`CCEGLView` vtable entry at byte offset `0xb0` when the
view exists, then performs `glClear(0x4100)`. The non-paused branch
updates `CCScheduler` with the current delta time before scene
transition and visit traversal. The exact target behind the pause/resume
virtual timing callback at vtable byte offset `0x60` remains to be mapped. This field mapping is confirmed by direct
retail method cross-references; it is not inferred from field offsets.

## Exact scene traversal boundary

`CCNode::visit()` at `0xacce40` is the virtual method reached through the
`+0x2e0` call above. The body:

- returns immediately when the node visibility byte at `this + 0x11e` is false;
- pushes the model-view matrix and applies the node transform;
- runs grid `beforeDraw()` / `afterDraw()` hooks when a grid is active;
- invokes the node's virtual draw entry at vtable byte offset `0x2d8`;
- traverses children held by the child-array object at `this + 0xd0`;
- visits negative-z children before the node draw call and remaining children
  after it, preserving the original child ordering.

This is the scene graph traversal that a Vulkan snapshot builder must
reproduce. It is not sufficient to enumerate only sprites or to draw all
children in arbitrary container order. Visibility, transforms, grid effects,
z-order and the node draw phase all affect output.

## Sprite draw path evidence

`CCSprite::draw()` at `0xb15700` confirms the stock sprite renderer is GLES:

- checks sprite render/visibility flags;
- enables the configured GL server state;
- uses the sprite's GL program and built-in uniforms;
- applies its blend function;
- binds the texture;
- configures position, UV and color vertex attributes;
- issues `glDrawArrays(GL_TRIANGLE_STRIP, 0, 4)`;
- increments the global draw count.

This establishes a concrete first Vulkan renderer vertical slice: reproduce
CCSprite's quad, texture, UV, vertex color/opacity, blend state and draw order
from live Cocos objects. It does not yet cover labels, particles, grids,
clipping/stencil, render textures, custom shaders or other node subclasses.

## Safe Geode takeover implications

- The existing Geode `CCDirector::drawScene()` hook is at the correct high-level
  boundary, but simply skipping the original method would also skip delta-time
  calculation, the conditional update callback, scene transitions, frame
  accounting and optional stats/MPF work.
- Calling the original method and drawing Vulkan afterward is not a takeover:
  the original GLES scene has already been rendered and presented.
- Do not manually call private methods or indirect vtable slots using guessed
  offsets from a hook. First resolve the director field types, exact callback
  targets, lifecycle ownership, and Geode SDK ABI for this retail build.
- A safer incremental design is to build and validate a read-only scene
  snapshot from the original Cocos graph while the original renderer remains
  active. Render that snapshot into an offscreen Vulkan target first, compare
  against the GLES frame, and only then implement a reversible presentation
  handoff.
- Never route gameplay updates, collisions, triggers or object mutation to
  renderer worker threads.

## Current status

This is the first exact 2.2081 `drawScene()` and scene-traversal disassembly
audit in the repository. It resolves the earlier blocker that only an older
Cocos fork reference was available.

It does **not** mean a Vulkan scene renderer exists, that the Geode hook has
been changed, that EGL has been released, or that a `.geode` has been built.
The backend remains a clear-only Vulkan prototype. No build or target-device
test is claimed by this audit.
