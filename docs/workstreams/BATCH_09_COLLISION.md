# Batch 09 — Collision port

Status: isolated workstream created from verified staging head. This branch is not a completed collision port.

## Scope
- Reconcile the exact 41 indirect dispatch sites in `collisionCheckObjects` and the 35 resolved sites in `checkCollisions` against the original ARM64 audit.
- Port candidate filtering and collision dispatch only where receiver type, slot identity, and call order are proven.
- Keep unresolved dispatches opaque; do not connect approximate `CollisionPass` bounds to production gameplay.
- Add parity fixtures for touching edges, OBB/AABB rejection, and dispatch order.

## Exit gate
Core tests pass; no unresolved slot is assigned a guessed method; live hookup remains disabled until object layouts and side effects are verified.
