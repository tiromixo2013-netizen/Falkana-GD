#include "Gd22PlayerManagerDispatch.h"
#include <cassert>
int main() {
 using namespace falkana::gameplay;
 bool called=false; float seenDelta=0.0f; bool seenFlag=true;
 assert(gd22UpdatePlayerInternalActions(0.25f,[&](float d,bool b){called=true;seenDelta=d;seenFlag=b;}));
 assert(called && seenDelta==0.25f && !seenFlag);
 assert(!gd22UpdatePlayerInternalActions(0.25f,{}));
 called=false; int e=0,p=0,x=0;
 auto dispatch=[&](int event,int player,int extra){called=true;e=event;p=player;x=extra;};
 assert(!gd22DispatchPlayerGameEvent(false,7,10,2,dispatch));
 assert(!called);
 assert(gd22DispatchPlayerGameEvent(true,7,10,2,dispatch));
 assert(called && e==10 && p==7 && x==2);
 assert(!gd22DispatchPlayerGameEvent(true,7,10,2,{}));
 return 0;
}
