#ifndef FALLOUT_CTR_ADVANCED_CONTROLS_H
#define FALLOUT_CTR_ADVANCED_CONTROLS_H
#include <algorithm>
#include <cstdio>
namespace fallout::ctr_advanced {
struct Values {
    int deadzone=15, camera=100, movement=100;
    bool follow=false, rememberZoom=true;
    constexpr bool operator==(const Values& o) const { return deadzone==o.deadzone && camera==o.camera && movement==o.movement && follow==o.follow && rememberZoom==o.rememberZoom; }
};
struct Range { int lo,hi,step; };
inline constexpr Range ranges[]={{5,30,5},{50,150,10},{50,150,10}};
inline constexpr int normalize(int n,Range r) {return r.lo+((std::clamp(n,r.lo,r.hi)-r.lo+r.step/2)/r.step)*r.step;}
inline constexpr Values normalize(Values v) {return {normalize(v.deadzone,ranges[0]),normalize(v.camera,ranges[1]),normalize(v.movement,ranges[2]),v.follow,v.rememberZoom};}
inline void readSetting(Values& v,const char* line) {
    int n;
    if(std::sscanf(line,"deadzone=%d",&n)==1) v.deadzone=normalize(n,ranges[0]);
    else if(std::sscanf(line,"camera-speed=%d",&n)==1) v.camera=normalize(n,ranges[1]);
    else if(std::sscanf(line,"movement-sensitivity=%d",&n)==1) v.movement=normalize(n,ranges[2]);
    else if(std::sscanf(line,"camera-follow=%d",&n)==1) v.follow=n==1;
    else if(std::sscanf(line,"remember-zoom=%d",&n)==1) v.rememberZoom=n==1;
}
inline bool writeSettings(std::FILE* file,Values v) {
    v=normalize(v);
    return std::fprintf(file,"deadzone=%d\ncamera-speed=%d\nmovement-sensitivity=%d\ncamera-follow=%d\nremember-zoom=%d\n",v.deadzone,v.camera,v.movement,v.follow,v.rememberZoom)>=0;
}
inline constexpr int deadzonePixels(int percent,int radius=33) {return (normalize(percent,ranges[0])*radius+50)/100;}
inline constexpr int cameraStep(int percent) {return 20*normalize(percent,ranges[1])/100;}
// Higher sensitivity requires less physical stick travel, not faster character animations.
inline constexpr int movementThreshold(int percent) {return (2800+normalize(percent,ranges[2])/2)/normalize(percent,ranges[2]);}
inline constexpr unsigned edgeInterval(int percent) {return static_cast<unsigned>(std::max(33,3300/normalize(percent,ranges[1])));}
inline constexpr int position(int v,Range r,int left,int right) {return left+(normalize(v,r)-r.lo)*(right-left)/(r.hi-r.lo);}
inline constexpr int fromPosition(int x,Range r,int left,int right) {return normalize(r.lo+((std::clamp(x,left,right)-left)*(r.hi-r.lo)+(right-left)/2)/(right-left),r);}
}
#endif
