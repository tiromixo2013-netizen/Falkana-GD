# Importing the original GD 2.2081 decompiled sources

Falkana now has an opt-in CMake target for the original RobTop reconstruction. It
is deliberately separate from the Axmol runtime target: original RobTop objects
must retain their own ABI, vtables, fields, and lifetime, while Axmol nodes are
presentation shadows. Do not cast one object family to the other.

## Configure the source import

Check out the pinned upstream reconstruction separately and configure Falkana
with:

```sh
-D FALKANA_PREPARE_DECOMPILED_GAMEPLAY_TARGET=ON
-D FALKANA_GD_DECOMPILED_SOURCE_DIR=/absolute/path/to/GD-2.2081-Decompiled
```

This exposes `falkana_robtop_decompiled`, an excluded-from-default object
target containing the repository's `src/*.cpp` files. It is intentionally not
linked into `Falkana` yet. The upstream project states that it has never been
compiled; its Cocos platform layer is a reconstruction/stub surface, not the
Axmol compatibility facade. Therefore the target is an import/build boundary,
not a claim that the gameplay library is already runnable.

## Runtime integration blockers verified in the pinned source

Before linking any of these objects into the Android app, resolve at least:

- `PlayerObject::update(float)` is declared but has no implementation in the
  decompiled source. Recover it from the matching Android ARM64 binary.
- `PlayerObject::collidedWithObject(float, GameObject*, CCRect&, bool)` is a
  stub returning false in the reconstruction.
- `GameObject::update(float)` is empty and
  `GameObject::hasBeenActivatedByPlayer(PlayerObject*)` returns false.
- `GJBaseGameLayer::checkSnapshot()` and
  `PlayLayer::activateEndTrigger(...)` are empty.
- The upstream README explicitly says the project has never been compiled and
  that some large classes are incomplete or incorrectly reconstructed.

These are not reasons to replace RobTop gameplay with a new simulation. Recover
missing behavior from the exact 2.2081 ARM64 ELF, preserve native call ordering,
and route Cocos calls through verified ABI thunks/facades. Do not link the
original `libcocos2dcpp.so`: it bundles the legacy Cocos implementation and
depends on GLES, which violates Falkana's Vulkan-only runtime requirement.

## Current status

- Source import target: added, opt-in, and not part of the default Android app.
- Cocos-to-Axmol compatibility: partial; it does not intercept all original
  Cocos call sites automatically.
- Original RobTop gameplay linked and playable on device: **not yet achieved**.
