#include "CocosNodeArrayCompat.h"
#include <cassert>
#include <cstdint>
#include <vector>

struct FakeNode { int id{}; };
using Registry = falkana::compat::CocosNodeBindingRegistry;
using Storage = falkana::gd22081::cocos_abi::CCArrayStorageAbi;
using Object = falkana::gd22081::cocos_abi::CCObjectPrefix;

int main() {
    Object a{}, b{}, c{};
    FakeNode na{1}, nb{2}, nc{3};
    Registry registry;
    assert(registry.bind(&a, &na, Registry::Ownership::Borrowed));
    assert(registry.bind(&b, &nb, Registry::Ownership::AdapterOwned));
    assert(registry.bind(&c, &nc, Registry::Ownership::Borrowed));

    Object* entries[] = {&c, &a, &b};
    Storage storage{3, 4, -1, 0, reinterpret_cast<std::uintptr_t>(entries)};
    std::vector<FakeNode*> output{&nc};
    assert((falkana::compat::resolveOriginalNodeArray(storage, registry, output)));
    assert(output.size() == 3);
    assert(output[0] == &nc && output[1] == &na && output[2] == &nb);

    // Missing bindings and malformed storage fail atomically.
    Object missing{};
    entries[1] = &missing;
    auto previous = output;
    assert(!falkana::compat::resolveOriginalNodeArray(storage, registry, output));
    assert(output == previous);

    entries[1] = &a;
    storage.count = 5;
    assert(!falkana::compat::resolveOriginalNodeArray(storage, registry, output));
    assert(output == previous);

    storage.count = 3;
    entries[1] = &c; // A single Axmol node cannot appear twice as two children.
    assert(!falkana::compat::resolveOriginalNodeArray(storage, registry, output));
    assert(output == previous);

    storage.count = 0;
    storage.objects = 0;
    assert(falkana::compat::resolveOriginalNodeArray(storage, registry, output));
    assert(output.empty());
}
