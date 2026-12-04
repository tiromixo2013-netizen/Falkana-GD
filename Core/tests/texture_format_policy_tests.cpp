#include "TextureFormatPolicy.h"

using namespace falkana::engine;

int main() {
    auto choice = TextureFormatPolicy::choose({true, true});
    if (choice.format != TextureFormat::ASTC_4x4_LDR || !choice.compressed) return 1;

    choice = TextureFormatPolicy::choose({false, true});
    if (choice.format != TextureFormat::ETC2_RGBA8 || !choice.compressed) return 2;

    choice = TextureFormatPolicy::choose({false, false});
    if (choice.format != TextureFormat::RGBA8 || choice.compressed) return 3;
    return 0;
}
