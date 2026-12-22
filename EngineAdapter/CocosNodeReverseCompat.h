#pragma once

#include "CocosNodeBindingRegistry.h"

#include <unordered_set>
#include <vector>

namespace falkana::compat {

// Reverse identity bridge used when a Cocos-facing facade asks Axmol for
// parent/child relationships. Original pointers are returned only from the
// generation-checked registry; Axmol pointers are never cast to Cocos types.
template <class NodeType>
const void* originalIdentityForAxmolNode(
    const NodeType& node, const CocosNodeBindingRegistry& registry) {
    const auto binding = registry.findAxmol(&node);
    return binding && registry.resolve(*binding) == &node
        ? binding->original : nullptr;
}

template <class NodeType>
bool originalParentForAxmolNode(
    const NodeType& node, const CocosNodeBindingRegistry& registry,
    const void*& originalParent) {
    originalParent = nullptr;
    const auto* parent = node.getParent();
    if (!parent)
        return true;
    const auto binding = registry.findAxmol(parent);
    if (!binding || registry.resolve(*binding) != parent)
        return false;
    originalParent = binding->original;
    return true;
}

template <class NodeType>
const void* originalChildForAxmolNodeByTag(
    const NodeType& parent, int tag, const CocosNodeBindingRegistry& registry) {
    auto* child = parent.getChildByTag(tag);
    if (!child || child->getParent() != &parent)
        return nullptr;
    return originalIdentityForAxmolNode(*child, registry);
}

template <class NodeType>
bool copyOriginalChildIdentitiesForAxmolNode(
    const NodeType& parent, const CocosNodeBindingRegistry& registry,
    std::vector<const void*>& destination) {
    const auto& children = parent.getChildren();
    std::vector<const void*> resolved;
    resolved.reserve(static_cast<std::size_t>(children.size()));
    std::unordered_set<const void*> unique;
    for (std::size_t i = 0; i < static_cast<std::size_t>(children.size()); ++i) {
        auto* child = children.at(static_cast<decltype(children.size())>(i));
        if (!child || child->getParent() != &parent)
            return false;
        const void* original = originalIdentityForAxmolNode(*child, registry);
        if (!original || !unique.insert(original).second)
            return false;
        resolved.push_back(original);
    }
    destination.swap(resolved);
    return true;
}

} // namespace falkana::compat
