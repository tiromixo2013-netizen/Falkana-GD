# Batch 13 — Axmol compatibility

Status: isolated workstream created from verified staging head. Axmol/Vulkan currently boots and renders the level-loading milestone; gameplay compatibility is incomplete.

## Scope
- Audit `Gd22AxmolRuntime`, `AxmolGdLevelScene`, and the engine adapter boundary.
- Define the narrow compatibility surface needed by RobTop logic: object lifetime, transforms, scheduling, actions, event dispatch, and scene/layer ownership.
- Keep original `libcocos2dcpp.so` as fallback until ABI and behavior parity are proven.
- Do not claim the original Cocos runtime has been replaced.

## Exit gate
Adapter APIs have lifecycle tests and Android Vulkan build coverage; original gameplay remains available as fallback.
