#include <cassert>
#include <cstdio>
#include "../firmware/MotionControl/motion_hw.h"
using namespace MotionHW;
static int32_t rawA=0,rawB=8000;
static void inputsAt(int32_t position){
  mockInputs=(mockInputs&~((1u<<LIM_A)|(1u<<LIM_B)))|(position<=rawA?1u<<LIM_A:0)|(position>=rawB?1u<<LIM_B:0);
}
static void single(){
  auto old=state();inputsAt(old.sled);
  if(tick%1000==0)keepAlive();
  if(tick%50==0)plannerOnce();
  onTick();auto q=state();
  // on homing finish only the coordinate origin changes, not physical position
  if(old.kind==HOME&&q.kind==IDLE&&q.homed){rawA+=q.sled-old.sled;rawB+=q.sled-old.sled;}
  inputsAt(q.sled);
}
static void complete(unsigned cap=3000000){for(unsigned i=0;i<cap&&state().kind!=IDLE;i++)single();assert(state().kind==IDLE);}
static void waitArm(){for(unsigned i=0;i<ARM_DELAY+10;i++)single();}
static void reference(bool b){assert(home(9000,400,40,b,8000,50,80,9000));complete();assert(state().homed&&!state().a&&!state().b&&state().fault==OK);}
static void rapid(bool b){auto q=state();int32_t dest=b?q.span:0;Plan p;p.zoom=false;p.ab=b;p.distance=std::abs(dest-q.sled)/80.;assert(makeProfile(p.distance,true,100,200,80,80,p.profile));assert(drive(p,80,q.span,nullptr,true));assert(state().kind==RAPID);complete();assert(state().sled==dest&&state().lens==q.lens&&state().fault==OK);}
int main(){
 assert(begin());s.pos=s.target=4000;assert(arm(false));waitArm();
 reference(false);assert(state().refA&&!state().refB&&state().sled==0);
 reference(true);auto q=state();assert(q.refA&&q.refB&&q.span>7800&&q.span<8000&&q.sled==q.span);
 auto spanAB=q.span;rapid(false);rapid(true);
 stop();assert(!state().refA&&!state().refB);assert(arm(false));waitArm();
 reference(true);assert(state().refB&&!state().refA&&state().sled==8000);
 reference(false);q=state();assert(q.refA&&q.refB&&q.sled==0&&q.span==spanAB);
 rapid(true);rapid(false);
 printf("PASS both reference orders, measured %ld steps, closed NC inputs, both rapid directions, no zoom motion\n",(long)q.span);
}
