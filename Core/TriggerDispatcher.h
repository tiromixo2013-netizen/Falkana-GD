#pragma once
#include <cstdint>
#include <vector>
namespace falkana::gameplay {
enum class TriggerKind : std::uint8_t { None, CoinPickup, LetterBlock, ModePortal, MirrorPortal, DualPortal, GravityPortal, TeleportPortal, JumpPad, GravityPad, SpiderPad, Ring, Modifier, SizePortal, Collectible, TouchTrigger, Solid, Hazard };
enum class CollisionStage : std::uint8_t { CoinPickup=0, LetterBlock=1, EarlyPortal=2, TouchTrigger=3, HazardAndSolid=4, GameplayInteraction=5 };
struct TriggerCandidate { std::uint64_t objectId{0}; std::uint64_t playerId{0}; TriggerKind kind{TriggerKind::None}; std::uint32_t scanOrder{0}; bool touchTriggered{false}; };
struct TriggerDispatch { TriggerCandidate candidate{}; CollisionStage stage{CollisionStage::GameplayInteraction}; bool oneShotPerPlayer{false}; };
struct ActivationRecord { std::uint64_t objectId{0}; std::uint64_t playerId{0}; };
class TriggerDispatcher final {
public:
 static CollisionStage stageFor(TriggerKind) noexcept;
 static bool isOneShotPerPlayer(TriggerKind) noexcept;
 static bool shouldDispatch(const TriggerCandidate&,const std::vector<ActivationRecord>&) noexcept;
 static std::vector<TriggerDispatch> order(const std::vector<TriggerCandidate>&);
 // Filters candidates against existing activation records and suppresses duplicate
 // one-shot candidates within the same ordered batch without mutating caller state.
 static std::vector<TriggerDispatch> orderEligible(const std::vector<TriggerCandidate>&,
                                                   const std::vector<ActivationRecord>&);
 static void markActivated(const TriggerCandidate&,std::vector<ActivationRecord>&);
 static void clearPlayer(std::uint64_t playerId,std::vector<ActivationRecord>&);
};
}
