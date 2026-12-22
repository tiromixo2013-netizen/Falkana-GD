#pragma once

#include "CocosNodeBindingRegistry.h"

#include <cstddef>
#include <vector>

namespace falkana::compat {

// Source-level scene-graph adapter. NodeType is ax::Node in production and a
// small fake in unit tests. Original Cocos pointers are identity keys only.
template <class NodeType>
class CocosNodeTreeCompat final {
public:
    explicit CocosNodeTreeCompat(CocosNodeBindingRegistry& registry)
        : registry_(registry) {}

    bool registerNode(const void* original, NodeType& axmol,
                      CocosNodeBindingRegistry::Ownership ownership) {
        return registry_.bind(original, &axmol, ownership);
    }

    bool attach(const void* originalParent, const void* originalChild,
                NodeType& parent, NodeType& child, int localZOrder, int tag) {
        if (!isBound(originalParent, parent) || !isBound(originalChild, child))
            return false;
        if (child.getParent() != nullptr)
            return false;
        for (auto* ancestor = &parent; ancestor; ancestor = ancestor->getParent()) {
            if (ancestor == &child)
                return false;
        }
        parent.addChild(&child, localZOrder, tag);
        return child.getParent() == &parent;
    }

    bool reorder(const void* originalParent, const void* originalChild,
                 NodeType& parent, NodeType& child, int localZOrder) {
        if (!isBound(originalParent, parent) || !isBound(originalChild, child) ||
            child.getParent() != &parent)
            return false;
        parent.reorderChild(&child, localZOrder);
        return child.getParent() == &parent && child.getLocalZOrder() == localZOrder;
    }

    // Invalidate every mapped original identity in a subtree before an
    // externally-owned scene root is destroyed by its Axmol parent.
    bool unbindSubtreeMappings(NodeType& root) {
        return unbindSubtree(root);
    }

    bool detach(const void* originalParent, const void* originalChild,
                NodeType& parent, NodeType& child, bool cleanup) {
        if (!isBound(originalParent, parent) || !isBound(originalChild, child) ||
            child.getParent() != &parent)
            return false;

        // Invalidate the entire subtree before cleanup can synchronously destroy
        // descendants. Keeping only the root mapping would leave dangling entries
        // for every mapped child released by Axmol's recursive cleanup.
        if (cleanup && !unbindSubtree(child))
            return false;
        parent.removeChild(&child, cleanup);
        // cleanup=true may destroy child synchronously; never dereference it again.
        return cleanup || child.getParent() == nullptr;
    }

private:
    bool unbindSubtree(NodeType& node) {
        // Snapshot descendants while the subtree is still alive.
        const auto& children = node.getChildren();
        std::vector<NodeType*> descendants;
        descendants.reserve(static_cast<std::size_t>(children.size()));
        for (std::size_t i = 0; i < static_cast<std::size_t>(children.size()); ++i)
            descendants.push_back(children.at(static_cast<decltype(children.size())>(i)));

        for (auto* descendant : descendants) {
            if (!descendant || !unbindSubtree(*descendant))
                return false;
        }
        const auto binding = registry_.findAxmol(&node);
        if (binding && !registry_.unbindAxmol(&node))
            return false;
        return true;
    }

    bool isBound(const void* original, NodeType& axmol) const {
        const auto handle = registry_.findOriginal(original);
        return handle && registry_.resolve(*handle) == &axmol;
    }

    CocosNodeBindingRegistry& registry_;
};

} // namespace falkana::compat
