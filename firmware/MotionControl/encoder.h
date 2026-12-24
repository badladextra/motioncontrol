#pragma once
#include "lens_library.h"
#include <algorithm>
// Profiles store raw 12-bit AS5600 samples in LensPoint.steps (NVS key lenslib7).
// The motor coordinate is derived only after a signed pulses/encoder-turn ratio is set.
namespace EncoderMap {
constexpr int N=4096, MAX_SPAN=3800, EDGE=4;
inline int wrap(int x){int a=x%N;return a<0?a+N:a;}
inline int delta(int a,int b){return wrap(a-b+N/2)-N/2;}
inline bool magnetOK(uint8_t s){return (s&0x38)==0x20;}
inline bool unwrap(const LensProfile&p,LensProfile&u){
 if(p.count<3||p.count>MAX_POINTS)return false;
 u=p;u.points[0].steps=0;int dir=0;
 for(uint32_t i=0;i<p.count;i++){
  if(p.points[i].steps<0||p.points[i].steps>=N||!validPoint(p.points[i].mm,p.points[i].steps))return false;
  if(!i)continue;
  if(p.points[i].mm<=p.points[i-1].mm)return false;
  int d=delta(p.points[i].steps,p.points[i-1].steps);
  if(std::abs(d)<2||std::abs(d)==N/2)return false;
  if(!dir)dir=d>0?1:-1;
  if(d*dir<=0)return false;
  u.points[i].steps=u.points[i-1].steps+d;
  if(std::abs(u.points[i].steps)>MAX_SPAN)return false;
 }
 return std::abs(u.points[u.count-1].steps)>=16;
}
inline bool coordinate(const LensProfile&p,const LensProfile&u,int raw,int&offset){
 if(raw<0||raw>=N||u.count<3)return false;
 int end=u.points[u.count-1].steps,dir=end>0?1:-1;
 int a=wrap((raw-p.points[0].steps)*dir);
 if(a>=N-EDGE)a-=N;
 if(a<-EDGE||a>std::abs(end)+EDGE)return false;
 offset=a*dir;return true;
}
inline bool focal(const LensProfile&u,int pos,float&mm){
 if(u.count<3)return false;
 int end=u.points[u.count-1].steps,dir=end>0?1:-1;
 pos=dir*std::max(0,std::min(std::abs(end),pos*dir));
 for(uint32_t i=1;i<u.count;i++){
  auto a=u.points[i-1],b=u.points[i];
  if(pos*dir<=b.steps*dir){mm=a.mm+(b.mm-a.mm)*(float)(pos-a.steps)/(b.steps-a.steps);return true;}
 }return false;
}
inline bool scaleOK(float ratio){return std::isfinite(ratio)&&std::fabs(ratio)>=1024&&std::fabs(ratio)<=100000;}
inline int32_t motor(int offset,float ratio){return (int32_t)std::lround((double)offset*ratio/N);}
inline bool motorMap(const LensProfile&u,float ratio,LensProfile&m){
 if(!scaleOK(ratio)||u.count<3)return false;
 m=u;for(uint32_t i=0;i<m.count;i++){m.points[i].steps=motor(u.points[i].steps,ratio);if(std::abs(m.points[i].steps)>20000)return false;}
 return validLensMap(m);
}
inline float trackingError(int offset,int32_t motorPosition,float ratio){
 return std::fabs(offset-(double)motorPosition*N/ratio);
}
}
