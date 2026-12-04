#include "TextureFormatPolicy.h"

using namespace falkana::engine;

int main() {
    auto choice = TextureFormatPolicy::choose({true, true});
    if (choice.format != TextureFormat::ASTC_LDR_6x6 || !choice.compressed) return 1;

    choice = TextureFormatPolicy::choose({false, true});
    if (choice.format != TextureFormat::ETC2_RGBA8 || !choice.compressed) return 2;

    choice = TextureFormatPolicy::choose({false, false});
    if (choice.format != TextureFormat::RGBA8 || choice.compressed) return 3;

    // ASTC unavailable must not block the ETC2 fallback.
    choice = TextureFormatPolicy::choose({false, true});
    if (choice.format == TextureFormat::ASTC_LDR_6x6) return 4;
    return 0;
}
