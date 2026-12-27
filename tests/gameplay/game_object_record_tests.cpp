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
        "103,1,128,1.5,129,0.75,155,12,156,13,274,4.5.6,"
        "64,1,67,0,108,9,121,1,134,1,135,0,136,1,137,1,"
        "193,1,279,1,289,1,343,4,356,1,372,1,446,2,"
        "495,1,496,1,497,3,507,1,509,1,96,1,116,0,511,1,"
        "19,2,21,7,22,8,41,1,42,0,43,010,44,");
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
    assert(shouldCreateGameObjectRecord(decoded, false));
    assert(!shouldCreateGameObjectRecord(decoded, true));
    near(*decoded.scaleX, 1.5f);
    near(*decoded.scaleY, 0.75f);
    assert(decoded.mainColorKeyIndex == 12);
    assert(decoded.detailColorKeyIndex == 13);
    assert(decoded.groupParents == "4.5.6");
    assert(decoded.isDontFade == true);
    assert(decoded.isDontEnter == false);
    assert(decoded.linkedGroup == 9);
    assert(decoded.isNoTouch == true);
    assert(decoded.isPassable == true);
    assert(decoded.isHide == false);
    assert(decoded.isNonStickX == true);
    assert(decoded.isIceBlock == true);
    assert(decoded.isGripSlope == true);
    assert(decoded.hasAreaParent == true);
    assert(decoded.isNonStickY == true);
    assert(decoded.enterChannel == 4);
    assert(decoded.isScaleStick == true);
    assert(decoded.hasNoAudioScale == true);
    assert(decoded.objectMaterial == 2);
    assert(decoded.isExtraSticky == true);
    assert(decoded.isDontBoostY == true);
    assert(decoded.customColorType == 3);
    assert(decoded.hasNoParticles == true);
    assert(decoded.isDontBoostX == true);
    assert(decoded.hasNoGlow == true);
    assert(decoded.hasNoEffects == false);
    assert(decoded.hasExtendedCollision == true);
    assert(decoded.baseColorId == 7);
    assert(decoded.detailColorId == 8);
    assert(decoded.legacyColorSelector == 2);
    assert(decoded.baseUsesHSV == true);
    assert(decoded.detailUsesHSV == false);
    assert(decoded.baseHSV == "010");
    assert(decoded.detailHSV == "");

    assert(mapSerializedObjectIdToFactoryKey(0x068) == 0x393);
    assert(mapSerializedObjectIdToFactoryKey(0x0DD) == 899);
    assert(mapSerializedObjectIdToFactoryKey(0x2A3) == 0x6C6);
    assert(mapSerializedObjectIdToFactoryKey(0x2A4) == 0x6C7);
    assert(mapSerializedObjectIdToFactoryKey(0x2A5) == 0x6C8);
    assert(mapSerializedObjectIdToFactoryKey(0x2CD) == 899);
    assert(mapSerializedObjectIdToFactoryKey(0x2CE) == 899);
    assert(mapSerializedObjectIdToFactoryKey(0x2E7) == 899);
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
    assert(shouldCreateGameObjectRecord(partial, true));
    assert(!partial.y);
    assert(!partial.rotation);
    assert(!partial.zLayer);
    assert(!partial.groups);
    assert(!partial.mainColorKeyIndex);
}
