#pragma once

#include "axmol/2d/ParticleSystem.h"

namespace falkana::compat {

// Narrow Cocos2d-x -> Axmol boundary for verified particle-system calls.
//
// In GD 2.2081 PlayerObject::update(float), the objects at PlayerObject
// offsets 2248 and 2256 are two independently-created CCParticleSystemQuad
// instances. Their respective setAngle(float) calls are at 0x63fa1c and
// 0x63fa60. Axmol's ParticleSystem exposes the same setAngle(float) operation.
//
// Keep the receivers separate at the original call sites and preserve the
// separately-computed angle values and update order. The independent particle
// system at PlayerObject offset 2232 also receives isActive() checks at
// 0x63f78c and 0x63fe5c; keep both original conditional checks in place.
// This adapter deliberately does not own, cache, merge, or create systems.
struct CocosParticleCompat final {
    static bool isActive(const ax::ParticleSystem& system) {
        return system.isActive();
    }

    static void setAngle(ax::ParticleSystem& system, float angle) {
        system.setAngle(angle);
    }
};

} // namespace falkana::compat
