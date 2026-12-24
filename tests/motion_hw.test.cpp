#include <cassert>
#include <cstdio>
#include "../firmware/MotionControl/motion_hw.h"
using namespace MotionHW;
static void advance(unsigned count,bool keep=true){for(unsigned n=0;n<count;n++){if(keep&&n%1000==0)keepAlive();if(n%20==0)plannerOnce();onTick();}plannerOnce();}
static void toggle(int pin,bool open){if(open)mockInputs|=1u<<pin;else mockInputs&=~(1u<<pin);}
static void simulateHome(bool fromA=false){
  if(fromA)toggle(LIM_A,true);
  bool back=false,fine=false; unsigned i=0;
  for(;i<250000&&state().kind==HOME;i++){
    toggle(LIM_A,state().sled<=0);
    if(i%1000==0)keepAlive();
    if(i%20==0)plannerOnce();
    onTick();
    auto r=state();back|=r.homePhase==BACK_OFF;fine|=r.homePhase==FINE_A;
    if(r.kind==HOME)assert(!r.homed);
  }
  assert(i<250000&&back&&fine&&state().homed&&state().sled==0&&state().kind==IDLE);
}
int main(){
 assert(begin());assert(!state().armed);assert(mockOutputs&(1u<<Z_EN));
 toggle(ESTOP,true);assert(!arm());toggle(ESTOP,false);
 toggle(LIM_A,true);toggle(LIM_B,true);assert(!arm());toggle(LIM_A,false);toggle(LIM_B,false);
 assert(arm());advance(220);assert(!(mockOutputs&(1u<<Z_EN)));
 assert(!jog(true,1000,80000));assert(jog(true,100,80000));advance(10500);assert(state().sled==100&&state().kind==IDLE);
 assert(home(1000,100,10));simulateHome();
 assert(home(1000,100,10));simulateHome(true);
 // Jog away from A, then clear the physical switch.
 assert(jog(true,100,80000));advance(200);toggle(LIM_A,false);advance(10500);assert(state().sled==100&&state().homed);
 assert(zeroLens());assert(state().zoomRef);LensProfile lens={};assert(setPoint(lens,24,0));assert(setPoint(lens,105,100));
 Plan p;p.distance=10;p.ab=true;p.zoom=true;p.zs=0;p.ze=100;p.f1=24;p.f2=105;assert(makeProfile(10,true,10,20,20,20,p.profile));
 assert(drive(p,80,80000,&lens));advance((unsigned)(p.profile.total*20000)+1000);assert(state().kind==IDLE);assert(state().sled==900&&state().lens==100&&state().homed&&state().progress==1);
 assert(!drive(p,80,950,&lens)); // bound and zoom start mismatch
 assert(moveLens(0,0,100));advance(11000);assert(state().lens==0);
 assert(drive(p,80,80000,&lens));advance(5000);toggle(LIM_B,true);advance(30);assert(!state().armed&&state().fault==LIMIT_B&&!state().homed);assert(mockOutputs&(1u<<Z_EN));toggle(LIM_B,false);
 assert(arm());advance(220);assert(jog(false,100,80000));advance(500);toggle(ESTOP,true);advance(1);assert(!state().armed&&state().fault==ESTOP_OPEN);toggle(ESTOP,false);
 assert(arm());advance(220);assert(jog(true,100,80000));advance(2000,false);assert(state().armed);advance(31000,false);assert(!state().armed&&state().fault==LINK_LOST);
 assert(arm());advance(220);assert(jog(true,100,80000));for(int i=0;i<1100;i++)onTick();assert(!state().armed&&state().fault==PLANNER_LOST);
 // A remains electrically open: bounded retreat must fault instead of zeroing.
 assert(arm());advance(220);toggle(LIM_A,true);assert(home(1000,40,5));advance(12000);
 assert(!state().armed&&!state().homed&&state().fault==RELEASE_FAILED);toggle(LIM_A,false);
 // Missing A: search distance limits motion.
 assert(arm());advance(220);assert(home(40,40,5));advance(12000);
 assert(!state().armed&&!state().homed&&state().fault==HOME_MISSED);
 puts("PASS: arm, NC limits, physical estop, jog bounds, homing, synchronized planned pulses, zoom positioning, software limits, both watchdogs, disable and reference invalidation (mock GPIO/timer)");
}
