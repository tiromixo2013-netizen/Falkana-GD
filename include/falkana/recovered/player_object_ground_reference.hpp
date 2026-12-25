#pragma once

#include <cstddef>

namespace falkana::recovered {

// Android64 2.2081 byte-layout port of
// PlayerObject::updateLastGroundObject(GameObject*) at ELF VA 0x006232FC.
// Both pointers must refer to live objects with the recovered Android64 layout.
void updateLastGroundObject(std::byte* playerObject,
                            const std::byte* gameObject) noexcept;

} // namespace falkana::recovered
