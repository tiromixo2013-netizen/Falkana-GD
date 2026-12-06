#pragma once

#include "Gd22081CocosObjectAbi.h"

#include <cstddef>
#include <vector>

namespace falkana::gd22081::cocos_abi {

// Semantic adapter for the verified 2.2081 CCObject/CCPoolManager lifetime
// path. This is not a drop-in binary CCAutoreleasePool object: it reproduces
// the observed retain/release and nested-pool semantics using Falkana-owned
// storage. Native object prefixes remain at their original field offsets.
class Gd22081AutoreleasePoolAdapter final {
public:
    Gd22081AutoreleasePoolAdapter() = default;
    ~Gd22081AutoreleasePoolAdapter();

    Gd22081AutoreleasePoolAdapter(const Gd22081AutoreleasePoolAdapter&) = delete;
    Gd22081AutoreleasePoolAdapter& operator=(const Gd22081AutoreleasePoolAdapter&) = delete;

    // Matches CCObject::autorelease(): register in the current pool and return
    // the same object pointer. The pool takes one retain and immediately
    // balances it with release, as CCArray::addObject + CCObject::release do.
    CCObjectPrefix* autorelease(CCObjectPrefix* object);

    // Matches CCPoolManager::push/pop. The root pool is lazily created and is
    // retained after pop; nested pools are drained and removed.
    void push();
    void pop();

    // Matches CCPoolManager::finalize(): drain every pool without destroying
    // the manager's root-pool container.
    void finalize();

    // Matches the destructor-side removeObject path: remove all autorelease
    // entries for this object from the current pool without releasing it.
    void removeObject(CCObjectPrefix* object) noexcept;

    std::size_t poolCount() const noexcept { return _pools.size(); }
    std::size_t currentObjectCount() const noexcept;
    std::size_t currentAutoreleaseCount(const CCObjectPrefix* object) const noexcept;

private:
    struct Pool {
        std::vector<CCObjectPrefix*> objects;
    };

    Pool& currentPool();
    void clear(Pool& pool) noexcept;

    std::vector<Pool> _pools;
};

} // namespace falkana::gd22081::cocos_abi
