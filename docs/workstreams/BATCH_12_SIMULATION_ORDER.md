# Batch 12 — Simulation update ordering

Status: isolated workstream created from verified staging head. The 15-phase pipeline is a tested scheduler, not yet the complete game update.

## Scope
- Compare the 15 phase slots and adaptive timewarp boundary against original `GJBaseGameLayer::update` at 0x89d808.
- Preserve ordering around spawn triggers, commands, player update, collisions, post-collision effects, camera, and snapshots.
- Keep strict `runComplete` preflight for production; test-only permissive `run` remains separate.
- Add order-trace fixtures from verified branch points.

## Exit gate
All production callbacks have explicit owners and ordering tests; no placeholder callback can make an incomplete simulation appear complete.
