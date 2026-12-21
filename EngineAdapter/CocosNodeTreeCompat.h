#pragma once

#include "CocosNodeBindingRegistry.h"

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

    bool detach(const void* originalParent, const void* originalChild,
                NodeType& parent, NodeType& child, bool cleanup) {
        if (!isBound(originalParent, parent) || !isBound(originalChild, child) ||
            child.getParent() != &parent)
            return false;

        // Invalidate identity before cleanup can release/destroy the Axmol node.
        if (cleanup && !registry_.unbindOriginal(originalChild))
            return false;
        parent.removeChild(&child, cleanup);
        // cleanup=true may destroy child synchronously; never dereference it again.
        return cleanup || child.getParent() == nullptr;
    }

private:
    bool isBound(const void* original, NodeType& axmol) const {
        const auto handle = registry_.findOriginal(original);
        return handle && registry_.resolve(*handle) == &axmol;
    }

    CocosNodeBindingRegistry& registry_;
};

} // namespace falkana::compat
