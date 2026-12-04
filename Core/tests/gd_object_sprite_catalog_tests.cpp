#include "GdObjectSpriteCatalog.h"

#include <cassert>
#include <string_view>

using falkana::gameplay::GdObjectSpriteCatalog;

int main() {
    assert(GdObjectSpriteCatalog::frameForObjectId(1) == "square_01_001.png");
    assert(GdObjectSpriteCatalog::frameForObjectId(8) == "spike_01_001.png");
    assert(GdObjectSpriteCatalog::frameForObjectId(12) == "portal_03_front_001.png");
    assert(GdObjectSpriteCatalog::frameForObjectId(142) == "secretCoin_01_001.png");
    assert(GdObjectSpriteCatalog::frameForObjectId(29).empty());
    assert(GdObjectSpriteCatalog::frameForObjectId(999999).empty());
    return 0;
}
