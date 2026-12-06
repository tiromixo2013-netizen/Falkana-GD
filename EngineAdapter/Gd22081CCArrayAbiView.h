#pragma once

#include "Gd22081CCArrayStorageOps.h"

namespace falkana::gd22081::cocos_abi {

// Non-owning adapter over an already-constructed original-layout CCArray.
// It does not construct/destroy CCObject state or export original mangled
// symbols; those require the separately verified native constructor/vtable
// and game-facing symbol bridge.
class CCArrayAbiView {
public:
    explicit CCArrayAbiView(CCArrayAbi* array) noexcept : array_(array) {}

    bool valid() const noexcept {
        return array_ != nullptr && array_->arrayStorage != 0;
    }

    std::uint32_t count() const noexcept {
        const auto* value = storage();
        return value ? value->count : 0;
    }

    std::uint32_t capacity() const noexcept {
        const auto* value = storage();
        return value ? value->capacity : 0;
    }

    CCObjectPrefix* objectAtIndex(std::uint32_t index) const noexcept {
        const auto* value = storage();
        if (!value || index >= value->count)
            return nullptr;
        auto* objects = reinterpret_cast<CCObjectPrefix**>(value->objects);
        return objects[index];
    }

    bool addObject(CCObjectPrefix* object) const noexcept {
        return ccarray::appendObject(storage(), object);
    }

    bool insertObject(CCObjectPrefix* object, std::uint32_t index) const noexcept {
        return ccarray::insertObjectAtIndex(storage(), object, index);
    }

    bool removeObjectAtIndex(std::uint32_t index,
                             bool releaseObject = true) const noexcept {
        return ccarray::removeObjectAtIndex(storage(), index, releaseObject);
    }

    bool removeObjectAtIndexChild(std::uint32_t index,
                                  bool releaseObject = true) const noexcept {
        return ccarray::removeObjectAtIndexChild(storage(), index, releaseObject);
    }

    bool fastRemoveObjectAtIndex(std::uint32_t index) const noexcept {
        return ccarray::fastRemoveObjectAtIndex(storage(), index);
    }

    bool fastRemoveObjectAtIndexChild(std::uint32_t index) const noexcept {
        return ccarray::fastRemoveObjectAtIndexChild(storage(), index);
    }

    bool removeObject(CCObjectPrefix* object,
                      bool releaseObject = true) const noexcept {
        return ccarray::removeObject(storage(), object, releaseObject);
    }

    void removeAllObjects() const noexcept {
        ccarray::removeAllObjects(storage());
    }

    std::int32_t indexOfObject(const CCObjectPrefix* object) const noexcept {
        return ccarray::indexOfObject(storage(), object);
    }

    bool containsObject(const CCObjectPrefix* object) const noexcept {
        return ccarray::containsObject(storage(), object);
    }

    bool exchangeObjectsAtIndexes(std::uint32_t first,
                                  std::uint32_t second) const noexcept {
        return ccarray::swapObjectsAtIndexes(storage(), first, second);
    }

    void recreateChildIndexes() const noexcept {
        ccarray::recreateChildIndexes(storage());
    }

private:
    ccarray::Storage* storage() const noexcept {
        return array_ ? reinterpret_cast<ccarray::Storage*>(array_->arrayStorage) : nullptr;
    }

    CCArrayAbi* array_{};
};

} // namespace falkana::gd22081::cocos_abi
