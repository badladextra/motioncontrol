#pragma once
#include "Arduino.h"
class WireFake {public:
 bool fail=false;uint8_t status=0x20;uint16_t raw=0;uint8_t reg=0;int left=0,i=0;
 bool begin(int,int,uint32_t){return true;}void setTimeOut(uint16_t){}
 void beginTransmission(uint8_t){}size_t write(uint8_t x){reg=x;return 1;}
 uint8_t endTransmission(bool=true){return fail?4:0;}
 size_t requestFrom(uint8_t,size_t n){left=fail?0:n;i=0;return left;}
 int available(){return left;}
 int read(){if(!left)return -1;left--;return reg==0x0B?(i++==0?status:i==2?(raw>>8)&15:raw&255):0;}
};
inline WireFake Wire;
