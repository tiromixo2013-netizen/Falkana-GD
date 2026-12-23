#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace falkana::gameplay::abi22081 {

// Byte offsets are relative to the primary vtable address point (not the
// Itanium vtable symbol start). These identities were resolved from the
// original Android ARM64 ELF and are used as compatibility-layer contracts.
enum class GJBaseGameLayerVSlot : std::uint16_t {
    PlayGravityEffect = 0x598
};

enum class GameObjectVSlot : std::uint16_t {
    SetPosition = 0x0b8,
    GetPosition = 0x0c0,
    TriggerObject = 0x500,
    GetObjectRect = 0x520,
    GetObjectRectAdjusted = 0x528,
    GetRealPosition = 0x540,
    TriggerActivated = 0x5c0,
    ActivatedByPlayer = 0x5f0,
    HasBeenActivatedByPlayer = 0x5f8,
    GetOrientedBox = 0x608,
    UpdateOrientedBox = 0x610,
    // PlayerObject::collidedWithObjectInternal dispatches this slot on GameObject
    // at ELF callsites 0x62eed4 and 0x62fba0. The native target is
    // GameObject::getType() const (0x00620894), which loads the int32 at +0x388.
    GetType = 0x6f8,
};

inline constexpr std::size_t kGameObjectTypeFieldOffset = 0x388;
inline constexpr std::uint32_t kCollisionSpecialObjectType = 0x15;
static_assert(static_cast<std::uint16_t>(GameObjectVSlot::GetType) == 0x6f8);
static_assert(kGameObjectTypeFieldOffset == 0x388);

struct DispatchSite {
    std::uint32_t elfAddress;
    GameObjectVSlot slot;
};

struct LayerDispatchSite {
    std::uint32_t elfAddress;
    GJBaseGameLayerVSlot slot;
};

// 38 GameObject-receiver indirect-call sites in collisionCheckObjects() at
// 0x88b734. GJBaseGameLayer receiver calls are listed separately below.
inline constexpr std::array<DispatchSite, 38> kCollisionCheckObjectsSites{{
    {0x88b78c, GameObjectVSlot::GetObjectRect},
    {0x88b804, GameObjectVSlot::HasBeenActivatedByPlayer},
    {0x88b970, GameObjectVSlot::GetType},
    {0x88b98c, GameObjectVSlot::GetObjectRect},
    {0x88b9e0, GameObjectVSlot::GetOrientedBox},
    {0x88b9f4, GameObjectVSlot::UpdateOrientedBox},
    {0x88ba04, GameObjectVSlot::GetOrientedBox},
    {0x88ba38, GameObjectVSlot::GetType},
    {0x88ba54, GameObjectVSlot::GetObjectRect},
    {0x88ba88, GameObjectVSlot::GetType},
    {0x88bae8, GameObjectVSlot::GetObjectRectAdjusted},
    {0x88bb90, GameObjectVSlot::GetObjectRect},
    {0x88bbc4, GameObjectVSlot::GetObjectRect},
    {0x88bc5c, GameObjectVSlot::GetPosition},
    {0x88bcc0, GameObjectVSlot::ActivatedByPlayer},
    {0x88bd44, GameObjectVSlot::ActivatedByPlayer},
    {0x88bdd4, GameObjectVSlot::TriggerActivated},
    {0x88be38, GameObjectVSlot::TriggerObject},
    {0x88bec4, GameObjectVSlot::TriggerObject},
    {0x88c010, GameObjectVSlot::GetPosition},
    {0x88c068, GameObjectVSlot::TriggerActivated},
    {0x88c0ac, GameObjectVSlot::GetPosition},
    {0x88c114, GameObjectVSlot::TriggerActivated},
    {0x88c154, GameObjectVSlot::TriggerObject},
    {0x88c16c, GameObjectVSlot::TriggerActivated},
    {0x88c230, GameObjectVSlot::GetPosition},
    {0x88c280, GameObjectVSlot::ActivatedByPlayer},
    {0x88c2c4, GameObjectVSlot::GetPosition},
    {0x88c314, GameObjectVSlot::ActivatedByPlayer},
    {0x88c3a4, GameObjectVSlot::GetPosition},
    {0x88c3f4, GameObjectVSlot::TriggerActivated},
    {0x88c444, GameObjectVSlot::GetPosition},
    {0x88c494, GameObjectVSlot::TriggerActivated},
    {0x88c524, GameObjectVSlot::GetPosition},
    {0x88c5d0, GameObjectVSlot::GetPosition},
    {0x88c630, GameObjectVSlot::ActivatedByPlayer},
    {0x88c6ac, GameObjectVSlot::GetPosition},
    {0x88c70c, GameObjectVSlot::ActivatedByPlayer},
}};

