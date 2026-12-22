#include "CocosNodeReverseCompat.h"

#include <cassert>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct FakeNode {
    FakeNode* parent{};
    std::vector<FakeNode*> children;
    int tag{};
    std::string name{};

    FakeNode* getParent() const { return parent; }
    const std::vector<FakeNode*>& getChildren() const { return children; }
    FakeNode* getChildByName(std::string_view value) const {
        for (auto* child : children)
            if (child && child->name == value) return child;
        return nullptr;
    }
    FakeNode* getChildByTag(int value) const {
        for (auto* child : children)
            if (child && child->tag == value) return child;
        return nullptr;
    }
    void addChild(FakeNode* child, int childTag, std::string childName = {}) {
        child->parent = this;
        child->tag = childTag;
        child->name = std::move(childName);
        children.push_back(child);
    }
};

int main() {
    using Registry = falkana::compat::CocosNodeBindingRegistry;
    Registry registry;
    int originalParent{}, originalA{}, originalB{}, unboundOriginal{};
    FakeNode parent, a, b, unbound;

    assert(registry.bind(&originalParent, &parent, Registry::Ownership::Borrowed));
    assert(registry.bind(&originalA, &a, Registry::Ownership::AdapterOwned));
    assert(registry.bind(&originalB, &b, Registry::Ownership::AdapterOwned));
    parent.addChild(&a, 11, "player");
    parent.addChild(&b, 22, "spider");

    assert(falkana::compat::originalIdentityForAxmolNode(parent, registry) == &originalParent);
    assert(falkana::compat::originalIdentityForAxmolNode(a, registry) == &originalA);

    const void* originalParentOut = reinterpret_cast<const void*>(0x1);
    assert(falkana::compat::originalParentForAxmolNode(a, registry, originalParentOut));
    assert(originalParentOut == &originalParent);
    assert(falkana::compat::originalParentForAxmolNode(parent, registry, originalParentOut));
    assert(originalParentOut == nullptr);

    assert(falkana::compat::originalChildForAxmolNodeByTag(parent, 22, registry) == &originalB);
    assert(falkana::compat::originalChildForAxmolNodeByTag(parent, 99, registry) == nullptr);
    assert(falkana::compat::originalChildForAxmolNodeByName(parent, "spider", registry) == &originalB);
    assert(falkana::compat::originalChildForAxmolNodeByName(parent, "missing", registry) == nullptr);
    assert(falkana::compat::originalChildForAxmolNodeAtIndex(parent, 0, registry) == &originalA);
    assert(falkana::compat::originalChildForAxmolNodeAtIndex(parent, 2, registry) == nullptr);
    assert(falkana::compat::mappedAxmolChildCount(parent, registry) == 2);

    std::vector<const void*> children{reinterpret_cast<const void*>(0x1)};
    assert(falkana::compat::copyOriginalChildIdentitiesForAxmolNode(parent, registry, children));
    assert(children.size() == 2 && children[0] == &originalA && children[1] == &originalB);

    // A partially mapped subtree must fail atomically rather than leak a
    // partial Cocos child array to the original caller.
    assert(registry.bind(&unboundOriginal, &unbound, Registry::Ownership::AdapterOwned));
    parent.addChild(&unbound, 33);
    const auto previous = children;
    assert(!falkana::compat::copyOriginalChildIdentitiesForAxmolNode(parent, registry, children));
    assert(children == previous);
    assert(falkana::compat::originalChildForAxmolNodeByTag(parent, 33, registry) == &unboundOriginal);
}
