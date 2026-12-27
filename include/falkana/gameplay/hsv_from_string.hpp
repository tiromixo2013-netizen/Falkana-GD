#pragma once

#include <cstddef>
#include <string_view>

namespace falkana::gameplay {

// The original GameToolbox::hsvFromString passes this exact one-byte
// delimiter from address 0x0107A380 in libcocos2dcpp.so (GD 2.2081).
inline constexpr std::string_view kHSVStringDelimiter = "a";

// Memory layout mirrors the 16-byte aggregate returned in AArch64 x0/x1:
// float components at byte offsets 0, 4, and 8; flags at offsets 12 and 13.
// The original binary's public semantic names for these components are not
// established, so they intentionally remain component0..2 / flag0..1.
struct HSVFromStringResult {
    float component0{};
    float component1{};
    float component2{};
    bool flag0{};
    bool flag1{};
};

static_assert(sizeof(HSVFromStringResult) == 16,
              "HSV result must preserve the original 16-byte aggregate");

[[nodiscard]] HSVFromStringResult parseHSVFromString(
    std::string_view serialized) noexcept;

[[nodiscard]] bool isDefaultHSVFromStringResult(
    const HSVFromStringResult& value) noexcept;

} // namespace falkana::gameplay
