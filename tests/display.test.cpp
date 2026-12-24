#include <cassert>
#include <cstring>
#include "../firmware/MotionControl/display_gc9a01.h"
int main(){
 MotionHW::State q;
 auto p=MotionScreen::labels(q,true,false,false,24,0,'\0');
 assert(!strcmp(p.zoom,"--.- mm")&&!strcmp(p.state,"AS5600 FEHLT"));
 q.homed=true;q.armed=true;
 p=MotionScreen::labels(q,true,true,true,50.2,25.0,'U');
 assert(!strcmp(p.zoom,"50.2 mm")&&!strcmp(p.sled,"S 25.0 mm")&&!strcmp(p.connection,"USB"));
 q.fault=MotionHW::ENCODER_TRACKING;
 p=MotionScreen::labels(q,true,true,true,50,25,'W');
 assert(!strcmp(p.state,"ZOOM ABWEICHUNG")&&p.color==0xF800);
 q.fault=MotionHW::OK; p=MotionScreen::labels(q,false,false,true,50,25,'U');assert(!strcmp(p.zoom,"~50.0 mm")&&!strcmp(p.state,"FREIGEGEBEN"));
 q.estop=true;
 p=MotionScreen::labels(q,true,true,true,50,25,'W');
 assert(!strcmp(p.state,"NOT-AUS"));
}
