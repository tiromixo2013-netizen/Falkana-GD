#pragma once

#include <cstddef>

namespace falkana::recovered {

// Exact byte-layout port of PlayerObject::updateJumpVariables() from
// Android64 Geometry Dash 2.2081 (ELF VA 0x0062E528).
// The caller must pass a live Android64-compatible PlayerObject allocation.
void updateJumpVariables(std::byte* playerObject) noexcept;

} // namespace falkana::recovered
