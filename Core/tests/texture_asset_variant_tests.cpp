#include "TextureAssetVariantResolver.h"
using namespace falkana::engine;
int main() {
    if (TextureAssetVariantResolver::resolve("textures/player", TextureFormat::ASTC_6x6_LDR) != "textures/player.astc.pvr") return 1;
    if (TextureAssetVariantResolver::resolve("textures/player", TextureFormat::RGBA8) != "textures/player.png") return 2;
    if (!TextureAssetVariantResolver::resolve("", TextureFormat::RGBA8).empty()) return 3;
    return 0;
}
