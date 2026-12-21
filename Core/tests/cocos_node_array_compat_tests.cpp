#include "CocosNodeArrayCompat.h"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <vector>

struct FakeNode {
    int id{};
    int z{1};
    int arrival{};
    FakeNode* parent{};
    std::vector<FakeNode*> children;

    FakeNode* getParent() const { return parent; }
    int getLocalZOrder() const { return z; }
    void reorderChild(FakeNode* child, int newZ) {
        assert(child && child->parent == this);
        child->z = newZ;
        child->arrival = ++nextArrival;
    }
    const std::vector<FakeNode*>& getChildren() const { return children; }
    int nextArrival{};
};
using Registry = falkana::compat::CocosNodeBindingRegistry;
using Storage = falkana::gd22081::cocos_abi::CCArrayStorageAbi;
using Object = falkana::gd22081::cocos_abi::CCObjectPrefix;

int main() {
    Object parentObject{}, a{}, b{}, c{};
    FakeNode parent{0}, na{1}, nb{2}, nc{3};
    Registry registry;
    assert(registry.bind(&parentObject, &parent, Registry::Ownership::Borrowed));
    assert(registry.bind(&a, &na, Registry::Ownership::Borrowed));
    assert(registry.bind(&b, &nb, Registry::Ownership::AdapterOwned));
    assert(registry.bind(&c, &nc, Registry::Ownership::Borrowed));

    na.parent = nb.parent = nc.parent = &parent;
    parent.children = {&na, &nb, &nc};
    Object* entries[] = {&c, &b, &a};
    Storage storage{3, 4, -1, 0, reinterpret_cast<std::uintptr_t>(entries)};

    std::vector<FakeNode*> output{&nc};
    assert(falkana::compat::resolveOriginalNodeArray(storage, registry, output));
    assert(output.size() == 3);
    assert(output[0] == &nc && output[1] == &nb && output[2] == &na);

    // Source CCArray order becomes Axmol's sibling arrival order. No eager sort
    // is performed; Axmol retains its normal lazy sort point during visit.
    assert(falkana::compat::synchronizeChildArrivalOrder(
        &parentObject, parent, storage, registry));
    assert(nc.arrival < nb.arrival && nb.arrival < na.arrival);
    assert(parent.children[0] == &na && parent.children[1] == &nb &&
           parent.children[2] == &nc);

    // A bad snapshot is rejected before any child arrival order is changed.
    const int oldA = na.arrival, oldB = nb.arrival, oldC = nc.arrival;
    Object missing{};
    entries[1] = &missing;
    assert(!falkana::compat::synchronizeChildArrivalOrder(
        &parentObject, parent, storage, registry));
    assert(na.arrival == oldA && nb.arrival == oldB && nc.arrival == oldC);

    entries[1] = &b;
    storage.count = 5;
    assert(!falkana::compat::resolveOriginalNodeArray(storage, registry, output));
    assert(output[0] == &nc && output[1] == &nb && output[2] == &na);

    storage.count = 3;
    entries[1] = &c; // duplicate Axmol child
    assert(!falkana::compat::resolveOriginalNodeArray(storage, registry, output));
    assert(output[0] == &nc && output[1] == &nb && output[2] == &na);

    // Pending CCArray child-index compaction uses null tombstones. The
    // resolver scans childIndex slots, skips tombstones, and checks live count.
    Object* tombstones[] = {&a, nullptr, &c, &b};
    storage.count = 2;
    storage.capacity = 4;
    storage.childIndex = 3;
    storage.objects = reinterpret_cast<std::uintptr_t>(tombstones);
    assert(falkana::compat::resolveOriginalNodeArray(storage, registry, output));
    assert(output.size() == 2 && output[0] == &na && output[1] == &nc);

    // A mismatch between physical non-null entries and logical count is invalid.
    storage.count = 3;
    assert(!falkana::compat::resolveOriginalNodeArray(storage, registry, output));
    assert(output.size() == 2 && output[0] == &na && output[1] == &nc);

    // The empty CCArray is a valid complete snapshot only for an empty parent.
    storage.count = 0;
    storage.childIndex = -1;
    storage.objects = 0;
    assert(falkana::compat::resolveOriginalNodeArray(storage, registry, output));
    assert(output.empty());
    assert(!falkana::compat::synchronizeChildArrivalOrder(
        &parentObject, parent, storage, registry));
    parent.children.clear();
    assert(falkana::compat::synchronizeChildArrivalOrder(
        &parentObject, parent, storage, registry));
}
