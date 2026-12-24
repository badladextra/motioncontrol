#pragma once
#include "Arduino.h"
enum HTTPMethod{HTTP_GET,HTTP_POST};
class WebServer {public:WebServer(int){};String arg(const char*){return "";}bool hasArg(const char*){return false;}HTTPMethod method(){return HTTP_GET;}void sendHeader(const char*,const char*){}void send(int,const char*,const String&){}void send_P(int,const char*,const char*){}template<class T>void on(const char*,HTTPMethod,T){}template<class T>void onNotFound(T){}void begin(){}void handleClient(){}};
