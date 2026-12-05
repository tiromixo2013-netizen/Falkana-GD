#pragma once

#include <array>
#include <cstdint>

namespace falkana::audit {

enum class Evidence : std::uint8_t { ExactSymbolBoundDisassembly };

struct FunctionRecord {
    const char* name;
    std::uint32_t elfVa;
    std::uint32_t byteSize;
    Evidence evidence;
};

// Addresses and sizes are the symbol-bounded ARM64 bodies recorded in the
// repository's GD-2.2081 research notes. This manifest is evidence indexing,
// not reconstructed C++ source and not proof of runtime parity.
inline constexpr std::array<FunctionRecord, 10> gd22081Functions{{
    {"PlayerObject::updateJumpVariables", 0x0062e528, 36, Evidence::ExactSymbolBoundDisassembly},
    {"PlayerObject::playerIsFalling", 0x006252d0, 52, Evidence::ExactSymbolBoundDisassembly},
    {"PlayerObject::playerIsFallingBugged", 0x00625304, 120, Evidence::ExactSymbolBoundDisassembly},
    {"PlayerObject::isFlying", 0x006253bc, 36, Evidence::ExactSymbolBoundDisassembly},
    {"PlayerObject::updateJump", 0x00634c40, 4284, Evidence::ExactSymbolBoundDisassembly},
    {"PlayerObject::updateMove", 0x0062b290, 5512, Evidence::ExactSymbolBoundDisassembly},
    {"PlayerObject::flipGravity", 0x0062e7d8, 520, Evidence::ExactSymbolBoundDisassembly},
    {"GJBaseGameLayer::playerTouchedRing", 0x0088b68c, 168, Evidence::ExactSymbolBoundDisassembly},
    {"GJBaseGameLayer::processCommands", 0x0088caa0, 416, Evidence::ExactSymbolBoundDisassembly},
    {"GJBaseGameLayer::update", 0x0089d808, 4392, Evidence::ExactSymbolBoundDisassembly}
}};

constexpr bool isSortedAndNonOverlapping() noexcept {
    for (std::size_t i = 1; i < gd22081Functions.size(); ++i) {
        const auto& previous = gd22081Functions[i - 1];
        const auto& current = gd22081Functions[i];
        if (current.elfVa < previous.elfVa + previous.byteSize)
            return false;
    }
    return true;
}

static_assert(isSortedAndNonOverlapping(),
              "GD 2.2081 manifest entries must be ordered and non-overlapping");

} // namespace falkana::audit
