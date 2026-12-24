/*
 * Motion Control v0.10 – ESP32-S3 with guarded motor outputs.
 * TARGET: Arduino-ESP32 (ESP32-S3 Dev Module).
 * STEP/DIR for DM542T and TMC2209; bench commissioning required.
 * Physical independent emergency-stop circuit is mandatory.
 */
#include <Arduino.h>
#include <esp32-hal-rgb-led.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Wire.h>
#include <math.h>
#include "ui.h"
#include "trajectory.h"
#include "lens_library.h"
#include "motion_hw.h"
#include "encoder.h"
#include "display_gc9a01.h"

// Explicit declaration for ArduinoDroid sketch preprocessing.
void registerApi(const char* path,HTTPMethod method,void (*handler)());
bool readPlan(Plan &p);


// Onboard RGB LED: generic ESP32-S3 board usually GPIO48.
// Set this to 38 if using an ESP32-S3-DevKitC-1 v1.1 with the LED there.
// Do not use this GPIO for motor signals.
#ifndef MOTION_RGB_PIN
 #ifdef PIN_RGB_LED
  #define MOTION_RGB_PIN PIN_RGB_LED
 #else
  #define MOTION_RGB_PIN 48
 #endif
#endif

WebServer server(80);
Preferences prefs;
const char* SSID="Hanny-Motion";
const char* PASSWORD="MotionSetup26";
String routerSsid,routerPassword;
LensLibrary lenses, lensBackup;
float pulseScale=0; // signed motor pulses per encoder revolution, explicitly commissioned
bool encoderEnabled=false; // off by default, legacy motor-step mode
bool encoderBus=false, encoderOK=false, encoderMapped=false, encoderReady=false;
int encoderRaw=-1, encoderOffset=0;
float focalActual=0;
uint32_t encoderAt=0;
LensProfile encoderUnwrapped, motorCurve;

float lengthMm=1000, calMm=40, calSteps=3200, maxSpeed=200, accel=80, decel=80, pitch=2, teeth=20, fullSteps=200, microsteps=16, gear=1;
float homeSpeed=2.5,rapidSpeed=100;
uint32_t sledRevision=0;int32_t appliedSpan=0;
long sledSteps=0, lensSteps=0;
bool running=false;
unsigned long started=0;
float progress=0, elapsed=0;
bool hasPlan=false;
Plan plan;
float startMm=0;
String controlOwner;
MotionHW::State hardware;
struct StopSnapshot{int32_t sled,lens;float mmPerPulse;};
StopSnapshot lastStop{};bool lastStopSaved=false;
bool controlMatches();
bool requireOwner();
void updateMotion();
void sampleEncoder(bool force=false);
bool syncZoom(bool start=false,float f=0);



// Dedicated non-blocking LED feedback. GET/status polls never trigger a flash.
uint8_t ledEvent=0; // 0 ready, 1 accepted command, 2 rejected command
unsigned long ledEventAt=0;
uint32_t lastLedColor=0xffffffffu;
void ledColor(uint8_t r,uint8_t g,uint8_t b){
  const uint32_t color=((uint32_t)r<<16)|((uint32_t)g<<8)|b;
  if(color==lastLedColor)return;
  rgbLedWrite(MOTION_RGB_PIN,r,g,b);
  lastLedColor=color;
}
void updateLed(){
  const auto status=MotionHW::state();if(status.estop){ledEvent=0;ledColor(65,0,0);return;}
  const unsigned long t=millis()-ledEventAt;
  if(ledEvent==1&&t<420){
    if(t<140||(t>=220&&t<360))ledColor(0,65,0);
    else ledColor(0,0,0);
    return;
  }
  if(ledEvent==2&&t<500){ledColor(70,0,0);return;}
  ledEvent=0;
  const auto q=MotionHW::state();if(q.fault!=MotionHW::OK&&q.fault!=MotionHW::MANUAL_STOP)ledColor(35,0,0);else if(q.paused||q.braking)ledColor(35,16,0);else if(q.armed)ledColor(0,18,0);else ledColor(0,0,10);
}
void flashLed(bool accepted){
  ledEvent=accepted?1:2;
  ledEventAt=millis();
  updateLed();
}

String jstr(const String &s) {
  String out="\"";
  for(unsigned i=0;i<s.length();i++) {
    unsigned char c=s[i];
    if(c=='"'||c=='\\') { out+='\\'; out+=(char)c; }
    else if(c>=32) out+=(char)c;
  }
  out+='"'; return out;
}
// The same API is available via HTTP and USB-UART. Serial frames:
 // @id<TAB>GET|POST<TAB>/api/path<TAB>URL-encoded-form<LF>
 // @id<TAB>status-code<TAB>body<LF>
