#include "Gd22ProcessMoveActionsStep.h"
#include <cassert>
#include <string>
#include <vector>
int main() {
 using namespace falkana::gameplay;
 std::vector<std::string> trace;
 Gd22MoveActionsStepCallbacks cb;
 cb.resetStepCounters=[&]{trace.emplace_back("reset");};
 cb.markMoveCommandNodes=[&]{trace.emplace_back("mark");};
 cb.processDynamicBeforeTransforms=[&](float d){assert(d==0.5f);trace.emplace_back("dynamic-before");};
 cb.processTransformActions=[&](bool f){assert(f);trace.emplace_back("transform");};
 cb.processRotationActions=[&]{trace.emplace_back("rotation");};
 cb.processDynamicAfterTransforms=[&](float d){assert(d==0.5f);trace.emplace_back("dynamic-after");};
 cb.processMoveActions=[&]{trace.emplace_back("move");};
 cb.processPlayerFollowActions=[&](float){trace.emplace_back("player-follow");};
 cb.processAdvancedFollowActions=[&](float){trace.emplace_back("advanced-follow");};
 cb.processFollowActions=[&]{trace.emplace_back("follow");};
 cb.processAreaActions=[&](float,bool f){assert(f);trace.emplace_back("area");};
 cb.shouldQuickUpdatePendingObjects=[&]{return true;};
 cb.quickUpdatePendingObjects=[&]{trace.emplace_back("quick-update");};
 assert(gd22ProcessMoveActionsStep(0.5f,true,cb));
 const std::vector<std::string> expected{"reset","mark","dynamic-before","transform","rotation","dynamic-after","move","player-follow","advanced-follow","follow","area","quick-update"};
 assert(trace==expected);
 cb.processRotationActions={};
 assert(!gd22ProcessMoveActionsStep(0.5f,true,cb));
 return 0;
}
