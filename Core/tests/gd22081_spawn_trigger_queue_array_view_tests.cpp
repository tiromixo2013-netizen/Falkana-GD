#include "Gd22081SpawnTriggerQueueArrayView.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

using falkana::gd22081::abi::SpawnTriggerQueueArrayView;
using falkana::gd22081::cocos_abi::CCArrayStorageAbi;

int main() {
    std::array<std::byte, 52> actionA{};
    std::array<std::byte, 52> actionB{};
    const std::uintptr_t ptrA = 0x1000;
    const std::uintptr_t ptrB = 0x2000;
    std::array<std::uintptr_t, 2> pointers{ptrA, ptrB};
    CCArrayStorageAbi storage{};
    storage.count = 2;
    storage.capacity = 2;
    storage.objects = reinterpret_cast<std::uintptr_t>(pointers.data());

    std::unordered_map<std::uintptr_t, std::span<std::byte>> objects{
        {ptrA, actionA}, {ptrB, actionB}
    };
    std::vector<std::span<std::byte>> views;
    const bool collected = SpawnTriggerQueueArrayView::collect(
        storage,
        [&](std::uintptr_t object, std::span<std::byte>& bytes) {
            const auto found = objects.find(object);
            if (found == objects.end()) return false;
            bytes = found->second;
            return true;
        }, views);
    assert(collected);
    assert(views.size() == 2);
    assert(views[0].data() == actionA.data());
    assert(views[1].data() == actionB.data());

    const auto oldOutput = views;
    storage.count = 3;
    const bool rejectedCapacity = SpawnTriggerQueueArrayView::collect(
        storage,
        [&](std::uintptr_t object, std::span<std::byte>& bytes) {
            const auto found = objects.find(object);
            if (found == objects.end()) return false;
            bytes = found->second;
            return true;
        }, views);
    assert(!rejectedCapacity);
    assert(views.size() == oldOutput.size());
    assert(views[0].data() == oldOutput[0].data());

    storage.count = 1;
    pointers[0] = 0;
    const bool rejectedNull = SpawnTriggerQueueArrayView::collect(
        storage,
        [&](std::uintptr_t object, std::span<std::byte>& bytes) {
            const auto found = objects.find(object);
            if (found == objects.end()) return false;
            bytes = found->second;
            return true;
        }, views);
    assert(!rejectedNull);
    assert(views.size() == oldOutput.size());

    storage.count = 1;
    pointers[0] = ptrA;
    objects[ptrA] = std::span<std::byte>(actionA.data(), 23);
    const bool rejectedShortObject = SpawnTriggerQueueArrayView::collect(
        storage,
        [&](std::uintptr_t object, std::span<std::byte>& bytes) {
            const auto found = objects.find(object);
            if (found == objects.end()) return false;
            bytes = found->second;
            return true;
        }, views);
    assert(!rejectedShortObject);
    assert(views.size() == oldOutput.size());
    return 0;
}
