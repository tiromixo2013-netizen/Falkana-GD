#pragma once

namespace falkana::gameplay {

// Recovered from libcocos2dcpp.so at ELF VA 0x0089e930.
// Ghidra's imported program maps this address as 0x0099e930 (+0x100000).
// GJBaseGameLayer::update loads it as a 64-bit double.
inline constexpr double kGameLayerSubstepScaleConstant = 60.0;

} // namespace falkana::gameplay
