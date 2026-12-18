# GD 2.2081 triggered-ID registry integration

Date: 2026-12-18

## Original behavior evidence

The original 2.2081 audit at `Falkana-GD-Assets/research/GD-2.2081-triggered-id-registry-and-spawn-queue-exact-audit.md` establishes that `GJEffectManager::hasBeenTriggered(int,int)` and `storeTriggeredID(int,int)` use a manager-owned ordered tree keyed by a pair of integers. The pair is compared lexicographically; duplicate inserts are ignored. The separate `processCommands` / `playerTouchedTrigger` audit confirms that the pair and insertion/removal order participate in trigger behavior.

## Falkana implementation

- `Core/Gd22TriggeredIdRegistry.h` implements the two-integer key with `std::set<std::pair<int,int>>`, preserving lexicographic ordering and duplicate suppression without copying the original allocator or tree-node ABI.
- Tests cover pair identity, key-order significance, duplicate insertion, ordered iteration, erase of present/absent keys, and clear.
- This change registers `Gd22TriggeredIdRegistry.cpp` in `falkana_core` and registers `gd22_triggered_id_registry_tests` with CTest.

## Scope boundary

This is a source-grounded data-structure port, not a complete trigger subsystem. It does not yet port `playerTouchedTrigger`, subtype virtual dispatch, spawn-key remapping, the original spawn-action queue, or connect the registry to the live Geometry Dash simulation. No Android or Geode runtime integration is claimed. The CMake change has not yet been built by CI or on-device.
