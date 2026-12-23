#pragma once

#include "Gd22081CCArrayAbi.h"
#include "Gd22081SpawnTriggerActionAbi.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <vector>

namespace falkana::gd22081::abi {

// Builds a stable per-step view of SpawnTriggerAction objects held by the
// original GJEffectManager CCArray. The resolver is the memory/lifetime gate:
// it must verify that each original pointer is live and expose its readable,
// writable object byte range for the duration of the simulation step.
class SpawnTriggerQueueArrayView final {
public:
    using ObjectResolver = std::function<bool(
        std::uintptr_t originalObject, std::span<std::byte>& objectBytes)>;

    static bool collect(
        const cocos_abi::CCArrayStorageAbi& storage,
        const ObjectResolver& resolver,
        std::vector<std::span<std::byte>>& output) {
        if (!resolver || storage.count > storage.capacity)
            return false;
        if (storage.count != 0 && storage.objects == 0)
            return false;

        const auto* objectPointers =
            reinterpret_cast<const std::uintptr_t*>(storage.objects);
        std::vector<std::span<std::byte>> candidate;
        candidate.reserve(storage.count);

        for (std::uint32_t i = 0; i < storage.count; ++i) {
            const auto object = objectPointers[i];
            if (object == 0)
                return false;
            std::span<std::byte> bytes;
            if (!resolver(object, bytes) ||
                bytes.size() < SpawnTriggerActionBytes::minimumSize)
                return false;
            candidate.push_back(bytes);
        }

        output.swap(candidate);
        return true;
    }
};

} // namespace falkana::gd22081::abi
