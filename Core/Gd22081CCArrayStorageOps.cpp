#include "Gd22081CCArrayAbi.h"
#include "Gd22081CCArrayStorageOps.h"

#include <cstdlib>
#include <cstring>
#include <limits>

namespace falkana::gd22081::cocos_abi::ccarray {
namespace {

Object** objectArray(Storage* storage) noexcept {
    return storage ? reinterpret_cast<Object**>(storage->objects) : nullptr;
}

const Object* const* objectArray(const Storage* storage) noexcept {
    return storage ? reinterpret_cast<const Object* const*>(storage->objects) : nullptr;
}

void retainIfPresent(Object* object) noexcept {
    if (object)
        retain(object);
}

void releaseIfPresent(Object* object) noexcept {
    if (object)
        release(object);
}

} // namespace

Storage* create(std::uint32_t requestedCapacity) noexcept {
    const std::uint32_t capacity = requestedCapacity == 0 ? 1 : requestedCapacity;
    if (capacity > std::numeric_limits<std::size_t>::max() / sizeof(Object*))
        return nullptr;

    auto* storage = static_cast<Storage*>(std::malloc(sizeof(Storage)));
    if (!storage)
        return nullptr;

    auto** objects = static_cast<Object**>(
        std::calloc(static_cast<std::size_t>(capacity), sizeof(Object*)));
    if (!objects) {
        std::free(storage);
        return nullptr;
    }

    storage->count = 0;
    storage->capacity = capacity;
    storage->childIndex = -1;
    storage->reserved0c = 0;
    storage->objects = reinterpret_cast<std::uintptr_t>(objects);
    return storage;
}

bool ensureExtraCapacity(Storage* storage, std::uint32_t extra) noexcept {
    if (!storage)
        return false;
    if (extra > std::numeric_limits<std::uint32_t>::max() - storage->count)
        return false;

    const std::uint32_t required = storage->count + extra;
    if (required <= storage->capacity)
        return true;

    std::uint32_t capacity = storage->capacity ? storage->capacity : 1;
    while (capacity < required) {
        if (capacity > std::numeric_limits<std::uint32_t>::max() / 2) {
            capacity = required;
            break;
        }
        capacity *= 2;
    }
    if (capacity > std::numeric_limits<std::size_t>::max() / sizeof(Object*))
        return false;

    auto** resized = static_cast<Object**>(
        std::realloc(objectArray(storage),
                     static_cast<std::size_t>(capacity) * sizeof(Object*)));
    if (!resized)
        return false;

    std::memset(resized + storage->capacity, 0,
                static_cast<std::size_t>(capacity - storage->capacity) *
                    sizeof(Object*));
    storage->objects = reinterpret_cast<std::uintptr_t>(resized);
    storage->capacity = capacity;
    return true;
}

bool appendObject(Storage* storage, Object* object) noexcept {
    if (!storage || !object || !ensureExtraCapacity(storage, 1))
        return false;
    retainIfPresent(object);
    objectArray(storage)[storage->count] = object;
    ++storage->count;
    return true;
}

bool insertObjectAtIndex(Storage* storage, Object* object,
                         std::uint32_t index) noexcept {
    if (!storage || !object || index > storage->count ||
        !ensureExtraCapacity(storage, 1))
        return false;

    auto** objects = objectArray(storage);
    if (index < storage->count) {
        std::memmove(objects + index + 1, objects + index,
                     static_cast<std::size_t>(storage->count - index) *
                         sizeof(Object*));
    }
    retainIfPresent(object);
    objects[index] = object;
    ++storage->count;
    return true;
}

bool removeObjectAtIndex(Storage* storage, std::uint32_t index,
                         bool releaseObject) noexcept {
    if (!storage || index >= storage->count)
        return false;

    auto** objects = objectArray(storage);
    Object* removed = objects[index];
    if (releaseObject)
        releaseIfPresent(removed);

    --storage->count;
    if (index < storage->count) {
        std::memmove(objects + index, objects + index + 1,
                     static_cast<std::size_t>(storage->count - index) *
                         sizeof(Object*));
    }
    objects[storage->count] = nullptr;
    return true;
}

bool fastRemoveObjectAtIndex(Storage* storage,
                             std::uint32_t index) noexcept {
    if (!storage || index >= storage->count)
        return false;

    auto** objects = objectArray(storage);
    Object* removed = objects[index];
    releaseIfPresent(removed);

    --storage->count;
    objects[index] = objects[storage->count];
    objects[storage->count] = nullptr;
    return true;
}

std::int32_t indexOfObject(const Storage* storage,
                           const Object* object) noexcept {
    if (!storage || !object)
        return -1;
    auto* objects = objectArray(storage);
    for (std::uint32_t i = 0; i < storage->count; ++i) {
        if (objects[i] == object)
            return static_cast<std::int32_t>(i);
    }
    return -1;
}

bool removeObject(Storage* storage, Object* object,
                  bool releaseObject) noexcept {
    const std::int32_t index = indexOfObject(storage, object);
    return index >= 0 &&
           removeObjectAtIndex(storage, static_cast<std::uint32_t>(index),
                               releaseObject);
}

void removeAllObjects(Storage* storage) noexcept {
    if (!storage)
        return;
    auto** objects = objectArray(storage);
    while (storage->count != 0) {
        --storage->count;
        Object* object = objects[storage->count];
        objects[storage->count] = nullptr;
        releaseIfPresent(object);
    }
}

bool containsObject(const Storage* storage, const Object* object) noexcept {
    return indexOfObject(storage, object) >= 0;
}

bool swapObjectsAtIndexes(Storage* storage, std::uint32_t first,
                          std::uint32_t second) noexcept {
    if (!storage || first >= storage->count || second >= storage->count)
        return false;
    auto** objects = objectArray(storage);
    Object* temporary = objects[first];
    objects[first] = objects[second];
    objects[second] = temporary;
    return true;
}

void destroy(Storage*& storage) noexcept {
    if (!storage)
        return;
    removeAllObjects(storage);
    std::free(objectArray(storage));
    std::free(storage);
    storage = nullptr;
}

} // namespace falkana::gd22081::cocos_abi::ccarray
