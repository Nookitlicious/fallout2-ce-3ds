#ifndef FALLOUT_CTR_ADVANCED_CONTROLS_H
#define FALLOUT_CTR_ADVANCED_CONTROLS_H
#include <algorithm>
#include <cstdio>
namespace fallout::ctr_advanced {
struct Values {
    int deadzone=15, camera=100, movement=100;
    bool follow=false, rememberZoom=true;
    bool achievements=true, achievementNotifications=true;
    bool enhancedVisuals=false, sharpText=true, enhancedContrast=true;
    // 0 pixel, 1 balanced, 2 smooth, 3 experimental Ultra.
    int textureMode=0, visualSharpness=2;
    constexpr bool operator==(const Values& o) const { return deadzone==o.deadzone && camera==o.camera && movement==o.movement && follow==o.follow && rememberZoom==o.rememberZoom && achievements==o.achievements && achievementNotifications==o.achievementNotifications && enhancedVisuals==o.enhancedVisuals && sharpText==o.sharpText && enhancedContrast==o.enhancedContrast && textureMode==o.textureMode && visualSharpness==o.visualSharpness; }
};
struct Range { int lo,hi,step; };
inline constexpr Range ranges[]={{5,30,5},{50,150,10},{50,150,10}};
inline constexpr int normalize(int n,Range r) {return r.lo+((std::clamp(n,r.lo,r.hi)-r.lo+r.step/2)/r.step)*r.step;}
inline constexpr Values normalize(Values v) {return {normalize(v.deadzone,ranges[0]),normalize(v.camera,ranges[1]),normalize(v.movement,ranges[2]),v.follow,v.rememberZoom,v.achievements,v.achievementNotifications,v.enhancedVisuals,v.sharpText,v.enhancedContrast,std::clamp(v.textureMode,0,3),std::clamp(v.visualSharpness,0,4)};}
inline void readSetting(Values& v,const char* line) {
    int n;
    if(std::sscanf(line,"deadzone=%d",&n)==1) v.deadzone=normalize(n,ranges[0]);
    else if(std::sscanf(line,"camera-speed=%d",&n)==1) v.camera=normalize(n,ranges[1]);
    else if(std::sscanf(line,"movement-sensitivity=%d",&n)==1) v.movement=normalize(n,ranges[2]);
    else if(std::sscanf(line,"camera-follow=%d",&n)==1) v.follow=n==1;
    else if(std::sscanf(line,"remember-zoom=%d",&n)==1) v.rememberZoom=n==1;
    else if(std::sscanf(line,"achievements=%d",&n)==1 && (n==0||n==1)) v.achievements=n==1;
    else if(std::sscanf(line,"achievement-notifications=%d",&n)==1 && (n==0||n==1)) v.achievementNotifications=n==1;
    else if(std::sscanf(line,"enhanced-visuals=%d",&n)==1 && (n==0||n==1)) v.enhancedVisuals=n==1;
    else if(std::sscanf(line,"sharp-text=%d",&n)==1 && (n==0||n==1)) v.sharpText=n==1;
    else if(std::sscanf(line,"enhanced-contrast=%d",&n)==1 && (n==0||n==1)) v.enhancedContrast=n==1;
    else if(std::sscanf(line,"smooth-textures=%d",&n)==1 && (n==0||n==1)) v.textureMode=n==1?1:0;
    else if(std::sscanf(line,"texture-mode=%d",&n)==1 && n>=0 && n<=3) v.textureMode=n;
    else if(std::sscanf(line,"visual-sharpness=%d",&n)==1 && n>=0 && n<=4) v.visualSharpness=n;
}
inline bool writeSettings(std::FILE* file,Values v) {
    v=normalize(v);
    return std::fprintf(file,"deadzone=%d\ncamera-speed=%d\nmovement-sensitivity=%d\ncamera-follow=%d\nremember-zoom=%d\nachievements=%d\nachievement-notifications=%d\nenhanced-visuals=%d\nsharp-text=%d\nenhanced-contrast=%d\nsmooth-textures=%d\ntexture-mode=%d\nvisual-sharpness=%d\n",v.deadzone,v.camera,v.movement,v.follow,v.rememberZoom,v.achievements,v.achievementNotifications,v.enhancedVisuals,v.sharpText,v.enhancedContrast,v.textureMode!=0,v.textureMode,v.visualSharpness)>=0;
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
