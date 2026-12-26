#pragma once

#include "falkana/gameplay/object_record_parser.hpp"

#include <optional>
#include <string>

namespace falkana::gameplay {

// Typed, engine-neutral projection of the GameObject fields whose serialized
// IDs have been cross-checked against Geode 2.2081 and Android64 factory code.
// Missing fields remain disengaged; defaults are applied later by the factory.
struct GameObjectRecordCommonFields {
    std::optional<int> objectId;                 // property 1
    std::optional<float> x;                      // property 2
    std::optional<float> y;                      // property 3
    std::optional<bool> flipX;                   // property 4
    std::optional<bool> flipY;                   // property 5
    std::optional<float> rotation;               // property 6
    std::optional<int> editorLayer;              // property 20
    std::optional<int> zLayer;                   // property 24
    std::optional<int> zOrder;                   // property 25
    std::optional<bool> hasGroupParent;           // property 34
    std::optional<std::string> groups;            // property 57
    std::optional<int> editorLayer2;             // property 61
    std::optional<bool> isHighDetail;             // property 103
    std::optional<float> scaleX;                 // property 128
    std::optional<float> scaleY;                 // property 129
    std::optional<std::string> groupParents;      // property 274
    std::optional<int> mainColorKeyIndex;        // property 155
    std::optional<int> detailColorKeyIndex;      // property 156
};

[[nodiscard]] GameObjectRecordCommonFields decodeGameObjectRecordCommonFields(
    const ObjectRecordFields& fields);

// Exact special-ID remaps observed before GameObject::createWithKey.
[[nodiscard]] int mapSerializedObjectIdToFactoryKey(int serializedObjectId) noexcept;

} // namespace falkana::gameplay
