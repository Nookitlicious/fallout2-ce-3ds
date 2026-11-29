#include "platform/ctr/ctr_gameplay_shortcuts.h"
#include "platform/ctr/ctr_advanced_controls.h"
#include <cassert>
#include <cstdio>
using namespace fallout;
int main() {
    using namespace ctr_gameplay;
    Chord c;
    assert(!c.update(true,false,false,false,true).consume);
    assert(c.update(true,true,false,false,true).action==Action::None);
    assert(c.update(true,true,false,true,true).action==Action::Save);
    assert(c.update(true,true,false,true,true).action==Action::None);
    assert(c.update(true,false,false,true,true).action==Action::None);
    assert(c.update(true,false,false,true,true).consume);
    assert(c.update(true,false,false,false,true).consume);
    assert(!c.update(true,false,false,false,true).consume);
    assert(c.update(true,true,false,false,true).consume);
    assert(c.update(true,true,true,false,true).action==Action::Load);
    assert(c.update(false,true,true,false,true).consume);
    assert(c.update(false,false,false,false,true).consume);
    assert(!c.update(false,false,false,false,true).consume);
    c.update(true,true,false,false,true);
    assert(c.update(true,false,false,false,true).action==Action::Pause);
    c.update(true,true,false,false,true);
    assert(c.update(true,true,true,true,true).action==Action::None);
    assert(c.update(true,false,false,false,true).action==Action::None);
    c.update(true,true,false,false,false);
    assert(c.update(true,true,false,true,false).action==Action::None);
    assert(c.update(true,false,false,false,false).action==Action::None);
    for(int max=0;max<=240;max+=8) for(int off=0;off<=max;++off) for(int player=-80;player<=720;player+=4) {
        const auto r=followAxis(player,off,400,max,32,6);
        assert(r.offset>=0&&r.offset<=max&&std::abs(r.offset-off)<=12);
        assert(r.scroll>=-1&&r.scroll<=1);
        if(r.scroll>0)assert(r.offset==max || (r.offset>=32&&r.offset>=max-36));
        if(r.scroll<0)assert(r.offset==0 || (max-r.offset>=32&&r.offset<=36));
        if(std::abs(player-off-200)<=25)assert(r.offset==off&&r.scroll==0);
    }
    assert(followAxis(226,0,400,240,32,5).offset==1);
    assert(followAxis(400,0,400,240,32,5).offset==10);
    // Running ahead makes the camera catch up without exceeding its cap.
    int offset=0, player=200;
    for(int i=0;i<32;++i){player+=5;offset=followAxis(player,offset,400,240,32,followStep(16,100)).offset;}
    assert(player-offset-200<=45);
    const auto wide=followViewport(633,380);
    assert(wide.width<=600&&wide.height<=348&&wide.width>0&&wide.height>0);
    const auto small=followViewport(400,240);assert(small.width==400&&small.height==240);
    assert(followStep(16,100)==5&&followStep(5000,150)==20);
    assert(followAxis(500,180,400,216,32,6).scroll==1);
    assert(followAxis(50,36,400,216,32,6).scroll==-1);
    assert(followAxis(300,0,400,0,32,4).scroll==1);
    assert(followAxis(200,0,400,0,32,4).scroll==0);
    ctr_advanced::Values a{25,140,60,true,false},b;
    auto* f=std::tmpfile();assert(f);assert(ctr_advanced::writeSettings(f,a));std::rewind(f);char line[64];
    while(std::fgets(line,sizeof(line),f))ctr_advanced::readSetting(b,line);
    std::fclose(f);assert(a==b);
    assert(!ctr_advanced::Values{}.follow&&ctr_advanced::Values{}.rememberZoom);
    std::puts("PASS: shortcut one-shot, shoulder suppression, modal release, combat gate, bounded camera follow and settings round trip");
}
