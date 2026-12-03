#pragma once
#include <cstdint>
#include <vector>
namespace falkana::gameplay {
enum class TriggerKind : std::uint8_t { None, ModePortal, MirrorPortal, DualPortal, GravityPortal, TeleportPortal, JumpPad, GravityPad, SpiderPad, Ring, Modifier, SizePortal, Collectible, TouchTrigger, Solid, Hazard };
enum class CollisionStage : std::uint8_t { CoinPickup=0, LetterBlock=1, EarlyPortal=2, TouchTrigger=3, HazardAndSolid=4, GameplayInteraction=5 };
struct TriggerCandidate { std::uint64_t objectId{0}; std::uint64_t playerId{0}; TriggerKind kind{TriggerKind::None}; std::uint32_t scanOrder{0}; bool touchTriggered{false}; };
struct TriggerDispatch { TriggerCandidate candidate{}; CollisionStage stage{CollisionStage::GameplayInteraction}; bool oneShotPerPlayer{false}; };
class TriggerDispatcher final {
public:
 static CollisionStage stageFor(TriggerKind) noexcept;
 static bool isOneShotPerPlayer(TriggerKind) noexcept;
 static bool shouldDispatch(const TriggerCandidate&, const std::vector<std::uint64_t>&) noexcept;
 static std::uint64_t activationKey(std::uint64_t objectId,std::uint64_t playerId) noexcept;
 static std::vector<TriggerDispatch> order(const std::vector<TriggerCandidate>&);
 static void markActivated(const TriggerCandidate&,std::vector<std::uint64_t>&);
 static void clearPlayer(std::uint64_t,const std::vector<TriggerCandidate>&,std::vector<std::uint64_t>&);
};
}
