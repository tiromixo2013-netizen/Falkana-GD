# Geometry Dash 2.2081 Cocos ABI: first class map

All addresses below are ELF virtual addresses from the exact ARM64
`libcocos2dcpp.so` symbol table. They are symbol boundaries, not source
reconstruction and not yet safe patch locations.

## Vtable symbol map

| Class | Vtable ELF VA | Symbol size |
|---|---:|---:|
| `cocos2d::CCObject` | `0x01200a60` | `0x60` |
| `cocos2d::CCNode` | `0x01200120` | `0x380` |
| `cocos2d::CCScene` | `0x01205680` | `0x380` |
| `cocos2d::CCDirector` | `0x01200e00` | `0x130` |
| `cocos2d::CCScheduler` | `0x011fb160` | `0x60` |
| `cocos2d::CCTexture2D` | `0x0121a220` | `0xb8` |
| `cocos2d::CCGLProgram` | `0x01218270` | `0x60` |
| `cocos2d::CCSprite` | `0x01218510` | `0x588` |
| `cocos2d::CCActionManager` | `0x011fef30` | `0x60` |

The symbol size is the size of the vtable object, not the C++ instance size.
It must not be interpreted directly as a count of callable slots: the Itanium
C++ ABI vtable contains offset-to-top and RTTI entries as well as function
pointers, and multiple-inheritance classes can contain secondary vtables.

## First verified function-symbol boundaries

| Function | ELF VA | Size |
|---|---:|---:|
| `CCObject::release()` | `0x00ad2ac4` | `0x2c` |
| `CCObject::retain()` | `0x00ad2af0` | `0x10` |
| `CCObject::autorelease()` | `0x00ad2b00` | `0x2c` |
| `CCObject::retainCount() const` | `0x00ad2b3c` | `0x08` |
| `CCNode::addChild(CCNode*, int)` | `0x00aca9c0` | `0x20` |
| `CCNode::addChild(CCNode*)` | `0x00aca9e0` | `0x24` |
| `CCNode::removeChild(CCNode*)` | `0x00acaa74` | `0x20` |
| `CCNode::onEnter()` | `0x00acd2d8` | `0xd8` |
| `CCNode::onExit()` | `0x00acd3f4` | `0xb0` |
| `CCNode::visit()` | `0x00acce40` | `0x15c` |
| `CCNode::update(float)` | `0x00acc080` | `0x84` |
| `CCNode::nodeToParentTransformFast()` | `0x00acc104` | `0x4b0` |
| `CCDirector::drawScene()` | `0x00ad7590` | `0x100` |
| `CCDirector::setOpenGLView(CCEGLView*)` | `0x00ad7830` | `0xcc` |
| `CCScheduler::update(float)` | `0x00ab267c` | `0x30c` |
| `CCTexture2D::initWithData(...)` | `0x00b31904` | `0x27c` |
| `CCGLProgram::use()` | `0x00b10e78` | `0x08` |

The short `CCGLProgram::use()` and `CCNode::draw()` symbols are not evidence
that their complete behavior is trivial; they may delegate through state,
virtual dispatch, or renderer command objects.

## Replacement order suggested by this map

1. **Object lifetime contract:** map the full `CCObject` layout, retain count,
   autorelease-pool behavior, destructor path, and allocator ownership. Do not
   replace `retain/release` until allocations and cross-library ownership are
   understood.
2. **Scene graph contract:** map `CCNode` fields and vtable slots, then lifecycle,
   child ownership/order, transforms, visit traversal, and scheduled updates.
3. **Director/scheduler contract:** recover frame-loop ownership, delta-time
   calculation, scene switching, scheduler ordering, pause/resume, and callback
   semantics.
4. **Renderer/texture contract:** map texture/program/renderer state and route
   the 84 imported GLES calls to the Vulkan-backed compatibility implementation.
5. **Incremental redirection:** redirect only functions whose ABI, side effects,
   and fallback behavior are verified. Preserve the original body for
   unsupported paths.

## Explicitly not inferred

This symbol map does not provide C++ instance sizes, field offsets, full
vtable slot meanings, calling-site coverage, allocator compatibility, or a
working trampoline. Those require class-layout and disassembly analysis before
any binary patch is attempted.
