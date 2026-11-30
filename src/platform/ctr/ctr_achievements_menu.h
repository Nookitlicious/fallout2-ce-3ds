#pragma once
#ifdef __3DS__
#include "ctr_achievements.h"
#include "ctr_achievement_art.h"
#include "ctr_controls_help.h"
namespace fallout { namespace ctr_ach {
inline void art(int win,int id,bool earned,int x,int y,int w,int h){
    FrmImage image;const int fid=artwork(id);
    if(fid<0||!image.lock(buildFid(OBJ_TYPE_SKILLDEX,fid,0,0,0))||!ctr_help::validImage(image))return;
    const int sw=image.getWidth(),sh=image.getHeight();const auto* src=image.getData();
    auto ink=[](unsigned char p){int c=Color2RGB(p);return std::max({(c>>10)&31,(c>>5)&31,c&31})<=9;};
    int l=sw,r=-1,t=sh,b=-1;for(int j=0;j<sh;++j)for(int i=0;i<sw;++i)if(ink(src[j*sw+i])){l=std::min(l,i);r=std::max(r,i);t=std::min(t,j);b=std::max(b,j);}
    if(r<l||b<t)return;
    const int cw=r-l+1,ch=b-t+1,dw=std::min(w,std::max(1,h*cw/ch)),dh=std::min(h,std::max(1,w*ch/cw));
    auto* dst=windowGetBuffer(win);const auto c=_colorTable[earned?992:448];
    for(int j=0;j<dh;++j)for(int i=0;i<dw;++i)if(ink(src[(t+j*ch/dh)*sw+l+i*cw/dw]))dst[(y+(h-dh)/2+j)*640+x+(w-dw)/2+i]=c;
}
inline constexpr int Rows=6;
inline void drawMenu(int win,const FrmImage& pip,const FrmImage& metal,const FrmImage& plate,int selected){
    using ctr_help::label;
    const int green=_colorTable[992],gold=_colorTable[18979],dark=_colorTable[0];
    const bool enabled=collectionAvailable();
    windowFill(win,0,0,640,480,dark);
    ctr_help::pipScreen(win,pip,120,0,400);ctr_help::controlPanel(win,metal);
    char str[96];
    label(win,140,30,360,19,"ACHIEVEMENTS",green,true);
    std::snprintf(str,sizeof(str),"UNLOCKED: %d / %d",enabled?ledger.total():0,Count);
    label(win,140,52,360,14,enabled?str:"MOD COLLECTION NOT AVAILABLE",green,true);
    if(enabled){
        windowFill(win,190,69,260,3,_colorTable[4228]);
        const int fill=260*ledger.total()/Count;
        if(fill>0)windowFill(win,190,69,fill,3,green);
    }
    if(enabled){
        const auto& d=defs[selected];const bool earned=ledger.unlocked(selected),secret=d.secret&&!earned;
        if(secret)label(win,149,91,128,36,"?",green,true);else art(win,selected,earned,148,78,130,111);
        label(win,286,79,204,18,secret?"HIDDEN ACHIEVEMENT":d.name,gold,true);
        std::string detail=secret?"Keep exploring.":d.description;
        // Wrap into at most three lines inside the CRT.
        const int old=fontGetCurrent();fontSetCurrent(101);int y=103;
        while(!detail.empty()&&y<151){size_t len=detail.size();while(len>1&&fontGetStringWidth(detail.substr(0,len).c_str())>200)--len;if(len<detail.size()){auto space=detail.rfind(' ',len);if(space!=std::string::npos&&space>0)len=space;}label(win,286,y,204,15,detail.substr(0,len).c_str(),green);detail.erase(0,len);while(!detail.empty()&&detail.front()==' ')detail.erase(0,1);y+=15;}fontSetCurrent(old);
        label(win,286,153,204,15,d.rank,gold);
        if(!secret){std::snprintf(str,sizeof(str),"%d / %d",ledger.entries[selected].best,d.target);label(win,286,170,204,14,str,green);windowFill(win,286,188,200,7,_colorTable[10570]);if(200*ledger.entries[selected].best/d.target>0)windowFill(win,286,188,200*ledger.entries[selected].best/d.target,7,green);}
        if(earned){const auto stamp=static_cast<std::time_t>(ledger.entries[selected].date);auto* tm=std::localtime(&stamp);if(tm&&std::strftime(str,sizeof(str),"Unlocked %Y-%m-%d",tm))label(win,286,200,204,13,str,green);}
        const int page=selected/Rows*Rows;
        for(int i=0;i<Rows&&page+i<Count;++i){const int id=page+i,y=248+i*28;ctr_help::settingsPlate(win,plate,170,y,300,26);const bool u=ledger.unlocked(id);label(win,180,y+6,235,15,defs[id].secret&&!u?"???":defs[id].name,id==selected?green:gold);label(win,415,y+6,45,15,u?"YES":"--",u?green:gold,true);if(id==selected){for(int x:{173,455}){windowFill(win,x,y+3,12,1,green);windowFill(win,x,y+22,12,1,green);}windowFill(win,173,y+3,1,20,green);windowFill(win,466,y+3,1,20,green);}}
    }else{label(win,140,108,360,17,"Vanilla achievement collection only.",green,true);label(win,140,132,360,17,"Mod saves are not scanned.",green,true);}
    if(storageError)label(win,170,420,300,13,"SD write failed - retrying",gold,true);
    else if(enabled&&!supported())label(win,170,420,300,13,"TRACKING OFF - COLLECTION RETAINED",gold,true);
    else {std::snprintf(str,sizeof(str),"PAGE %d / %d   D-PAD: SELECT",selected/Rows+1,(Count+Rows-1)/Rows);label(win,170,420,300,13,str,gold,true);}
    for(int i=0;i<3;++i){int x=170+i*101;ctr_help::settingsPlate(win,plate,x,440,98,32);label(win,x,449,98,15,i==0?"PREV":i==1?"NEXT":"BACK",gold,true);}
    windowRefresh(win);ctr_gfx_invalidate();
}
inline void showMenu(){
    if(screenGetWidth()!=640||screenGetHeight()!=480)return;
    if(collectionAvailable())load();
    const auto prevLayout=ctr_rectMap.main;const auto prevMode=ctr_input.mode;const bool hidden=cursorIsHidden();int mx,my;mouseGetPosition(&mx,&my);
    const int win=windowCreate(0,0,640,480,_colorTable[0],WINDOW_MODAL|WINDOW_MOVE_ON_TOP);if(win<0)return;
    mouseHideCursor();ctr_input.mode=DISPLAY_MODE_ADAPT;setActiveRectMap(DISPLAY_CONTROLS_HELP);ctr_input_sync_help_buttons();
    FrmImage pip,metal,plate;pip.lock(buildFid(OBJ_TYPE_INTERFACE,127,0,0,0));metal.lock(buildFid(OBJ_TYPE_INTERFACE,220,0,0,0));plate.lock(buildFid(OBJ_TYPE_INTERFACE,221,0,0,0));
    int selected=0;bool done=false;u32 previous=ctr_input.frame.kHeld;drawMenu(win,pip,metal,plate,selected);
    while(!done&&_game_user_wants_to_quit==0){sharedFpsLimiter.mark();const int key=inputGetInput();const u32 held=ctr_input.frame.kHeld,pressed=held&~previous;previous=held;const int old=selected;
        if(pressed&KEY_DUP)selected=std::max(0,selected-1);if(pressed&KEY_DDOWN)selected=std::min(Count-1,selected+1);if(pressed&KEY_DLEFT)selected=std::max(0,(selected/Rows-1)*Rows);if(pressed&KEY_DRIGHT)selected=std::min((Count-1)/Rows*Rows,(selected/Rows+1)*Rows);
        if((pressed&KEY_B)||key==KEY_ESCAPE)done=true;
        int x,y;if(ctr_input_take_help_touch(&x,&y)){if(x>=10&&x<310&&y>=8&&y<176){int row=(y-8)/28;selected=std::min(Count-1,selected/Rows*Rows+row);}else if(y>=200&&y<232&&x>=10&&x<310){if(x<108)selected=std::max(0,(selected/Rows-1)*Rows);else if(x>=111&&x<209)selected=std::min((Count-1)/Rows*Rows,(selected/Rows+1)*Rows);else if(x>=212)done=true;}}
        Gesture g;while(touch_get_gesture(&g)){}if(old!=selected)drawMenu(win,pip,metal,plate,selected);renderPresent();sharedFpsLimiter.throttle();}
    while(_game_user_wants_to_quit==0&&(ctr_input.frame.kHeld&(KEY_TOUCH|KEY_A|KEY_B))){sharedFpsLimiter.mark();inputGetInput();Gesture g;while(touch_get_gesture(&g)){}renderPresent();sharedFpsLimiter.throttle();}
    ctr_input_sync_help_buttons();windowDestroy(win);ctr_input.mode=prevMode;setActiveRectMap(prevLayout);_mouse_set_position(mx,my);if(!hidden)mouseShowCursor();ctr_gfx_invalidate();if(collectionAvailable())flush();
}
}}
#endif
