#include "platform/ctr/ctr_combat_ui.h"
#include "platform/ctr/ctr_touch_play.h"
#include "platform/ctr/ctr_inventory_info.h"
#include "platform/ctr/ctr_hud_polish.h"
#include <cassert>
#include <cstdio>
using namespace fallout;
int main() {
    using namespace ctr_touch;
    const auto stats=hudTiles[StatsTile].dst;
    assert(combatToggle.x>=stats.x&&combatToggle.x+combatToggle.w<=stats.x+stats.w);
    assert(combatToggle.y>=stats.y&&combatToggle.y+combatToggle.h<=stats.y+20);
    for(const auto& cmd:combatButtons)assert(!combatToggle.contains(cmd.dst.x,cmd.dst.y));
    int n=0;
    for(int y=0;y<240;++y)for(int x=0;x<320;++x){
        Action expect=None;
        for(const auto& b:combatButtons)if(b.dst.contains(x,y)){
            assert(expect==None);expect=b.action;
            assert(!controlPad.contains(x,y));
            for(const auto& cmd:commandButtons)assert(!cmd.dst.contains(x,y));
            for(const auto& tile:hudTiles)if(&tile!=&hudTiles[0])assert(!tile.dst.contains(x,y));
        }
        for(bool square:{false,true}){
            assert(!combatCommand(hit(x,y,square,false)));
            assert(!combatCommand(hit(x,y,square,true,false)));
            assert((hit(x,y,square,true,false)==ToggleCombatLog)==combatToggle.contains(x,y));
            if(combatToggle.contains(x,y)){
                assert(hit(x,y,square,true,true)==ToggleCombatLog);
                assert(hit(x,y,square,false)==None);
                assert(!hudTiles[0].dst.contains(x,y));
                assert(!hudTiles[CombatTile].dst.contains(x,y));
                assert(pressedAction(true,ToggleCombatLog,x,y,0,0,true,square,false)==ToggleCombatLog);
                assert(pressedAction(true,ToggleCombatLog,x,y,0,0,false,square,false)==None);
            }
            assert((combatCommand(hit(x,y,square,true)))==(expect!=None));
            if(expect!=None){
                assert(hit(x,y,square,true)==expect);
                assert(pressedAction(true,expect,x,y,0,0,true,square)==expect);
                assert(pressedAction(true,expect,x,y,0,0,false,square)==None);
                assert(pressedAction(false,expect,x,y,0,0,true,square)==None);
            }
            ++n;
        }
    }
    using namespace ctr_combat_ui;
    // Test the exact renderer's original-art crop and nine-slice mapping.
    for(const auto crop:{LogMonitorCrop}){
        for(int y=0;y<MonitorHeight;++y)for(int x=0;x<MonitorWidth;++x){
            const int sx=ctr_inventory_info::sliceAxis(x,MonitorWidth,crop.w,MonitorLeft,MonitorRight,crop.l,crop.r);
            const int sy=ctr_inventory_info::sliceAxis(y,MonitorHeight,crop.h,MonitorTop,MonitorBottom,crop.t,crop.b);
            assert(sx>=0&&sx<crop.w&&sy>=0&&sy<crop.h);
            assert(monitorInterior(x,y)==(sx>=crop.l&&sx<crop.w-crop.r&&sy>=crop.t&&sy<crop.h-crop.b));
            assert(hudTiles[0].dst.contains(x,y));
            assert(!combatToggle.contains(x,y));
            for(const auto& b:combatButtons)assert(!b.dst.contains(x,y));
        }
    }
    for(int y=ReadoutY;y<ReadoutBottom;++y)for(int x=ReadoutX;x<ReadoutX+ReadoutWidth;++x)assert(monitorInterior(x,y));
    // Exercise the four-row text layout and the taller-font fallback.
    for(int count:{4,3})for(int line=1;line<=16;++line){
        const auto l=ctr_hud_polish::layout(ReadoutWidth,ReadoutBottom-ReadoutY,count,line,ReadoutWidth,1);
        assert(l.valid==(count*line<=ReadoutBottom-ReadoutY));
        if(!l.valid)continue;
        for(int row=0;row<count;++row)for(int y=ReadoutY+l.y+row*l.step;y<ReadoutY+l.y+row*l.step+line;++y)
            for(int x=ReadoutX;x<ReadoutX+(count==4&&row>=2?ShortReadoutWidth:l.width);++x){
                assert(monitorInterior(x,y));
                if(count==4&&ReadoutY+l.y+l.step+line<=ReticleY-ReticleRadius)assert(!reticlePixel(x,y));
            }
    }
    for(int y=ReticleY-ReticleRadius;y<=ReticleY+ReticleRadius;++y)
        for(int x=ReticleX-ReticleRadius;x<=ReticleX+ReticleRadius;++x)if(reticlePixel(x,y)){
            assert(monitorInterior(x,y));assert(x>=ReadoutX+ShortReadoutWidth);
        }
    assert(reticlePixel(ReticleX,ReticleY));
    puts("Live bezel crop, glass bounds, four-row readout and reticle separation: PASS");
    resetOverlay();assert(!overlay);selectOverlay(true);assert(overlay);selectOverlay(false);assert(!overlay);selectOverlay(true);assert(overlay);toggleOverlay();assert(!overlay);selectOverlay(false);selectOverlay(true);assert(!overlay);toggleOverlay();assert(overlay);selectOverlay(false);assert(overlay);resetOverlay();assert(!overlay);
    int shotCounts[8]{};
    for(int y=0;y<240;++y)for(int x=0;x<320;++x){
        int hit=shotHit(x,y);
        assert(hit>=-2&&hit<8);
        if(hit>=0){assert((hit>=4)==(x>=160));++shotCounts[hit];}
        assert((hit==-2)==(y>=ChoiceHeight));
        ++n;
    }
    for(int count:shotCounts)assert(count>3000);
    for(int i=0;i<4;++i){constexpr int row[]={32,98,161,226};const int y=(row[i]+10)*ChoiceHeight/SourceHeight;assert(shotHit(80,y)==i&&shotHit(240,y)==i+4);}
    for(int i=-1;i<10;++i){assert(cycleIndex(i,10,1)==(i+1)%10);assert(cycleIndex(i,10,-1)==(i<0?9:(i+9)%10));}
    assert(cycleIndex(-1,0,1)==-1);
    for(int ap=0;ap<=12;++ap)for(int cost=-1;cost<=15;++cost){
        int green=0,yellow=0;
        for(int i=0;i<12;++i){int v=lamp(i,ap,cost);green+=(v==1);yellow+=(v==2);}
        assert(green+yellow==ap);assert(yellow==(cost>=0&&cost<=ap?cost:0));
    }
    puts("Combat strip, release gating, aimed-shot regions, target cycling and AP preview: PASS");
    printf("%d pixel checks\n",n);
}
