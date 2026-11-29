#ifndef FALLOUT_CTR_COMBAT_UI_H
#define FALLOUT_CTR_COMBAT_UI_H
#include <algorithm>
namespace fallout::ctr_combat_ui {
constexpr int Reload=2140,Aim=2141;
// Visual-only CRT layout. The original combat hit rectangles are unchanged.
inline constexpr int MonitorWidth=196,MonitorHeight=78;
inline constexpr int MonitorLeft=9,MonitorRight=9,MonitorTop=12,MonitorBottom=11;
struct MonitorCrop {int x,y,w,h,l,r,t,b;};
inline constexpr MonitorCrop PipMonitorCrop{240,20,400,460,14,12,26,24};
inline constexpr MonitorCrop LogMonitorCrop{0,0,206,100,23,16,24,16};
inline constexpr bool monitorInterior(int x,int y){
    return x>=MonitorLeft&&x<MonitorWidth-MonitorRight&&y>=MonitorTop&&y<MonitorHeight-MonitorBottom;
}
inline constexpr int ReadoutX=15,ReadoutY=16,ReadoutWidth=166,ReadoutBottom=64;

constexpr int LeftWidth=168,RightX=338,RightWidth=166,SourceHeight=256,ChoiceHeight=216;
// The original called-shot rows start at source y=32,98,161,226.
// Map each enlarged touchscreen column to its corresponding engine row.
inline constexpr int shotHit(int x,int y) {
    if(x<0||x>=320||y<0||y>=240)return -1;
    if(y>=ChoiceHeight)return -2; // cancel
    const int sy=y*SourceHeight/ChoiceHeight;
    constexpr int starts[]={32,98,161,226};
    for(int i=0;i<4;++i)if(sy>=starts[i]-6&&sy<starts[i]+26)return i+(x>=160?4:0);
    return -1;
}
inline constexpr int cycleIndex(int index,int count,int direction) {
    return count<=0?-1:index<0?(direction<0?count-1:0):(index+(direction<0?count-1:1))%count;
}
// 0=unavailable, 1=remaining, 2=would be consumed. Only affordable actions preview.
inline constexpr int lamp(int index,int ap,int cost){return index>=ap?0:cost>=0&&cost<=ap&&index>=ap-cost?2:1;}
struct Status { char target[56]{}; char detail[80]{}; int ap=-1,cost=-1,maxAp=0; bool active=false,enabled=false; };
inline Status status;
inline bool overlay=false;
inline bool manualLog=false;
inline bool manualTarget=false;
inline bool hadTarget=false;
inline void resetOverlay(){overlay=false;manualLog=false;manualTarget=false;hadTarget=false;}
inline void selectOverlay(bool target){if(target&&!hadTarget&&!manualLog)overlay=true;
    if(!target&&!manualTarget)overlay=false;
    hadTarget=target;}
inline void toggleOverlay(){overlay=!overlay;manualLog=!overlay;manualTarget=overlay;}
}
#endif
