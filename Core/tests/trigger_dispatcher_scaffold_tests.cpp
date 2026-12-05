#include "TriggerDispatcher.h"
#include <vector>
int main() {
    using namespace falkana::gameplay;
    std::vector<TriggerCandidate> in{
        {10,1,TriggerKind::Hazard,0,false},
        {11,1,TriggerKind::TouchTrigger,1,false},
        {12,1,TriggerKind::CoinPickup,2,false},
        {13,1,TriggerKind::ModePortal,3,false},
        {14,1,TriggerKind::TouchTrigger,4,true},
        {15,1,TriggerKind::Ring,5,false}
    };
    auto out=TriggerDispatcher::order(in);
    if(out.size()!=6) return 1;
    if(out[0].candidate.kind!=TriggerKind::CoinPickup) return 2;
    if(out[1].candidate.kind!=TriggerKind::ModePortal) return 3;
    if(out[2].candidate.kind!=TriggerKind::TouchTrigger || out[2].candidate.touchTriggered) return 4;
    std::vector<ActivationRecord> records;
    if(!TriggerDispatcher::shouldDispatch(in[2],records)) return 5;
    TriggerDispatcher::markActivated(in[2],records);
    if(TriggerDispatcher::shouldDispatch(in[2],records)) return 6;
    if(!TriggerDispatcher::shouldDispatch(in[0],records)) return 7;
    TriggerDispatcher::clearPlayer(1,records);
    if(!records.empty()) return 8;

    // Eligible ordering removes inactive touch triggers and suppresses duplicate
    // one-shot candidates in the same batch, without mutating caller records.
    std::vector<TriggerCandidate> batch{
        {20,2,TriggerKind::Ring,0,false},
        {20,2,TriggerKind::Ring,1,false},
        {21,2,TriggerKind::TouchTrigger,2,false},
        {22,2,TriggerKind::TouchTrigger,3,true},
        {23,2,TriggerKind::Solid,4,false},
        {23,2,TriggerKind::Solid,5,false}
    };
    const auto eligible=TriggerDispatcher::orderEligible(batch,records);
    if(eligible.size()!=4) return 9;
    if(eligible[0].candidate.objectId!=22) return 10;
    if(eligible[1].candidate.objectId!=23 || eligible[2].candidate.objectId!=23) return 11;
    if(eligible[3].candidate.objectId!=20) return 13;
    if(!records.empty()) return 12;
    return 0;
}
