# Original GD 2.2081 particle-pool behavior recovered from Android64

Date: 2026-12-31  
Binary: `libcocos2dcpp.so`, AArch64, BuildID `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`  
Ghidra image-base addresses are ELF VA + `0x100000`.

## Why the first adapter is not yet a concrete Axmol particle implementation

The current `AxmolCoinEffectAdapter` is an engine-neutral orchestration contract with fake-backend tests. Its backend method must not be implemented as a bare `ax::ParticleSystem::create(plist)` call and treated as equivalent to the original. The original method uses a layer-owned keyed particle pool and a claim/unclaim lifecycle.

## Recovered call chain

### `EnhancedGameObject::updateUserCoin`

ELF VA `0x652708` (Ghidra `0x752708`):

1. If byte `this + 0x289` is set, return.
2. Ask `GJBaseGameLayer::hasUniqueCoin(this)`; cache result at `this + 0x596`.
3. If the coin is not unique, call:
   `GameObject::createAndAddParticle(objectType@+0x388, "coinEffect.plist", 0, rawPositionType=2)`.
4. If a non-null `CCParticleSystemQuad*` is returned and object ID at `this + 0x3f4` is not `0x8e`, set start RGB to white and end RGB to 0.5 gray, preserving each alpha.
5. Set `m_particleOffset` at `this + 0x31c` to `(0,-19)`.

The returned pointer is the pooled system instance selected by the layer, not a newly created-and-attached sprite.

### `GameObject::createAndAddParticle`

ELF VA `0x644788` (Ghidra `0x744788`):

- Read the active `GJBaseGameLayer*` from `GameManager + 0x1d8`.
- If the layer pointer is null, or the GameObject guard byte at `this + 0x405` is set, return null.
- Otherwise call `GJBaseGameLayer::createParticle(objectType, plistName, tag, positionType)`.
- Build the same particle key and store it in the GameObject's particle-key member (the HPP identifies `m_particleString`).
- Set the object's particle-enabled byte (HPP identifies `m_hasParticles`).
- Return the particle pointer returned by the layer pool.

The exact semantic identity of the `GameManager + 0x1d8` layer pointer and the `+0x405` guard byte still require explicit layout verification before any field binding is written.

### `GJBaseGameLayer::createParticle`

ELF VA `0x8906f0` (Ghidra `0x9906f0`):

- Particle caching is disabled when `GameManager + 0x335` is set.
- The key is formed from object type, plist name, tag, and raw position type.
- The layer stores keyed arrays in its particle dictionary (member region begins at `this + 0x3130`).
- A per-key cached particle array is reused. A new particle system is only made when that array's count is below the layer's particle-system limit at `this + 0x3128`.
- New instance: `CCParticleSystemQuad::create(plist, true)`; set tag; set position type; stop the system; set visible false; append to the keyed cached array.
- The function returns the selected system pointer (or null when caching is disabled / limit reached).

This is a pool/prewarm step. It does not itself attach the particle to the active render layer.

### Claim/unclaim lifecycle

- `GJBaseGameLayer::claimParticle(std::string, int)`, ELF `0x867eb0`: takes the last instance from the keyed cached array, moves it into the claimed array, adds it to the appropriate particle layer if it has no parent, tracks it in the active-particle array, and makes it visible.
- `GJBaseGameLayer::unclaimParticle(const char*, CCParticleSystemQuad*)`, ELF `0x8681c4`: returns the instance to its keyed cache, removes it from active/claimed arrays, hides it, and resets its running state.
- `GJBaseGameLayer::updateParticles(float)`, ELF `0x888994`: updates active particles, handles completed systems, and re-buckets systems into the appropriate keyed arrays.

## Axmol API facts verified at pinned revision

Pinned Axmol: `e0e8181770ff914e54ae33be61dab2595430303c`.

- `ax::ParticleSystem::create(std::string_view)` exists.
- `ax::ParticleSystem::PositionType` is a scoped enum: `FREE`, `RELATIVE`, `GROUPED`. The original raw value `2` maps to `GROUPED` for this pinned API.
- Start/end colors use `ax::Color` (renamed from Color4F), with float RGBA fields; getters return const references and setters accept const references.
- `ax::ParticleSystemQuad::create(std::string_view)` exists.

## Migration requirements

1. Keep the current adapter tests as tests of the orchestration contract only; they do not prove pool integration.
2. Implement a layer-owned Axmol particle pool with explicit keying, per-key capacity, prewarm/hidden state, claim/unclaim, active updates, and the correct particle render-layer routing.
3. Keep GameObject particle-key and has-particle state in semantic model fields; do not overlay Cocos memory layout.
4. Only after the layer runtime owns those semantics should `updateUserCoin` use the concrete Axmol pool and mutate the returned `ax::ParticleSystem` colors.
5. Do not create an isolated particle directly on the scene and call that a faithful replacement.

## Evidence boundaries

The addresses and control flow above come from the Android64 binary's decompilation. HPP member names come from generated Geode declarations. HPP declarations are useful semantic names but are not implementation bodies and do not alone prove every byte offset. Keep the still-unverified fields marked as such.
