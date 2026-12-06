#include "Gd22081AutoreleasePoolAdapter.h"

#include <algorithm>

namespace falkana::gd22081::cocos_abi {

Gd22081AutoreleasePoolAdapter::~Gd22081AutoreleasePoolAdapter() {
    finalize();
    _pools.clear();
}

Gd22081AutoreleasePoolAdapter::Pool&
Gd22081AutoreleasePoolAdapter::currentPool() {
    if (_pools.empty())
        push();
    return _pools.back();
}

CCObjectPrefix* Gd22081AutoreleasePoolAdapter::autorelease(CCObjectPrefix* object) {
    if (!object)
        return nullptr;

    auto& pool = currentPool();
    pool.objects.push_back(object);

    // Original CCAutoreleasePool::addObject records the entry in CCArray,
    // increments +0x18, then balances the temporary retain with release().
    retain(object);
    ++object->autoreleasePoolCount;
    release(object);
    return object;
}

void Gd22081AutoreleasePoolAdapter::push() {
    _pools.emplace_back();
}

void Gd22081AutoreleasePoolAdapter::clear(Pool& pool) noexcept {
    // Original clear() decrements every object's +0x18 counter before
    // CCArray::removeAllObjects releases the array's retained references.
    for (auto* object : pool.objects) {
        if (object && object->autoreleasePoolCount != 0)
            --object->autoreleasePoolCount;
    }

    for (auto* object : pool.objects) {
        if (object)
            release(object);
    }
    pool.objects.clear();
}

void Gd22081AutoreleasePoolAdapter::pop() {
    if (_pools.empty())
        return;

    clear(_pools.back());
    if (_pools.size() > 1)
        _pools.pop_back();
}

void Gd22081AutoreleasePoolAdapter::finalize() {
    for (auto& pool : _pools)
        clear(pool);
}

void Gd22081AutoreleasePoolAdapter::removeObject(CCObjectPrefix* object) noexcept {
    if (!object || _pools.empty())
        return;

    // CCPoolManager::removeObject delegates to the current release pool.
    // Remove every matching entry without releasing: this is the destructor
    // path, and each removed registration must also leave +0x18 bookkeeping.
    auto& entries = _pools.back().objects;
    auto it = entries.begin();
    while (it != entries.end()) {
        if (*it != object) {
            ++it;
            continue;
        }

        it = entries.erase(it);
        if (object->autoreleasePoolCount != 0)
            --object->autoreleasePoolCount;
    }
}

std::size_t Gd22081AutoreleasePoolAdapter::currentObjectCount() const noexcept {
    return _pools.empty() ? 0 : _pools.back().objects.size();
}

std::size_t Gd22081AutoreleasePoolAdapter::currentAutoreleaseCount(
    const CCObjectPrefix* object) const noexcept {
    if (!object || _pools.empty())
        return 0;
    return static_cast<std::size_t>(std::count(
        _pools.back().objects.begin(), _pools.back().objects.end(), object));
}

} // namespace falkana::gd22081::cocos_abi
