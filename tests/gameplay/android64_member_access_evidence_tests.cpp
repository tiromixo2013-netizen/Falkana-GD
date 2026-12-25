#include "falkana/recovered/android64_member_access_evidence.hpp"

#include <cassert>
#include <cstddef>

int main() {
    using namespace falkana::recovered::android64;
    static_assert(PlayerObject::kObservedAccessCount > 0);
    static_assert(GameObject::kObservedAccessCount > 0);
    static_assert(GJBaseGameLayer::kObservedAccessCount > 0);
    static_assert(PlayLayer::kObservedAccessCount > 0);
    static_assert(GameManager::kObservedAccessCount > 0);
    static_assert(PlayerObject::kBromaDeclaredMemberCount == 294);
    static_assert(GJBaseGameLayer::kBromaDeclaredMemberCount == 413);

    bool foundVelocitySlot = false;
    for (const auto& access : PlayerObject::kObservedAccesses) {
        if (access.offset == 0xAC8u && access.width == 8u) {
            foundVelocitySlot = true;
            assert(access.reads > 0);
            assert(access.writes > 0);
        }
    }
    assert(foundVelocitySlot);
    return 0;
}
