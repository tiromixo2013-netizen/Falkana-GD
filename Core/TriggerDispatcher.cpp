#include "TriggerDispatcher.h"
#include <algorithm>
namespace falkana::gameplay {
CollisionStage TriggerDispatcher::stageFor(TriggerKind k) noexcept {
 switch(k) {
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
std::uint64_t TriggerDispatcher::activationKey(std::uint64_t objectId,std::uint64_t playerId) noexcept {
 std::uint64_t x=objectId+0x9e3779b97f4a7c15ULL;
 x^=playerId+0x9e3779b97f4a7c15ULL+(x<<6)+(x>>2);
 return x;
}
bool TriggerDispatcher::shouldDispatch(const TriggerCandidate& c,const std::vector<std::uint64_t>& keys) noexcept {
 if(c.kind==TriggerKind::None) return false;
 if(c.kind==TriggerKind::TouchTrigger&&!c.touchTriggered) return false;
 if(!isOneShotPerPlayer(c.kind)) return true;
 return std::find(keys.begin(),keys.end(),activationKey(c.objectId,c.playerId))==keys.end();
}
std::vector<TriggerDispatch> TriggerDispatcher::order(const std::vector<TriggerCandidate>& candidates) {
 std::vector<TriggerDispatch> out; out.reserve(candidates.size());
 for(const auto& c:candidates) if(c.kind!=TriggerKind::None) out.push_back({c,stageFor(c.kind),isOneShotPerPlayer(c.kind)});
 std::stable_sort(out.begin(),out.end(),[](const auto& a,const auto& b){ if(a.stage!=b.stage) return a.stage<b.stage; return a.candidate.scanOrder<b.candidate.scanOrder; });
 return out;
}
void TriggerDispatcher::markActivated(const TriggerCandidate& c,std::vector<std::uint64_t>& keys) {
 if(!isOneShotPerPlayer(c.kind)) return;
 const auto key=activationKey(c.objectId,c.playerId);
 if(std::find(keys.begin(),keys.end(),key)==keys.end()) keys.push_back(key);
}
void TriggerDispatcher::clearPlayer(std::uint64_t playerId,const std::vector<TriggerCandidate>& known,std::vector<std::uint64_t>& keys) {
 for(const auto& c:known) { if(c.playerId==playerId) continue; const auto key=activationKey(c.objectId,playerId); keys.erase(std::remove(keys.begin(),keys.end(),key),keys.end()); }
}
}
