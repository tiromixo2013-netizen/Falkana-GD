#pragma once

#include "falkana/gameplay/player_collision_contacts.hpp"

#include <cstdint>
#include <functional>

namespace falkana::gameplay {

// Narrow source-level port of PlayerObject::storeCollision(PlayerCollisionDirection, int).
// The four dictionary pointers and collision object pointer are supplied by the caller;
// this type does not pretend to be the full Android64 PlayerObject layout.
struct PlayerCollisionStoreState {
    std::uint32_t ids[4]{};
    std::uintptr_t dictionaries[4]{};
    std::uintptr_t collisionObject{};
};

struct PlayerCollisionStoreCallbacks {
    // Mirrors CCDictionary::setObject(collisionObject, id) when the selected
    // dictionary pointer is non-null and the stored id actually changes.
    std::function<void(std::uintptr_t dictionary, std::uintptr_t object,
                       std::uint32_t id)> setObject;
};

class PlayerCollisionStore {
public:
    static bool store(PlayerCollisionStoreState& state,
                      PlayerCollisionDirection direction,
                      std::uint32_t id,
                      const PlayerCollisionStoreCallbacks& callbacks = {});
};

} // namespace falkana::gameplay
