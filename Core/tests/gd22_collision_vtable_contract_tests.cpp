#include "Gd22CollisionVTableContract.h"

#include <cassert>
#include <cstdint>

int main() {
    using namespace falkana::gameplay::abi22081;
    static_assert(static_cast<std::uint16_t>(GameObjectVSlot::GetPosition) == 0x0c0);
    static_assert(static_cast<std::uint16_t>(GameObjectVSlot::SetPosition) == 0x0b8);
    static_assert(static_cast<std::uint16_t>(GameObjectVSlot::GetObjectRect) == 0x520);
    static_assert(static_cast<std::uint16_t>(GameObjectVSlot::GetOrientedBox) == 0x608);
    static_assert(kCollisionCheckObjectsSites.size() == 41);
    static_assert(kCheckCollisionsIndirectCalls == 36);
    static_assert(kCheckCollisionsResolvedSites.size() == 35);
    assert(kCollisionCheckObjectsSites.front().elfAddress == 0x88b78c);
    assert(kCollisionCheckObjectsSites.back().elfAddress == 0x88c748);
    assert(kCheckCollisionsResolvedSites.front().elfAddress == 0x894a50);
    static_assert(kTriggerDispatchEvidence.size() == 3);
    static_assert(kTriggerDispatchEvidence[0].slot == 0x710);
    static_assert(kTriggerDispatchEvidence[0].targetAddress == 0x00640b3c);
    static_assert(kTriggerDispatchEvidence[0].slotAddress == 0x1168d50);
    static_assert(kRingTouchDispatch.functionEntry == 0x0088b68c);
    static_assert(kRingTouchDispatch.elfAddress == 0x0088b6cc);
    static_assert(kRingTouchDispatch.slot == 0x710);
    static_assert(kRingTouchDispatch.targetAddress == 0x00755e5c);
    static_assert(kRingTouchDispatch.slotAddress == 0x1167510);
    return 0;
}
