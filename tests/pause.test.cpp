#include <cassert>
#include <cstdio>
#include "../firmware/MotionControl/motion_hw.h"
using namespace MotionHW;
static void advance(double seconds,int dir=0){
  int32_t before=state().sled;
  for(unsigned i=0;i<(unsigned)(seconds*TICKS_PER_SEC);i++){
    if(i%2500==0)keepAlive();
    if(i%50==0)plannerOnce();
    onTick();
    int32_t now=state().sled;if(dir)assert((now-before)*dir>=0);before=now;
  }plannerOnce();
}
int main(){
 assert(begin());assert(mockOutputs&(1u<<S_EN));assert(arm());advance(.3);assert(!(mockOutputs&(1u<<S_EN)));
 // Valid mock references and calibrated endpoints.
 homed=refA=refB=true;span=80000;assert(zeroLens());
 LensProfile lens={};assert(setPoint(lens,24,0));assert(setPoint(lens,105,800));
 Plan p;p.distance=1000;p.zoom=true;p.zs=20;p.ze=80;p.f1=24;p.f2=105;
 assert(makeProfile(1000,true,150,200,80,80,p.profile));
 for(int dir:{1,-1}){
   p.ab=dir==1;p.f1=dir==1?24:105;p.f2=dir==1?105:24;
   assert(drive(p,80,80000,&lens));
   advance(1,dir);assert(requestPause());advance(2,dir);auto q=state();assert(q.paused&&q.kind==IDLE&&q.armed&&q.homed&&q.zoomRef&&q.speed==0);
   auto x=q.sled,z0=q.lens;assert(!drive(p,80,80000,&lens));assert(!jog(true,1,80000));
   advance(1,dir);assert(state().sled==x&&state().lens==z0);assert(resume());assert(state().sled==x&&state().lens==z0);
   advance(3,dir);assert(requestPause());advance(2,dir);q=state();assert(q.paused&&q.progress>0.2&&q.progress<0.8);x=q.sled;z0=q.lens;
   advance(.5,dir);assert(state().sled==x&&state().lens==z0);assert(resume());advance(12,dir);
   assert(state().kind==IDLE&&!state().paused&&state().sled==(dir==1?80000:0)&&state().lens==(dir==1?800:0));
 }
 assert(drive(p,80,80000,&lens)==false);p.ab=true;p.f1=24;p.f2=105;assert(drive(p,80,80000,&lens));advance(2,1);assert(requestPause());advance(3,1);assert(state().paused);
 auto saved=state();mockInputs|=1u<<ESTOP;onTick();auto q=state();assert(q.sled==saved.sled&&q.lens==saved.lens&&!q.armed&&!q.homed&&!q.zoomRef&&!q.paused);
 assert(mockOutputs&(1u<<S_EN));assert(mockOutputs&(1u<<Z_EN));assert(!resume());puts("PASS: controlled pause/resume twice each direction, monotonic actual pulses and zoom, E-stop retains last step counters and disables both drives");
}
