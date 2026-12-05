#include "Gd22UpdateTimeMod.h"
#include <cassert>
#include <vector>
int main() {
 using namespace falkana::gameplay;
 Gd22TimeModLayerState s{0.75f,true,true}; std::vector<unsigned> calls;
 auto apply=[&](unsigned p,float v,bool f){assert(v==1.25f);assert(f);calls.push_back(p);};
 assert(gd22UpdateTimeMod(s,1.25f,false,true,apply));
 assert(s.storedTimeMod==1.25f && s.storedTimeModActive && calls.empty());
 assert(gd22UpdateTimeMod(s,1.25f,true,true,apply));
 assert(s.storedTimeMod==0.0f && !s.storedTimeModActive);
 assert((calls==std::vector<unsigned>{0u,1u}));
 s.secondaryPlayerActive=false;calls.clear();
 assert(gd22UpdateTimeMod(s,0.5f,true,false,apply));
 assert((calls==std::vector<unsigned>{0u}));
 assert(!gd22UpdateTimeMod(s,0.5f,true,false,{})); return 0;
}
