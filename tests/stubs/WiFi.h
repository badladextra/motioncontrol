#pragma once
#include "Arduino.h"
#define WIFI_AP_STA 3
#define WL_CONNECTED 3
struct IP{String toString(){return "192.168.4.1";}};
struct WiFiFake{void mode(int){}bool softAP(const char*,const char*){return true;}IP softAPIP(){return {};}IP localIP(){return {};}int status(){return WL_CONNECTED;}void setAutoReconnect(bool){}void begin(const char*,const char*){}void disconnect(bool,bool){}};inline WiFiFake WiFi;
