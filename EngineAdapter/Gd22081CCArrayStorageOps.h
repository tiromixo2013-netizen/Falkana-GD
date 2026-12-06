#pragma once

#include "Gd22081CCArrayAbi.h"

#include <cstdint>

namespace falkana::gd22081::cocos_abi::ccarray {

using Storage = CCArrayStorageAbi;
using Object = CCObjectPrefix;

// Operations mirror the inspected valid-index paths in GD 2.2081's
// ccArray* helpers. They operate on the original 0x18-byte storage layout.
Storage* create(std::uint32_t requestedCapacity) noexcept;
void destroy(Storage*& storage) noexcept;

bool ensureExtraCapacity(Storage* storage, std::uint32_t extra) noexcept;
bool appendObject(Storage* storage, Object* object) noexcept;
bool insertObjectAtIndex(Storage* storage, Object* object,
                         std::uint32_t index) noexcept;
bool removeObjectAtIndex(Storage* storage, std::uint32_t index,
                         bool releaseObject) noexcept;
bool fastRemoveObjectAtIndex(Storage* storage,
                             std::uint32_t index) noexcept;
bool removeObject(Storage* storage, Object* object,
                  bool releaseObject) noexcept;
void removeAllObjects(Storage* storage) noexcept;
void updateChildIndexes(Storage* storage) noexcept;
void recreateChildIndexes(Storage* storage) noexcept;
bool appendObjectChild(Storage* storage, Object* object) noexcept;
bool removeObjectAtIndexChild(Storage* storage, std::uint32_t index,
                              bool releaseObject) noexcept;
bool fastRemoveObjectAtIndexChild(Storage* storage,
                                  std::uint32_t index) noexcept;
std::int32_t objectChildIndex(const Object* object) noexcept;
std::int32_t indexOfObject(const Storage* storage,
                           const Object* object) noexcept;
bool containsObject(const Storage* storage,
                    const Object* object) noexcept;
bool swapObjectsAtIndexes(Storage* storage, std::uint32_t first,
                          std::uint32_t second) noexcept;

} // namespace falkana::gd22081::cocos_abi::ccarray
