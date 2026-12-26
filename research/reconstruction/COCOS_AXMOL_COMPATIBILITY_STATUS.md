# Cocos2d-x removal and Axmol-native boundary

Pinned Axmol revision: `41d1979b406518176f86ac459470850dbef92e77`  
Pinned Geode bindings: `3cb8b7f7e1a699f6862bf1b2a4f7c0dfd66188aa`  
Target ABI: Android `arm64-v8a`

## Current architecture

The old source-compatibility facade exposing `cocos2d::CC*` aliases has been removed from the active branch. The replacement is `include/falkana/axmol/adapter.hpp`, namespace `falkana::axmol_adapter`, using Axmol-native types directly.

The Android target compiles `android-integration/src/axmol/adapter.cpp`; CMake no longer includes a Cocos-named adapter source. The gameplay core remains engine-neutral and does not include Axmol headers. Axmol dependencies are confined to the Android engine boundary.

## Axmol-native calls now covered by the compile probe

- Geometry: `ax::Vec2`, `ax::Size`, `ax::Rect`, vector length/distance/normalization/component multiply/clamp.
- Scene graph: position, scale, rotation, visibility, opacity, local Z order, world/local conversion, child snapshot, child lookup, child removal, remove-all, detach, sorting.
- Actions: delay, callable callback, sequence, scale-to, hide, run action, lookup by tag, stop by tag, stop all.
- Director/view: canvas size, pixel canvas size, visible size/origin, visible right edge.
- Resources: sprite creation, texture-cache access, image loading.

The recovered `CCDirector::getScreenRight` use is represented as the right edge of Axmol's visible rectangle (`visibleOrigin.x + visibleSize.x`). This is an explicit source-level mapping, not a Cocos ABI alias.

## Build verification

The Cocos-facade removal and first Axmol-native boundary passed Android ARM64 shared-library build, ELF ABI checks, Vulkan configuration checks, and Axmol symbol-link verification in run [52019117359](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/52019117359).

A second build is running for the expanded action/child/screen-edge adapter probe: [52020127244](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/52020127244). Its result is not yet known.

## Semantic work still required

A compile probe does not prove runtime parity. The remaining work is not to recreate Cocos classes, but to port each recovered behavior into native Axmol or engine-neutral Falkana code:

1. Sprite display frames, texture atlas behavior, blend/color state, and resource search-path/lifetime semantics.
2. Selector callbacks: identify each real target method and lifetime, then create safe Axmol callables; never translate selectors mechanically.
3. Cocos array/list ownership and mutation semantics: replace each call site with an explicit typed container and verified iteration/order behavior.
4. Input dispatch and touch coordinate conversion, scheduling/timing, scene lifecycle, and cleanup.
5. Rebuild actual Geometry Dash scene/layer entry points and connect recovered gameplay state to the Axmol scene.

The original decompilation and function index may still contain Cocos names because they are evidence describing the original binary. They are not runtime dependencies and should not be edited to erase evidence. No Cocos binary ABI compatibility is claimed, and no complete Geometry Dash replacement/APK is claimed.
