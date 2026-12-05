#include "Gd22PlayerTouchedTriggerManifest.h"

#include <cassert>

int main() {
    using namespace falkana::gameplay::abi22081;
    static_assert(kPlayerTouchedTriggerCalls.size() == 7);
    static_assert(triggerCallsitesAscending());
    assert(kPlayerTouchedTriggerCalls.front().elfAddress == 0x88775c);
    assert(kPlayerTouchedTriggerCalls.front().kind == TriggerCallKind::HasBeenTriggered);
    assert(kPlayerTouchedTriggerCalls[1].kind == TriggerCallKind::StoreTriggeredId);
    assert(kPlayerTouchedTriggerCalls[2].kind == TriggerCallKind::TriggerObject);
    assert(kPlayerTouchedTriggerCalls[3].kind == TriggerCallKind::TriggerActivated);
    assert(kPlayerTouchedTriggerCalls[4].kind == TriggerCallKind::PowerOnObject);
    assert(kPlayerTouchedTriggerCalls[5].kind == TriggerCallKind::RemoveTriggeredId);
    assert(kPlayerTouchedTriggerCalls.back().kind == TriggerCallKind::UpdateRemapKeys);
    return 0;
}
