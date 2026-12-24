#pragma once
#include <Arduino.h>
#include "motion_hw.h"
#include <stdio.h>
#include <cmath>
#include <string.h>

// The controller runs without a display library as well. Install Adafruit
// GC9A01A, Adafruit GFX and Adafruit BusIO in ArduinoDroid to enable the screen.
#ifndef MOTION_DISPLAY
 #define MOTION_DISPLAY 1
#endif
#if MOTION_DISPLAY && __has_include(<Adafruit_GC9A01A.h>) && __has_include(<Adafruit_GFX.h>) && __has_include(<SPI.h>)
 #include <SPI.h>
 #include <Adafruit_GFX.h>
 #include <Adafruit_GC9A01A.h>
 #define MOTION_DISPLAY_AVAILABLE 1
#else
 #define MOTION_DISPLAY_AVAILABLE 0
#endif

namespace MotionScreen {
constexpr int SCK_PIN=14,MOSI_PIN=15,DC_PIN=16,CS_PIN=17,RST_PIN=18;
struct Labels {
  char zoom[24],sled[24],connection[24],state[24];
  uint16_t color;
};
inline Labels labels(const MotionHW::State& q,bool enabled,bool sensor,bool mapped,float focal,float sledMm,char transport){
  Labels l{};
  if((!enabled||sensor)&&mapped&&std::isfinite(focal))snprintf(l.zoom,sizeof(l.zoom),enabled?"%.1f mm":"~%.1f mm",(double)focal);
  else snprintf(l.zoom,sizeof(l.zoom),"--.- mm");
  if(q.homed&&std::isfinite(sledMm))snprintf(l.sled,sizeof(l.sled),"S %.1f mm",(double)sledMm);
  else snprintf(l.sled,sizeof(l.sled),"S --.- mm");
  snprintf(l.connection,sizeof(l.connection),"%s",transport=='U'?"USB":transport=='W'?"WLAN":enabled?"MOTION CONTROL":"SCHRITTMODUS");
  l.color=0xFFFF;
  const char* status="GESPERRT";
  if(q.estop){status="NOT-AUS";l.color=0xF800;}
  else if(q.fault!=MotionHW::OK&&q.fault!=MotionHW::MANUAL_STOP){
    status=q.fault==MotionHW::ENCODER_FAULT?"AS5600 FEHLER":q.fault==MotionHW::ENCODER_TRACKING?"ZOOM ABWEICHUNG":"FEHLER / STOP";
    l.color=0xF800;
  }else if(q.paused){status="PAUSE";l.color=0xFFE0;}
  else if(q.braking){status="BREMSEN";l.color=0xFFE0;}
  else if(q.kind==MotionHW::HOME){status=q.homeSide==2?"REFERENZ B":"REFERENZ A";l.color=0xFFE0;}
  else if(q.kind==MotionHW::ZOOM_REF){status="ZOOM REFERENZ";l.color=0xFFE0;}
  else if(q.kind==MotionHW::RAPID){status="EILGANG";l.color=0x07FF;}
  else if(q.kind!=MotionHW::IDLE){status="FAHRT";l.color=0x07E0;}
  else if(enabled&&!sensor){status="AS5600 FEHLT";l.color=0xFFE0;}
  else if(enabled&&!mapped){status="ZOOM EINLERNEN";l.color=0xFFE0;}
  else if(q.armed){status="FREIGEGEBEN";l.color=0x07E0;}
  snprintf(l.state,sizeof(l.state),"%s",status);
  return l;
}
#if MOTION_DISPLAY_AVAILABLE
// GFX canvas for short, bounded SPI transfers; no full-screen redraw in loop.
static Adafruit_GC9A01A lcd(&SPI,DC_PIN,CS_PIN,RST_PIN);
static GFXcanvas16 line(180,30);
static bool ready=false;
static uint32_t last=0;
static Labels previous{};
static bool first=true;
inline void drawLine(int y,const char* s,uint8_t size,uint16_t color){
  line.fillScreen(0);
  line.setTextWrap(false);
  line.setTextColor(color);
  line.setTextSize(size);
  const int w=(int)strlen(s)*6*size;
  line.setCursor(w>=180?0:(180-w)/2,(30-8*size)/2);
  line.print(s);
  lcd.drawRGBBitmap(30,y,line.getBuffer(),180,30);
}
inline void begin(){
  if(!line.getBuffer())return;
  SPI.begin(SCK_PIN,-1,MOSI_PIN,CS_PIN);
  lcd.begin(16000000); // Conservative SPI clock; short wires.
  lcd.setRotation(0);
  lcd.fillScreen(0);
  lcd.drawCircle(119,119,115,0x4208);
  ready=true;
}
inline void update(const MotionHW::State& q,bool enabled,bool sensor,bool mapped,float focal,float sledMm,char transport){
  if(!ready)return;
  const uint32_t now=millis();if(!first&&(uint32_t)(now-last)<200)return;last=now;
  Labels current=labels(q,enabled,sensor,mapped,focal,sledMm,transport);
  if(first||strcmp(current.connection,previous.connection))drawLine(42,current.connection,2,0xBDF7);
  if(first||strcmp(current.zoom,previous.zoom))drawLine(78,current.zoom,3,0xFFFF);
  if(first||strcmp(current.sled,previous.sled))drawLine(119,current.sled,2,0xFFFF);
  if(first||strcmp(current.state,previous.state)||current.color!=previous.color)drawLine(158,current.state,2,current.color);
  previous=current;first=false;
}
#else
inline void begin(){}
inline void update(const MotionHW::State&,bool,bool,bool,float,float,char){}
#endif
}
