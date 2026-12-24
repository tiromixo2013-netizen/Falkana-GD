#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace falkana::gameplay::abi22081 {

// Byte offsets are relative to the primary vtable address point (not the
// Itanium vtable symbol start). These identities were resolved from the
// original Android ARM64 ELF and are used as compatibility-layer contracts.
enum class GameObjectVSlot : std::uint16_t {
    SetPosition = 0x0b8,
    GetPosition = 0x0c0,
    TriggerObject = 0x500,
    GetObjectRect = 0x520,
    GetObjectRectAdjusted = 0x528,
    TriggerActivated = 0x5c0,
    ActivatedByPlayer = 0x5f0,
    HasBeenActivatedByPlayer = 0x5f8,
    GetOrientedBox = 0x608,
    UpdateOrientedBox = 0x610,
    GetType = 0x6f8,
    Slot500ReceiverUnresolved = 0x500
};

struct DispatchSite {
    std::uint32_t elfAddress;
    GameObjectVSlot slot;
};

// Exact 41 indirect-call sites in collisionCheckObjects() at 0x88b734.
// The order below is ascending instruction address and preserves the
// receiver-independent slot identity only; it does not assert derived overrides.
inline constexpr std::array<DispatchSite, 41> kCollisionCheckObjectsSites{{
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
    {0x88bc44, static_cast<GameObjectVSlot>(0x598)},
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
    {0x88c66c, static_cast<GameObjectVSlot>(0x598)},
    {0x88c6ac, GameObjectVSlot::GetPosition},
    {0x88c70c, GameObjectVSlot::ActivatedByPlayer},
    {0x88c748, static_cast<GameObjectVSlot>(0x598)}
}};

inline constexpr std::size_t kCollisionCheckObjectsIndirectCalls = 41;
inline constexpr std::size_t kCheckCollisionsIndirectCalls = 36;

// checkCollisions() has a partial identity pass only. These are the confirmed
// sites; remaining branches stay unresolved and must not be guessed.
inline constexpr std::array<DispatchSite, 35> kCheckCollisionsResolvedSites{{
    {0x894a50, GameObjectVSlot::GetPosition},
    {0x894b14, GameObjectVSlot::GetPosition},
    {0x894b7c, GameObjectVSlot::GetPosition},
    {0x894bec, GameObjectVSlot::GetPosition},
    {0x894c0c, GameObjectVSlot::SetPosition},
    {0x894c84, GameObjectVSlot::GetPosition},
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
    {0x8954b0, GameObjectVSlot::Slot500ReceiverUnresolved},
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

static_assert(kCollisionCheckObjectsSites.size() == kCollisionCheckObjectsIndirectCalls);
static_assert(kCheckCollisionsResolvedSites.size() < kCheckCollisionsIndirectCalls);
static_assert(isAscending(kCollisionCheckObjectsSites));
static_assert(isAscending(kCheckCollisionsResolvedSites));

struct TriggerDispatchEvidence {
    std::uint32_t elfAddress;
    std::uint16_t slot;
    const char* receiver;
    const char* identity;
    std::uint32_t vtableSymbol;
    std::uint32_t slotAddress;
    std::uint32_t targetAddress;
};

// Receiver-specific resolution from exact call instructions plus original
// ELF vtable relocations. Address point = vtable symbol + 0x10.
inline constexpr std::array<TriggerDispatchEvidence, 3> kTriggerDispatchEvidence{{
    {0x0088775c, 0x710, "EffectGameObject*", "EnhancedGameObject::powerOnObject(int)",
     0x1168630, 0x1168d50, 0x00640b3c},
    {0x008876dc, 0x500, "EffectGameObject*", "GameObject::triggerObject base slot",
     0, 0, 0},
    {0x008876f0, 0x5c0, "EffectGameObject*", "GameObject::triggerActivated base slot",
     0, 0, 0}
}};

// Exact BLR in playerTouchedRing, with its receiver and argument provenance.
struct FunctionDispatchEvidence {
    std::uint32_t functionEntry;
    std::uint32_t elfAddress;
    std::uint16_t slot;
    const char* receiver;
    const char* identity;
    std::uint32_t vtableSymbol;
    std::uint32_t slotAddress;
    std::uint32_t targetAddress;
};
inline constexpr FunctionDispatchEvidence kRingTouchDispatch{
    0x0088b68c, 0x0088b6cc, 0x710, "RingObject*",
    "RingObject::powerOnObject(int)", 0x1166df0, 0x1167510, 0x00755e5c
};

static_assert(kTriggerDispatchEvidence[0].slot == 0x710);
static_assert(kTriggerDispatchEvidence[0].vtableSymbol + 0x10 +
              kTriggerDispatchEvidence[0].slot == kTriggerDispatchEvidence[0].slotAddress);
static_assert(kTriggerDispatchEvidence[0].targetAddress == 0x00640b3c);
static_assert(kTriggerDispatchEvidence[1].slot == 0x500);
static_assert(kTriggerDispatchEvidence[2].slot == 0x5c0);
static_assert(kRingTouchDispatch.slot == 0x710);
static_assert(kRingTouchDispatch.vtableSymbol + 0x10 +
              kRingTouchDispatch.slot == kRingTouchDispatch.slotAddress);
static_assert(kRingTouchDispatch.targetAddress == 0x00755e5c);

} // namespace falkana::gameplay::abi22081
