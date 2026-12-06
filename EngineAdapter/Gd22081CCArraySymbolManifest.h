#pragma once

// Geometry Dash Android 2.2081 ARM64 CCArray ELF evidence.
// Addresses and symbol sizes are from the preserved original ELF symbol dump.
// This is an address manifest only: it does not claim CCArray field offsets,
// sizeof(CCArray), method semantics, or a binary-compatible replacement.

#include <array>
#include <cstdint>
#include <string_view>

namespace falkana::gd22081::cocos_abi {

enum class CCArraySymbolKind : std::uint8_t {
    Method, BackingArrayHelper, VTable, TypeInfo, TypeName
};

struct CCArraySymbolRecord {
    std::uint64_t address;
    std::uint32_t size;
    CCArraySymbolKind kind;
    std::string_view mangledName;
};

inline constexpr std::array<CCArraySymbolRecord, 16> kCCArraySymbolManifest{{
    {0x00ad3f18ULL, 56U, CCArraySymbolKind::Method, "_ZN7cocos2d7CCArrayC1Ev"},
    {0x00ad3ed0ULL, 64U, CCArraySymbolKind::Method, "_ZN7cocos2d7CCArrayC1Ej"},
    {0x00ad3e94ULL, 60U, CCArraySymbolKind::Method, "_ZN7cocos2d7CCArray16initWithCapacityEj"},
    {0x00ad404cULL, 16U, CCArraySymbolKind::Method, "_ZN7cocos2d7CCArray13objectAtIndexEj"},
    {0x00ad4198ULL, 8U, CCArraySymbolKind::Method, "_ZN7cocos2d7CCArray9addObjectEPNS_8CCObjectE"},
    {0x00ad4620ULL, 8U, CCArraySymbolKind::Method, "_ZN7cocos2d7CCArray19removeObjectAtIndexEjb"},
    {0x00ad463cULL, 8U, CCArraySymbolKind::Method, "_ZN7cocos2d7CCArray16removeAllObjectsEv"},
    {0x00b20e10ULL, 100U, CCArraySymbolKind::BackingArrayHelper, "_ZN7cocos2d10ccArrayNewEj"},
    {0x00b20eacULL, 64U, CCArraySymbolKind::BackingArrayHelper, "_ZN7cocos2d26ccArrayEnsureExtraCapacityEPNS_8_ccArrayEj"},
    {0x00b20fb4ULL, 64U, CCArraySymbolKind::BackingArrayHelper, "_ZN7cocos2d19ccArrayAppendObjectEPNS_8_ccArrayEPNS_8CCObjectE"},
    {0x00b212d8ULL, 112U, CCArraySymbolKind::BackingArrayHelper, "_ZN7cocos2d26ccArrayRemoveObjectAtIndexEPNS_8_ccArrayEjb"},
    {0x00b2149cULL, 68U, CCArraySymbolKind::BackingArrayHelper, "_ZN7cocos2d23ccArrayRemoveAllObjectsEPNS_8_ccArrayE"},
    {0x00f17d00ULL, 19U, CCArraySymbolKind::TypeName, "_ZTSN7cocos2d7CCArrayE"},
    {0x01200bc0ULL, 24U, CCArraySymbolKind::TypeInfo, "_ZTIN7cocos2d7CCArrayE"},
    {0x01200be0ULL, 96U, CCArraySymbolKind::VTable, "_ZTVN7cocos2d7CCArrayE"},
    {0x00b218b4ULL, 92U, CCArraySymbolKind::BackingArrayHelper, "_ZN7cocos2d11ccCArrayNewEj"},
}};

inline constexpr std::uint64_t kCCArrayVTableAddress = 0x01200be0ULL;
inline constexpr std::uint32_t kCCArrayVTableSymbolSize = 96U;
inline constexpr std::uint64_t kCCArrayTypeInfoAddress = 0x01200bc0ULL;
inline constexpr std::uint32_t kCCArrayTypeInfoSymbolSize = 24U;

static_assert(kCCArraySymbolManifest.size() == 16U);
static_assert(sizeof(std::uintptr_t) == 8U);
static_assert(kCCArrayVTableSymbolSize == 12U * sizeof(std::uintptr_t));

} // namespace falkana::gd22081::cocos_abi
