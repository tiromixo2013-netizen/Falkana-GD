#include "Gd22CollisionVTableContract.h"

#include <cassert>
#include <cstdint>

int main() {
    using namespace falkana::gameplay::abi22081;
    static_assert(static_cast<std::uint16_t>(GJBaseGameLayerVSlot::PlayGravityEffect) == 0x598);
    static_assert(static_cast<std::uint16_t>(GameObjectVSlot::GetPosition) == 0x0c0);
    static_assert(static_cast<std::uint16_t>(GameObjectVSlot::SetPosition) == 0x0b8);
    static_assert(static_cast<std::uint16_t>(GameObjectVSlot::GetObjectRect) == 0x520);
    static_assert(static_cast<std::uint16_t>(GameObjectVSlot::GetType) == 0x6f8);
    static_assert(static_cast<std::uint16_t>(GameObjectVSlot::GetRealPosition) == 0x540);
    static_assert(static_cast<std::uint16_t>(GameObjectVSlot::GetOrientedBox) == 0x608);
    static_assert(kCollisionCheckObjectsSites.size() == 38);
    static_assert(kCollisionCheckObjectsLayerSites.size() == 3);
    static_assert(kCollisionCheckObjectsSites.size() + kCollisionCheckObjectsLayerSites.size() == 41);
    static_assert(kCheckCollisionsIndirectCalls == 36);
    static_assert(kCheckCollisionsResolvedSites.size() == 36);
    static_assert(static_cast<std::uint16_t>(GameObjectVSlot::TriggerObject) == 0x500);
    assert(kCollisionCheckObjectsSites.front().elfAddress == 0x88b78c);
    assert(kCollisionCheckObjectsSites.back().elfAddress == 0x88c70c);
    assert(kCollisionCheckObjectsLayerSites.front().elfAddress == 0x88bc44);
    assert(kCollisionCheckObjectsLayerSites.back().elfAddress == 0x88c748);
    assert(kCheckCollisionsResolvedSites.front().elfAddress == 0x894a50);
    assert(kCheckCollisionsResolvedSites.back().elfAddress == 0x895868);
    assert(kCheckCollisionsResolvedSites[6].elfAddress == 0x894cb0);
    assert(kCheckCollisionsResolvedSites[6].slot == GameObjectVSlot::TriggerObject);
    assert(kCheckCollisionsResolvedSites[24].elfAddress == 0x8954b0);
    assert(kCheckCollisionsResolvedSites[24].slot == GameObjectVSlot::TriggerObject);
    return 0;
}
