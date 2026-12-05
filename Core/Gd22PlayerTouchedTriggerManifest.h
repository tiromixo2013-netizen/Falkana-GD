#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace falkana::gameplay::abi22081 {

enum class TriggerCallKind : std::uint8_t {
    PowerOnObject,
    HasBeenTriggered,
    StoreTriggeredId,
    TriggerObject,
    TriggerActivated,
    RemoveTriggeredId,
    UpdateRemapKeys
};

struct TriggerCallsite {
    std::uint32_t elfAddress;
    TriggerCallKind kind;
    std::uint16_t virtualSlot;
    const char* receiver;
    const char* target;
    const char* argumentFlow;
};

// Exact call instructions from GJBaseGameLayer::playerTouchedTrigger()
// (ELF 0x887514, 716 bytes). These entries record call targets/argument
// provenance only; they do not claim that the surrounding manager/tree logic
// has been ported.
inline constexpr std::array<TriggerCallsite, 7> kPlayerTouchedTriggerCalls{{
    {0x88769c, TriggerCallKind::HasBeenTriggered, 0, "GJEffectManager*",
     "GJEffectManager::hasBeenTriggered(int,int)", "w1 = EffectGameObject + 900; w2 = local secondary key"},
    {0x8876b4, TriggerCallKind::StoreTriggeredId, 0, "GJEffectManager*",
     "GJEffectManager::storeTriggeredID(int,int)", "w1 = EffectGameObject + 900; w2 = local secondary key"},
    {0x8876dc, TriggerCallKind::TriggerObject, 0x500, "EffectGameObject*",
     "GameObject::triggerObject(GJBaseGameLayer*,int,vector<int> const*)",
     "x1 = GJBaseGameLayer; w2 = PlayerObject + 900; x3 = null"},
    {0x8876f0, TriggerCallKind::TriggerActivated, 0x5c0, "EffectGameObject*",
     "GameObject::triggerActivated(float)", "s0 = 0.0f"},
    {0x88775c, TriggerCallKind::PowerOnObject, 0x710, "EffectGameObject*",
     "EnhancedGameObject::powerOnObject(int)", "w1 = *(int32_t*)(GJBaseGameLayer + 976)"},
    {0x887770, TriggerCallKind::RemoveTriggeredId, 0, "GJEffectManager*",
     "GJEffectManager::removeTriggeredID(int,int)", "w1 = EffectGameObject + 900; w2 = local secondary key"},
    {0x88778c, TriggerCallKind::UpdateRemapKeys, 0, "SpawnTriggerGameObject*",
     "SpawnTriggerGameObject::updateRemapKeys(vector<int> const&)",
     "x1 = temporary empty vector; reached only when object type == 0x4f4"}
}};

constexpr bool triggerCallsitesAscending() noexcept {
    for (std::size_t i = 1; i < kPlayerTouchedTriggerCalls.size(); ++i) {
        if (kPlayerTouchedTriggerCalls[i - 1].elfAddress >=
            kPlayerTouchedTriggerCalls[i].elfAddress) return false;
    }
    return true;
}

static_assert(kPlayerTouchedTriggerCalls.size() == 7);
static_assert(triggerCallsitesAscending());
static_assert(kPlayerTouchedTriggerCalls[0].elfAddress == 0x88769c);
static_assert(kPlayerTouchedTriggerCalls[2].elfAddress == 0x8876dc);
static_assert(kPlayerTouchedTriggerCalls[3].elfAddress == 0x8876f0);
static_assert(kPlayerTouchedTriggerCalls[4].elfAddress == 0x88775c);
static_assert(kPlayerTouchedTriggerCalls[4].virtualSlot == 0x710);
static_assert(kPlayerTouchedTriggerCalls[6].elfAddress == 0x88778c);

} // namespace falkana::gameplay::abi22081
