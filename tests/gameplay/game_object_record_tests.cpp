#include "falkana/gameplay/game_object_record.hpp"

#include <cassert>
#include <cmath>

using namespace falkana::gameplay;

namespace {
void near(float actual, float expected) {
    assert(std::abs(actual - expected) < 1.0e-5f);
}
}

int main() {
    const auto parsed = parseObjectRecord(
        "1,915,2,120.5,3,-44,4,1,5,0,6,90,"
        "20,7,24,2,25,-3,34,1,57,1.2.3,61,8,"
        "103,1,128,1.5,129,0.75,155,12,156,13,274,4.5.6");
    const auto decoded = decodeGameObjectRecordCommonFields(parsed.fields);

    assert(decoded.objectId == 915);
    near(*decoded.x, 120.5f);
    near(*decoded.y, -44.0f);
    assert(decoded.flipX == true);
    assert(decoded.flipY == false);
    near(*decoded.rotation, 90.0f);
    assert(decoded.editorLayer == 7);
    assert(decoded.zLayer == 2);
    assert(decoded.zOrder == -3);
    assert(decoded.hasGroupParent == true);
    assert(decoded.groups == "1.2.3");
    assert(decoded.editorLayer2 == 8);
    assert(decoded.isHighDetail == true);
    near(*decoded.scaleX, 1.5f);
    near(*decoded.scaleY, 0.75f);
    assert(decoded.mainColorKeyIndex == 12);
    assert(decoded.detailColorKeyIndex == 13);
    assert(decoded.groupParents == "4.5.6");

    assert(mapSerializedObjectIdToFactoryKey(0x068) == 0x393);
    assert(mapSerializedObjectIdToFactoryKey(0x0DD) == 899);
    assert(mapSerializedObjectIdToFactoryKey(0x2A3) == 0x6C6);
    assert(mapSerializedObjectIdToFactoryKey(0x2A4) == 0x6C7);
    assert(mapSerializedObjectIdToFactoryKey(0x2A5) == 0x6C8);
    assert(mapSerializedObjectIdToFactoryKey(0x2CD) == 899);
    assert(mapSerializedObjectIdToFactoryKey(0x2CE) == 899);
    assert(mapSerializedObjectIdToFactoryKey(0x3F0) == 0x50C);
    assert(mapSerializedObjectIdToFactoryKey(0x7AC) == 0x7AC);
    assert(mapSerializedObjectIdToFactoryKey(0x7DB) == 0x7AC);
    assert(mapSerializedObjectIdToFactoryKey(0x7DC) == 0x7DC);
    assert(mapSerializedObjectIdToFactoryKey(915) == 915);

    const auto partial = decodeGameObjectRecordCommonFields(
        parseObjectRecord("1,42,2,,103,0").fields);
    assert(partial.objectId == 42);
    assert(partial.x == 0.0f);
    assert(partial.isHighDetail == false);
    assert(!partial.y);
    assert(!partial.rotation);
    assert(!partial.zLayer);
    assert(!partial.groups);
    assert(!partial.mainColorKeyIndex);
}
