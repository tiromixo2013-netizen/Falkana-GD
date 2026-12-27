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
    std::optional<bool> isDontFade;               // property 64
    std::optional<bool> isDontEnter;              // property 67
    std::optional<int> linkedGroup;                // property 108
    std::optional<bool> isNoTouch;                 // property 121
    std::optional<bool> isPassable;                // property 134
    std::optional<bool> isHide;                    // property 135
    std::optional<bool> isNonStickX;               // property 136
    std::optional<bool> isIceBlock;                // property 137
    std::optional<bool> isGripSlope;               // property 193
    std::optional<bool> hasAreaParent;             // property 279
    std::optional<bool> isNonStickY;               // property 289
    std::optional<int> enterChannel;               // property 343
    std::optional<bool> isScaleStick;              // property 356
    std::optional<bool> hasNoAudioScale;           // property 372
    std::optional<int> objectMaterial;             // property 446
    std::optional<bool> isExtraSticky;              // property 495
    std::optional<bool> isDontBoostY;               // property 496
    std::optional<int> customColorType;             // property 497
    std::optional<bool> hasNoParticles;             // property 507
    std::optional<bool> isDontBoostX;               // property 509
    std::optional<bool> hasNoGlow;                  // property 96
    std::optional<bool> hasNoEffects;               // property 116
    std::optional<bool> hasExtendedCollision;        // property 511
    // Color IDs are stored in GJSpriteColor::m_colorID, not as engine objects.
    std::optional<int> baseColorId;                  // property 21
    std::optional<int> detailColorId;                // property 22
    std::optional<int> legacyColorSelector;           // property 19; raw selector, semantic name unconfirmed
    std::optional<bool> baseUsesHSV;                 // property 41
    std::optional<bool> detailUsesHSV;               // property 42
    std::optional<std::string> baseHSV;              // property 43
    std::optional<std::string> detailHSV;            // property 44
};

[[nodiscard]] GameObjectRecordCommonFields decodeGameObjectRecordCommonFields(
    const ObjectRecordFields& fields);

// Exact special-ID remaps observed before GameObject::createWithKey.
// param_4 is an opaque original factory mode flag. The ARM64 body rejects
// high-detail records only when this flag is true.
[[nodiscard]] bool shouldCreateGameObjectRecord(
    const GameObjectRecordCommonFields& fields, bool param4) noexcept;

[[nodiscard]] int mapSerializedObjectIdToFactoryKey(int serializedObjectId) noexcept;

} // namespace falkana::gameplay
