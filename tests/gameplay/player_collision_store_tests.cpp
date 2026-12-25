#include "falkana/gameplay/player_collision_store.hpp"

#include <cassert>
#include <cstdint>
#include <vector>

using namespace falkana::gameplay;

struct Insert {
    std::uintptr_t dictionary;
    std::uintptr_t object;
    std::uint32_t id;
};

int main() {
    PlayerCollisionStoreState state{};
    state.collisionObject = 0x5900U;
    state.dictionaries[0] = 0x5980U; // top
    state.dictionaries[1] = 0x5A00U; // bottom
    state.dictionaries[2] = 0x5A80U; // left
    state.dictionaries[3] = 0x5B00U; // right

    std::vector<Insert> inserted;
    PlayerCollisionStoreCallbacks callbacks;
    callbacks.setObject = [&](std::uintptr_t dictionary, std::uintptr_t object,
                              std::uint32_t id) {
        inserted.push_back({dictionary, object, id});
    };

    assert(PlayerCollisionStore::store(state, PlayerCollisionDirection::Top, 17U, callbacks));
    assert(state.ids[0] == 17U);
    assert(inserted.size() == 1U);
    assert(inserted.back().dictionary == 0x5980U);
    assert(inserted.back().object == 0x5900U);
    assert(inserted.back().id == 17U);

    // Same id returns before touching the dictionary, as the binary does.
    assert(!PlayerCollisionStore::store(state, PlayerCollisionDirection::Top, 17U, callbacks));
    assert(inserted.size() == 1U);

    assert(PlayerCollisionStore::store(state, PlayerCollisionDirection::Bottom, 21U, callbacks));
    assert(PlayerCollisionStore::store(state, PlayerCollisionDirection::Left, 22U, callbacks));
    assert(PlayerCollisionStore::store(state, PlayerCollisionDirection::Right, 23U, callbacks));
    assert(inserted.size() == 4U);
    assert(inserted[1].dictionary == 0x5A00U);
    assert(inserted[2].dictionary == 0x5A80U);
    assert(inserted[3].dictionary == 0x5B00U);

    // Null dictionary still updates the per-direction id, but performs no insertion.
    state.dictionaries[2] = 0U;
    assert(PlayerCollisionStore::store(state, PlayerCollisionDirection::Left, 24U, callbacks));
    assert(state.ids[2] == 24U);
    assert(inserted.size() == 4U);
    return 0;
}
