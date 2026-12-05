#include "CollisionPass.h"
int main() {
    using namespace falkana::gameplay;
    const auto normal=CollisionPass::playerBounds({0,0},false);
    const auto mini=CollisionPass::playerBounds({0,0},true);
    if(normal.outer.width!=30.0 || mini.outer.width!=18.0) return 1;
    if(!CollisionPass::circleIntersectsRect({0,0},5.0,{-2,-2,4,4})) return 2;
    if(CollisionPass::circleIntersectsRect({20,20},5.0,{-2,-2,4,4})) return 3;
    if(!CollisionPass::touchTriggerContact({0,0,10,10},{5,5,10,10},true,true)) return 4;
    if(CollisionPass::touchTriggerContact({0,0,10,10},{5,5,10,10},true,false)) return 5;
    if(!CollisionPass::solidContact({0,0,10,10},{9,9,10,10})) return 6;
    return 0;
}
