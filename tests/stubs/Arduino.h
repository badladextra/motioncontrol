#pragma once
#include <cstdint>
#include <initializer_list>
#define IRAM_ATTR
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define pdPASS 1
#define pdMS_TO_TICKS(t) (t)
using portMUX_TYPE=int;
#define portMUX_INITIALIZER_UNLOCKED 0
inline void portENTER_CRITICAL(portMUX_TYPE*){}
inline void portEXIT_CRITICAL(portMUX_TYPE*){}
inline void portENTER_CRITICAL_ISR(portMUX_TYPE*){}
inline void portEXIT_CRITICAL_ISR(portMUX_TYPE*){}
struct hw_timer_t{};
inline hw_timer_t* timerBegin(unsigned){static hw_timer_t t;return &t;}
inline void timerAttachInterrupt(hw_timer_t*,void(*)()){}
inline void timerAlarm(hw_timer_t*,uint64_t,bool,uint64_t){}
inline int xTaskCreatePinnedToCore(void(*)(void*),const char*,unsigned,void*,int,void*,int){return pdPASS;}
inline void vTaskDelay(unsigned){}
inline uint32_t mockInputs=0,mockOutputs=0;
inline void digitalWrite(int p,int v){if(v)mockOutputs|=1u<<p;else mockOutputs&=~(1u<<p);}
inline void pinMode(int,int){}
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <type_traits>
#define PROGMEM
class String {
 std::string v;
 public:
 String()=default;String(const char*s):v(s?s:""){} String(std::string s):v(s){} String(char c):v(1,c){};
 template<class T,typename std::enable_if<std::is_arithmetic<T>::value,int>::type=0> String(T n):v(std::to_string(n)){}
 String(float n,unsigned d){char b[100];std::snprintf(b,sizeof(b),"%.*f",(int)d,n);v=b;}
 String(double n,unsigned d){char b[100];std::snprintf(b,sizeof(b),"%.*f",(int)d,n);v=b;}
 unsigned length()const{return v.size();}const char*c_str()const{return v.c_str();}char operator[](unsigned i)const{return v[i];}
 bool startsWith(const char*s)const{return v.rfind(s,0)==0;}int indexOf(char c,unsigned x=0)const{auto p=v.find(c,x);return p==std::string::npos?-1:(int)p;}
 String substring(unsigned a,unsigned b=~0u)const{return a<v.size()?String(v.substr(a,b-a)):String();}
 float toFloat()const{return std::strtof(v.c_str(),nullptr);}void trim(){auto a=v.find_first_not_of(" \r\n\t");if(a==std::string::npos){v.clear();return;}v=v.substr(a,v.find_last_not_of(" \r\n\t")-a+1);}
 String& operator+=(const String&s){v+=s.v;return *this;}bool operator==(const String&s)const{return v==s.v;}bool operator!=(const String&s)const{return v!=s.v;}
 friend String operator+(const String&a,const String&b){return String(a.v+b.v);}
};
inline uint32_t millis(){return 0;}inline void delay(unsigned){}
struct SerialFake{void begin(int){}int available(){return 0;}int read(){return 0;}template<class T>void print(T){}template<class T>void println(T){}};inline SerialFake Serial;
template<class T> T constrain(T v,T a,T b){return v<a?a:v>b?b:v;}
