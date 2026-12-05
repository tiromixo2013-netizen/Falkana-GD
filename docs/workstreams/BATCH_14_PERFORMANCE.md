# Batch 14 — Performance

Status: isolated workstream created from verified staging head. No measured gameplay FPS or draw-call improvement is claimed.

## Scope
- Establish reproducible CPU/GPU/frame-time and draw-call baselines before changing hot paths.
- Integrate spatial candidate windows and contiguous render-batch planning only where ordering and culling semantics are preserved.
- Evaluate object pooling/instancing after gameplay ownership and mutation lifetimes are known.
- Keep parallel work limited to independent CPU preprocessing; simulation and collision side effects remain deterministic and ordered.

## Exit gate
Before/after measurements on Android ARM64, correctness tests, bounded memory behavior, and no regression in object ordering.
