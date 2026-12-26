#include "falkana/gameplay/player_pre_collision.hpp"

#include <cassert>
#include <cstdint>
#include <string>
#include <vector>

using namespace falkana::gameplay;

int main() {
    PlayerPreCollisionState state;
    state.grounded = true;
    state.previousGrounded = false;
    state.field820 = true;
    state.field988 = true;
    state.field989 = false;
    state.field659 = false;
    state.fieldB29 = false;
    state.fieldB2A = false;
    state.fieldB0C = 3;
    state.fieldA70 = 12.5;
    state.fieldB10 = -1.0;
    state.contactCoordinates = {1.0, 2.0, 3.0, 4.0};
    state.rememberedObject = 0x1000;
    state.secondaryRememberedObject = 0x2000;
    state.collisionPointerArray = 0x3000;
    state.collisionPointerCount = 8;
    state.transientNodeHead = 0x4000;
    state.transientNodeTailOrState = 0x5000;

    std::vector<std::string> order;
    std::vector<std::pair<std::int32_t, std::uintptr_t>> inserted;
    PlayerPreCollisionCallbacks callbacks;
    callbacks.releaseTransientNodes = [&](std::uintptr_t head) {
        assert(head == 0x4000);
        order.emplace_back("free");
    };
    callbacks.clearCollisionPointerArray = [&](std::uintptr_t array, std::size_t count) {
        assert(array == 0x3000 && count == 8);
        order.emplace_back("clear");
    };
    callbacks.readCollisionKey = [&](std::uintptr_t object) {
        order.emplace_back(object == 0x1000 ? "read1" : "read2");
        return object == 0x1000 ? 11 : 22;
    };
    callbacks.insertRememberedObject = [&](std::int32_t key, std::uintptr_t object) {
        order.emplace_back(object == 0x1000 ? "insert1" : "insert2");
        inserted.emplace_back(key, object);
    };

    PlayerPreCollision::run(state, callbacks);
    assert(state.previousGrounded);
    assert(!state.field820 && state.field989 && !state.field988);
    assert((state.contactCoordinates == std::array<double,4>{0,0,0,0}));
    assert(state.fieldB0C == 0 && state.fieldB10 == 12.5);
    assert(state.field659 && state.rememberedObject == 0x1000);
    assert(state.transientNodeHead == 0 && state.transientNodeTailOrState == 0);
    assert((order == std::vector<std::string>{
        "free", "clear", "read1", "insert1", "read2", "insert2"}));
    assert(inserted.size() == 2 && inserted[0].first == 11 && inserted[1].first == 22);

    // Once +0x659 is already set, preCollision clears the +0x660 remembered object.
    state.field659 = true;
    state.rememberedObject = 0x1000;
    order.clear();
    inserted.clear();
    PlayerPreCollision::run(state, callbacks);
    assert(state.rememberedObject == 0);
    assert((order == std::vector<std::string>{"clear", "read2", "insert2"}));
    assert(inserted.size() == 1 && inserted[0].second == 0x2000);

    // The B0C reset only occurs for grounded && !B29 && !B2A && B0C > 0.
    state.grounded = false;
    state.fieldB0C = 9;
    state.fieldB10 = -3.0;
    state.rememberedObject = 0;
    state.secondaryRememberedObject = 0;
    PlayerPreCollision::run(state);
    assert(state.fieldB0C == 9 && state.fieldB10 == -3.0);
    return 0;
}
