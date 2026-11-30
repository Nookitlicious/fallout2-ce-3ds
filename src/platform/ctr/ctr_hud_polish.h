#ifndef FALLOUT_CTR_HUD_POLISH_H
#define FALLOUT_CTR_HUD_POLISH_H
#include <algorithm>
namespace fallout::ctr_hud_polish {
// All coordinates are relative to the available CRT interior. Keep every
// existing line and its native font; padding is reduced before any clipping.
struct Readout { int x,y,width,step; bool valid; };
inline constexpr Readout layout(int width,int height,int count,int lineHeight,int widest,int maxGap=2) {
    if(width<=0||height<=0||count<=0||lineHeight<=0||count>height/lineHeight)return {0,0,0,0,false};
    const int spare=height-count*lineHeight;
    const int gap=count>1?std::min(maxGap,std::max(0,(spare-4)/(count-1))):0;
    const int x=std::clamp((width-widest)/2,0,4);
    return {x,(spare-gap*(count-1))/2,width-2*x,lineHeight+gap,true};
}
}
#endif
