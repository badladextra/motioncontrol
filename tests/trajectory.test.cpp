#include "../firmware/MotionControl/trajectory.h"
#include <cassert>
#include <cmath>
#include <iostream>
int main(){
 Profile q;
 assert(makeProfile(1000,true,50,60,80,40,q));
 assert(std::fabs(q.total-20.9375)<1e-8);
 assert(std::fabs(positionAt(q,q.total)-1000)<1e-8);
 assert(positionAt(q,0)==0);
 assert(std::fabs(positionAt(q,q.ta)-q.da)<1e-8);
 assert(std::fabs(positionAt(q,q.ta+q.tc)-(q.da+q.dc))<1e-8);
 assert(makeProfile(1000,false,25,60,80,40,q));
 assert(std::fabs(q.total-25)<1e-8);
 assert(!makeProfile(1000,false,2,60,80,40,q));
 assert(!makeProfile(1000,true,61,60,80,40,q));
 assert(makeProfile(10,true,60,60,80,40,q));
 assert(q.tc<1e-8);assert(q.v<60);
 assert(positionAt(q,q.total)==10);
 std::cout << "PASS: trapezoidal and triangular trajectories, time mode, limits and endpoints\n";
}
