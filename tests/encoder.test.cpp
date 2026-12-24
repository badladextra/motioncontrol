#include <cassert>
#include <cstdio>
#include "../firmware/MotionControl/encoder.h"
using namespace EncoderMap;
int main(){
 LensProfile p={},u={},m={};int offset;float f;
 assert(!magnetOK(0)&&magnetOK(0x20)&&!magnetOK(0x30)&&!magnetOK(0x28));
 assert(setPoint(p,24,3800)&&setPoint(p,50,100)&&setPoint(p,105,1100));
 assert(unwrap(p,u)&&u.points[1].steps==396&&u.points[2].steps==1396);
 assert(coordinate(p,u,100,offset)&&offset==396);
 assert(coordinate(p,u,600,offset)&&offset==896&&focal(u,offset,f)&&std::fabs(f-77.5)<.001);
 assert(!coordinate(p,u,2000,offset));
 assert(coordinate(p,u,3798,offset)&&offset==-2&&focal(u,offset,f)&&f==24);
 assert(motorMap(u,6400,m)&&m.points[0].steps==0&&m.points[1].steps==619&&m.points[2].steps==2181);
 assert(motorMap(u,-6400,m)&&m.points[2].steps==-2181);
 assert(!motorMap(u,0,m)&&!motorMap(u,100000,m));
 assert(trackingError(396,619,6400)<1);
 LensProfile reverse={};assert(setPoint(reverse,24,100)&&setPoint(reverse,50,3800)&&setPoint(reverse,105,2800));assert(unwrap(reverse,u)&&u.points[2].steps==-1396);assert(coordinate(reverse,u,3300,offset)&&offset==-896&&focal(u,offset,f)&&std::fabs(f-77.5)<.001);
 reverse.points[2].steps=3900;assert(!unwrap(reverse,u));
 LensProfile tooFar={};assert(setPoint(tooFar,24,0)&&setPoint(tooFar,50,1500)&&setPoint(tooFar,70,3000)&&setPoint(tooFar,105,3900));assert(!unwrap(tooFar,u));
 LensProfile half={};assert(setPoint(half,24,0)&&setPoint(half,50,2048)&&setPoint(half,105,3000));assert(!unwrap(half,u));
 puts("PASS: AS5600 status, wrap in both directions, absolute focal interpolation, signed ratio, bounds, invalid calibration and tracking");
}
