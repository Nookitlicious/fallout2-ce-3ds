#include "platform/ctr/ctr_inventory_tap.h"
#include <cassert>
#include <cstdio>
using namespace fallout::ctr_inventory_tap;
int main(){
    const unsigned char mask[9]={0,0,0,0,7,0,0,0,0};
    for(int y=0;y<3;++y)for(int x=0;x<3;++x)
        assert(outlinePixel(mask,3,3,x,y)==((x==1)!=(y==1)));
    assert(!outlinePixel(mask,3,3,-1,1));
    assert(!outlinePixel(mask,3,3,3,1));
    const unsigned char edge[4]={7,0,0,0};
    assert(outlinePixel(edge,2,2,1,0)&&outlinePixel(edge,2,2,0,1));
    assert(!outlinePixel(edge,2,2,1,1));
    assert(!drag(104,104,100,100));assert(drag(105,100,100,100));assert(drag(100,95,100,100));
    Selection a;assert(a.update(false,false,-1,false,0,0)==-3);
    assert(a.update(true,true,-1,true,20,30)==-3);
    assert(a.update(false,true,-1,true,24,34)==-3);
    assert(a.update(false,false,-1,true,24,34)==-3);
    assert(a.update(true,true,-1,true,20,30)==-3);
    assert(a.update(false,true,1,false,25,30)==-2);
    Selection b;assert(b.update(true,true,2,false,20,30)==-3);
    assert(b.update(false,false,2,false,20,30)==2);
    Selection c;assert(c.update(true,true,2,false,20,30)==-3);
    assert(c.update(false,false,1,false,20,30)==-1);
    Selection d;assert(d.update(true,true,-1,false,20,30)==-1);
    int checks=0;
    for(int width:{480,499,537})for(int height:{180,376,377})for(int x=0;x+64<=width;x+=4)for(int y=0;y+48<=height;y+=4)for(int n=2;n<=4;++n){
        Box slot{x,y,64,48};auto p=popup(slot,width,height,28,25,n);if(!p.w)continue;
        assert(p.x>=0&&p.y>=0&&p.x+p.w<=width&&p.y+p.h<=height);
        assert(p.x+p.w<=slot.x||p.x>=slot.x+slot.w);
        for(int i=0;i<n;++i)assert(hit(p,p.x+1,p.y+1+i*32,32,n)==i);
        ++checks;
    }
    std::printf("PASS: tap, drag, persistent selection, release confirmation, dismissal and %d popup layout checks\n",checks);
}
