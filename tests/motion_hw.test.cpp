#include <cassert>
#include <cstdio>
#include "../firmware/MotionControl/motion_hw.h"
using namespace MotionHW;
// Existing test durations are expressed in the former 50 us units.
static void advance(unsigned count,bool keep=true){for(unsigned n=0;n<count*50/TICK_US;n++){if(keep&&n%(50000/TICK_US)==0)keepAlive();if(n%(1000/TICK_US)==0)plannerOnce();onTick();}plannerOnce();}
static void toggle(int pin,bool open){if(open)mockInputs|=1u<<pin;else mockInputs&=~(1u<<pin);}
static void simulateHome(bool fromA=false){
  if(fromA)toggle(LIM_A,true);
  bool back=false,fine=false; unsigned i=0;
  for(;i<250000*50/TICK_US&&state().kind==HOME;i++){
    toggle(LIM_A,state().sled<=0);
    if(i%(50000/TICK_US)==0)keepAlive();
    if(i%(1000/TICK_US)==0)plannerOnce();
    onTick();
    auto r=state();back|=r.homePhase==BACK_OFF;fine|=r.homePhase==FINE_A;
    if(r.kind==HOME)assert(!r.homed);
  }
  assert(i<250000*50/TICK_US&&back&&fine&&state().homed&&state().sled==0&&state().kind==IDLE);
}
int main(){
 assert(begin());assert(!state().armed);assert(mockOutputs&(1u<<Z_EN));
 toggle(ESTOP,true);assert(!arm());toggle(ESTOP,false);
 toggle(LIM_A,true);toggle(LIM_B,true);assert(!arm());toggle(LIM_A,false);toggle(LIM_B,false);
 assert(arm());advance(5200);assert(!(mockOutputs&(1u<<Z_EN)));
 assert(!jog(true,1000,80000));assert(jog(true,100,80000));advance(10500);assert(state().sled==100&&state().kind==IDLE);
 assert(home(1000,100,10));simulateHome();
 assert(home(1000,100,10));simulateHome(true);
 // Jog away from A, then clear the physical switch.
 assert(jog(true,100,80000));advance(200);toggle(LIM_A,false);advance(10500);assert(state().sled==100&&state().homed);
 assert(zeroLens());assert(state().zoomRef);LensProfile lens={};assert(setPoint(lens,24,0));assert(setPoint(lens,105,100));
 Plan p;p.distance=10;p.ab=true;p.zoom=true;p.zs=0;p.ze=100;p.f1=24;p.f2=105;assert(makeProfile(10,true,10,20,20,20,p.profile));
 assert(drive(p,80,80000,&lens));advance((unsigned)(p.profile.total*20000)+1000);assert(state().kind==IDLE);assert(state().sled==900&&state().lens==100&&state().homed&&state().progress==1);
 assert(!drive(p,80,950,&lens)); // bound and zoom start mismatch
 // 200 mm/s at 80 pulses/mm requires 16,000 pulses/s. Verify both
 // directions and synchronized zoom over an 800 mm trapezoidal drive.
 Plan fast=p;fast.distance=800;fast.ab=true;fast.f1=105;fast.f2=24;
 assert(makeProfile(800,true,200,200,80,80,fast.profile));
 assert(fast.profile.v==200&&fast.profile.total==6.5);
 assert(drive(fast,80,80000,&lens));
 advance(60000); // 3.000 s, during cruise
 int32_t cruise=state().sled;
 advance(2000); // 100 ms
 assert(state().sled-cruise==1600);
 advance(71000);
 assert(state().kind==IDLE&&state().sled==64900&&state().lens==0);
 fast.ab=false;fast.f1=24;fast.f2=105;
 assert(drive(fast,80,80000,&lens));advance(132000);
 assert(state().kind==IDLE&&state().sled==900&&state().lens==100);
 // At 160 pulses/mm, 200 mm/s is over the firmware pulse budget.
 fast.ab=true;fast.zoom=false;assert(!drive(fast,160,100000000,nullptr));
 puts("PASS: 200 mm/s, 16,000 pulses/s, 800 mm in both directions, synchronized zoom");
 assert(moveLens(0,0,100));advance(11000);assert(state().lens==0);
 fast.ab=true;fast.zoom=true;fast.f1=24;fast.f2=105;assert(drive(fast,80,80000,&lens));advance(60000);toggle(LIM_B,true);advance(30);assert(!state().armed&&state().fault==LIMIT_B&&!state().homed);assert(mockOutputs&(1u<<Z_EN));toggle(LIM_B,false);
 assert(arm());advance(5200);assert(jog(false,100,80000));advance(500);toggle(ESTOP,true);advance(1);assert(!state().armed&&state().fault==ESTOP_OPEN);toggle(ESTOP,false);
 assert(arm());advance(5200);assert(jog(true,100,80000));advance(2000,false);assert(state().armed);advance(31000,false);assert(!state().armed&&state().fault==LINK_LOST);
 assert(arm());advance(5200);assert(jog(true,100,80000));for(int i=0;i<PLANNER_TICKS+100;i++)onTick();assert(!state().armed&&state().fault==PLANNER_LOST);
 // A remains electrically open: bounded retreat must fault instead of zeroing.
 assert(arm());advance(5200);toggle(LIM_A,true);assert(home(1000,40,5));advance(12000);
 assert(!state().armed&&!state().homed&&state().fault==RELEASE_FAILED);toggle(LIM_A,false);
 // Missing A: search distance limits motion.
 assert(arm());advance(5200);assert(home(40,40,5));advance(12000);
 assert(!state().armed&&!state().homed&&state().fault==HOME_MISSED);
 puts("PASS: arm, NC limits, physical estop, jog bounds, homing, synchronized planned pulses, zoom positioning, software limits, both watchdogs, disable and reference invalidation (mock GPIO/timer)");
}
