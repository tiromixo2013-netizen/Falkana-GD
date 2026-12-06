# Cocos2d-x source compatibility boundary

EngineAdapter/Cocos2dSourceCompat.h is the first source-level facade for code that is being ported from Cocos2d-x to Axmol.

## Initial mappings

| Cocos2d-x concept | Falkana facade | Axmol target |
|---|---|---|
| CCNode | cocos_compat::Node | ax::Node |
| CCScene | cocos_compat::Scene | ax::Scene |
| CCSprite | cocos_compat::Sprite | ax::Sprite |
| CCLabel | cocos_compat::Label | ax::Label |
| CCPoint | cocos_compat::Point | ax::Vec2 |
| CCSize | cocos_compat::Size | ax::Size |
| CCRect | cocos_compat::Rect | ax::Rect |

The facade currently provides explicit factories and narrow adapters for child attachment, position, and visibility. It intentionally does not emulate Cocos2d-x reference-count macros, scheduler semantics, event dispatch, actions, texture/cache ownership, renderer internals, or private class layouts. Those need individually audited adapters with lifetime and behavior tests.

## Non-negotiable separation

- Core/ must remain engine-independent and must not include this facade.
- Gameplay and physics state, equations, collision ordering, and simulation timing are not modified by these adapters.
- All rendering and GPU resource work must flow through Axmol's Vulkan backend.
- Android builds remain Vulkan-only; no GLES/OpenGL fallback is introduced.

## Binary compatibility warning

This facade is for source-level adaptation only. It does not make the original precompiled Geometry Dash libcocos2dcpp.so binary ABI-compatible with Axmol. That binary imports GLES and expects Cocos2d-x symbols, object layouts, vtable order, allocator/refcount behavior, and engine-owned lifetimes. A true binary shim would need exact ABI evidence and implementation for every imported surface; this header must never be presented as that shim.

## Next compatibility batches

1. Inventory exact imported symbols and data layouts from the target ARM64 ELF.
2. Implement only the source-level engine calls represented in recovered game logic, one subsystem at a time.
3. Add parity tests for object lifetime, update ordering, transforms, and collision callback ordering before wiring gameplay callbacks into Gd22AxmolRuntime.
4. Keep unsupported calls explicit and fail closed rather than silently substituting different semantics.
