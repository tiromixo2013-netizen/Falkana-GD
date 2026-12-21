#pragma once

#include "CocosNodeBindingRegistry.h"
#include "Gd22081CCArrayAbi.h"

#include <cstdint>
#include <unordered_set>
#include <vector>

namespace falkana::compat {

// Read-only bridge from the original 2.2081 CCArray storage to Axmol nodes.
// It preserves CCArray order and never casts a Cocos object pointer to ax::Node*.
template <class NodeType>
bool resolveOriginalNodeArray(
    const gd22081::cocos_abi::CCArrayStorageAbi& source,
    const CocosNodeBindingRegistry& registry,
    std::vector<NodeType*>& destination) {
    using OriginalObject = gd22081::cocos_abi::CCObjectPrefix;
    if (source.count > source.capacity || (source.count != 0 && source.objects == 0))
        return false;

    auto** objects = reinterpret_cast<OriginalObject* const*>(source.objects);
    std::vector<NodeType*> resolved;
    resolved.reserve(source.count);
    std::unordered_set<NodeType*> unique;
    for (std::uint32_t i = 0; i < source.count; ++i) {
        const auto* original = objects[i];
        if (!original) return false;
        const auto binding = registry.findOriginal(original);
        if (!binding) return false;
        auto* node = static_cast<NodeType*>(registry.resolve(*binding));
        if (!node || !unique.insert(node).second) return false;
        resolved.push_back(node);
    }

    // Publish only a complete snapshot; failures leave the caller's data intact.
    destination.swap(resolved);
    return true;
}

} // namespace falkana::compat
