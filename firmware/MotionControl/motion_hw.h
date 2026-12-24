#pragma once
// ESP32-S3, Arduino-ESP32 3.x. All signals are GPIO numbers, not header positions.
#include <Arduino.h>
#include <soc/soc.h>
#include <soc/gpio_reg.h>
#include "trajectory.h"
#include "lens_library.h"
namespace MotionHW {
constexpr int S_STEP=4,S_DIR=5,S_EN=21,Z_STEP=8,Z_DIR=9,Z_EN=10,LIM_A=11,LIM_B=12,ESTOP=13;
// DM542T common anode: GPIO HIGH turns on the external open-collector sink.
// Adjust only after low-speed direction test with unloaded mechanics.
constexpr bool S_INVERT=false,Z_INVERT=false;
// 20 us ticks: 20 us HIGH + at least 20 us LOW = 25 kHz physical ceiling.
constexpr uint32_t TICK_US=20,TICKS_PER_SEC=1000000/TICK_US;
constexpr uint32_t HEARTBEAT_TICKS=1500000/TICK_US,PLANNER_TICKS=50000/TICK_US;
constexpr uint32_t ENCODER_TIMEOUT=150000/TICK_US,ARM_DELAY=250000/TICK_US,DIR_SETUP=100/TICK_US;
constexpr uint32_t S_RUN_INTERVAL=2,Z_RUN_INTERVAL=1000/TICK_US,JOG_INTERVAL=5000/TICK_US,HOME_FINE_INTERVAL=10000/TICK_US,HOME_DEBOUNCE=20000/TICK_US;
// Reserve 20% of the nominal sled pulse capacity for planner scheduling.
constexpr uint32_t SLED_PULSE_LIMIT=20000,HOME_SEARCH_PULSE_LIMIT=2000;
static_assert(SLED_PULSE_LIMIT<TICKS_PER_SEC/S_RUN_INTERVAL,"Sled pulse headroom");
constexpr int32_t MAX_Z_JOG=20000, RELEASE_STEPS=500;
enum Kind:uint8_t {IDLE,DRIVE,JOG,HOME,RAPID,ZOOM_REF};
enum HomePhase:uint8_t {NO_HOME,SEEK_A,VERIFY_A,BACK_OFF,CLEAR_A,WAIT_A,FINE_A,VERIFY_FINE};
enum Fault:uint8_t {OK,ESTOP_OPEN,BOTH_LIMITS,LIMIT_A,LIMIT_B,LINK_LOST,PLANNER_LOST,HOME_MISSED,RELEASE_FAILED,TRACKING,MANUAL_STOP,TIMER_FAILURE,ENCODER_FAULT,ENCODER_TRACKING,HOME_SPAN};
struct Axis{int32_t pos=0,target=0;uint32_t next=0;bool high=false,positive=false;};
struct Job{Kind kind=IDLE;Plan plan;LensProfile lens;double spmm=1;int32_t s0=0,z0=0,sEnd=0,zEnd=0;uint32_t start=0,seq=0;Profile segment;double offset=0,elapsedBase=0,brakeV=0,brakeDuration=0,brakeEnd=0;bool braking=false;};
struct State{int32_t sled=0,lens=0; bool armed=false,homed=false,zoomRef=false,a=false,b=false,estop=false; bool refA=false,refB=false; int32_t span=0;uint8_t homeSide=1; Kind kind=IDLE; HomePhase homePhase=NO_HOME; Fault fault=OK;float elapsed=0,progress=0,speed=0;bool paused=false,braking=false;};
static portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
static hw_timer_t *timer=nullptr;
static Axis s,z;
static Job job;
static volatile uint32_t tick=0,heartbeat=0,plannerBeat=0;
static volatile bool armed=false,homed=false,zoomRef=false;
static volatile Fault fault=OK;
static volatile Kind kind=IDLE;
static volatile HomePhase homePhase=NO_HOME;
static volatile uint32_t homeStart=0, homeAt=0, closedAt=0,homeTimeout=0;
static volatile int32_t seekBound=0, releaseBound=0, tripPos=0, homeRelease=0, homeClear=0;
static volatile bool closedCounting=false,refA=false,refB=false,homeFinal=false,homeOppositeKnown=false;
static volatile int32_t span=0,refBPosition=0,homeAnchorB=0,homeNominal=0,homeMinSpan=1,homeMaxSpan=2000000;
static volatile int homeDir=-1;
static volatile uint8_t homeSide=1;
static volatile uint32_t homeInterval=JOG_INTERVAL,homeFineInterval=HOME_FINE_INTERVAL,homeBackInterval=JOG_INTERVAL;
static inline void IRAM_ATTR clearReferences(){homed=refA=refB=false;span=refBPosition=0;}
static volatile float elapsed=0,progress=0,speed=0;
static volatile bool paused=false,pauseRequested=false;
static volatile uint32_t seq=0, armTick=0;
static volatile int32_t releaseOrigin=0;
static volatile int releaseSide=0;
static volatile bool initialized=false;
static volatile bool encoderGuard=false;
static volatile uint32_t encoderBeat=0;
static inline void IRAM_ATTR pin(int p,bool high){if(high)REG_WRITE(GPIO_OUT_W1TS_REG,1u<<p);else REG_WRITE(GPIO_OUT_W1TC_REG,1u<<p);}
static inline bool IRAM_ATTR input(uint32_t bits,int p){return (bits&(1u<<p))!=0;}
static inline uint32_t IRAM_ATTR inputs(){return REG_READ(GPIO_IN_REG);}
static inline void IRAM_ATTR clearPulses(){pin(S_STEP,false);pin(Z_STEP,false);s.high=z.high=false;}
static inline void IRAM_ATTR halt(Fault reason){
  clearPulses();paused=pauseRequested=false;speed=0;encoderGuard=false;s.target=s.pos;z.target=z.pos;kind=IDLE;homePhase=NO_HOME;armed=false;clearReferences();zoomRef=false;fault=reason;seq++;releaseSide=0;pin(Z_EN,true);pin(S_EN,true);
}
static inline void IRAM_ATTR finish(){speed=0;pauseRequested=false;clearPulses();s.target=s.pos;z.target=z.pos;kind=IDLE;homePhase=NO_HOME;seq++;releaseSide=0;}
static inline void IRAM_ATTR axisTick(Axis &a,int step,int dir,bool invert,uint32_t interval){
  if(a.high){pin(step,false);a.high=false;return;}
  if(a.target==a.pos)return;
  bool positive=a.target>a.pos;
  if(positive!=a.positive){a.positive=positive;pin(dir,positive!=invert);a.next=tick+DIR_SETUP;return;}
  if((int32_t)(tick-a.next)<0)return;
  pin(step,true);a.high=true;a.pos+=positive?1:-1;a.next=tick+interval;
}
// Two-pass homing: raw opening immediately suppresses pulses; contact must be stable
// before reversing/zeroing. All release and seek movements are travel-bounded.
static inline void IRAM_ATTR beginRelease(bool finalPass=false){
  clearPulses();homeFinal=finalPass;tripPos=s.pos;releaseBound=s.pos-homeDir*homeRelease;
  s.target=releaseBound;homePhase=BACK_OFF;closedCounting=false;homeAt=tick;
}
static inline void IRAM_ATTR finishHome(){
  int32_t measured=0;
  if(homeOppositeKnown){
    measured=homeSide==2?s.pos:homeAnchorB-s.pos;
    if(measured<homeMinSpan||measured>homeMaxSpan){halt(HOME_SPAN);return;}
  }
  if(homeSide==1){s.pos=s.target=0;refA=true;refB=homeOppositeKnown;refBPosition=measured;}
  else{s.pos=s.target=homeOppositeKnown?measured:homeNominal;refB=true;refA=homeOppositeKnown;refBPosition=s.pos;}
  span=measured;homed=true;progress=1;finish();
}
static inline void IRAM_ATTR homeTick(bool a,bool b){
  if(tick-homeStart>homeTimeout){halt(HOME_MISSED);return;}
  const bool hit=homeSide==1?a:b,opposite=homeSide==1?b:a;
  const int other=homeSide==1?2:1;
  if(opposite){
    if(homePhase!=SEEK_A||releaseSide!=other){halt(other==1?LIMIT_A:LIMIT_B);return;}
    if((s.pos-releaseOrigin)*homeDir>=homeRelease){halt(RELEASE_FAILED);return;}
  }else if(releaseSide==other)releaseSide=0;
  switch(homePhase){
    case SEEK_A: case FINE_A:
      if(hit){clearPulses();s.target=s.pos;homeAt=tick;homePhase=(homePhase==FINE_A?VERIFY_FINE:VERIFY_A);return;}
      if(s.pos==s.target&&!s.high){halt(HOME_MISSED);return;}
      axisTick(s,S_STEP,S_DIR,S_INVERT,homePhase==FINE_A?homeFineInterval:opposite?homeBackInterval:homeInterval);return;
    case VERIFY_A: case VERIFY_FINE:
      if(!hit){s.target=seekBound;homePhase=(homePhase==VERIFY_FINE?FINE_A:SEEK_A);return;}
      if(tick-homeAt<HOME_DEBOUNCE)return;
      beginRelease(homePhase==VERIFY_FINE);return;
    case BACK_OFF:
      if(hit)closedCounting=false;
      else{
        if(!closedCounting){closedAt=tick;closedCounting=true;}
        if(tick-closedAt>=HOME_DEBOUNCE){
          clearPulses();if((releaseBound-s.pos)*(-homeDir)<homeClear){halt(RELEASE_FAILED);return;}
          s.target=s.pos-homeDir*homeClear;homePhase=CLEAR_A;return;
        }
      }
      if(s.pos==s.target&&!s.high){if(hit)halt(RELEASE_FAILED);return;}
      axisTick(s,S_STEP,S_DIR,S_INVERT,homeFinal?homeFineInterval:homeBackInterval);return;
    case CLEAR_A:
      if(hit){closedCounting=false;s.target=releaseBound;homePhase=BACK_OFF;return;}
      if(s.pos==s.target&&!s.high){homeAt=tick;homePhase=WAIT_A;return;}
      axisTick(s,S_STEP,S_DIR,S_INVERT,homeFinal?homeFineInterval:homeBackInterval);return;
    case WAIT_A:
      if(hit){closedCounting=false;s.target=releaseBound;homePhase=BACK_OFF;return;}
      if(tick-homeAt>=HOME_DEBOUNCE){if(homeFinal)finishHome();else{seekBound=tripPos+homeDir*homeClear;s.target=seekBound;homePhase=FINE_A;}}return;
    default:halt(HOME_MISSED);return;
  }
}
static void IRAM_ATTR onTick(){
  portENTER_CRITICAL_ISR(&mux);tick++;
  if(!armed){portEXIT_CRITICAL_ISR(&mux);return;}
  uint32_t in=inputs();bool a=input(in,LIM_A),b=input(in,LIM_B);
  if(input(in,ESTOP))halt(ESTOP_OPEN);
  else if(a&&b)halt(BOTH_LIMITS);
  else if(encoderGuard&&tick-encoderBeat>ENCODER_TIMEOUT)halt(ENCODER_FAULT);
  else if(tick-heartbeat>HEARTBEAT_TICKS)halt(LINK_LOST);
  else if(paused&&(a||b))halt(a?LIMIT_A:LIMIT_B);
  else if(kind!=IDLE&&tick-plannerBeat>PLANNER_TICKS)halt(PLANNER_LOST);
  else if(kind==HOME&&tick-armTick>=ARM_DELAY){homeTick(a,b);}
  else if(kind!=IDLE&&tick-armTick>=ARM_DELAY){
    // Raw NC input is checked before each pulse; opening toward the switch stops both axes.
    const bool towardA=((kind==DRIVE||kind==RAPID)&&!job.plan.ab)||(kind==JOG&&(s.target<s.pos||(s.high&&!s.positive)));
    const bool towardB=((kind==DRIVE||kind==RAPID)&&job.plan.ab)||(kind==JOG&&(s.target>s.pos||(s.high&&s.positive)));
    if(kind==RAPID&&(a||b))halt(a?LIMIT_A:LIMIT_B);
    else if(a&&(towardA||(towardB&&releaseSide!=1)))halt(LIMIT_A);
    else if(b&&(towardB||(towardA&&releaseSide!=2)))halt(LIMIT_B);
    else{
      if(releaseSide==1&&!a)releaseSide=0;
      if(releaseSide==2&&!b)releaseSide=0;
      int32_t moved=s.pos-releaseOrigin;if(moved<0)moved=-moved;
      if(releaseSide&&moved>=RELEASE_STEPS)halt(RELEASE_FAILED);
      else {
        axisTick(s,S_STEP,S_DIR,S_INVERT,(kind==DRIVE||kind==RAPID)?S_RUN_INTERVAL:JOG_INTERVAL);
        axisTick(z,Z_STEP,Z_DIR,Z_INVERT,(kind==DRIVE||kind==RAPID)?Z_RUN_INTERVAL:JOG_INTERVAL);
      }
    }
  }else if(s.high||z.high)clearPulses();
  portEXIT_CRITICAL_ISR(&mux);
}
static void plannerOnce(){
  static uint32_t previous=0;static Job local;
    uint32_t now,version;Kind k;int32_t sp,zp,st,zt;bool sh,zh,request;
    portENTER_CRITICAL(&mux);
    now=tick;plannerBeat=now;version=seq;k=kind;sp=s.pos;zp=z.pos;st=s.target;zt=z.target;sh=s.high;zh=z.high;request=pauseRequested;
    if(previous!=version){local=job;previous=version;}
    portEXIT_CRITICAL(&mux);
    if(k==DRIVE||k==RAPID){
      double t=(now-local.start)*(TICK_US/1000000.0), total=local.braking?local.brakeDuration:local.segment.total;
      double dt=std::fmin(t,total);
      double distance=local.braking?(dt>=total?local.brakeEnd:local.offset+local.brakeV*dt-.5*local.plan.profile.B*dt*dt):local.offset+positionAt(local.segment,dt);
      double v=local.braking?std::fmax(0.0,local.brakeV-local.plan.profile.B*dt):dt<=local.segment.ta?local.segment.A*dt:dt<=local.segment.ta+local.segment.tc?local.segment.v:local.segment.B*(total-dt);
      if(request&&!local.braking&&t<total){
        local.braking=true;local.brakeV=v;local.brakeDuration=v/local.plan.profile.B;
        local.brakeEnd=std::fmin((double)local.plan.distance,distance+.5*v*local.brakeDuration);
        local.offset=distance;local.elapsedBase+=dt;local.start=now;
        portENTER_CRITICAL(&mux);
        if(seq!=version||kind!=k){portEXIT_CRITICAL(&mux);return;}
        job=local;pauseRequested=false;portEXIT_CRITICAL(&mux);
        t=dt=0;total=local.brakeDuration;
      }
      distance=std::fmin((double)local.plan.distance,std::fmax(0.0,distance));
      const bool atEnd=t>=total&&(!local.braking||distance+1e-8>=local.plan.distance);
      if(atEnd)distance=local.plan.distance;
      float pr=(float)(distance/local.plan.distance);
      int32_t ns=atEnd?local.sEnd:local.s0+(int32_t)std::lround((local.plan.ab?1:-1)*distance*local.spmm);
      int32_t nz=local.z0;bool valid=true;
      if(local.plan.zoom){double f=(pr*100-local.plan.zs)/(local.plan.ze-local.plan.zs);f=std::fmin(1.0,std::fmax(0.0,f));if(f<=0)nz=local.z0;else if(f>=1)nz=local.zEnd;else valid=lensPosition(local.lens,local.plan.f1+f*(local.plan.f2-local.plan.f1),nz);}
      portENTER_CRITICAL(&mux);
      if(seq==version&&(kind==DRIVE||kind==RAPID)){
        if(!valid||std::abs(ns-s.pos)>80||std::abs(nz-z.pos)>32)halt(TRACKING);
        else{elapsed=(float)(local.elapsedBase+dt);progress=pr;speed=(float)v;s.target=ns;z.target=nz;
          if(t>=total&&s.pos==ns&&z.pos==nz&&!s.high&&!z.high){paused=local.braking&&!atEnd;if(!paused)progress=1;finish();}
        }
      }
      portEXIT_CRITICAL(&mux);
    }else if(k==HOME){
      portENTER_CRITICAL(&mux);if(seq==version&&kind==HOME)elapsed=(now-homeStart)*(TICK_US/1000000.0f);portEXIT_CRITICAL(&mux);
    }else if(k==JOG||k==ZOOM_REF){
      portENTER_CRITICAL(&mux);
      if(seq==version&&kind==k&&s.pos==s.target&&z.pos==z.target&&!s.high&&!z.high){finish();}
      portEXIT_CRITICAL(&mux);
    }
 }
static void planner(void*){for(;;){plannerOnce();vTaskDelay(pdMS_TO_TICKS(1)>0?pdMS_TO_TICKS(1):1);}}
static bool begin(){
  // External pull-down on STEP and DIR, pull-up on TMC ENN, NC input loops with pull-ups required.
  pinMode(S_EN,INPUT_PULLUP);pin(S_EN,true);pinMode(S_EN,OUTPUT);pin(S_EN,true);
  pinMode(Z_EN,INPUT_PULLUP);pin(Z_EN,true);pinMode(Z_EN,OUTPUT);pin(Z_EN,true);
  for(int p:{S_STEP,S_DIR,Z_STEP,Z_DIR}){pin(p,false);pinMode(p,OUTPUT);pin(p,false);}
  for(int p:{LIM_A,LIM_B,ESTOP})pinMode(p,INPUT_PULLUP);
  pin(S_DIR,S_INVERT);pin(Z_DIR,Z_INVERT);
  timer=timerBegin(1000000);if(!timer){fault=TIMER_FAILURE;return false;}
  timerAttachInterrupt(timer,&onTick);timerAlarm(timer,TICK_US,true,0);
  if(xTaskCreatePinnedToCore(planner,"motion-plan",8192,nullptr,4,nullptr,0)!=pdPASS){fault=TIMER_FAILURE;return false;}
  initialized=true;return true;
}
static State state(){State r;portENTER_CRITICAL(&mux);uint32_t in=inputs();r.sled=s.pos;r.lens=z.pos;r.armed=armed;r.homed=homed;r.refA=refA;r.refB=refB;r.span=span;r.homeSide=homeSide;r.zoomRef=zoomRef;r.a=input(in,LIM_A);r.b=input(in,LIM_B);r.estop=input(in,ESTOP);r.kind=kind;r.homePhase=homePhase;r.fault=fault;r.elapsed=elapsed;r.progress=progress;r.speed=speed;r.paused=paused;r.braking=(kind==DRIVE||kind==RAPID)&&(pauseRequested||job.braking);portEXIT_CRITICAL(&mux);return r;}
static bool arm(bool zoomEnable=true){bool ok=false;portENTER_CRITICAL(&mux);uint32_t in=inputs();if(initialized&&kind==IDLE&&!armed&&!input(in,ESTOP)&&!(input(in,LIM_A)&&input(in,LIM_B))){fault=OK;heartbeat=tick;plannerBeat=tick;armTick=tick;armed=true;clearReferences();zoomRef=false;s.target=s.pos;z.target=z.pos;s.next=z.next=tick+ARM_DELAY;pin(S_EN,false);pin(Z_EN,!zoomEnable);ok=true;}portEXIT_CRITICAL(&mux);return ok;}
static void keepAlive(){portENTER_CRITICAL(&mux);if(armed)heartbeat=tick;portEXIT_CRITICAL(&mux);}
static void stop(){portENTER_CRITICAL(&mux);halt(MANUAL_STOP);portEXIT_CRITICAL(&mux);}
static bool requestPause(){bool ok=false;portENTER_CRITICAL(&mux);if(armed&&(paused||kind==DRIVE||kind==RAPID)){if(!paused&&!job.braking)pauseRequested=true;ok=true;}portEXIT_CRITICAL(&mux);return ok;}
static bool resume(){
  Job j;uint32_t version;portENTER_CRITICAL(&mux);uint32_t in=inputs();
  if(!paused||!armed||!homed||kind!=IDLE||input(in,ESTOP)||input(in,LIM_A)||input(in,LIM_B)||(job.plan.zoom&&!zoomRef)){portEXIT_CRITICAL(&mux);return false;}
  j=job;version=seq;j.elapsedBase=elapsed;portEXIT_CRITICAL(&mux);
  const double rem=j.plan.distance-j.brakeEnd; const Profile &q=j.plan.profile;
  if(!makeProfile(rem,true,q.v,q.v,q.A,q.B,j.segment))return false;
  j.offset=j.brakeEnd;j.braking=false;
  bool ok=false;portENTER_CRITICAL(&mux);in=inputs();
  if(seq==version&&paused&&armed&&homed&&kind==IDLE&&!input(in,ESTOP)&&!input(in,LIM_A)&&!input(in,LIM_B)&&(!j.plan.zoom||zoomRef)){
    j.start=tick;j.seq=seq+1;job=j;kind=j.kind;paused=pauseRequested=false;speed=0;plannerBeat=heartbeat=tick;seq++;ok=true;
  }portEXIT_CRITICAL(&mux);return ok;
}
static bool cancelPaused(){bool ok=false;portENTER_CRITICAL(&mux);if(kind==IDLE){paused=pauseRequested=false;encoderGuard=false;elapsed=progress=speed=0;seq++;ok=true;}portEXIT_CRITICAL(&mux);return ok;}
static void invalidateSled(){portENTER_CRITICAL(&mux);clearReferences();portEXIT_CRITICAL(&mux);}
static void invalidateLens(){portENTER_CRITICAL(&mux);zoomRef=false;pin(Z_EN,true);portEXIT_CRITICAL(&mux);}
static bool syncLens(int32_t value){bool ok=false;portENTER_CRITICAL(&mux);if(armed&&kind==IDLE&&!paused&&!encoderGuard&&value>=-MAX_Z_JOG&&value<=MAX_Z_JOG){z.pos=z.target=value;zoomRef=true;pin(Z_EN,false);ok=true;}portEXIT_CRITICAL(&mux);return ok;}
static bool guardActive(){portENTER_CRITICAL(&mux);bool r=encoderGuard;portEXIT_CRITICAL(&mux);return r;}
static void setGuard(bool on){portENTER_CRITICAL(&mux);encoderGuard=on&&armed;encoderBeat=tick;portEXIT_CRITICAL(&mux);}
static void feedGuard(){portENTER_CRITICAL(&mux);if(encoderGuard)encoderBeat=tick;portEXIT_CRITICAL(&mux);}
static void encoderFault(bool tracking){portENTER_CRITICAL(&mux);if(armed&&encoderGuard)halt(tracking?ENCODER_TRACKING:ENCODER_FAULT);portEXIT_CRITICAL(&mux);}
static bool zeroLens(){bool ok=false;portENTER_CRITICAL(&mux);if(armed&&kind==IDLE&&!paused){z.pos=z.target=0;zoomRef=true;ok=true;}portEXIT_CRITICAL(&mux);return ok;}
static bool jog(bool sledAxis,int32_t delta,int32_t maxSled){bool ok=false;portENTER_CRITICAL(&mux);uint32_t in=inputs();bool a=input(in,LIM_A),b=input(in,LIM_B);
  if(armed&&tick-armTick>=ARM_DELAY&&kind==IDLE&&!paused&&delta&&!(a&&b)&&!input(in,ESTOP)){
    int32_t p=sledAxis?s.pos:z.pos;int64_t target=(int64_t)p+delta;
    if(sledAxis&&!(delta<0&&a)&&!(delta>0&&b)&&(!homed?(std::abs(delta)<=100&&target>=-1000000000&&target<=1000000000):(target>=0&&target<=maxSled))){
      releaseSide=a?1:b?2:0;releaseOrigin=s.pos;s.target=(int32_t)target;ok=true;
    }else if(!sledAxis&&std::abs(delta)<=100&&target>=-MAX_Z_JOG&&target<=MAX_Z_JOG){z.target=(int32_t)target;ok=true;}
    if(ok){elapsed=progress=0;job.kind=JOG;kind=JOG;plannerBeat=tick;heartbeat=tick;seq++;}
  }portEXIT_CRITICAL(&mux);return ok;}
static bool moveLens(int32_t target,int32_t minPos,int32_t maxPos,bool reference=false){bool ok=false;portENTER_CRITICAL(&mux);if(armed&&tick-armTick>=ARM_DELAY&&zoomRef&&kind==IDLE&&!paused&&!input(inputs(),ESTOP)&&z.pos>=minPos&&z.pos<=maxPos&&target>=minPos&&target<=maxPos&&target>=-MAX_Z_JOG&&target<=MAX_Z_JOG){z.target=target;s.target=s.pos;releaseSide=0;job.kind=reference?ZOOM_REF:JOG;kind=job.kind;progress=elapsed=0;plannerBeat=heartbeat=tick;seq++;ok=true;}portEXIT_CRITICAL(&mux);return ok;}
static bool home(int32_t maxTravel,int32_t releaseSteps,int32_t clearSteps,bool toB=false,int32_t nominalB=0,uint32_t interval=JOG_INTERVAL,int32_t minSpan=1,int32_t maxSpan=2000000){
  bool ok=false;portENTER_CRITICAL(&mux);uint32_t in=inputs();bool a=input(in,LIM_A),b=input(in,LIM_B);
  if(armed&&tick-armTick>=ARM_DELAY&&kind==IDLE&&!paused&&!(a&&b)&&!input(in,ESTOP)&&maxTravel>0&&maxTravel<=2000000&&releaseSteps>=4&&releaseSteps<=RELEASE_STEPS&&clearSteps>=1&&clearSteps<releaseSteps&&interval>=TICKS_PER_SEC/HOME_SEARCH_PULSE_LIMIT&&interval<=1000000&&minSpan>=1&&maxSpan>=minSpan&&(!toB||nominalB>=minSpan&&nominalB<=maxSpan)){
    homeSide=toB?2:1;homeDir=toB?1:-1;homeFinal=false;
    homeOppositeKnown=toB?refA:refB;homeAnchorB=refBPosition;homeNominal=nominalB;homeMinSpan=minSpan;homeMaxSpan=maxSpan;
    homeInterval=interval;homeFineInterval=std::max(HOME_FINE_INTERVAL,interval*4);homeBackInterval=std::max(JOG_INTERVAL,interval);
    homed=false;span=0;if(toB)refB=false;else refA=false;releaseSide=(toB?a:b)?(toB?1:2):0;releaseOrigin=s.pos;homeRelease=releaseSteps;homeClear=clearSteps;homeStart=tick;homeTimeout=(uint32_t)std::min<uint64_t>(1800ULL*TICKS_PER_SEC,(uint64_t)maxTravel*interval+(uint64_t)releaseSteps*(homeBackInterval+3ULL*homeFineInterval)+5ULL*TICKS_PER_SEC);homeAt=tick;closedCounting=false;
    seekBound=s.pos+homeDir*maxTravel;z.target=z.pos;progress=elapsed=0;job.kind=HOME;kind=HOME;plannerBeat=heartbeat=tick;seq++;
    if(toB?b:a)beginRelease();else{s.target=seekBound;homePhase=SEEK_A;}
    ok=true;
  }portEXIT_CRITICAL(&mux);return ok;
}
static const char* homePhaseText(HomePhase h,uint8_t side=1){switch(h){case SEEK_A:return side==2?"B suchen":"A suchen";case VERIFY_A:return side==2?"B prüfen":"A prüfen";case BACK_OFF:return "Endschalter freifahren";case CLEAR_A:return "Freifahrabstand";case WAIT_A:return "Richtungswechsel";case FINE_A:return "Feinreferenz";case VERIFY_FINE:return "Nullpunkt prüfen";default:return "";}}
static bool drive(const Plan&p,double spmm,int32_t maxSled,const LensProfile* lp,bool rapid=false){
  State q=state();if(!q.armed||!q.homed||q.kind!=IDLE||q.paused||(rapid&&(!q.refA||!q.refB||q.a||q.b||p.zoom||maxSled!=q.span)))return false;
  if(!std::isfinite(spmm)||spmm<=0||p.distance*spmm>1000000000.0)return false;
  const int32_t steps=(int32_t)std::lround(p.distance*spmm);int64_t end=(int64_t)q.sled+(p.ab?steps:-steps);
  if(steps<=0||end<0||end>maxSled||p.profile.v*spmm>SLED_PULSE_LIMIT+1e-6||(!p.ab&&q.a)||(p.ab&&q.b))return false;
  Job j;j.kind=rapid?RAPID:DRIVE;j.plan=p;j.segment=p.profile;j.spmm=spmm;j.s0=q.sled;j.sEnd=(int32_t)end;j.z0=q.lens;j.zEnd=q.lens;
  if(p.zoom){int32_t first,last;if(!q.zoomRef||!lp||!lensPosition(*lp,p.f1,first)||!lensPosition(*lp,p.f2,last)||q.lens!=first)return false;
    // Bound every intermediate slope using the worst-case sled velocity.
    double maxSlope=0;for(uint32_t i=1;i<lp->count;i++)maxSlope=std::fmax(maxSlope,std::abs((double)lp->points[i].steps-lp->points[i-1].steps)/(lp->points[i].mm-lp->points[i-1].mm));
    double rate=maxSlope*std::abs(p.f2-p.f1)*p.profile.v/(p.distance*((p.ze-p.zs)/100.0));
    if(rate>800||first<-MAX_Z_JOG||first>MAX_Z_JOG||last<-MAX_Z_JOG||last>MAX_Z_JOG)return false;j.lens=*lp;j.zEnd=last;
  }
  bool ok=false;portENTER_CRITICAL(&mux);uint32_t in=inputs();if(armed&&tick-armTick>=ARM_DELAY&&homed&&kind==IDLE&&!paused&&!input(in,ESTOP)&&!(input(in,LIM_A)&&input(in,LIM_B))&&s.pos==q.sled&&z.pos==q.lens&&!(p.ab?input(in,LIM_B):input(in,LIM_A))){
    j.start=tick+0;j.seq=seq+1;job=j;releaseSide=input(in,LIM_A)?1:input(in,LIM_B)?2:0;releaseOrigin=s.pos;progress=elapsed=0;kind=j.kind;plannerBeat=heartbeat=tick;seq++;ok=true;}
  portEXIT_CRITICAL(&mux);return ok;
}
static const char* faultText(Fault f){switch(f){case OK:return "";case ESTOP_OPEN:return "Not-Aus-Kreis offen";case BOTH_LIMITS:return "Beide Endschalter offen";case LIMIT_A:return "Endschalter A erreicht";case LIMIT_B:return "Endschalter B erreicht";case LINK_LOST:return "Verbindungs-Watchdog";case PLANNER_LOST:return "Motion-Watchdog";case HOME_MISSED:return "Referenzschalter nicht gefunden";case HOME_SPAN:return "Gemessene Strecke außerhalb der Grenzen";case RELEASE_FAILED:return "Endschalter hat nicht freigegeben";case TRACKING:return "Pulsfolge zu langsam / Trackingfehler";case MANUAL_STOP:return "Motoren stromlos – letzte Position gespeichert, neu referenzieren";case TIMER_FAILURE:return "Timer/Task nicht gestartet";case ENCODER_FAULT:return "AS5600 fehlt / Magnet / Winkelgrenze";case ENCODER_TRACKING:return "Zoom Ist/Soll Abweichung – Mechanik prüfen";default:return "Unbekannter Fehler";}}
}
