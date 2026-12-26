# PlayLayer object-creation recovery review (2026-12-27)

## Source and extraction result

- Source binary: `libcocos2dcpp.so` from the existing Ghidra APK-analysis artifact.
- Workflow: `Export PlayLayer Object Creation Pipeline`, run ID `52024778005`.
- Artifact: `playlayer-object-creation-export`, artifact ID `17942635017`.
- The export contains 180 functions; all 180 have successful Ghidra C decompilations.
- The three target routines were found by symbol and exported:
  - `PlayLayer::prepareCreateObjectsFromSetup`, Ghidra VA `0x006D5B9C`, 1,096 body bytes.
  - `PlayLayer::processCreateObjectsFromSetup`, Ghidra VA `0x006DD06C`, 2,480 body bytes.
  - `PlayLayer::createObjectsFromSetupFinished`, Ghidra VA `0x006D7CB0`, 988 body bytes.

This is a successful extraction/decompilation, not a C++ port or proof of runtime parity.

## Recovered lifecycle

### 1. prepareCreateObjectsFromSetup

Observed behavior:
- Inspects the supplied level setup string and distinguishes the settings-bearing form from the alternate form.
- In the settings-bearing path, tokenizes settings data, builds the settings-string collection, creates a `LevelSettingsObject` from the first settings record, retains it, copies the initial color-related values, invokes `GJBaseGameLayer::loadLevelSettings`, synchronizes effect-manager colors, and asks `GameManager` to load the selected font.
- Creates and retains the temporary `CCArray` used to collect up to three user-coin objects.
- Resets the object-creation progress/index state and initializes the setup processing state.

The C output still contains implementation-level string/refcount artifacts. The exact serialized settings grammar and every field offset should be recovered from the helper routines before implementing a parser.

### 2. processCreateObjectsFromSetup

Observed behavior:
- Reads the pending object-record vector from the PlayLayer-owned range at offsets `0x37A8..0x37B0`, with the current record index at `0x37CC`.
- Processes a bounded slice per call. The slice size is derived from the total pending record count and a divisor based on roughly one unit per thousand records plus a base allowance, capped by a binary constant. Do not replace this with an arbitrary fixed batch size; recover the cap constant and exact integer conversion before porting.
- Parses each record's comma-delimited fields. A leading numeric selector is used to route data into an indexed auxiliary vector; the selected vectors and the serialized record are passed to `GameObject::objectFromVector` together with the game-layer pointer and a settings-derived boolean.
- Handles special object types:
  - Type `0x1F`: calls `StartPosObject::loadSettingsFromString`; when selected by the object's virtual type query, stores at most three objects in the temporary coin array and also adds the object to the PlayLayer.
  - Type `0x811`: calls `ParticleGameObject::updateParticleStruct`.
  - Type `0x16`: object admission is conditional on the recovered game-level setting flag.
- Initializes primary/secondary color-channel IDs through a PlayLayer-owned dictionary. Missing keys allocate a small ref-counted Cocos object containing the next color index; the resulting color-key indices are written into `GameObject::m_mainColorKeyIndex` / `m_detailColorKeyIndex` at offsets `0x518` and `0x51C` (Geode properties 155/156). These are distinct from the separate active main/detail color ID members. For objects already carrying an ID, the layer's next-ID counter is advanced to remain above it.
- Admits the remaining eligible objects through `PlayLayer::addObject`.
- Updates the processed-record index and progress field at `0x3254`. When all records have been processed, it calls `createObjectsFromSetupFinished`, sets progress to 1.0, and calls `setupHasCompleted`.

Important unresolved items:
- The precise semantic names for the raw PlayLayer offsets and the two settings flags.
- The exact object-record grammar, token-to-vector mapping, and all `objectFromVector` branches.
- The binary cap used by the per-call batch divisor.
- Whether the current implementation's helper/vector scratch storage is purely temporary or carries additional cross-record state.

### 3. createObjectsFromSetupFinished

Observed order:
1. Sorts the collected user-coin objects by real X position.
2. Assigns indices 1..3 and calls `EnhancedGameObject::updateUserCoin` for each.
3. If the relevant completion/portal flag is clear, computes the end portal's X position from the layer's right edge and recovered constants, creates the `EndPortalObject`, positions it, adds it to the layer and object collection, updates colors, and synchronizes the layer's portal position.
4. Calls `LevelTools::sortSpeedObjects`.
5. Calls `GJBaseGameLayer::orderSpawnObjects`.
6. Calls `GJBaseGameLayer::updateMaxGameplayY`.
7. Releases the temporary settings strings and coin array.
8. Advances creation-history state and grows/adjusts the associated color/float/index storage to the required capacity.

## Engine boundary evidence from these routines

The original game logic is interleaved with Cocos services. Direct dependencies visible in these bodies include:
- `CCArray`: create, retain, count, indexed access, append, clear, release.
- `CCDictionary`: lookup and insert for color-channel ID allocation.
- `CCObject`: retain/release/autorelease and reference-count ownership.
- `CCDirector`: screen-right calculation used to place the end portal.
- `CCPoint`: position construction/assignment.
- `CCNode`/PlayLayer virtual dispatch: object insertion and position-related operations.
- C++ `std::string`/`std::vector` storage and cleanup.

Therefore the object-creation pipeline cannot be separated by deleting Cocos symbols. A proper Axmol migration needs engine-neutral equivalents for object collections, keyed maps, ownership/lifetime, coordinate queries, and scene insertion, while preserving the recovered call ordering and object state.

## Recommended next reconstruction slice

1. Recover `GameObject::objectFromVector` at `0x00754DB0` and `PlayLayer::addObject` at `0x006CC428` as the next paired targets. They are the object factory and the actual scene/layer insertion boundary.
2. Export and map the called parsing helpers around `FUN_00E16674`, `FUN_00E14F84`, `FUN_00E163D4`, and `FUN_00E174B8`; do not assign semantic names until their string/token behavior is verified.
3. Recover the relevant PlayLayer and GameObject field offsets into named typed structures.
4. Implement a Cocos-free, engine-neutral object-record parser/factory contract first; then provide an Axmol adapter for insertion, transforms, collections, and lifetime.
5. Add fixture-based tests for record parsing, special object types, color-ID allocation, incremental batch progress, and completion ordering.

## Scope and limitations

- The 180 exported functions are decompiled C listings and supporting assembly/xref files, not buildable C++ source.
- This report documents observed behavior and dependencies. It does not claim the full Geometry Dash game has been reconstructed, that Cocos has been removed from the original binary, or that the new Axmol library runs the original game.
