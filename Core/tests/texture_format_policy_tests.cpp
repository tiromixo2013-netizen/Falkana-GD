#include "TextureFormatPolicy.h"
using namespace falkana::engine;
int main() {
    auto choice = TextureFormatPolicy::choose({true});
    if (choice.format != TextureFormat::ASTC_6x6_LDR || !choice.compressed) return 1;
    choice = TextureFormatPolicy::choose({false});
    if (choice.format != TextureFormat::RGBA8 || choice.compressed) return 2;
    return 0;
}