// Three gravity-portal response calls use the GJBaseGameLayer receiver,
// not the GameObject receiver. Keeping a separate typed table prevents
// accidental dispatch through the wrong class vtable.
inline constexpr std::array<LayerDispatchSite, 3> kCollisionCheckObjectsLayerSites{{
    {0x88bc44, GJBaseGameLayerVSlot::PlayGravityEffect},
    {0x88c66c, GJBaseGameLayerVSlot::PlayGravityEffect},
    {0x88c748, GJBaseGameLayerVSlot::PlayGravityEffect}
}};

inline constexpr std::size_t kCollisionCheckObjectsIndirectCalls = 41;
inline constexpr std::size_t kCollisionCheckObjectsGameObjectIndirectCalls = 38;
inline constexpr std::size_t kCollisionCheckObjectsLayerIndirectCalls = 3;
inline constexpr std::size_t kCheckCollisionsIndirectCalls = 36;

// All 36 GameObject-receiver indirect-call sites in checkCollisions() are
// listed with their base-vtable slot identities. Derived overrides and runtime
// receiver lifetime remain separate compatibility work.
inline constexpr std::array<DispatchSite, 36> kCheckCollisionsResolvedSites{{
    {0x894a50, GameObjectVSlot::GetPosition},
    {0x894b14, GameObjectVSlot::GetPosition},
    {0x894b7c, GameObjectVSlot::GetPosition},
    {0x894bec, GameObjectVSlot::GetPosition},
    {0x894c0c, GameObjectVSlot::SetPosition},
    {0x894c84, GameObjectVSlot::GetPosition},
    {0x894cb0, GameObjectVSlot::TriggerObject},
    {0x894ccc, GameObjectVSlot::GetPosition},
    {0x894ce8, GameObjectVSlot::GetPosition},
    {0x894d1c, GameObjectVSlot::SetPosition},
    {0x894d38, GameObjectVSlot::GetPosition},
    {0x894fdc, GameObjectVSlot::GetPosition},
    {0x895010, GameObjectVSlot::GetPosition},
    {0x895030, GameObjectVSlot::SetPosition},
    {0x89509c, GameObjectVSlot::GetPosition},
    {0x8950bc, GameObjectVSlot::SetPosition},
    {0x895104, GameObjectVSlot::GetPosition},
    {0x895124, GameObjectVSlot::SetPosition},
    {0x895170, GameObjectVSlot::GetPosition},
    {0x89519c, GameObjectVSlot::GetPosition},
    {0x895238, GameObjectVSlot::GetObjectRect},
    {0x895344, GameObjectVSlot::GetObjectRect},
    {0x8953b4, GameObjectVSlot::GetObjectRect},
    {0x895400, GameObjectVSlot::UpdateOrientedBox},
    {0x8954b0, GameObjectVSlot::TriggerObject},
    {0x8954c8, GameObjectVSlot::GetOrientedBox},
    {0x8954dc, GameObjectVSlot::GetOrientedBox},
    {0x895598, GameObjectVSlot::GetPosition},
    {0x895614, GameObjectVSlot::GetPosition},
    {0x895638, GameObjectVSlot::SetPosition},
    {0x8956f0, GameObjectVSlot::GetPosition},
    {0x895718, GameObjectVSlot::GetPosition},
    {0x89573c, GameObjectVSlot::GetPosition},
    {0x8957f0, GameObjectVSlot::GetPosition},
    {0x895814, GameObjectVSlot::SetPosition},
    {0x895868, GameObjectVSlot::GetPosition}
}};

constexpr bool isAscending(const auto& sites) noexcept {
    for (std::size_t i = 1; i < sites.size(); ++i) {
        if (sites[i - 1].elfAddress >= sites[i].elfAddress) return false;
    }
    return true;
}

static_assert(kCollisionCheckObjectsSites.size() == kCollisionCheckObjectsGameObjectIndirectCalls);
static_assert(kCollisionCheckObjectsLayerSites.size() == kCollisionCheckObjectsLayerIndirectCalls);
static_assert(kCollisionCheckObjectsSites.size() + kCollisionCheckObjectsLayerSites.size() ==
              kCollisionCheckObjectsIndirectCalls);
static_assert(kCheckCollisionsResolvedSites.size() == kCheckCollisionsIndirectCalls);
static_assert(isAscending(kCollisionCheckObjectsSites));
static_assert(isAscending(kCheckCollisionsResolvedSites));

} // namespace falkana::gameplay::abi22081
