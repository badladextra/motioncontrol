#pragma once
#include <cmath>
#include <algorithm>
struct Profile {
  double d=0,A=0,B=0,v=0,ta=0,td=0,da=0,dd=0,dc=0,tc=0,total=0;
};
struct Plan { float distance=0,zs=0,ze=100,f1=24,f2=105,request=0; bool zoom=true,ab=true,speedMode=true; Profile profile; };
inline bool makeProfile(double d,bool speedMode,double request,double V,double A,double B,Profile &q){
  if(!std::isfinite(d)||!std::isfinite(request)||!std::isfinite(V)||!std::isfinite(A)||!std::isfinite(B)||d<=0||request<=0||V<=0||A<=0||B<=0)return false;
  double k=1/A+1/B, vm=std::fmin(V,std::sqrt(2*d/k)), tmin=d/vm+.5*vm*k, v=0;
  if(speedMode){if(request>V+1e-6)return false;v=std::fmin(request,vm);}
  else {if(request<tmin-1e-6)return false;v=2*d/(request+std::sqrt(std::fmax(0.0,request*request-2*d*k)));}
  q.d=d;q.A=A;q.B=B;q.v=v;q.ta=v/A;q.td=v/B;q.da=.5*v*q.ta;q.dd=.5*v*q.td;q.dc=std::fmax(0.0,d-q.da-q.dd);q.tc=q.dc/v;q.total=q.ta+q.tc+q.td;
  return std::isfinite(q.total)&&q.total<=3600.001;
}
inline double positionAt(const Profile&q,double t){
  t=std::fmin(q.total,std::fmax(0.0,t));
  if(t<=q.ta)return .5*q.A*t*t;
  if(t<=q.ta+q.tc)return q.da+q.v*(t-q.ta);
  double r=q.total-t;return q.d-.5*q.B*r*r;
}
