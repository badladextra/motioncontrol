#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>

constexpr uint32_t LENS_MAGIC=0x4C4E5334, MAX_LENSES=12, MAX_POINTS=32;
struct LensPoint {float mm; int32_t steps;};
struct LensProfile {uint32_t id; char name[65]; uint32_t count; LensPoint points[MAX_POINTS];};
struct LensLibrary {uint32_t magic, count, activeId, nextId, revision; LensProfile profiles[MAX_LENSES];};

inline int lensIndex(const LensLibrary& l,uint32_t id){for(uint32_t i=0;i<l.count&&i<MAX_LENSES;i++)if(l.profiles[i].id==id)return i;return -1;}
inline LensProfile* findLens(LensLibrary& l,uint32_t id){int i=lensIndex(l,id);return i<0?nullptr:&l.profiles[i];}
inline const LensProfile* findLens(const LensLibrary& l,uint32_t id){int i=lensIndex(l,id);return i<0?nullptr:&l.profiles[i];}
inline LensProfile* activeLens(LensLibrary& l){return findLens(l,l.activeId);}
inline bool validPoint(float mm,int32_t steps){return std::isfinite(mm)&&mm>=1&&mm<=2000&&steps>=-10000000&&steps<=10000000;}
inline bool setLensName(LensProfile& p,const char* name){if(!name)return false;size_t n=std::strlen(name);if(!n||n>64)return false;std::memset(p.name,0,sizeof(p.name));std::memcpy(p.name,name,n);return true;}
inline void initLibrary(LensLibrary& l,const char* name){std::memset(&l,0,sizeof(l));l.magic=LENS_MAGIC;l.count=1;l.activeId=1;l.nextId=2;l.profiles[0].id=1;setLensName(l.profiles[0],name);}
inline bool validLibrary(const LensLibrary& l){
 if(l.magic!=LENS_MAGIC||!l.count||l.count>MAX_LENSES||l.nextId==0||!findLens(l,l.activeId))return false;
 for(uint32_t i=0;i<l.count;i++){
  const auto&p=l.profiles[i];
  if(!p.id||p.id>=l.nextId||!p.name[0]||!std::memchr(p.name,0,sizeof(p.name))||p.count>MAX_POINTS)return false;
  for(uint32_t j=0;j<i;j++)if(l.profiles[j].id==p.id)return false;
  for(uint32_t j=0;j<p.count;j++)if(!validPoint(p.points[j].mm,p.points[j].steps)||(j&&p.points[j].mm<=p.points[j-1].mm))return false;
 }
 return true;
}
inline bool addLens(LensLibrary& l,const char* name,const LensProfile* copy=nullptr){
 if(l.count>=MAX_LENSES||l.nextId==UINT32_MAX)return false;
 LensProfile p={};if(copy)p=*copy;if(!setLensName(p,name))return false;
 p.id=l.nextId++;l.profiles[l.count++]=p;l.activeId=p.id;return true;
}
inline bool removeLens(LensLibrary& l,uint32_t id){
 int i=lensIndex(l,id);if(i<0||l.count<=1)return false;
 for(uint32_t j=i;j+1<l.count;j++)l.profiles[j]=l.profiles[j+1];
 l.count--;std::memset(&l.profiles[l.count],0,sizeof(LensProfile));
 if(l.activeId==id)l.activeId=l.profiles[0].id;return true;
}
inline int pointIndex(const LensProfile&p,float mm){for(uint32_t i=0;i<p.count;i++)if(std::fabs(p.points[i].mm-mm)<.0005f)return i;return -1;}
inline bool removePoint(LensProfile&p,float mm){int i=pointIndex(p,mm);if(i<0)return false;for(uint32_t j=i;j+1<p.count;j++)p.points[j]=p.points[j+1];p.count--;p.points[p.count]={};return true;}
inline bool setPoint(LensProfile&p,float mm,int32_t steps,bool editing=false,float oldMm=0){
 if(!validPoint(mm,steps))return false;
 int old=editing?pointIndex(p,oldMm):-1;int match=pointIndex(p,mm);
 if((editing&&old<0)||(match>=0&&match!=old)||(!editing&&p.count>=MAX_POINTS))return false;
 if(editing)removePoint(p,oldMm);
 uint32_t i=0;while(i<p.count&&p.points[i].mm<mm)i++;
 for(uint32_t j=p.count;j>i;j--)p.points[j]=p.points[j-1];
 p.points[i]={mm,steps};p.count++;return true;
}
inline bool validLensMap(const LensProfile&p){
 if(p.count<2)return false;int sign=p.points[1].steps>p.points[0].steps?1:-1;
 for(uint32_t i=1;i<p.count;i++)if(p.points[i].mm<=p.points[i-1].mm||sign*(p.points[i].steps-p.points[i-1].steps)<=0)return false;
 return true;
}
inline bool lensPosition(const LensProfile&p,float f,int32_t& result){
 if(!validLensMap(p)||f<p.points[0].mm||f>p.points[p.count-1].mm)return false;
 for(uint32_t i=1;i<p.count;i++)if(f<=p.points[i].mm){
  float t=(f-p.points[i-1].mm)/(p.points[i].mm-p.points[i-1].mm);
  result=(int32_t)std::lround(p.points[i-1].steps+t*(p.points[i].steps-p.points[i-1].steps));return true;
 }
 return false;
}
