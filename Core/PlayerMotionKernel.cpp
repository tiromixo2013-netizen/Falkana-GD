#include "PlayerMotionKernel.h"
#include <algorithm>
namespace falkana::gameplay {
void PlayerMotionKernel::updateJump(PlayerMotionState& s, double dt) noexcept {
 const double g=s.gravity, flip=s.gravityFlipped?-1.0:1.0;
 double size=s.mini?0.8:1.0;
 if(s.mode==PlayerMode::Ship||s.mode==PlayerMode::UFO||s.mode==PlayerMode::Wave) {
  if(s.mini) size=0.85;
  double upper=8.0/size; const double lower=-6.4/size;
  if(s.mode==PlayerMode::Ship) {
   double accel=s.holding?-1.0:0.8;
   const bool falling=s.gravityFlipped?s.verticalVelocity>g:s.verticalVelocity<g;
   if(!s.holding&&!falling) accel=1.2;
   const double extra=(s.holding&&falling)?0.5:0.4;
   s.verticalVelocity-=g*dt*flip*accel*extra/size;
  } else if(s.mode==PlayerMode::UFO) {
   if(s.holding&&s.justHeld) {
    s.justHeld=false;
    const double next=flip*(s.mini?8.0:7.0)*size;
    if((!s.gravityFlipped&&s.verticalVelocity<next)||next<s.verticalVelocity) s.verticalVelocity=next;
   }
   double mult=0.8;
   const bool falling=s.gravityFlipped?s.verticalVelocity>g:s.verticalVelocity<g;
   if(!falling) mult=1.2;
   s.verticalVelocity-=g*dt*flip*mult*0.5/size;
  }
  if(!s.gravityFlipped) { if(s.verticalVelocity<=lower) s.verticalVelocity=lower; }
  else { if(s.verticalVelocity<=-upper) s.verticalVelocity=-upper; upper=6.4/size; }
  if(s.verticalVelocity>=upper) s.verticalVelocity=upper;
  return;
 }
 const double gravityMult=s.mode==PlayerMode::Ball?0.6:1.0;
 if(s.holding&&s.onGround) {
  s.rising=true; s.onGround=false; s.verticalVelocity=flip*s.jumpHeight*size;
  if(s.mode==PlayerMode::Ball) { setGravityFlipped(s,!s.gravityFlipped); s.holding=false; s.verticalVelocity*=0.6; }
 } else if(s.rising) {
  s.verticalVelocity-=g*dt*flip*gravityMult;
  const bool falling=s.gravityFlipped?s.verticalVelocity>g:s.verticalVelocity<g;
  if(falling) { s.rising=false; s.onGround=false; }
 } else {
  if(!s.gravityFlipped) { if(s.verticalVelocity < -g*2.0) s.onGround=false; }
  else { if(s.verticalVelocity > g*2.0) s.onGround=false; }
  s.verticalVelocity-=g*dt*flip*gravityMult;
  s.verticalVelocity=s.gravityFlipped?std::min(s.verticalVelocity,15.0):std::max(s.verticalVelocity,-15.0);
  if(!s.gravityFlipped) { if(s.verticalVelocity>=g*2.0) return; }
  else { if(s.verticalVelocity<=g*2.0) return; }
  if(s.gravityFlipped) { if(s.verticalVelocity>=-4.0) return; }
  else { if(s.verticalVelocity<=4.0) return; }
 }
}
void PlayerMotionKernel::setGravityFlipped(PlayerMotionState& s,bool flipped) noexcept {
 if(s.gravityFlipped!=flipped) { s.gravityFlipped=flipped; s.verticalVelocity/=2.0; }
}
void PlayerMotionKernel::hitGround(PlayerMotionState& s) noexcept { s.verticalVelocity=0; s.holding=false; s.onGround=true; }
void PlayerMotionKernel::propell(PlayerMotionState& s,double force,double vehicleSize) noexcept {
 s.rising=true; s.onGround=false;
 s.verticalVelocity=(s.gravityFlipped?-1.0:1.0)*16.0*force*(vehicleSize==1.0?1.0:0.8);
 if(s.mode==PlayerMode::Ball||s.mode==PlayerMode::Spider) s.verticalVelocity*=0.6;
}
}
