#include "platform/ctr/ctr_hud_polish.h"
#include <cassert>
#include <cstdio>
using namespace fallout::ctr_hud_polish;
int main(){
    int checks=0;
    for(int height:{48,60})for(int width:{166,167})for(int count=1;count<=12;++count)
    for(int line=1;line<=24;++line)for(int widest=0;widest<=width+5;++widest){
        const auto r=layout(width,height,count,line,widest);
        assert(r.valid==(count<=height/line));
        if(r.valid){
            assert(r.x>=0&&r.x<=4&&r.width>0&&r.x+r.width<=width);
            assert(r.y>=0&&r.step>=line&&r.y+(count-1)*r.step+line<=height);
            if(widest<=width)assert(r.width>=widest);
        }
        ++checks;
    }
    assert(!layout(167,60,0,12,160).valid);
    assert(!layout(167,60,5,0,160).valid);
    assert(layout(167,60,5,11,150).x==4);
    printf("HUD readout geometry: %d cases PASS\n",checks);
}
