#pragma once

namespace falkana::gameplay {

// Recovered from libcocos2dcpp.so at ELF VA 0x0089e930.
// Ghidra's imported program maps this address as 0x0099e930 (+0x100000).
// GJBaseGameLayer::update loads it as a 64-bit double.
inline constexpr double kGameLayerSubstepScaleConstant = 60.0;

// Recovered from PlayerObject::setYVelocity at ELF VA 0x00622B00
// (Ghidra address 0x00722B00); the binary stores this as a double.
inline constexpr double kPlayerVelocityPrecisionScale = 1000.0;

// PlayerObject::updateJump non-flying path, literals in the original ELF.
// Ghidra literal addresses 0x00735CFC and 0x00735D04 map to ELF
// 0x00635CFC and 0x00635D04 respectively (+0x100000 import bias).
inline constexpr float kNonFlyingJumpBaseScale = 0.9581990242F;
inline constexpr float kNonFlyingJumpBranchScale = 0.6000000238F;

} // namespace falkana::gameplay
