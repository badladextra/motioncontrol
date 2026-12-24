#include <cassert>
#include <cstdio>
#include "../firmware/MotionControl/MotionControl.ino"
int main(){
  using namespace MotionHW;
  initLibrary(lenses,"Test");auto*p=activeLens(lenses);
  assert(setPoint(*p,24,3800)&&setPoint(*p,50,100)&&setPoint(*p,105,1100));
  encoderEnabled=true;pulseScale=6400;encoderBus=true;Wire.raw=100;sampleEncoder(true);
  assert(encoderOK&&encoderReady&&encoderMapped&&focalActual==50);
  assert(MotionHW::begin()&&MotionHW::arm(false));assert(mockOutputs&(1u<<Z_EN));
  assert(syncZoom());assert(state().zoomRef&&state().lens==619);
  assert(!(mockOutputs&(1u<<Z_EN)));
  Wire.raw=600;setGuard(true);sampleEncoder(true);assert(!state().armed&&state().fault==ENCODER_TRACKING);
  assert(MotionHW::arm(false));Wire.raw=600;assert(syncZoom());assert(state().lens==1400);
  setGuard(true);Wire.fail=true;sampleEncoder(true);assert(!state().armed&&state().fault==ENCODER_FAULT);
  Wire.fail=false;assert(MotionHW::arm(false));Wire.raw=100;assert(syncZoom());setGuard(true);
  for(unsigned i=0;i<ENCODER_TIMEOUT+2;i++){if(i%100==0)keepAlive();onTick();}
  assert(!state().armed&&state().fault==ENCODER_FAULT);
  Wire.status=0x10;sampleEncoder(true);assert(!encoderOK&&!encoderReady);
  // Sensor missing does not prevent independent carriage arm.
  assert(MotionHW::arm(false));assert(!syncZoom());assert(state().armed&&!state().zoomRef);
  assert(mockOutputs&(1u<<Z_EN));
  // Manual mode: missing magnet does not affect a manually referenced zoom.
  MotionHW::stop();encoderEnabled=false;Wire.fail=true;sampleEncoder(true);
  assert(!encoderOK&&!encoderReady&&!guardActive());
  initLibrary(lenses,"Schritt");p=activeLens(lenses);
  assert(setPoint(*p,24,0)&&setPoint(*p,105,1000));
  assert(MotionHW::arm(false)&&MotionHW::syncLens(0));
  float est=0;assert(estimatedFocal(est)&&est==24);
  for(unsigned i=0;i<ARM_DELAY+1;i++)onTick();
  assert(MotionHW::jog(false,1,0));sampleEncoder(true);
  assert(state().armed&&state().fault==OK&&!guardActive());
  assert(!strcmp(lensKey(),"lenslib4"));encoderEnabled=true;assert(!strcmp(lensKey(),"lenslib7"));
  puts("PASS: optional AS5600, manual reference and step mode without sensor, distinct NVS keys");
  puts("PASS: real firmware integration (mock I2C): absolute sync, wrong position, cable loss, stale sample watchdog, magnet invalid, sled-only arm");
}
