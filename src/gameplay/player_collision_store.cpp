#include "falkana/gameplay/player_collision_store.hpp"

#include <cstddef>

namespace falkana::gameplay {

bool PlayerCollisionStore::store(PlayerCollisionStoreState& state,
                                 PlayerCollisionDirection direction,
                                 std::uint32_t id,
                                 const PlayerCollisionStoreCallbacks& callbacks) {
    const auto index = static_cast<std::size_t>(direction);
    if (index >= 4U) return false;

    // Original offsets:
    // ids: top +0x5BC, bottom +0x5B8, left +0x5C0, right +0x5C4
    // dictionaries: top +0x598, bottom +0x5A0, left +0x5A8, right +0x5B0
    if (state.ids[index] == id) return false;
    state.ids[index] = id;

    const std::uintptr_t dictionary = state.dictionaries[index];
    if (dictionary != 0U && callbacks.setObject) {
        callbacks.setObject(dictionary, state.collisionObject, id);
    }
    return true;
}

} // namespace falkana::gameplay
