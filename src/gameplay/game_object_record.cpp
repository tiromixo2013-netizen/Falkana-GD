#include "falkana/gameplay/game_object_record.hpp"

#include <cstdlib>
#include <string>

namespace falkana::gameplay {
namespace {

int asInt(const std::string& value) {
    return std::atoi(value.c_str());
}

float asFloat(const std::string& value) {
    return static_cast<float>(std::atof(value.c_str()));
}

std::optional<int> intField(const ObjectRecordFields& fields, int id) {
    const auto* value = fields.get(id);
    if (!value)
        return std::nullopt;
    return asInt(*value);
}

std::optional<float> floatField(const ObjectRecordFields& fields, int id) {
    const auto* value = fields.get(id);
    if (!value)
        return std::nullopt;
    return asFloat(*value);
}

std::optional<bool> boolField(const ObjectRecordFields& fields, int id) {
    const auto value = intField(fields, id);
    if (!value)
        return std::nullopt;
    return *value != 0;
}

std::optional<std::string> stringField(const ObjectRecordFields& fields, int id) {
    const auto* value = fields.get(id);
    if (!value)
        return std::nullopt;
    return *value;
}

} // namespace

GameObjectRecordCommonFields decodeGameObjectRecordCommonFields(
    const ObjectRecordFields& fields) {
    GameObjectRecordCommonFields result;
    result.objectId = intField(fields, 1);
    result.x = floatField(fields, 2);
    result.y = floatField(fields, 3);
    result.flipX = boolField(fields, 4);
    result.flipY = boolField(fields, 5);
    result.rotation = floatField(fields, 6);
    result.editorLayer = intField(fields, 20);
    result.zLayer = intField(fields, 24);
    result.zOrder = intField(fields, 25);
    result.hasGroupParent = boolField(fields, 34);
    result.groups = stringField(fields, 57);
    result.editorLayer2 = intField(fields, 61);
    result.isHighDetail = boolField(fields, 103);
    result.scaleX = floatField(fields, 128);
    result.scaleY = floatField(fields, 129);
    result.mainColorKeyIndex = intField(fields, 155);
    result.detailColorKeyIndex = intField(fields, 156);
    result.groupParents = stringField(fields, 274);
    return result;
}

int mapSerializedObjectIdToFactoryKey(int serializedObjectId) noexcept {
    switch (serializedObjectId) {
    case 0x068: return 0x393;
    case 0x0DD: return 899;
    case 0x2A3: return 0x6C6;
    case 0x2A4: return 0x6C7;
    case 0x2A5: return 0x6C8;
    case 0x2CD:
    case 0x2CE: return 899;
    case 0x3F0: return 0x50C;
    default:
        if (serializedObjectId >= 0x7AC && serializedObjectId <= 0x7DB)
            return 0x7AC;
        return serializedObjectId;
    }
}

} // namespace falkana::gameplay