struct SerialArg {String key,value;};
SerialArg usbArgs[24];int usbArgCount=0;bool usbMode=false,usbPost=false;String usbRequestId,usbLine;bool usbOverflow=false;
struct Route {const char* path; HTTPMethod method; void (*handler)();};
Route routes[40];int routeCount=0;
String requestArg(const char* key){if(!usbMode)return server.arg(key);for(int i=0;i<usbArgCount;i++)if(usbArgs[i].key==key)return usbArgs[i].value;return "";}
bool requestHasArg(const char* key){if(!usbMode)return server.hasArg(key);for(int i=0;i<usbArgCount;i++)if(usbArgs[i].key==key)return true;return false;}
String controlKey(){String token=requestArg("client");if(token.length()<8||token.length()>64)return "";return String(usbMode?"U:":"W:")+token;}
bool controlMatches(){String k=controlKey();return k.length()&&k==controlOwner;}
void usbReply(int code,const String& data){Serial.print("@");Serial.print(usbRequestId);Serial.print("\t");Serial.print(code);Serial.print("\t");Serial.println(data);}
bool quietReply=false;
void sendJson(const String &data){if(!quietReply&&(usbMode?usbPost:server.method()==HTTP_POST))flashLed(true);if(usbMode){usbReply(200,data);return;}server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",data);}
void error(int code,const char* message){if(usbMode?usbPost:server.method()==HTTP_POST)flashLed(false);if(usbMode){usbReply(code,String(message));return;}server.send(code,"text/plain; charset=utf-8",message);}
bool requireOwner(){if(!MotionHW::state().armed||!controlMatches()){error(409,"Motoren nicht freigegeben oder anderer Steuerclient");return false;}return true;}
void registerApi(const char* path,HTTPMethod method,void (*handler)()){
  if(routeCount<40)routes[routeCount++]={path,method,handler};server.on(path,method,handler);
}
int hexDigit(char c){if(c>='0'&&c<='9')return c-'0';if(c>='A'&&c<='F')return c-'A'+10;if(c>='a'&&c<='f')return c-'a'+10;return -1;}
String decodeForm(const String& s){String out;for(unsigned i=0;i<s.length();i++){char c=s[i];if(c=='+')out+=' ';else if(c=='%'&&i+2<s.length()){int a=hexDigit(s[i+1]),b=hexDigit(s[i+2]);if(a>=0&&b>=0){char x=(char)(a*16+b);if(x)out+=x;i+=2;}else out+=c;}else out+=c;}return out;}
void dispatchUsb(const String& line){
  if(!line.startsWith("@"))return;int a=line.indexOf('\t'),b=line.indexOf('\t',a+1),c=line.indexOf('\t',b+1);
  if(a<2||b<=a||c<=b)return;
  String id=line.substring(1,a);if(id.length()>12)return;for(unsigned i=0;i<id.length();i++)if(id[i]<'0'||id[i]>'9')return;
  usbRequestId=id;usbMode=true;usbArgCount=0;
  String method=line.substring(a+1,b),path=line.substring(b+1,c),body=line.substring(c+1);
  usbPost=(method=="POST");
  int pos=0;while(pos<(int)body.length()&&usbArgCount<24){int e=body.indexOf('&',pos);if(e<0)e=body.length();String pair=body.substring(pos,e);int k=pair.indexOf('=');if(k>0)usbArgs[usbArgCount++]={decodeForm(pair.substring(0,k)),decodeForm(pair.substring(k+1))};pos=e+1;}
  bool handled=false;
  for(int i=0;i<routeCount;i++)if(path==routes[i].path&&((method=="GET"&&routes[i].method==HTTP_GET)||(method=="POST"&&routes[i].method==HTTP_POST))){routes[i].handler();handled=true;break;}
  if(!handled)error(404,"Unbekannte USB-Anfrage");
  usbMode=false;usbPost=false;usbArgCount=0;
}
void pollUsb(){
  int count=0;while(Serial.available()&&count++<256){char c=(char)Serial.read();if(c=='\n'){if(!usbOverflow)dispatchUsb(usbLine);usbLine="";usbOverflow=false;}else if(c!='\r'&&!usbOverflow){if(usbLine.length()<2048)usbLine+=c;else{usbOverflow=true;usbLine="";}}}
}
// Validate the full decimal string before conversion using Arduino String.
bool numberArg(const char* key,float &v){
  if(!requestHasArg(key))return false;
  String s=requestArg(key);
  const unsigned n=s.length();
  if(n==0||n>64)return false;
  unsigned i=0;
  if(s[0]=='+'||s[0]=='-')i++;
  unsigned digits=0;
  while(i<n&&s[i]>='0'&&s[i]<='9'){i++;digits++;}
  if(i<n&&s[i]=='.'){
    i++;
    while(i<n&&s[i]>='0'&&s[i]<='9'){i++;digits++;}
  }
  if(!digits)return false;
  if(i<n&&(s[i]=='e'||s[i]=='E')){
    i++;
    if(i<n&&(s[i]=='+'||s[i]=='-'))i++;
    const unsigned exponentStart=i;
    while(i<n&&s[i]>='0'&&s[i]<='9')i++;
    if(i==exponentStart)return false;
  }
  if(i!=n)return false;
  const float parsed=s.toFloat();
  if(!isfinite(parsed))return false;
  v=parsed;
  return true;
}
bool inRange(float a,float lo,float hi){return isfinite(a)&&a>=lo&&a<=hi;}
String lensJson(const LensProfile&p){
  String s="{\"id\":"+jstr(String(p.id))+",\"name\":"+jstr(String(p.name))+",\"points\":[";
  for(uint32_t i=0;i<p.count;i++){if(i)s+=",";s+="{\"mm\":"+String(p.points[i].mm,3)+",\"steps\":"+String((long)p.points[i].steps)+"}";}
  return s+"]}";
}
String configJson(){
  String s=String("{\"sledPulseLimit\":")+String(MotionHW::SLED_PULSE_LIMIT)+",\"sledRevision\":"+String(sledRevision)+",\"encoder\":"+(encoderEnabled?"true":"false")+",\"encoderSupported\":true,\"pulseScale\":"+String(pulseScale,4)+",\"sled\":{\"length\":"+String(lengthMm,6)+",\"calMm\":"+String(calMm,3)+",\"calSteps\":"+String(calSteps,3)+",\"maxSpeed\":"+String(maxSpeed,3)+",\"homeSpeed\":"+String(homeSpeed,3)+",\"rapidSpeed\":"+String(rapidSpeed,3)+",\"accel\":"+String(accel,3)+",\"decel\":"+String(decel,3)+",\"pitch\":"+String(pitch,3)+",\"teeth\":"+String(teeth,0)+",\"fullSteps\":"+String(fullSteps,0)+",\"microsteps\":"+String(microsteps,0)+",\"gear\":"+String(gear,4)+"},\"activeLensId\":"+jstr(String(lenses.activeId))+",\"lensRevision\":"+String(lenses.revision)+",\"lenses\":[";
  for(uint32_t i=0;i<lenses.count;i++){if(i)s+=",";s+=lensJson(lenses.profiles[i]);}
  return s+"]}";
}
String profileJson(const Profile&q){
  return String("{\"d\":")+String(q.d,5)+",\"A\":"+String(q.A,5)+",\"B\":"+String(q.B,5)+",\"v\":"+String(q.v,5)+",\"ta\":"+String(q.ta,5)+",\"td\":"+String(q.td,5)+",\"da\":"+String(q.da,5)+",\"dd\":"+String(q.dd,5)+",\"dc\":"+String(q.dc,5)+",\"tc\":"+String(q.tc,5)+",\"total\":"+String(q.total,5)+"}";
}
String planJson(){
  if(!hasPlan)return "null";
  return String("{\"startMm\":")+String(startMm,5)+",\"distance\":"+String(plan.distance,5)+",\"duration\":"+String(plan.profile.total,5)+",\"zs\":"+String(plan.zs,3)+",\"ze\":"+String(plan.ze,3)+",\"f1\":"+String(plan.f1,3)+",\"f2\":"+String(plan.f2,3)+",\"zoom\":"+(plan.zoom?"1":"0")+",\"direction\":"+jstr(plan.ab?"ab":"ba")+",\"profile\":"+profileJson(plan.profile)+"}";
}
String statusJson(){
  const auto q=MotionHW::state();
  return String("{\"device\":\"ESP32\",\"mode\":\"hardware\",\"encoderEnabled\":")+(encoderEnabled?"true":"false")+",\"encoderOK\":"+(encoderOK?"true":"false")+",\"encoderMapped\":"+(encoderMapped?"true":"false")+",\"encoderReady\":"+(encoderReady?"true":"false")+",\"encoderRaw\":"+String(encoderRaw)+",\"focalActual\":"+(encoderMapped?String(focalActual,3):String("null"))+",\"running\":"+(q.kind!=MotionHW::IDLE?"true":"false")+",\"paused\":"+(q.paused?"true":"false")+",\"braking\":"+(q.braking?"true":"false")+",\"lastStopMm\":"+(lastStopSaved?String(lastStop.sled*lastStop.mmPerPulse,3):String("null"))+",\"lastStopZoomSteps\":"+(lastStopSaved?String(lastStop.lens):String("null"))+",\"speed\":"+String(q.speed,3)+",\"motion\":"+jstr(q.paused?"paused":q.kind==MotionHW::ZOOM_REF?"zoomRef":q.kind==MotionHW::RAPID?"rapid":q.kind==MotionHW::DRIVE?"drive":q.kind==MotionHW::HOME?"home":q.kind==MotionHW::JOG?"jog":"idle")+",\"homePhase\":"+jstr(MotionHW::homePhaseText(q.homePhase,q.homeSide))+",\"armed\":"+(q.armed?"true":"false")+",\"homed\":"+(q.homed?"true":"false")+",\"refA\":"+(q.refA?"true":"false")+",\"refB\":"+(q.refB?"true":"false")+",\"spanSteps\":"+String(q.span)+",\"homeSide\":"+String(q.homeSide)+",\"sledRevision\":"+String(sledRevision)+",\"zoomRef\":"+(q.zoomRef?"true":"false")+",\"limitA\":"+(q.a?"true":"false")+",\"limitB\":"+(q.b?"true":"false")+",\"estop\":"+(q.estop?"true":"false")+",\"fault\":"+jstr(MotionHW::faultText(q.fault))+",\"progress\":"+String(q.progress,5)+",\"elapsed\":"+String(q.elapsed,4)+",\"activeLensId\":"+jstr(String(lenses.activeId))+",\"lensRevision\":"+String(lenses.revision)+",\"plan\":"+planJson()+",\"sledSteps\":"+String(q.sled)+",\"lensSteps\":"+String(q.lens)+"}";
}
String stepJson(){return String("{\"sledSteps\":")+String(sledSteps)+",\"lensSteps\":"+String(lensSteps)+"}";}
void configReply(){sendJson(String("{\"config\":")+configJson()+",\"sledSteps\":"+String(sledSteps)+",\"lensSteps\":"+String(lensSteps)+"}");}
void saveConfig(){
  prefs.putFloat("length",lengthMm);prefs.putFloat("calMm",calMm);prefs.putFloat("calSteps",calSteps);
  prefs.putFloat("maxSpeed",maxSpeed);prefs.putFloat("homeSpeed",homeSpeed);prefs.putFloat("rapidSpeed",rapidSpeed);prefs.putFloat("accel",accel);prefs.putFloat("decel",decel);prefs.putFloat("pitch",pitch);prefs.putFloat("teeth",teeth);prefs.putFloat("fullSteps",fullSteps);prefs.putFloat("microsteps",microsteps);prefs.putFloat("gear",gear);

}
const char* lensKey(){return encoderEnabled?"lenslib7":"lenslib4";}
void loadLensLibrary(){
  const char* key=lensKey();
  if(prefs.getBytesLength(key)==sizeof(lenses)&&prefs.getBytes(key,&lenses,sizeof(lenses))==sizeof(lenses)&&validLibrary(lenses))return;
  if(encoderEnabled&&prefs.getBytesLength("lenslib4")==sizeof(lenses)&&prefs.getBytes("lenslib4",&lenses,sizeof(lenses))==sizeof(lenses)&&validLibrary(lenses)){
    for(uint32_t i=0;i<lenses.count;i++){lenses.profiles[i].count=0;memset(lenses.profiles[i].points,0,sizeof(lenses.profiles[i].points));}lenses.revision++;
  }else{
    initLibrary(lenses,"Lumix S 24-105");
    if(!encoderEnabled){String name=prefs.getString("lensName","Lumix S 24-105");setLensName(lenses.profiles[0],name.c_str());auto &p=lenses.profiles[0];int cnt=constrain(prefs.getInt("cnt",0),0,(int)MAX_POINTS);if(cnt&&prefs.getBytesLength("points")==cnt*sizeof(LensPoint)&&prefs.getBytes("points",p.points,cnt*sizeof(LensPoint))==cnt*sizeof(LensPoint))p.count=cnt;if(!validLibrary(lenses))p.count=0;}
  }
  prefs.putBytes(key,&lenses,sizeof(lenses));
}
void loadConfig(){
  lengthMm=prefs.getFloat("length",1000);calMm=prefs.getFloat("calMm",40);calSteps=prefs.getFloat("calSteps",3200);
  maxSpeed=prefs.getFloat("maxSpeed",200);homeSpeed=prefs.getFloat("homeSpeed",2.5);rapidSpeed=prefs.getFloat("rapidSpeed",100);if(!inRange(homeSpeed,.1,30))homeSpeed=2.5;if(!inRange(rapidSpeed,.1,1000))rapidSpeed=100;accel=prefs.getFloat("accel",80);decel=prefs.getFloat("decel",80);pitch=prefs.getFloat("pitch",2);teeth=prefs.getFloat("teeth",20);fullSteps=prefs.getFloat("fullSteps",200);microsteps=prefs.getFloat("microsteps",16);gear=prefs.getFloat("gear",1);
  encoderEnabled=prefs.getInt("encMode",0)==1;
  pulseScale=prefs.getFloat("encScale",0);if(!EncoderMap::scaleOK(pulseScale))pulseScale=0;
  loadLensLibrary();
  if(!inRange(lengthMm,1,20000)||!inRange(calMm,.001,20000)||!inRange(calSteps,.001,10000000)||!inRange(lengthMm*calSteps/calMm,1,1000000000)){lengthMm=1000;calMm=40;calSteps=3200;}
  if(!inRange(maxSpeed,.1,1000))maxSpeed=200;if(!inRange(accel,.1,10000))accel=80;if(!inRange(decel,.1,10000))decel=80;
}
void sampleEncoder(bool force){
  uint32_t now=millis();if(!force&&(uint32_t)(now-encoderAt)<10)return;encoderAt=now;
  const auto before=MotionHW::state();
  encoderOK=encoderMapped=encoderReady=false;encoderRaw=-1;
  if(!encoderEnabled)return;
  if(encoderBus){
    Wire.beginTransmission((uint8_t)0x36);Wire.write((uint8_t)0x0B);
    if(Wire.endTransmission(false)==0&&Wire.requestFrom((uint8_t)0x36,(size_t)3)==3&&Wire.available()>=3){
      uint8_t st=Wire.read();int hi=Wire.read(),lo=Wire.read();
      if(EncoderMap::magnetOK(st)&&hi>=0&&lo>=0){encoderOK=true;encoderRaw=((hi&15)<<8)|lo;}
    }
    for(int i=0;i<3&&Wire.available()>0;i++)Wire.read();
  }
  const auto*p=activeLens(lenses);
  if(encoderOK&&p&&EncoderMap::unwrap(*p,encoderUnwrapped)&&EncoderMap::coordinate(*p,encoderUnwrapped,encoderRaw,encoderOffset)){
    encoderMapped=EncoderMap::focal(encoderUnwrapped,encoderOffset,focalActual);
    encoderReady=encoderMapped&&EncoderMap::motorMap(encoderUnwrapped,pulseScale,motorCurve);
  }
  const auto q=MotionHW::state();
  if(MotionHW::guardActive()){
    if(!encoderReady){MotionHW::encoderFault(false);return;}
    // Compare with the pulse positions bracketing the I2C sample, not the commanded target.
    const double u1=(double)before.lens*EncoderMap::N/pulseScale,u2=(double)q.lens*EncoderMap::N/pulseScale;
    const double lo=std::min(u1,u2),hi=std::max(u1,u2);
    const double e=encoderOffset<lo?lo-encoderOffset:encoderOffset>hi?encoderOffset-hi:0;
    if(e>(q.kind==MotionHW::IDLE?8:16)){MotionHW::encoderFault(true);return;}
    if(q.kind==MotionHW::IDLE&&before.kind==MotionHW::IDLE&&!q.paused){MotionHW::setGuard(false);}
    else MotionHW::feedGuard();
  }else if(q.armed&&q.zoomRef&&(!encoderReady||EncoderMap::trackingError(encoderOffset,q.lens,pulseScale)>8))MotionHW::invalidateLens();
}
bool syncZoom(bool start,float f){
  sampleEncoder(true);
  if(!encoderEnabled||!encoderReady)return false;
  int32_t pos=EncoderMap::motor(encoderOffset,pulseScale);
  // Snap only a small, measured start tolerance; never treat an arbitrary point as zero.
  if(start){int32_t desired;if(!lensPosition(motorCurve,f,desired)||EncoderMap::trackingError(encoderOffset,desired,pulseScale)>4)return false;pos=desired;}
  int32_t a=motorCurve.points[0].steps,b=motorCurve.points[motorCurve.count-1].steps;
  pos=std::max(std::min(a,b),std::min(std::max(a,b),pos));
  return MotionHW::syncLens(pos);
}
// Parse a positive uint32_t and reject overflow before multiplication.
bool idArg(uint32_t &id){
  String s=requestArg("id");
  if(!s.length())return false;
  uint32_t n=0;
  for(unsigned i=0;i<s.length();i++){
    const char c=s[i];
    if(c<'0'||c>'9')return false;
    const uint32_t digit=(uint32_t)(c-'0');
    if(n>(UINT32_MAX-digit)/10u)return false;
    n=n*10u+digit;
  }
  if(!n)return false;
  id=n;
  return true;
}
LensProfile* targetLens(){uint32_t id;if(!idArg(id)||id!=lenses.activeId){error(409,"Objektiv zuerst auswählen");return nullptr;}auto*p=findLens(lenses,id);if(!p)error(404,"Objektiv nicht gefunden");return p;}
void beginLensChange(){lensBackup=lenses;}
void commitLensChange(){
  lenses.revision++;
  if(!validLibrary(lenses)||prefs.putBytes(lensKey(),&lenses,sizeof(lenses))!=sizeof(lenses)){lenses=lensBackup;error(507,"Objektivbibliothek konnte nicht gespeichert werden");return;}
  if(encoderEnabled)MotionHW::invalidateLens();sampleEncoder(true);configReply();
}
void updateMotion(){
  const auto prev=hardware.kind;const auto previousFault=hardware.fault;const bool wasArmed=hardware.armed;hardware=MotionHW::state();
  if((hardware.fault==MotionHW::ESTOP_OPEN||hardware.fault==MotionHW::MANUAL_STOP)&&previousFault!=hardware.fault&&wasArmed){
    lastStop={hardware.sled,hardware.lens,calMm/calSteps};lastStopSaved=prefs.putBytes("lastStop10",&lastStop,sizeof(lastStop))==sizeof(lastStop);
  }
  if(hardware.kind==MotionHW::IDLE&&prev==MotionHW::RAPID&&!hardware.paused)hasPlan=false;
  if(hardware.homed&&hardware.refA&&hardware.refB&&hardware.span>0){
    if(appliedSpan!=hardware.span){appliedSpan=hardware.span;lengthMm=(float)(hardware.span*((double)calMm/calSteps));prefs.putFloat("length",lengthMm);sledRevision++;}
  }else appliedSpan=0;
  running=hardware.kind!=MotionHW::IDLE;sledSteps=hardware.sled;lensSteps=hardware.lens;elapsed=hardware.elapsed;progress=hardware.progress;
  if(!hardware.armed)controlOwner="";
}
bool idle(){updateMotion();if(running||hardware.paused){error(409,"Fahrt läuft oder pausiert – zuerst fortsetzen oder verwerfen");return false;}if(hardware.armed&&!controlMatches()){error(409,"Anderer Steuerclient hat die Freigabe");return false;}return true;}
bool readPlan(Plan &p){
  if(!idle()) return false;
  float zoom;
  if(!numberArg("distance",p.distance)||!numberArg("request",p.request)||!numberArg("zs",p.zs)||!numberArg("ze",p.ze)||!numberArg("f1",p.f1)||!numberArg("f2",p.f2)||!numberArg("zoom",zoom)) {error(400,"Fehlende oder ungültige Parameter");return false;}
  if(!inRange(p.distance,1,lengthMm+0.00001f)||!inRange(p.request,.001,3600)||!inRange(p.zs,0,99)||!inRange(p.ze,1,100)||p.ze<=p.zs||!inRange(p.f1,1,2000)||!inRange(p.f2,1,2000)||(zoom!=0&&zoom!=1)||(requestArg("direction")!="ab"&&requestArg("direction")!="ba")){error(400,"Fahrtparameter prüfen");return false;}
  p.zoom=zoom!=0;p.ab=requestArg("direction")=="ab";
  if(requestArg("lensId")!=String(lenses.activeId)){error(409,"Objektivprofil hat sich geändert");return false;}
  const auto*lp=activeLens(lenses);
  if(p.zoom&&lp&&(encoderEnabled?lp->count>=3:validLensMap(*lp))&&(p.f1<lp->points[0].mm||p.f1>lp->points[lp->count-1].mm||p.f2<lp->points[0].mm||p.f2>lp->points[lp->count-1].mm)){error(400,"Brennweite außerhalb der Kennlinie");return false;}
  if(requestArg("mode")!="speed"&&requestArg("mode")!="time"){error(400,"Unbekannter Fahrmodus");return false;}
  p.speedMode=requestArg("mode")=="speed";
  if(!makeProfile(p.distance,p.speedMode,p.request,std::fmin((double)maxSpeed,(double)MotionHW::SLED_PULSE_LIMIT*calMm/calSteps),accel,decel,p.profile)){error(400,"Geschwindigkeit oder Dauer überschreitet Fahrprofilgrenzen");return false;}
  return true;
}
void previewRun(){
  Plan p;
  if(!readPlan(p))return;
  sendJson("{\"accepted\":true}");
}
void startRun(){
  updateMotion();
  if(hardware.paused){
    if(!requireOwner())return;
    if(MotionHW::guardActive())sampleEncoder(true);
    if(!hasPlan||!MotionHW::resume()){error(409,"Fortsetzen nicht möglich – Referenzen und Endschalter prüfen");return;}
    updateMotion();sendJson(statusJson());return;
  }
  Plan p;if(!readPlan(p)||!requireOwner())return;
  const auto q=MotionHW::state();const double spmm=(double)calSteps/calMm;
  if(!q.homed||!q.refA||!q.refB||q.a||q.b){error(409,"Schlitten zuerst an A und B referenzieren");return;}
  if(q.sled!=(p.ab?0:q.span)){error(409,"Zuerst Eilgang zum gewählten Startpunkt");return;}
  const LensProfile* curve=activeLens(lenses);
  if(p.zoom){
    if(encoderEnabled){if(!q.zoomRef||!syncZoom(true,p.f1)){error(409,"AS5600, Kalibrierung, Übersetzung und gemessene Startbrennweite prüfen");return;}curve=&motorCurve;}
    else if(!q.zoomRef||!curve||!validLensMap(*curve)){error(409,"Manuelle Zoomreferenz und Schritt-Kennlinie erforderlich");return;}
  }
  if(p.zoom&&encoderEnabled)MotionHW::setGuard(true);
  if(!MotionHW::drive(p,spmm,q.span,p.zoom?curve:nullptr)){MotionHW::setGuard(false);error(409,"Strecke, Endschalter, Startbrennweite oder maximale Pulsrate prüfen");return;}
  startMm=q.sled/spmm;plan=p;hasPlan=true;updateMotion();sendJson(statusJson());
}
String networkJson(){
  const bool connected=WiFi.status()==WL_CONNECTED;
  return String("{\"apIp\":")+jstr(WiFi.softAPIP().toString())+",\"routerSsid\":"+jstr(routerSsid)+",\"connected\":"+(connected?"true":"false")+",\"routerIp\":"+jstr(connected?WiFi.localIP().toString():String(""))+"}";
}
void setup(){
  MotionHW::begin();
  Serial.begin(115200);
  updateLed();
  prefs.begin("motionctrl",false);loadConfig();lastStopSaved=prefs.getBytesLength("lastStop10")==sizeof(lastStop)&&prefs.getBytes("lastStop10",&lastStop,sizeof(lastStop))==sizeof(lastStop)&&isfinite(lastStop.mmPerPulse)&&lastStop.mmPerPulse>0;
  encoderBus=Wire.begin(6,7,100000);Wire.setTimeOut(10);sampleEncoder(true);
  MotionScreen::begin();
  WiFi.mode(WIFI_AP_STA);if(!WiFi.softAP(SSID,PASSWORD))Serial.println("Access point failed; USB remains available");
  Serial.print("AP IP: ");Serial.println(WiFi.softAPIP());
  WiFi.setAutoReconnect(true);
  routerSsid=prefs.getString("routerSSID","");routerPassword=prefs.getString("routerPass","");
  if(routerSsid.length())WiFi.begin(routerSsid.c_str(),routerPassword.c_str());
  server.on("/",HTTP_GET,[]{server.send_P(200,"text/html; charset=utf-8",UI_HTML);});
  registerApi("/api/network",HTTP_GET,[]{sendJson(networkJson());});
  registerApi("/api/network/connect",HTTP_POST,[]{
    if(!idle())return;String name=requestArg("ssid"),pw=requestArg("password");
    if(!name.length()||name.length()>32||pw.length()>63||(pw.length()>0&&pw.length()<8)){error(400,"WLAN-Name oder Passwort prüfen");return;}
    routerSsid=name;routerPassword=pw;prefs.putString("routerSSID",name);prefs.putString("routerPass",pw);
    WiFi.setAutoReconnect(true);WiFi.begin(routerSsid.c_str(),routerPassword.c_str());sendJson(networkJson());
  });
  registerApi("/api/network/disconnect",HTTP_POST,[]{
    if(!idle())return;routerSsid="";routerPassword="";prefs.remove("routerSSID");prefs.remove("routerPass");
    WiFi.setAutoReconnect(false);WiFi.disconnect(false,true);sendJson(networkJson());
  });
  registerApi("/api/config",HTTP_GET,[]{sendJson(configJson());});
  registerApi("/api/status",HTTP_GET,[]{updateMotion();sendJson(statusJson());});
  registerApi("/api/heartbeat",HTTP_POST,[]{
    if(!requireOwner())return;MotionHW::keepAlive();quietReply=true;sendJson("{\"alive\":true}");quietReply=false;
  });
  registerApi("/api/arm",HTTP_POST,[]{
    updateMotion();String key=controlKey();if(!key.length()||requestArg("confirm")!="yes"||!MotionHW::arm(false)){error(409,"Freigabe verweigert: Not-Aus-Kreis, Endschalter, Timer und Steuerclient prüfen");return;}
    controlOwner=key;hasPlan=false;if(encoderEnabled)syncZoom();updateMotion();sendJson(statusJson());
  });
  registerApi("/api/disarm",HTTP_POST,[]{MotionHW::stop();updateMotion();sendJson(statusJson());});
  registerApi("/api/params",HTTP_POST,previewRun);
  registerApi("/api/start",HTTP_POST,startRun);
  registerApi("/api/stop",HTTP_POST,[]{MotionHW::stop();updateMotion();sendJson(statusJson());});
  registerApi("/api/pause",HTTP_POST,[]{
    updateMotion();if(!requireOwner())return;
    if(!MotionHW::requestPause()){if(running)MotionHW::stop();else{error(409,"Keine Fahrt aktiv");return;}}
    updateMotion();sendJson(statusJson());
  });
  registerApi("/api/reset",HTTP_POST,[]{updateMotion();if(running||(hardware.armed&&!controlMatches())||!MotionHW::cancelPaused()){error(409,"Fahrt läuft oder anderer Steuerclient");return;}hasPlan=false;updateMotion();sendJson(statusJson());});
  registerApi("/api/sled/config",HTTP_POST,[]{
    if(!idle())return;float l,m,s,v,a,b,p,t,f,u,g,hs=homeSpeed,rs=rapidSpeed;
    if((requestHasArg("homeSpeed")&&!numberArg("homeSpeed",hs))||(requestHasArg("rapidSpeed")&&!numberArg("rapidSpeed",rs))||!inRange(hs,.1,30)||!inRange(rs,.1,1000)){error(400,"Referenz- oder Eilganggeschwindigkeit prüfen");return;}
    if(!numberArg("length",l)||!numberArg("calMm",m)||!numberArg("calSteps",s)||!numberArg("maxSpeed",v)||!numberArg("accel",a)||!numberArg("decel",b)||!numberArg("pitch",p)||!numberArg("teeth",t)||!numberArg("fullSteps",f)||!numberArg("microsteps",u)||!numberArg("gear",g)||!inRange(l,1,20000)||!inRange(m,.001,20000)||!inRange(s,.001,10000000)||!inRange(v,.1,1000)||!inRange(a,.1,10000)||!inRange(b,.1,10000)||!inRange(p,.1,25)||!inRange(t,1,300)||!inRange(f,1,1000)||!inRange(u,1,256)||!inRange(g,.01,1000)||t!=roundf(t)||f!=roundf(f)||u!=roundf(u)||l*s/m>1000000000){error(400,"Kalibrierwerte prüfen");return;}
    const bool scaleChanged=(fabs((double)s/m-(double)calSteps/calMm)>0.000001)||fabs(l-lengthMm)>0.00001;
    lengthMm=l;calMm=m;calSteps=s;maxSpeed=v;homeSpeed=hs;rapidSpeed=rs;accel=a;decel=b;pitch=p;teeth=t;fullSteps=f;microsteps=u;gear=g;if(scaleChanged)MotionHW::invalidateSled();sledRevision++;saveConfig();updateMotion();configReply();
  });
  registerApi("/api/rapid",HTTP_POST,[]{
    if(!idle()||!requireOwner())return;
    const auto q=MotionHW::state();String side=requestArg("side");
    if(requestArg("confirm")!="yes"||(side!="a"&&side!="b")||!q.homed||!q.refA||!q.refB||q.a||q.b){error(409,"Eilgang: beide Referenzen und freie Endschalter erforderlich");return;}
    const int32_t target=side=="a"?0:q.span;
    if(q.sled==target){hasPlan=false;sendJson(statusJson());return;}
    const double ratio=(double)calSteps/calMm,cap=std::fmin((double)maxSpeed,(double)MotionHW::SLED_PULSE_LIMIT/ratio);
    Plan p;p.zoom=false;p.ab=target>q.sled;p.distance=std::abs(target-q.sled)/ratio;p.request=std::fmin((double)rapidSpeed,cap);
    if(!makeProfile(p.distance,true,p.request,cap,accel,decel,p.profile)||!MotionHW::drive(p,ratio,q.span,nullptr,true)){error(409,"Eilgang nicht möglich: Strecke, Rampen oder Freigabe prüfen");return;}
    startMm=q.sled/ratio;plan=p;hasPlan=true;updateMotion();sendJson(statusJson());
  });
  registerApi("/api/jog",HTTP_POST,[]{
    if(!idle()||!requireOwner())return;float steps;if(!numberArg("steps",steps)||!inRange(steps,-1000,1000)||steps!=roundf(steps)||steps==0){error(400,"Schritte prüfen");return;}
    String axis=requestArg("axis");if(axis!="sled"&&axis!="lens"){error(400,"Unbekannte Achse");return;}
    if(axis=="sled"){
      if(!MotionHW::jog(true,(int32_t)steps,(hardware.refA&&hardware.refB)?hardware.span:lroundf(lengthMm*calSteps/calMm))){error(409,"Jog abgelehnt: Richtung, Grenzen oder Referenz prüfen.");return;}
    }else if(!encoderEnabled){
      if(!MotionHW::state().zoomRef||!MotionHW::jog(false,(int32_t)steps,0)){error(409,"Manuelle Zoomreferenz setzen; maximal 100 Pulse je Jog");return;}
    }else{
      if(std::abs(steps)>100||!MotionHW::state().zoomRef||!syncZoom()){error(409,"AS5600, Zoomreferenz, Übersetzung und Joggrenze prüfen");return;}
      int32_t a=motorCurve.points[0].steps,b=motorCurve.points[motorCurve.count-1].steps;
      MotionHW::setGuard(true);
      if(!MotionHW::moveLens(MotionHW::state().lens+(int32_t)steps,std::min(a,b),std::max(a,b))){MotionHW::setGuard(false);error(409,"Jog außerhalb der kalibrierten Zoomgrenzen");return;}
    }
    hasPlan=false;updateMotion();sendJson(statusJson());
  });
  registerApi("/api/home",HTTP_POST,[]{
    if(!idle()||!requireOwner())return;
    if(requestArg("axis")=="sled"){
      const double ratio=(double)calSteps/calMm;const double searchSteps=((double)lengthMm+std::fmax(20.0,lengthMm*.1))*ratio;
      String side=requestArg("side");if(side!=""&&side!="a"&&side!="b"){error(400,"Referenzseite A oder B wählen");return;}
      if(side=="b"?hardware.refB:hardware.refA){error(409,"Diese Seite ist bereits referenziert");return;}
      const double rate=std::fmin((double)MotionHW::HOME_SEARCH_PULSE_LIMIT,std::fmin((double)homeSpeed,(double)maxSpeed)*ratio);
      const double interval=std::ceil(MotionHW::TICKS_PER_SEC/rate);
      const int32_t minSpan=(int32_t)std::fmax(1.0,std::ceil(ratio)),maxSpan=(int32_t)std::fmin(2000000.0,std::floor(20000.0*ratio));
      const int32_t releaseSteps=(int32_t)std::fmin(500.0,std::floor(5.0*ratio));
      const int32_t clearSteps=(int32_t)std::fmax(1.0,std::fmin(releaseSteps/4.0,std::ceil(.5*ratio)));
      if(requestArg("confirm")!="yes"||searchSteps<1||searchSteps>2000000||interval>1000000||!MotionHW::home(lround(searchSteps),releaseSteps,clearSteps,side=="b",lround(lengthMm*ratio),(uint32_t)interval,minSpan,maxSpan)){error(409,"Auto-Referenz verweigert: Richtung, Kalibrierung, Not-Aus und Endschalter prüfen");return;}
    }else if(requestArg("axis")=="lens"){
      if(hardware.zoomRef){error(409,"Zoom bereits referenziert");return;}
      if(requestArg("confirm")!="yes"||!(encoderEnabled?syncZoom():MotionHW::syncLens(0))){error(409,"Zoomreferenz nicht möglich: Sensor bzw. manuellen Nullpunkt prüfen");return;}
    }else{error(400,"Unbekannte Achse");return;}
    hasPlan=false;updateMotion();sendJson(statusJson());
  });
  registerApi("/api/lens/position",HTTP_POST,[]{
    if(!idle()||!requireOwner())return;float f;int32_t target;
    if(encoderEnabled){
      if(requestArg("confirm")!="yes"||!syncZoom()){error(409,"AS5600, Kalibrierung, Magnet und Übersetzung prüfen");return;}
    }else if(!MotionHW::state().zoomRef){error(409,"Ohne Sensor zuerst manuell an der eingelernten Nullmarke referenzieren");return;}
    const LensProfile* curve=encoderEnabled?&motorCurve:activeLens(lenses);
    if(!curve||!numberArg("mm",f)||!lensPosition(*curve,f,target)){error(409,"Brennweite und Kennlinie prüfen");return;}
    int32_t a=curve->points[0].steps,b=curve->points[curve->count-1].steps;
    if(encoderEnabled)MotionHW::setGuard(true);
    if(!MotionHW::moveLens(target,std::min(a,b),std::max(a,b),true)){MotionHW::setGuard(false);error(409,"Gemessene Position oder Ziel außerhalb der Kennlinie");return;}
    hasPlan=false;updateMotion();sendJson(statusJson());
  });
  registerApi("/api/lens/new",HTTP_POST,[]{
    if(!idle())return;String name=requestArg("name");name.trim();beginLensChange();
    if(!addLens(lenses,name.c_str())){error(400,"Objektivname prüfen oder maximal 12 Profile");return;}MotionHW::invalidateLens();commitLensChange();
  });
  registerApi("/api/lens/select",HTTP_POST,[]{
    if(!idle())return;uint32_t id;if(!idArg(id)||!findLens(lenses,id)){error(404,"Objektiv nicht gefunden");return;}
    beginLensChange();if(lenses.activeId!=id)MotionHW::invalidateLens();lenses.activeId=id;commitLensChange();
  });
  registerApi("/api/lens/copy",HTTP_POST,[]{
    if(!idle())return;auto*p=targetLens();if(!p)return;String name=requestArg("name");name.trim();beginLensChange();
    if(!addLens(lenses,name.c_str(),p)){error(400,"Objektivname prüfen oder maximal 12 Profile");return;}MotionHW::invalidateLens();commitLensChange();
  });
  registerApi("/api/lens/rename",HTTP_POST,[]{
    if(!idle())return;auto*p=targetLens();if(!p)return;String name=requestArg("name");name.trim();beginLensChange();
    if(!setLensName(*p,name.c_str())){error(400,"Objektivname prüfen");return;}commitLensChange();
  });
  registerApi("/api/lens/remove",HTTP_POST,[]{
    if(!idle())return;auto*p=targetLens();if(!p)return;uint32_t id=p->id;beginLensChange();
    if(!removeLens(lenses,id)){error(400,"Mindestens ein Objektiv muss erhalten bleiben");return;}MotionHW::invalidateLens();commitLensChange();
  });
  registerApi("/api/lens/point",HTTP_POST,[]{
    if(!idle())return;
    if(encoderEnabled&&MotionHW::state().armed){error(409,"Motoren zum Einlernen zuerst sperren");return;}
    auto*p=targetLens();if(!p)return;float mm,old=0,steps=0;bool editing=requestHasArg("oldMm");
    if(!numberArg("mm",mm)||(editing&&!numberArg("oldMm",old))){error(400,"Brennweite prüfen");return;}
    if(encoderEnabled){sampleEncoder(true);if(requestArg("capture")!="yes"||!encoderOK){error(400,"AS5600/Magnet prüfen");return;}steps=encoderRaw;}
    else {if(!requireOwner()||!MotionHW::state().zoomRef){error(409,"Manuelle Referenz setzen");return;}if(!numberArg("steps",steps)||steps!=roundf(steps)||!inRange(steps,-20000,20000)||steps!=MotionHW::state().lens){error(400,"Aktuelle Motorposition übernehmen");return;}}
    beginLensChange();if(!setPoint(*p,mm,(int32_t)steps,editing,old)){error(400,"Kalibrierungspunkt fehlt, ist doppelt oder Limit erreicht");return;}commitLensChange();
  });
  registerApi("/api/encoder/mode",HTTP_POST,[]{
    if(!idle())return;
    if(MotionHW::state().armed){error(409,"Motoren zuerst sperren");return;}
    float v;if(!numberArg("enabled",v)||(v!=0&&v!=1)){error(400,"Sensorwahl prüfen");return;}
    if(encoderEnabled!=(v==1)){
      if(prefs.putInt("encMode",v==1?1:0)!=sizeof(int32_t)){error(507,"Sensorwahl nicht gespeichert");return;}
      encoderEnabled=v==1;MotionHW::setGuard(false);MotionHW::invalidateLens();hasPlan=false;loadLensLibrary();sampleEncoder(true);
    }
    configReply();
  });
  registerApi("/api/encoder/scale",HTTP_POST,[]{
    if(!idle()||MotionHW::state().armed){error(409,"Motoren zuerst sperren");return;}
    float v;if(!numberArg("scale",v)||!EncoderMap::scaleOK(v)){error(400,"Vorzeichen und 1024–100000 Pulse pro Encoderumdrehung prüfen");return;}
    if(prefs.putFloat("encScale",v)!=sizeof(float)){error(507,"Übersetzung konnte nicht gespeichert werden");return;}
    pulseScale=v;MotionHW::invalidateLens();sampleEncoder(true);configReply();
  });
  registerApi("/api/lens/delete",HTTP_POST,[]{
    if(!idle())return;auto*p=targetLens();if(!p)return;float mm;if(!numberArg("mm",mm)){error(400,"Brennweite fehlt");return;}
    beginLensChange();if(!removePoint(*p,mm)){error(404,"Punkt nicht gefunden");return;}commitLensChange();
  });
  server.onNotFound([]{error(404,"Nicht gefunden");});
  server.begin();
}
bool estimatedFocal(float &out){
  const auto q=MotionHW::state();const auto*p=activeLens(lenses);
  if(encoderEnabled||!q.zoomRef||!p||!validLensMap(*p))return false;
  for(uint32_t i=1;i<p->count;i++){const auto a=p->points[i-1],b=p->points[i];if(q.lens>=std::min(a.steps,b.steps)&&q.lens<=std::max(a.steps,b.steps)){out=a.mm+(b.mm-a.mm)*(q.lens-a.steps)/(float)(b.steps-a.steps);return true;}}
  return false;
}
void loop(){sampleEncoder();updateMotion();server.handleClient();pollUsb();updateLed();const auto q=MotionHW::state();float f=focalActual;bool known=encoderEnabled?encoderMapped:estimatedFocal(f);MotionScreen::update(q,encoderEnabled,encoderOK,known,f,q.sled*calMm/calSteps,controlOwner.length()?controlOwner[0]:'\0');delay(1);}
