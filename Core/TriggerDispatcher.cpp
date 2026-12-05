#include "TriggerDispatcher.h"
#include <algorithm>
namespace falkana::gameplay {
CollisionStage TriggerDispatcher::stageFor(TriggerKind k) noexcept {
 switch(k) {
 case TriggerKind::CoinPickup: return CollisionStage::CoinPickup;
 case TriggerKind::LetterBlock: return CollisionStage::LetterBlock;
 case TriggerKind::ModePortal: case TriggerKind::MirrorPortal: case TriggerKind::DualPortal: return CollisionStage::EarlyPortal;
 case TriggerKind::TouchTrigger: return CollisionStage::TouchTrigger;
 case TriggerKind::Solid: case TriggerKind::Hazard: return CollisionStage::HazardAndSolid;
 default: return CollisionStage::GameplayInteraction;
 }
}
bool TriggerDispatcher::isOneShotPerPlayer(TriggerKind k) noexcept {
 switch(k) {
 case TriggerKind::TouchTrigger: case TriggerKind::Solid: case TriggerKind::Hazard: case TriggerKind::None: return false;
 default: return true;
 }
}
bool TriggerDispatcher::shouldDispatch(const TriggerCandidate& c,const std::vector<ActivationRecord>& records) noexcept {
 if(c.kind==TriggerKind::None) return false;
 if(c.kind==TriggerKind::TouchTrigger&&!c.touchTriggered) return false;
 if(!isOneShotPerPlayer(c.kind)) return true;
 return std::none_of(records.begin(),records.end(),[&](const auto& r){return r.objectId==c.objectId&&r.playerId==c.playerId;});
}
std::vector<TriggerDispatch> TriggerDispatcher::order(const std::vector<TriggerCandidate>& candidates) {
 std::vector<TriggerDispatch> out; out.reserve(candidates.size());
 for(const auto& c:candidates) if(c.kind!=TriggerKind::None) out.push_back({c,stageFor(c.kind),isOneShotPerPlayer(c.kind)});
 std::stable_sort(out.begin(),out.end(),[](const auto& a,const auto& b){if(a.stage!=b.stage)return a.stage<b.stage;return a.candidate.scanOrder<b.candidate.scanOrder;});
 return out;
}
std::vector<TriggerDispatch> TriggerDispatcher::orderEligible(
    const std::vector<TriggerCandidate>& candidates,
    const std::vector<ActivationRecord>& records) {
 auto ordered = order(candidates);
 std::vector<TriggerDispatch> eligible;
 eligible.reserve(ordered.size());
 std::vector<ActivationRecord> seen = records;
 for (const auto& dispatch : ordered) {
  const auto& candidate = dispatch.candidate;
  if (!shouldDispatch(candidate, seen)) continue;
  eligible.push_back(dispatch);
  if (dispatch.oneShotPerPlayer) seen.push_back({candidate.objectId, candidate.playerId});
 }
 return eligible;
}
void TriggerDispatcher::markActivated(const TriggerCandidate& c,std::vector<ActivationRecord>& records) {
 if(!isOneShotPerPlayer(c.kind)) return;
 if(std::none_of(records.begin(),records.end(),[&](const auto& r){return r.objectId==c.objectId&&r.playerId==c.playerId;}))
  records.push_back({c.objectId,c.playerId});
}
void TriggerDispatcher::clearPlayer(std::uint64_t id,std::vector<ActivationRecord>& records) {
 records.erase(std::remove_if(records.begin(),records.end(),[&](const auto& r){return r.playerId==id;}),records.end());
}
}
