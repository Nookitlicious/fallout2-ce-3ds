#pragma once
#ifdef __3DS__
#include <3ds.h>
#include <sys/stat.h>
#include <vector>
#include "ctr_controls_help.h"
#include "ctr_update_state.h"
#include "ctr_achievements_menu.h"
namespace fallout { namespace ctr_update {
inline void showMenu(){
    if(screenGetWidth()!=640||screenGetHeight()!=480)return;
    const auto oldLayout=ctr_rectMap.main;const auto oldMode=ctr_input.mode;const bool hidden=cursorIsHidden();int mx,my;mouseGetPosition(&mx,&my);
    const int win=windowCreate(0,0,640,480,_colorTable[0],WINDOW_MODAL|WINDOW_MOVE_ON_TOP);if(win<0)return;
    mouseHideCursor();ctr_input.mode=DISPLAY_MODE_ADAPT;setActiveRectMap(DISPLAY_CONTROLS_HELP);ctr_input_sync_help_buttons();
    FrmImage pip,metal,plate;pip.lock(buildFid(OBJ_TYPE_INTERFACE,127,0,0,0));metal.lock(buildFid(OBJ_TYPE_INTERFACE,220,0,0,0));plate.lock(buildFid(OBJ_TYPE_INTERFACE,221,0,0,0));
    initChannel();pollCheck();const auto base=currentBase;bool done=false;int selected=0,notesPage=0;u32 prev=ctr_input.frame.kHeld;std::string status=checkStatus;
    auto draw=[&](unsigned progress=0,unsigned total=0){using ctr_help::label;const int green=_colorTable[992],gold=_colorTable[18979];windowFill(win,0,0,640,480,_colorTable[0]);ctr_help::pipScreen(win,pip,120,0,400);ctr_help::controlPanel(win,metal);
        label(win,140,30,360,18,"PIP-BOY 2000 / SOFTWARE UPDATE",green,true);char b[120];
        ctr_ach::art(win,ctr_ach::Geck,true,145,52,85,76);
        std::snprintf(b,sizeof(b),"INSTALLED BUILD: %u",Build);label(win,237,54,257,14,b,green);
        if(available()){std::snprintf(b,sizeof(b),"AVAILABLE BUILD: %u",currentFeed.manifest.build);label(win,237,72,257,14,b,gold);label(win,237,89,257,13,currentFeed.manifest.tag.c_str(),green);
            std::snprintf(b,sizeof(b),"CIA %u KiB / 3DSX %u KiB",(currentFeed.manifest.cia.size+1023)/1024,(currentFeed.manifest.homebrew.size+1023)/1024);label(win,237,105,257,13,b,green);}
        else label(win,237,72,257,14,base.empty()?"PUBLIC CHANNEL":"LOCAL TEST CHANNEL",gold);
        label(win,140,129,360,14,status.c_str(),green,true);
        if(total){windowFill(win,155,151,330,8,_colorTable[4228]);if(progress)windowFill(win,155,151,int(uint64_t(progress)*330/total),8,green);std::snprintf(b,sizeof(b),"%lu / %lu KiB",(unsigned long)(progress/1024),(unsigned long)(total/1024));label(win,140,167,360,14,b,green,true);}
        else {std::vector<std::string> lines;const int old=fontGetCurrent();fontSetCurrent(101);std::istringstream in(currentFeed.notes);std::string line;
            while(std::getline(in,line)){while(!line.empty()){size_t n=line.size();while(n>1&&fontGetStringWidth(line.substr(0,n).c_str())>340)--n;if(n<line.size()){auto space=line.rfind(' ',n);if(space!=std::string::npos&&space>0)n=space;}lines.push_back(line.substr(0,n));line.erase(0,n);while(!line.empty()&&line.front()==' ')line.erase(0,1);} }fontSetCurrent(old);
            int pages=std::max(1,int((lines.size()+3)/4));notesPage=std::clamp(notesPage,0,pages-1);std::snprintf(b,sizeof(b),"WHAT'S NEW  %d/%d",notesPage+1,pages);label(win,140,145,360,13,b,gold,true);
            for(int i=0;i<4&&notesPage*4+i<int(lines.size());++i)label(win,150,160+i*13,340,13,lines[notesPage*4+i].c_str(),green);
            if(lines.empty())label(win,150,166,340,14,"No release notes available",green,true);}
        const char* labels[]={"CHECK FOR UPDATES","DOWNLOAD CIA","DOWNLOAD 3DSX","PREV NOTES","NEXT NOTES","BACK"};
        for(int i=0;i<6;++i){const int x=172+(i%2)*150,y=258+(i/2)*66;ctr_help::settingsPlate(win,plate,x,y,146,58);label(win,x+3,y+20,140,18,labels[i],i==selected?green:gold,true);}windowRefresh(win);ctr_gfx_invalidate();};
    draw();while(!done&&_game_user_wants_to_quit==0){sharedFpsLimiter.mark();int key=inputGetInput();u32 held=ctr_input.frame.kHeld,pressed=held&~prev;prev=held;int action=-1;
        if(pollCheck()){status=checkStatus;notesPage=0;draw();}
        if(pressed&KEY_DUP){selected=std::max(0,selected-2);draw();}if(pressed&KEY_DDOWN){selected=std::min(5,selected+2);draw();}if(pressed&KEY_DLEFT){selected=std::max(0,selected-1);draw();}if(pressed&KEY_DRIGHT){selected=std::min(5,selected+1);draw();}if(pressed&KEY_A)action=selected;if((pressed&KEY_B)||key==KEY_ESCAPE)done=true;
        int x,y;if(ctr_input_take_help_touch(&x,&y)&&x>=12&&x<308&&y>=18&&y<208&&((y-18)%66)<58&&((x-12)%150)<146){action=((y-18)/66)*2+(x-12)/150;selected=action;}
        Gesture g;while(touch_get_gesture(&g)){}if(action==5)done=true;
        if(!done&&action>=0&&action<5){
            if(action==0){
                if(base.empty()){
                    status="Checking GitHub... B: cancel";draw();renderPresent();u64 lastDraw=0;
                    auto tick=[&](unsigned){const u64 nowMs=osGetTime();if(!lastDraw||nowMs-lastDraw>=100){draw();renderPresent();lastDraw=nowMs;}inputGetInput();u32 now=ctr_input.frame.kHeld;bool cancel=(now&KEY_B)&&!(prev&KEY_B);prev=now;return !cancel&&_game_user_wants_to_quit==0&&aptMainLoop();};
                    checkPublic(tick);status=checkStatus;notesPage=0;
                }else{startCheck();status=checkStatus;}
            }
            else if(action==3){notesPage=std::max(0,notesPage-1);}
            else if(action==4){++notesPage;}
            else if(checkInProgress())status="Wait for update check";
            else if(!available()||!fresh)status="Check for updates before downloading";
            else {const auto& manifest=currentFeed.manifest;unsigned total=(action==1?manifest.cia:manifest.homebrew).size;
                u64 lastDraw=0;auto tick=[&](unsigned received){const u64 nowMs=osGetTime();if(!lastDraw||nowMs-lastDraw>=100){draw(received,total);renderPresent();lastDraw=nowMs;}inputGetInput();u32 now=ctr_input.frame.kHeld;bool cancel=(now&KEY_B)&&!(prev&KEY_B);prev=now;return !cancel&&_game_user_wants_to_quit==0&&aptMainLoop();};
                status="Downloading... B: cancel";download(manifest,action==1,base,tick,status);}
            ctr_input_sync_help_buttons();prev=ctr_input.frame.kHeld;draw();}
        renderPresent();sharedFpsLimiter.throttle();}
    while(_game_user_wants_to_quit==0&&(ctr_input.frame.kHeld&(KEY_TOUCH|KEY_A|KEY_B))){sharedFpsLimiter.mark();inputGetInput();Gesture g;while(touch_get_gesture(&g)){}renderPresent();sharedFpsLimiter.throttle();}
    ctr_input_sync_help_buttons();windowDestroy(win);ctr_input.mode=oldMode;setActiveRectMap(oldLayout);_mouse_set_position(mx,my);if(!hidden)mouseShowCursor();ctr_gfx_invalidate();
}
}}
#endif
