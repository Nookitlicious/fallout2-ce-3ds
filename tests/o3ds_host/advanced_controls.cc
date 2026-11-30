#include "platform/ctr/ctr_advanced_controls.h"
#include "platform/ctr/ctr_touch_play.h"
#include "platform/ctr/ctr_new_controls.h"
#include <cassert>
#include <cstdio>
using namespace fallout;
int main() {
    using namespace ctr_advanced;
    assert((Values{}==Values{15,100,100}));
    assert((normalize(Values{-999,999,93})==Values{5,150,90}));
    for(const auto r:ranges) {
        int last=r.lo;
        for(int x=0;x<320;++x) {
            int n=fromPosition(x,r,32,287);
            assert(n>=last&&n>=r.lo&&n<=r.hi&&(n-r.lo)%r.step==0);
            last=n;
        }
        for(int n=r.lo;n<=r.hi;n+=r.step) assert(fromPosition(position(n,r,32,287),r,32,287)==n);
    }
    for(int d=5;d<=30;d+=5) {
        const int z=deadzonePixels(d);
        for(int x=-33;x<=33;++x) {
            auto normal=ctr_touch::routeTouch(false,false,0,0,x,0,10,z);
            auto direct=ctr_touch::routeTouch(true,true,0,0,x,0,10,z);
            auto swapped=ctr_touch::routeTouch(true,false,0,0,x,0,10,z);
            assert((normal.cursor.x==0)==(x>=-z&&x<=z));
            assert(normal.cursor.x==direct.cursor.x);
            assert((swapped.camera.x==0)==(x>=-z&&x<=z));
        }
    }
    assert(cameraStep(50)==10&&cameraStep(100)==20&&cameraStep(150)==30);
    assert(edgeInterval(50)==66&&edgeInterval(100)==33&&edgeInterval(150)==33);
    assert(movementThreshold(50)==56&&movementThreshold(100)==28&&movementThreshold(150)==19);
    for(int p=50;p<=150;p+=10) for(int x=0;x<=200;++x) for(int dir=-1;dir<=1;++dir) {
        auto pan=ctr_new_controls::panAxis(x,200,dir,cameraStep(p));
        assert(pan.offset>=0&&pan.offset<=200&&pan.cursorShift==pan.offset-x);
    }
    Values original{25,140,60,true,false,false,false}; std::FILE* f=std::tmpfile(); assert(f);
    assert(writeSettings(f,original)); std::rewind(f); Values loaded; char line[64];
    while(std::fgets(line,sizeof(line),f)) readSetting(loaded,line);
    std::fclose(f); assert(loaded==original);
    assert(Values{}.achievements&&Values{}.achievementNotifications);
    readSetting(loaded,"achievement-notifications=7");assert(!loaded.achievementNotifications);
    readSetting(loaded,"unrelated=123"); assert(loaded==original);
    readSetting(loaded,"deadzone=999"); assert(loaded.deadzone==30);
    for(bool earn:{false,true})for(bool notify:{false,true}){
        Values v;v.achievements=earn;v.achievementNotifications=notify;
        std::FILE* file=std::tmpfile();assert(file&&writeSettings(file,v));std::rewind(file);
        Values restored;while(std::fgets(line,sizeof(line),file))readSetting(restored,line);
        std::fclose(file);assert(restored==v&&normalize(v)==v);
    }
    for(int bits=0;bits<16;++bits){
        Values v;v.enhancedVisuals=bits&1;v.sharpText=bits&2;v.enhancedContrast=bits&4;v.textureMode=(bits&8)?1:0;
        std::FILE* file=std::tmpfile();assert(file&&writeSettings(file,v));std::rewind(file);
        Values restored;while(std::fgets(line,sizeof(line),file))readSetting(restored,line);
        std::fclose(file);assert(restored==v&&normalize(v)==v);
        readSetting(restored,"enhanced-visuals=7");assert(restored==v);
    }
    assert(!Values{}.enhancedVisuals);
    std::puts("PASS: advanced ranges, slider round trips, touch deadzones, camera bounds, movement threshold and preference round trip");
}
