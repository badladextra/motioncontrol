#pragma once
#include "Arduino.h"
class Preferences{public:void begin(const char*,bool){}float getFloat(const char*,float d){return d;}int getInt(const char*,int d){return d;}String getString(const char*,const char*d){return d;}size_t getBytesLength(const char*){return 0;}size_t getBytes(const char*,void*,size_t){return 0;}size_t putBytes(const char*,const void*,size_t n){return n;}size_t putInt(const char*,int){return sizeof(int32_t);}size_t putFloat(const char*,float){return sizeof(float);}void putString(const char*,const String&){}void remove(const char*){}};
