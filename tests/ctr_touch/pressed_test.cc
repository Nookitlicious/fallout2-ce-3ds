#include "platform/ctr/ctr_touch_play.h"
#include <cassert>
#include <cstdio>
using namespace fallout::ctr_touch;
int main(){
    const auto at=[](Action a,int x,int y,bool owned=true,bool combat=false){int sx=0,sy=0;hudSource(x,y,sx,sy);return pressedAction(owned,a,x,y,sx,sy,combat);};
    int n=0;
    for(const auto& k:commandButtons){
        auto b=k.dst;
        assert(pressedFid(k.action)>=0);
        assert(at(k.action,b.x,b.y)==k.action);
        assert(at(k.action,b.x,b.y,false)==None);
        assert(at(k.action,0,239)==None);
        for(int y=b.y;y<b.y+b.h;++y)for(int x=b.x;x<b.x+b.w;++x){assert(at(k.action,x,y)==k.action);++n;}
    }
    for(Action a:{Hands,Skills,Options,EndTurn,EndCombat,Hud}){
        auto b=hudPressBox(a);assert(b.w>0&&b.h>0&&b.x>=0&&b.y>=0&&b.x+b.w<=320&&b.y+b.h<=240);
        for(int y=0;y<240;++y)for(int x=0;x<320;++x){
            assert((at(a,x,y,true,true)==a)==b.contains(x,y));
            if(a==EndTurn||a==EndCombat)assert(at(a,x,y)==None);
            ++n;
        }
    }
    // The central stick must not intercept any visible live HUD or command.
    assert(cx==184 && cy==175 && controlPad.w==77 && controlPad.h==77 && hit(cx,cy)==Stick);
    assert(controlPad.x>=0 && controlPad.y>=0 && controlPad.x+controlPad.w<=320 && controlPad.y+controlPad.h<=240);
    for(int delta=-100;delta<=100;++delta){
        assert(padDelta(delta)==std::clamp(delta,-33,33));
    }
    assert(padDelta(-radius)==-33 && padDelta(radius)==33);
    for(int px:{controlPad.x,controlPad.x+controlPad.w-1})
        for(int py:{controlPad.y,controlPad.y+controlPad.h-1})assert(hit(px,py)==Stick);
    for(int y=0;y<240;++y)for(int x=0;x<320;++x){
        if(controlPad.contains(x,y)){
            assert(hit(x,y)==Stick);
            for(const auto& tile:hudTiles)assert(!tile.dst.contains(x,y));
            for(const auto& command:commandButtons)assert(!command.dst.contains(x,y));
            assert(!directToggle.contains(x,y)&&!runToggle.contains(x,y));
        }
        ++n;
    }
    for(const auto& tile:hudTiles){
        assert(tile.dst.x>=0&&tile.dst.y>=0&&tile.dst.x+tile.dst.w<=320&&tile.dst.y+tile.dst.h<=240);
        for(const auto& other:hudTiles)if(&tile!=&other)
            assert(tile.dst.x+tile.dst.w<=other.dst.x||other.dst.x+other.dst.w<=tile.dst.x||tile.dst.y+tile.dst.h<=other.dst.y||other.dst.y+other.dst.h<=tile.dst.y);
    }
    for(const auto& button:commandButtons){
        const auto b=button.dst;
        assert(b.x>=0&&b.y>=0&&b.x+b.w<=320&&b.y+b.h<=240);
        for(int y=b.y;y<b.y+b.h;++y)for(int x=b.x;x<b.x+b.w;++x){
            assert(!directToggle.contains(x,y)&&!runToggle.contains(x,y)&&!controlPad.contains(x,y));
            for(const auto& tile:hudTiles)assert(!tile.dst.contains(x,y));
            assert(hit(x,y)==button.action);
        }
    }
    assert(hit(controlPad.x,controlPad.y)==Stick);
    assert(hit(controlPad.x+controlPad.w-1,controlPad.y+controlPad.h-1)==Stick);
    // The four navigation keys use equal spacing and widths, and the bottom
    // row has a shared baseline, equal gaps and no overlaps with live tiles.
    for(int i=1;i<4;++i){
        const auto a=commandButtons[i-1].dst,b=commandButtons[i].dst;
        assert(a.y==b.y&&a.h==b.h&&a.w==b.w&&b.x-(a.x+a.w)==8);
    }
    const Box bottom[]={directToggle,runToggle,commandButtons[4].dst,commandButtons[5].dst};
    const Action actions[]={DirectToggle,RunToggle,Interact,ActionMode};
    for(int i=0;i<4;++i){
        const auto b=bottom[i];
        assert(b.y==216&&b.h==22&&b.x>=0&&b.x+b.w<=320&&b.y+b.h<=240);
        if(i)assert(b.x-(bottom[i-1].x+bottom[i-1].w)==4);
        for(int y=b.y;y<b.y+b.h;++y)for(int x=b.x;x<b.x+b.w;++x){
            assert(!controlPad.contains(x,y));
            for(const auto& tile:hudTiles)assert(!tile.dst.contains(x,y));
            assert(hit(x,y)==actions[i]);
            assert(at(actions[i],x,y)==actions[i]);
            ++n;
        }
    }
    assert(hit(210,220)==Interact&&hit(290,220)==ActionMode);
    assert(hit(280,20)==EndTurn&&hit(280,65)==EndCombat);
    for(bool swapped:{false,true}){
        const auto r=routeTouch(swapped,true,80,-80,24,-24,15);
        assert(r.cursor.x==3&&r.cursor.y==-3&&r.camera.x==0&&r.camera.y==0);
    }
    for(int y=0;y<240;++y)for(int x=0;x<320;++x){
        const int dx=x-cx,dy=y-cy;
        assert((hit(x,y,false)==Stick)==(dx*dx+dy*dy<=radius*radius));
        if(!controlPad.contains(x,y))assert(hit(x,y,false)==hit(x,y,true));
        ++n;
    }
    assert(hit(controlPad.x,controlPad.y,false)==None);
    assert(hit(cx,cy,false)==Stick);
    assert(at(Stick,cx,cy)==None);
    assert(at(DirectToggle,directToggle.x,directToggle.y)==DirectToggle);
    assert(at(RunToggle,runToggle.x,runToggle.y)==RunToggle);
    assert(at(Hud,0,0)==None);
    assert(pressedAction(true,Hud,0,0,300,430,true)==None);
    assert(pressedAction(true,Hud,100,180,0,380,true)==None);
    assert(at(Inventory,commandButtons[1].dst.x,commandButtons[1].dst.y)==None);
    puts("Touch press-state, drag-out, release, HUD geometry and combat gating: PASS");printf("%d pixel checks\n",n);
}
