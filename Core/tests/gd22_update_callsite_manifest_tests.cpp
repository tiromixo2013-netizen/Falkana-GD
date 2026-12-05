#include "Gd22UpdateCallsiteManifest.h"

#include <cassert>
#include <cstdint>

int main() {
    using namespace falkana::audit;
    static_assert(gd22081UpdateCallsites.size() == 26);
    static_assert(gd22081UpdateTailCallsites.size() == 2);
    static_assert(updateCallsitesAscending(gd22081UpdateCallsites));
    static_assert(updateCallsitesAscending(gd22081UpdateTailCallsites));

    assert(gd22081UpdateCallsites.front().callerInstruction == 0x0089d8b0);
    assert(gd22081UpdateCallsites.back().callerInstruction == 0x0089e390);
    assert(gd22081UpdateTailCallsites.front().callerInstruction == 0x0089e40c);
    assert(gd22081UpdateTailCallsites.back().callerInstruction == 0x0089e424);
    assert(gd22081UpdateCallsites[9].callee[0] == 'G');
    return 0;
}
