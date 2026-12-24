#include "../firmware/MotionControl/lens_library.h"
#include <cassert>
#include <iostream>
int main(){
 LensLibrary lib;initLibrary(lib,"Lumix 24-105");assert(validLibrary(lib));auto*p=activeLens(lib);assert(p);
 assert(setPoint(*p,24,0));assert(setPoint(*p,50,1000));assert(setPoint(*p,105,3000));assert(validLensMap(*p));
 assert(!setPoint(*p,50,999));assert(setPoint(*p,55,1200,true,50));assert(pointIndex(*p,50)<0&&pointIndex(*p,55)>=0);
 int32_t steps=0;assert(lensPosition(*p,39.5f,steps)&&steps==600);assert(!lensPosition(*p,120,steps));
 assert(addLens(lib,"Copy",p));auto*q=activeLens(lib);assert(q&&q->id!=p->id);assert(setLensName(*q,"Other"));assert(removePoint(*q,55));assert(p->count==3&&q->count==2);
 assert(addLens(lib,"New"));assert(activeLens(lib)->count==0);assert(validLibrary(lib));assert(removeLens(lib,lib.activeId));assert(lib.activeId==p->id);
 LensLibrary snapshot;std::memcpy(&snapshot,&lib,sizeof(lib));assert(validLibrary(snapshot));assert(snapshot.profiles[0].count==3);
 for(unsigned i=lib.count;i<MAX_LENSES;i++)assert(addLens(lib,"Lens"));
 assert(!addLens(lib,"Too many"));assert(validLibrary(lib));
 std::cout<<"PASS: create, select, rename, independent copy, edit, duplicate rejection, range, persistence structure, capacity\n";
}
