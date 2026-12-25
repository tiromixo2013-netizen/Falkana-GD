#pragma once

#include <cstddef>

namespace falkana::recovered {

// Exact Android64 Geometry Dash 2.2081 port of
// PlayerObject::resetCollisionValues() at ELF VA 0x006232E4.
// Clears four consecutive double-width collision values at +0x930..+0x948.
void resetCollisionValues(std::byte* playerObject) noexcept;

} // namespace falkana::recovered
