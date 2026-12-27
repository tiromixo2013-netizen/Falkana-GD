# ObjectToolbox factory-key to frame inventory

The generated header `include/falkana/axmol/generated/objecttoolbox_frame_map.hpp` is a data inventory recovered from the Geometry Dash 2.2081 ARM64 `libcocos2dcpp.so`.

## Evidence chain

- `ObjectToolbox::init` at `0x0091d680` calls the large initializer at `0x008ef958`.
- String construction/copy callsites in that initializer were traced back to the integer factory-key stores.
- `ObjectToolbox::intKeyToFrame` at `0x008ef7d0` accesses a `std::map<int, std::string>`; its missing-key path inserts a default empty string. The generated static lookup is an inventory helper, not a replacement for the original mutating map semantics.
- The recovered frame names were checked against the APK's bundled plist `frames` dictionaries and loose PNG names.

## Current verified inventory

- 3,955 recovered records.
- 3,954 unique factory keys after collapsing one duplicate key-190 record with the same frame string and source pointer.
- 3,940 unique keys match a bundled atlas frame.
- 14 names remain in the binary string inventory but were not found in the bundled APK assets. They remain present with `bundledAssetVerified == false`; do not invent replacements.

The atlas plist field contains every matching plist basename separated by semicolons. For example, HD and standard-density variants may both be listed. This is evidence of frame-name presence, not proof of the correct runtime atlas-loading order.

## Runtime integration boundary

The generated map is not yet wired into `createGameObjectVisual`. That adapter currently resolves an asset path and creates an Axmol sprite from the path. A recovered atlas frame name is not a standalone image path. Before switching it to `SpriteFrameCache` or `Sprite::createWithSpriteFrameName`, recover the game's atlas registration/loading sequence and HD/SD selection behavior. Keep the 14 unresolved assets unavailable rather than silently substituting another frame.
