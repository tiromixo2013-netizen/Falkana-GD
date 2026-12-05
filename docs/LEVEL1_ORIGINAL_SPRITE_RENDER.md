# Original Geometry Dash 2.2081 Level 1 render pass

This milestone renders the original Level 1 object stream through Axmol using the original GJ_GameSheet.plist/GJ_GameSheet.png and GJ_GameSheet02.plist/GJ_GameSheet02.png atlas pairs extracted from the verified APK.

## What is now connected

- AxmolGdLevelLoader reads Content/levels/1.txt, decodes URL-safe Base64 and GZIP, retains header metadata, and parses numeric object properties.
- GdObjectSpriteCatalog maps Level 1 renderable object IDs to sprite-frame names checked against the original 2.2081 atlas frame dictionaries.
- AxmolGdLevelScene loads the two original atlases, uses the independent render-section window to select the initial camera candidates, and creates Axmol sprites at serialized object coordinates.
- Object properties 4/5 (flip), 6 (rotation), 24/25 (layer ordering), and 32 (uniform scale) are applied in this visual pass.

The current catalog covers 26 object IDs. In the original built-in Level 1 payload, 2,272 of 2,291 object records use catalogued sprite IDs; five additional IDs are editor/trigger-related entries retained in the document but not drawn as ordinary sprites. Remaining IDs are not silently converted to placeholder squares.

## Explicit limitations

This is the first visible asset/object migration milestone, not a playable Geometry Dash port. The Android app now uses a 480x320 logical design resolution to match the original GD coordinate grid, and it currently draws only the initial visible section. It does not yet implement camera following, the player, collision response, trigger execution, color-channel effects, object-specific animation, parallax backgrounds, audio synchronization, or RobTop's exact physics. The 90-unit Y origin adjustment is a compatibility reference used by the existing migration notes and still requires device-side visual comparison against the original game.

No OpenGD source implementation was copied into Falkana. The sprite catalog is a compact lookup of original frame names verified against the 2.2081 asset atlases; the game runtime remains a separate Axmol/Vulkan implementation.

## Render batching integration update

The Axmol scene now feeds resolved sprite-frame texture identities into the Core `GdRenderBatchPlanner`. The planner forms stable adjacent material runs without sorting the source objects. The adapter then splits each run at exact Z-order boundaries before using `SpriteBatchNode`, with a per-sprite fallback if a batch cannot be created or any sprite in that run fails to instantiate. This is a draw-submission optimization only; it does not alter object state, transparency order, collision behavior, or simulation timing.

The camera-relative transform contract is present, but the current built-in scene still supplies a fixed `cameraLeft = 0`. Dynamic camera follow, zoom/rotation, and camera triggers remain unimplemented. The player sprite and full live object animation/effect systems also remain unimplemented.
