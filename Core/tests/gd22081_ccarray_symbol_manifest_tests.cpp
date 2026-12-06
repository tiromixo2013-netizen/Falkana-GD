#include "Gd22081CCArraySymbolManifest.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <string_view>

using namespace falkana::gd22081::cocos_abi;

namespace {

bool hasSymbol(std::string_view name, CCArraySymbolKind kind,
               std::uint64_t address, std::uint32_t size) {
    for (const auto& record : kCCArraySymbolManifest) {
        if (record.mangledName == name && record.kind == kind &&
            record.address == address && record.size == size)
            return true;
    }
    return false;
}

void testManifestIsAddressSorted() {
    for (std::size_t i = 1; i < kCCArraySymbolManifest.size(); ++i)
        assert(kCCArraySymbolManifest[i - 1].address <=
               kCCArraySymbolManifest[i].address);
}

void testCCArrayEntryPoints() {
    assert(hasSymbol("_ZN7cocos2d7CCArrayC1Ev", CCArraySymbolKind::Method,
                     0x00ad3f18ULL, 56U));
    assert(hasSymbol("_ZN7cocos2d7CCArrayC1Ej", CCArraySymbolKind::Method,
                     0x00ad3ed0ULL, 64U));
    assert(hasSymbol("_ZN7cocos2d7CCArray13objectAtIndexEj",
                     CCArraySymbolKind::Method, 0x00ad404cULL, 16U));
    assert(hasSymbol("_ZN7cocos2d7CCArray9addObjectEPNS_8CCObjectE",
                     CCArraySymbolKind::Method, 0x00ad4198ULL, 8U));
    assert(hasSymbol("_ZN7cocos2d7CCArray16removeAllObjectsEv",
                     CCArraySymbolKind::Method, 0x00ad463cULL, 8U));
}

void testVTableAndBackingStorageEvidence() {
    assert(hasSymbol("_ZTVN7cocos2d7CCArrayE", CCArraySymbolKind::VTable,
                     kCCArrayVTableAddress, kCCArrayVTableSymbolSize));
    assert(hasSymbol("_ZTIN7cocos2d7CCArrayE", CCArraySymbolKind::TypeInfo,
                     kCCArrayTypeInfoAddress, kCCArrayTypeInfoSymbolSize));
    assert(hasSymbol("_ZN7cocos2d10ccArrayNewEj",
                     CCArraySymbolKind::BackingArrayHelper, 0x00b20e10ULL, 100U));
    assert(hasSymbol("_ZN7cocos2d19ccArrayAppendObjectEPNS_8_ccArrayEPNS_8CCObjectE",
                     CCArraySymbolKind::BackingArrayHelper, 0x00b20fb4ULL, 64U));
    assert(hasSymbol("_ZN7cocos2d23ccArrayRemoveAllObjectsEPNS_8_ccArrayE",
                     CCArraySymbolKind::BackingArrayHelper, 0x00b2149cULL, 68U));
}

} // namespace

int main() {
    static_assert(kCCArraySymbolManifest.size() == 16U);
    static_assert(kCCArrayVTableSymbolSize == 96U);
    testManifestIsAddressSorted();
    testCCArrayEntryPoints();
    testVTableAndBackingStorageEvidence();
    return 0;
}
