#ifndef FALLOUT_CTR_INVENTORY_TAP_H
#define FALLOUT_CTR_INVENTORY_TAP_H
#include <algorithm>
namespace fallout::ctr_inventory_tap {
inline constexpr bool drag(int x,int y,int sx,int sy) {
    return x-sx>=5||sx-x>=5||y-sy>=5||sy-y>=5;
}
struct Box {int x,y,w,h; constexpr bool contains(int px,int py) const {return px>=x&&py>=y&&px<x+w&&py<y+h;}};
inline constexpr Box popup(Box slot,int pitch,int height,int iconW,int iconH,int count) {
    const int w=std::max(34,iconW+8),row=std::max(32,iconH+6),h=row*count+2;
    if(count<1||count>4||w>pitch||h>height)return {0,0,0,0};
    int x=slot.x+slot.w+4;
    if(x+w>pitch-4)x=slot.x-w-4;
    if(x<0)return {0,0,0,0};
    return {x,std::clamp(slot.y,0,height-h),w,h};
}
inline constexpr int hit(Box p,int px,int py,int row,int count) {
    return p.contains(px,py)?std::clamp((py-p.y-1)/row,0,count-1):-1;
}
struct Selection {
    int pressed=-1,startX=0,startY=0;bool selectedPress=false;
    // -3 means keep open, -2 drag selected item, -1 dismiss, >=0 action.
    int update(bool down,bool held,int icon,bool selected,int x,int y) {
        if(down&&held&&pressed==-1&&!selectedPress) {
            if(icon>=0)pressed=icon;
            else if(selected){selectedPress=true;startX=x;startY=y;}
            else return -1;
        }
        if(selectedPress&&held&&drag(x,y,startX,startY))return -2;
        if(!held&&selectedPress)selectedPress=false;
        if(!held&&pressed>=0)return icon==pressed?pressed:-1;
        return -3;
    }
};
}
#endif
