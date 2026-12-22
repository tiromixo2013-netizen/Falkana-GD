#include "CocosNodeTreeCompat.h"
#include <cassert>
#include <vector>

struct FakeNode {
    FakeNode* parent{};
    std::vector<FakeNode*> children;
    int z{};
    int tag{};

    FakeNode* getParent() const { return parent; }
    const std::vector<FakeNode*>& getChildren() const { return children; }
    int getLocalZOrder() const { return z; }
    void addChild(FakeNode* child, int localZ, int childTag) {
        if (!child || child->parent) return;
        child->parent = this;
        child->z = localZ;
        child->tag = childTag;
        children.push_back(child);
    }
    void reorderChild(FakeNode* child, int localZ) {
        if (!child || child->parent != this) return;
        child->z = localZ;
    }
    void removeChild(FakeNode* child, bool) {
        if (!child || child->parent != this) return;
        for (auto it = children.begin(); it != children.end(); ++it) {
            if (*it == child) { children.erase(it); break; }
        }
        child->parent = nullptr;
    }
};

using Registry = falkana::compat::CocosNodeBindingRegistry;
using Tree = falkana::compat::CocosNodeTreeCompat<FakeNode>;

int main() {
    Registry registry;
    Tree tree(registry);
    int originalParent{}, originalChild{}, unrelatedOriginal{};
    FakeNode parent, child, unrelated;

    assert(tree.registerNode(&originalParent, parent, Registry::Ownership::Borrowed));
    assert(tree.registerNode(&originalChild, child, Registry::Ownership::AdapterOwned));
    assert(tree.registerNode(&unrelatedOriginal, unrelated, Registry::Ownership::Borrowed));

    assert(tree.attach(&originalParent, &originalChild, parent, child, -3, 42));
    assert(child.getParent() == &parent);
    assert(child.getLocalZOrder() == -3);
    assert(child.tag == 42);
    assert(!tree.attach(&originalParent, &originalChild, parent, child, 0, 0));

    int originalGrandchild{};
    FakeNode grandchild;
    assert(tree.registerNode(&originalGrandchild, grandchild, Registry::Ownership::Borrowed));
    assert(tree.attach(&originalChild, &originalGrandchild, child, grandchild, 0, 7));
    assert(!tree.reorder(&unrelatedOriginal, &originalChild, unrelated, child, 8));
    assert(tree.reorder(&originalParent, &originalChild, parent, child, 8));
    assert(child.getLocalZOrder() == 8);

    // Non-cleanup detach preserves the mapping for a later reparent.
    assert(tree.detach(&originalParent, &originalChild, parent, child, false));
    assert(registry.findOriginal(&originalChild));
    assert(tree.attach(&originalParent, &originalChild, parent, child, 1, 42));

    // Cleanup detach invalidates the mapping before node destruction.
    auto stale = registry.findOriginal(&originalChild);
    assert(stale);
    assert(tree.detach(&originalParent, &originalChild, parent, child, true));
    assert(!registry.findOriginal(&originalChild));
    assert(!registry.findOriginal(&originalGrandchild));
    assert(registry.resolve(*stale) == nullptr);
    assert(!tree.attach(&originalParent, &originalChild, parent, child, 0, 0));

    // Explicit subtree invalidation is used when a runtime-owned root is
    // destroyed by its Axmol parent. It must invalidate every identity while
    // leaving the still-live fake tree untouched until the owner removes it.
    int originalRoot{}, originalNested{}, originalLeaf{};
    FakeNode root, nested, leaf;
    assert(tree.registerNode(&originalRoot, root, Registry::Ownership::AdapterOwned));
    assert(tree.registerNode(&originalNested, nested, Registry::Ownership::AdapterOwned));
    assert(tree.registerNode(&originalLeaf, leaf, Registry::Ownership::AdapterOwned));
    assert(tree.attach(&originalRoot, &originalNested, root, nested, 0, 1));
    assert(tree.attach(&originalNested, &originalLeaf, nested, leaf, 0, 2));
    const auto staleRoot = registry.findOriginal(&originalRoot);
    const auto staleNested = registry.findOriginal(&originalNested);
    const auto staleLeaf = registry.findOriginal(&originalLeaf);
    assert(staleRoot && staleNested && staleLeaf);
    assert(tree.unbindSubtreeMappings(root));
    assert(!registry.findOriginal(&originalRoot));
    assert(!registry.findOriginal(&originalNested));
    assert(!registry.findOriginal(&originalLeaf));
    assert(registry.resolve(*staleRoot) == nullptr);
    assert(registry.resolve(*staleNested) == nullptr);
    assert(registry.resolve(*staleLeaf) == nullptr);
    assert(nested.getParent() == &root);
    assert(leaf.getParent() == &nested);
}
