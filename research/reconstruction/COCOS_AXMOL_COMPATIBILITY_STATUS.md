# Cocos2d-x removal and Axmol-native boundary

Pinned Axmol revision: `41d1979b406518176f86ac459470850dbef92e77`  
Pinned Geode bindings: `3cb8b7f7e1a699f6862bf1b2a4f7c0dfd66188aa`  
Target ABI: Android `arm64-v8a`

## Current architecture change

The old source-compatibility facade that exposed `cocos2d::CC*` aliases has been removed from the active branch. The deleted headers were:

- `include/falkana/compat/cocos2d_types.hpp`
- `include/falkana/compat/cocos2d_math.hpp`
- `include/falkana/compat/cocos2d_node_compat.hpp`
- `include/falkana/compat/cocos2d_action_compat.hpp`
- `include/falkana/compat/cocos2d_director_compat.hpp`
- `include/falkana/compat/cocos2d_texture_compat.hpp`

The replacement boundary is `include/falkana/axmol/adapter.hpp`, in namespace `falkana::axmol_adapter`. It exposes Axmol-native types (`ax::Node`, `ax::Sprite`, `ax::Vec2`, `ax::Rect`, `ax::Director`, etc.) and explicit adapter functions. It contains no Cocos namespace or `CC*` aliases.

The Android shared library now compiles `android-integration/src/axmol/adapter.cpp` against the pinned Axmol headers. Its CMake target no longer compiles a Cocos-named compatibility source.

## Important distinction

This removes the Cocos compatibility facade from Falkana's new runtime boundary; it does **not** mean every recovered Geometry Dash call site has already been rewritten or that the game is fully ported. Recovered original functions still need their Cocos-dependent behavior reconstructed as engine-neutral gameplay logic plus Axmol-specific rendering, input, action, resource, and lifecycle adapters.

No Cocos binary ABI compatibility is attempted. Do not reintroduce `cocos2d::CC*` aliases into gameplay headers.

## Remaining Axmol integration work

1. Compile and verify the new adapter against the exact pinned Axmol revision on Android CI.
2. Implement verified sprite/frame/texture, label, animation, and blend behavior with Axmol-native APIs.
3. Implement input/event routing, scheduler semantics, and resource lifetime without Cocos autorelease assumptions.
4. Reconstruct selector-based callbacks as explicit callables only after identifying each original target method and lifetime.
5. Rebuild recovered Geometry Dash scene/layer entry points on Axmol and verify actual stage startup.

## Verification boundary

A successful shared-library link proves the Axmol adapter compiles and links; it does not prove runtime parity or that Geometry Dash's recovered scene graph is connected. Android CI is pending for this adapter migration.
