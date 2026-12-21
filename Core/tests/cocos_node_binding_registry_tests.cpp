#include "CocosNodeBindingRegistry.h"
#include <cassert>

using Registry = falkana::compat::CocosNodeBindingRegistry;

int main() {
    Registry registry;
    int originalA = 1, originalB = 2, axmolA = 3, axmolB = 4;

    assert(!registry.bind(nullptr, &axmolA, Registry::Ownership::Borrowed));
    assert(!registry.bind(&originalA, nullptr, Registry::Ownership::Borrowed));
    assert(registry.bind(&originalA, &axmolA, Registry::Ownership::Borrowed));
    assert(registry.size() == 1);

    auto first = registry.findOriginal(&originalA);
    assert(first && first->axmol == &axmolA);
    assert(registry.resolve(*first) == &axmolA);
    auto reverse = registry.findAxmol(&axmolA);
    assert(reverse && reverse->original == &originalA);

    // Neither side may be aliased to a second live binding.
    assert(!registry.bind(&originalA, &axmolB, Registry::Ownership::AdapterOwned));
    assert(!registry.bind(&originalB, &axmolA, Registry::Ownership::AdapterOwned));
    assert(registry.bind(&originalB, &axmolB, Registry::Ownership::AdapterOwned));

    assert(registry.unbindOriginal(&originalA));
    assert(!registry.findOriginal(&originalA));
    assert(!registry.findAxmol(&axmolA));
    assert(registry.resolve(*first) == nullptr);

    // Rebinding the same address must not revive an old copied handle.
    assert(registry.bind(&originalA, &axmolA, Registry::Ownership::Borrowed));
    assert(registry.resolve(*first) == nullptr);
    auto second = registry.findOriginal(&originalA);
    assert(second && second->generation != first->generation);
    assert(registry.resolve(*second) == &axmolA);

    assert(!registry.unbindOriginal(reinterpret_cast<void*>(0x1)));
    assert(registry.unbindAxmol(&axmolA));
    assert(!registry.findOriginal(&originalA));
    assert(registry.unbindOriginal(&originalB));
    assert(registry.size() == 0);
}
