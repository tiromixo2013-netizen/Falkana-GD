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
    if (source.count > source.capacity || source.childIndex < -1)
        return false;

    // CCArray child removal can leave null tombstones until updateChildIndexes().
    // childIndex stores the physical scan limit from before those removals;
    // count remains the number of live entries.
    const std::uint32_t scanCount = source.childIndex == -1
        ? source.count : static_cast<std::uint32_t>(source.childIndex);
    if (scanCount > source.capacity || (scanCount != 0 && source.objects == 0))
        return false;

    auto* objects = reinterpret_cast<OriginalObject* const*>(source.objects);
    std::vector<NodeType*> resolved;
    resolved.reserve(source.count);
    std::unordered_set<NodeType*> unique;
    for (std::uint32_t i = 0; i < scanCount; ++i) {
        const auto* original = objects[i];
        if (!original) continue; // pending child-index compaction tombstone
        const auto binding = registry.findOriginal(original);
        if (!binding) return false;
        auto* node = static_cast<NodeType*>(registry.resolve(*binding));
        if (!node || !unique.insert(node).second) return false;
        resolved.push_back(node);
    }
    if (resolved.size() != source.count)
        return false;

    // Publish only a complete snapshot; failures leave the caller's data intact.
    destination.swap(resolved);
    return true;
}

 
// Recreate the original Cocos sibling arrival sequence on Axmol without
// forcing a sort. Both engines sort lazily by (local Z, arrival) on visit;
// calling reorderChild in source-array order reproduces the relative arrival
// order, including equal-Z siblings, while preserving each Axmol node's Z.
template <class NodeType>
bool synchronizeChildArrivalOrder(
    const void* originalParent,
    NodeType& axmolParent,
    const gd22081::cocos_abi::CCArrayStorageAbi& source,
    const CocosNodeBindingRegistry& registry) {
    const auto parentBinding = registry.findOriginal(originalParent);
    if (!parentBinding || registry.resolve(*parentBinding) != &axmolParent)
        return false;

    std::vector<NodeType*> ordered;
    if (!resolveOriginalNodeArray(source, registry, ordered))
        return false;

    const auto& currentChildren = axmolParent.getChildren();
    if (static_cast<std::size_t>(currentChildren.size()) != ordered.size())
        return false;

    // Validate the complete sibling set before mutating any arrival order.
    std::unordered_set<NodeType*> currentSet;
    for (std::size_t i = 0; i < static_cast<std::size_t>(currentChildren.size()); ++i) {
        auto* child = currentChildren.at(static_cast<decltype(currentChildren.size())>(i));
        if (!child || child->getParent() != &axmolParent || !currentSet.insert(child).second)
            return false;
    }
    for (auto* child : ordered) {
        if (currentSet.find(child) == currentSet.end() || child->getParent() != &axmolParent)
            return false;
    }

    for (auto* child : ordered)
        axmolParent.reorderChild(child, child->getLocalZOrder());
    return true;
}

} // namespace falkana::compat
