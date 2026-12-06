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

    // Original CCAutoreleasePool::addObject first calls CCArray::addObject
    // (which retains), increments CCObject +0x18, then calls release().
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
        if (object)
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

    auto& entries = _pools.back().objects;
    const auto occurrences = object->autoreleasePoolCount;
    for (std::uint32_t removed = 0; removed < occurrences; ++removed) {
        const auto it = std::find(entries.begin(), entries.end(), object);
        if (it == entries.end())
            break;
        // Native removeObject passes cleanup=false: erase the array entry
        // without issuing another release during object destruction.
        entries.erase(it);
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
