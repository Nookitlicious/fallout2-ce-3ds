#ifndef FALLOUT_CTR_CONTROLS_HELP_H
#define FALLOUT_CTR_CONTROLS_HELP_H

#include "ctr_visual_filter.h"

#include <algorithm>
#include <array>
#include <string>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include "art.h"
#include "color.h"
#include "game.h"
#include "input.h"
#include "kb.h"
#include "mouse.h"
#include "obj_types.h"
#include "svga.h"
#include "skill.h"
#include "stat.h"
#include "perk.h"
#include "text_font.h"
#include "touch.h"
#include "window_manager.h"
#include "ctr_gfx.h"
#include "ctr_input.h"
#include "ctr_cursor_speed.h"
#include "ctr_preference_switch.h"
#include "ctr_rectmap.h"
#include "ctr_touch_play.h"
#include "ctr_original_hud_buttons.h"

namespace fallout {
namespace ctr_help {
struct Page { const char* title; const char* button; std::array<const char*, 8> lines; };
inline constexpr Page pages[] = {
    {"GENERAL GAMEPLAY", "GENERAL", {"Circle Pad: Move cursor", "D-pad: Pan camera", "R: Interact / left-click", "L: Change cursor / right-click", "A: Switch screen focus", "SELECT: Change screen layout", "SELECT + Up/Down: Zoom", "3D slider: Zoom; Touch: UI"}},
    {"COMBAT & MOVEMENT", "COMBAT", {"L: Change cursor mode", "Point at a tile and press R.", "Movement uses AP in combat.", "Tap the weapon to attack.", "Select a target with R.", "Check AP before an action.", "Tap END TURN when finished.", "Equip weapons in inventory."}},
    {"WORLD MAP", "WORLD MAP", {"D-pad: Pan map", "Circle Pad: Move cursor", "A / R: Select destination", "X: Enter known location", "Y: Switch town / world map", "SELECT: Swap screens", "Entrances: D-pad select/page", "A confirms; B / X returns"}},
    {"INVENTORY", "INVENTORY", {"Touch INV to open inventory.", "Touch to select items.", "Drag items into equip slots.", "Check item weight / quantity.", "L: Change cursor mode", "Use equipped items in game.", "Check your carry weight.", "Tap DONE to close inventory."}},
    {"DIALOGUE", "DIALOGUE", {"Talk with interaction cursor.", "Touch a response; PREV/NEXT if shown.", "Read the NPC reply on top.", "Tap REVIEW for dialogue log.", "D-pad / Circle Pad: Scroll", "B: Close dialogue review", "Tap BARTER when available.", "Use speech to avoid some fights."}},
    {"CHARACTER & PIP-BOY", "CHARACTER", {"Touch CHAR for character stats.", "D-pad Up/Down: Scroll", "R / L: Left / right-click", "A / B: Confirm / close dialogs", "Touch PIP to open Pip-Boy.", "Circle Pad / D-pad: Cursor", "A / R: Select Pip-Boy entry", "Touch the displayed buttons."}},
    {"BEGINNER TIPS", "BEGINNER TIPS", {"Talk to people for quests.", "Save often in multiple slots.", "L: Switch cursor modes", "Use the skill menu for actions.", "Pip-Boy shows quest progress.", "Keep enough AP to move.", "You can avoid some fights.", "Options > Controls: This guide"}},
    {"MODS & INSTALL", "MODS & INSTALL", {"Mods are downloaded separately.", "Use the GitHub install guide.", "Et Tu / Nevada / Sonora: games", "UPU: Fallout 2 enhancements", "Install each in its own profile.", "Select mod, then relaunch.", "Profiles keep separate saves.", "Some PC mods are incompatible."}},
    {"ADVANCED SETTINGS", "ADVANCED", {"Options > Control Settings", "L / R: Change settings tab", "PRESETS: Choose Touch Play", "Knob: Joystick / Touch Pad", "Cursor: 50 / 150 / 250%", "ADVANCED: Deadzone / camera", "Movement: DIRECT sensitivity", "RESET twice; APPLY to save"}},
    {"GAMEPLAY OPTIONS", "GAMEPLAY", {"Hold START, then tap R: Save", "Hold START, then tap L: Load", "Confirm before quick load", "GAMEPLAY: Camera follow", "Manual pan overrides follow", "Remember Zoom: Last zoom", "Achievements: Gameplay tab", "Notices can be disabled"}},
    {"NEW 3DS CONTROLS", "NEW 3DS", {"", "", "", "", "A still switches focus.", "Circle Pad still moves cursor.", "D-pad overrides C-stick.", "Settings: ddraw.ini"}},
};
inline constexpr int kPageCount = sizeof(pages)/sizeof(pages[0]);
inline constexpr int kTopX = 120, kBottomX = 160, kBottomY = 240;
struct Hit { int x,y,w,h; };
template <size_t N> inline constexpr bool settingsRowsValid(const Hit (&rows)[N]) {
    for(size_t i=0;i<N;++i){const auto a=rows[i];
        if(a.x<0||a.y<23||a.w<=0||a.h<=0||a.x+a.w>320||a.y+a.h>228)return false;
        for(size_t j=0;j<i;++j){const auto b=rows[j];
            if(a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h)return false;
        }
    }
    return true;
}
inline constexpr Hit choiceRect(int index, int count) {
    if(count>9)return {12+(index%2)*152,32+(index/2)*30,144,26};
    if (index == count) return {count == 9 ? 164 : 88, 180, 144, 30};
    return {12 + (index % 2)*152, 36 + (index/2)*36, 144, 30};
}
inline constexpr bool guideLayoutValid(int count) {
    for(int i=0;i<=count;++i){const auto a=choiceRect(i,count);if(a.x<0||a.y<0||a.x+a.w>320||a.y+a.h>219)return false;for(int j=0;j<i;++j){const auto b=choiceRect(j,count);if(a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h)return false;}}return true;
}
static_assert(guideLayoutValid(kPageCount)&&guideLayoutValid(kPageCount-1),"Guide buttons must fit both models");
inline int touchChoice(int x, int y, int count) {
    for (int i=0;i<=count;++i) {
        const auto r=choiceRect(i,count);
        if(x>=r.x && x<r.x+r.w && y>=r.y && y<r.y+r.h) return i;
    }
    return -1;
}
inline int cardId(int page) {
    // Same original skilldex artwork used by the character editor.
    switch(page) {
        case 0: return statGetFrmId(STAT_AGILITY);
        case 1: return skillGetFrmId(SKILL_SMALL_GUNS);
        case 2: return skillGetFrmId(SKILL_OUTDOORSMAN);
        case 3: return perkGetFrmId(PERK_PACK_RAT);
        case 4: return skillGetFrmId(SKILL_SPEECH);
        case 5: return statGetFrmId(STAT_STRENGTH);
        case 6: return statGetFrmId(STAT_INTELLIGENCE);
        case 7: return skillGetFrmId(SKILL_REPAIR);
        case 10: return skillGetFrmId(SKILL_SCIENCE);
        default: return -1;
    }
}
inline void label(int win, int x, int y, int width, int maxHeight, const char* value, int color, bool centered=false) {
    const int old = fontGetCurrent();
    for (int font : {101, 103, 100, 0}) {
        fontSetCurrent(font);
        if (fontGetLineHeight() > 0 && fontGetLineHeight() <= maxHeight && fontGetStringWidth(value) <= width) break;
    }
    if (fontGetLineHeight() > 0 && fontGetLineHeight() <= maxHeight && fontGetStringWidth(value) <= width) {
        if (centered) x += (width-fontGetStringWidth(value))/2;
        windowDrawText(win,value,fontGetStringWidth(value),x,y,color | 0x02000000);
    }
    fontSetCurrent(old);
}
// Map the genuine Pip-Boy screen and bezel together. Keep the outer
// edges intact and compress only the center; never tile the curved bezel.
inline int insetAxis(int pos,int dest,int src,int first,int last) {
    if(pos<first) return pos;
    if(pos>=dest-last) return src-(dest-pos);
    return first+(pos-first)*(src-first-last)/(dest-first-last);
}
inline bool validImage(const FrmImage& image) {
    return image.isLocked() && image.getWidth()>0 && image.getHeight()>0;
}
inline void pipScreen(int win,const FrmImage& pip,int x,int y,int w,bool extraContrast=false) {
    // Original pipboy.cc defines the CRT content at (254,46), 374x410.
    // Crop (240,20)..(640,480), preserving 14/12px horizontal and
    // 26/24px vertical borders. Content then occupies y=26..215.
    windowFill(win,x,y,w,240,_colorTable[10570]);
    if(!validImage(pip) || pip.getWidth()!=640 || pip.getHeight()!=480) {
        windowFill(win,x+14,y+26,w-26,190,_colorTable[0]);
        return;
    }
    auto* dst=windowGetBuffer(win); const auto* src=pip.getData();
    // Tint only the original CRT glass. Retain its texture and every bezel pixel.
    unsigned char glass[256];
    for(int i=0;i<256;++i){
        const int rgb=Color2RGB(i);
        const int factor=extraContrast?2:3;
        const int r=((rgb>>10)&31)*factor/5,g=((rgb>>5)&31)*factor/5,b=(rgb&31)*factor/5;
        glass[i]=_colorTable[(r<<10)|(g<<5)|b];
    }
    for(int j=0;j<240;++j) for(int i=0;i<w;++i){
        const int sy=20+insetAxis(j,240,460,26,24),sx=240+insetAxis(i,w,400,14,12);
        const auto px=src[sy*640+sx];
        dst[(y+j)*640+x+i]=(sx>=254&&sx<628&&sy>=46&&sy<456)?glass[px]:px;
    }
}
// A physical control panel, not a second CRT. The original Options
// casing is bare metal; retain its edges while resampling the interior.
inline void controlPanel(int win,const FrmImage& panel) {
    windowFill(win,kBottomX,kBottomY,320,240,_colorTable[10570]);
    if(!validImage(panel)) return;
    const int sw=panel.getWidth(),sh=panel.getHeight();
    const int cx=std::min(12,sw/3),cy=std::min(12,sh/3);
    auto* dst=windowGetBuffer(win); const auto* src=panel.getData();
    for(int j=0;j<240;++j) for(int i=0;i<320;++i) {
        const int sx=insetAxis(i,320,sw,cx,cx);
        const int sy=insetAxis(j,240,sh,cy,cy);
        dst[(kBottomY+j)*640+kBottomX+i]=src[sy*sw+sx];
    }
}
inline void buttonArt(int win,const FrmImage& image,int x,int y,int w,int h,bool selected) {
    if(!validImage(image)) {
        windowFill(win,x,y,w,h,_colorTable[10570]);
        windowFill(win,x+1,y+1,w-2,h-2,_colorTable[0]);
    } else {
        auto* dst=windowGetBuffer(win);
        // Exact original button pixels, resampled just to the final touch size.
        for(int j=0;j<h;++j) for(int i=0;i<w;++i) {
            const auto px=image.getData()[(j*image.getHeight()/h)*image.getWidth()+i*image.getWidth()/w];
            if(px!=0) dst[(y+j)*640+x+i]=px;
        }
    }
    if(selected) {
        const int green=_colorTable[992];
        windowFill(win,x,y,w,1,green); windowFill(win,x,y+h-1,w,1,green);
        windowFill(win,x,y,1,h,green); windowFill(win,x+w-1,y,1,h,green);
    }
}
// Preserve the original raised edges instead of stretching them with the face.
inline void settingsPlate(int win,const FrmImage& art,int x,int y,int w,int h) {
    if(!validImage(art) || art.getWidth()<3 || art.getHeight()<3) {
        buttonArt(win,art,x,y,w,h,false);
        return;
    }
    const int sw=art.getWidth(),sh=art.getHeight();
    const int ex=std::min({4,sw/3,w/3}),ey=std::min({3,sh/3,h/3});
    auto* dst=windowGetBuffer(win); const auto* src=art.getData();
    for(int j=0;j<h;++j) for(int i=0;i<w;++i) {
        const auto px=src[insetAxis(j,h,sh,ey,ey)*sw+insetAxis(i,w,sw,ex,ex)];
        if(px!=0) dst[(y+j)*640+x+i]=px;
    }
}
// Full original master-volume preference panel, without its runtime labels.
// Keep the y axis at native scale. Stretch only the track/face horizontally;
// the 10px side borders stay intact. Track source: x384..623, y196..207.
inline void settingsSliderPanel(int win,const FrmImage& prefs,const FrmImage& fallback,int x,int y,int w,int h) {
    constexpr int sx=374,sy=161,sw=260,sh=51,edge=10;
    if(h!=sh || w<=2*edge || !validImage(prefs) || prefs.getWidth()<sx+sw || prefs.getHeight()<sy+sh) {
        settingsPlate(win,fallback,x,y,w,h);
        windowFill(win,x+edge,y+35,w-2*edge,12,_colorTable[0]);
        windowFill(win,x+edge,y+40,w-2*edge,2,_colorTable[10570]);
        return;
    }
    auto* dst=windowGetBuffer(win); const auto* src=prefs.getData();
    const int stride=prefs.getWidth();
    for(int j=0;j<h;++j) for(int i=0;i<w;++i)
        dst[(y+j)*640+x+i]=src[(sy+j)*stride+sx+insetAxis(i,w,sw,edge,edge)];
}
inline bool drawCard(int win,int page,int x,int y,int w,int h) {
    FrmImage card;
    const int id=cardId(page);
    if(id<0 || !card.lock(buildFid(OBJ_TYPE_SKILLDEX,id,0,0,0)) || !validImage(card)) return false;
    const int sw=card.getWidth(),sh=card.getHeight();
    // Original card art is ink on pale paper. Recolor only its dark ink to
    // terminal green, retaining the original drawing and its aspect ratio.
    auto ink=[](unsigned char px){ const int rgb=Color2RGB(px); return std::max({(rgb>>10)&31,(rgb>>5)&31,rgb&31})<=9; };
    int l=sw,t=sh,r=-1,b=-1;
    for(int j=0;j<sh;++j) for(int i=0;i<sw;++i) if(ink(card.getData()[j*sw+i])) {l=std::min(l,i);r=std::max(r,i);t=std::min(t,j);b=std::max(b,j);}
    if(r<l || b<t) return false;
    const int cw=r-l+1,ch=b-t+1;
    const int dw=std::min(w,std::max(1,h*cw/ch)),dh=std::min(h,std::max(1,w*ch/cw));
    auto* dst=windowGetBuffer(win); const int green=_colorTable[992];
    for(int j=0;j<dh;++j) for(int i=0;i<dw;++i)
        if(ink(card.getData()[(t+j*ch/dh)*sw+l+i*cw/dw])) dst[(y+(h-dh)/2+j)*640+x+(w-dw)/2+i]=green;
    return true;
}
// Draw all previews from the real HUD tile rectangles and original interface
// artwork. These remain schematic previews, not captured gameplay frames.
inline void touchHudPreview(int win,int x,int y,int w,int h,const FrmImage& hud,const FrmImage& mapFace,bool square,bool detailed) {
    using namespace ctr_touch;
    const int metal=_colorTable[10570],black=_colorTable[0],green=_colorTable[992],ivory=_colorTable[32747];
    auto scale=[&](const Box& b){return Box{x+b.x*w/320,y+b.y*h/240,(b.x+b.w)*w/320-b.x*w/320,(b.y+b.h)*h/240-b.y*h/240};};
    auto* out=windowGetBuffer(win);
    windowFill(win,x,y,w,h,metal);
    for(const auto& t:hudTiles){
        const auto b=scale(t.dst);const int sy=t.src.y-380;
        if(b.w<=0||b.h<=0)continue;
        if(validImage(hud)&&t.src.x>=0&&t.src.x<hud.getWidth()&&sy>=0&&sy<hud.getHeight()){
            const int sw=std::min(t.src.w,hud.getWidth()-t.src.x),sh=std::min(t.src.h,hud.getHeight()-sy);
            for(int j=0;j<b.h;++j)for(int i=0;i<b.w;++i)
                out[(b.y+j)*640+b.x+i]=hud.getData()[(sy+j*sh/b.h)*hud.getWidth()+t.src.x+i*sw/b.w];
        }else windowFill(win,b.x,b.y,b.w,b.h,black);
    }
    auto plate=[&](const Box& original,const char* name,bool red){
        const auto b=scale(original);if(b.w<=0||b.h<=0)return;
        if(!ctr_original_hud::paint(out+b.y*640+b.x,640,b.w,b.h,mapFace,true))
            windowFill(win,b.x,b.y,b.w,b.h,black);
        if(red&&b.w>2&&b.h>2){
            for(int j=1;j<b.h-1;++j)for(int i=1;i<b.w-1;++i){
                auto& px=out[(b.y+j)*640+b.x+i];const int rgb=Color2RGB(px);
                const int r=std::min(31,7+((rgb>>10)&31));
                px=_colorTable[(r<<10)|(((rgb>>5)&31)/4<<5)|((rgb&31)/4)];
            }
        }
        if(detailed&&b.w>4&&b.h>4)label(win,b.x+1,b.y+1,b.w-2,b.h-2,name,ivory,true);
    };
    for(const auto& key:commandButtons)plate(key.dst,key.label,key.action==Interact||key.action==ActionMode);
    plate(directToggle,"DIRECT",false);plate(runToggle,"AUTO RUN",false);
    const auto b=scale(controlPad);
    if(b.w>0&&b.h>0){
        for(int j=0;j<b.h;++j)for(int i=0;i<b.w;++i){
            const int dx=(2*i+1-b.w)*radius/b.w,dy=(2*j+1-b.h)*radius/b.h;
            const int ax=std::abs(dx),ay=std::abs(dy),edge=std::max(ax,ay),d=dx*dx+dy*dy;
            if(square){
                const bool arrow=(ax<=4&&ay>=15)||(ay<=4&&ax>=15)||(std::abs(ax-ay)<=3&&edge>=16&&edge<=28);
                out[(b.y+j)*640+b.x+i]=edge>=radius-4?metal:arrow?green:_colorTable[132];
            }else if(d<=radius*radius){
                out[(b.y+j)*640+b.x+i]=d>=(radius-4)*(radius-4)?metal:d<=14*14?_colorTable[(10<<10)|(9<<5)|7]:_colorTable[4228];
            }
        }
    }
}
inline bool drawTouchPlayCard(int win,int x,int y,const FrmImage& hud,const FrmImage& mapFace) {
    constexpr int width=144,height=108;
    label(win,x,y,width,14,"TOUCH PLAY",_colorTable[(28<<10)|(21<<5)|8],true);
    touchHudPreview(win,x,y+16,width,height,hud,mapFace,ctrTouchSquarePad(),true);
    return true;
}
// Two-screen layout thumbnails. The gameplay scene is a schematic, while
// HUD portions use the original interface FRM and the actual Touch Play boxes.
// Drawing directly into the modal avoids screenshots, extra files and GPU state.
inline void presetPreview(int win,int preset,int x,int y,int w,int h,const FrmImage& hud,const FrmImage& mapFace,bool square=ctrTouchSquarePad()) {
    const bool sideBySide=h<50;
    const int topH=sideBySide?std::min(h,(w-3)/3):(h-3)/2;
    const int botH=sideBySide?topH:h-3-topH;
    const int tw=std::min(w,topH*5/3),bw=std::min(w,botH*4/3);
    const int ty=sideBySide?y+(h-topH)/2:y;
    const int tx=sideBySide?x+(w-tw-bw-3)/2:x+(w-tw)/2;
    const int bx=sideBySide?tx+tw+3:x+(w-bw)/2, by=sideBySide?ty:y+topH+3;
    const int metal=_colorTable[10570],black=_colorTable[0];
    auto screen=[&](int sx,int sy,int sw,int sh,bool game){
        windowFill(win,sx,sy,sw,sh,metal);
        windowFill(win,sx+1,sy+1,sw-2,sh-2,black);
        if(game){
            // Isometric ground and character marker, not a fabricated screenshot.
            windowFill(win,sx+2,sy+2,sw-4,sh-4,_colorTable[(9<<10)|(8<<5)|5]);
            auto* out=windowGetBuffer(win);
            for(int j=2;j<sh-2;++j)for(int i=2;i<sw-2;++i)
                if((i+2*j)%9==0||(i-2*j+sh*2)%9==0)out[(sy+j)*640+sx+i]=_colorTable[(12<<10)|(10<<5)|7];
            const int mx=sx+sw/2,my=sy+sh/2;
            windowFill(win,mx-1,my-2,3,4,_colorTable[(6<<10)|(12<<5)|23]);
            windowFill(win,mx,my-3,1,2,_colorTable[(27<<10)|(21<<5)|10]);
        }
    };
    screen(tx,ty,tw,topH,preset!=1);
    screen(bx,by,bw,botH,preset==1);
    const int hx=preset==1?tx+2:bx+2,hy=preset==1?ty+2:by+2;
    const int hw=(preset==1?tw:bw)-4,hh=(preset==1?topH:botH)-4;
    auto tile=[&](int sx,int sy,int sw,int sh,int dx,int dy,int dw,int dh){
        if(dw<=0||dh<=0)return;
        if(validImage(hud)&&sx>=0&&sy>=0&&sx<hud.getWidth()&&sy<hud.getHeight()) {
            sw=std::min(sw,hud.getWidth()-sx);sh=std::min(sh,hud.getHeight()-sy);
            auto* out=windowGetBuffer(win);const auto* in=hud.getData();const int stride=hud.getWidth();
            for(int j=0;j<dh;++j)for(int i=0;i<dw;++i)
                out[(dy+j)*640+dx+i]=in[(sy+j*sh/dh)*stride+sx+i*sw/dw];
        }else windowFill(win,dx,dy,dw,dh,metal);
    };
    if(preset==2) {
        touchHudPreview(win,hx,hy,hw,hh,hud,mapFace,square,false);
    }else {
        // Classic and Alternative both have the real two-row HUD, but on
        // opposite screens. The gameplay schematic makes this unmistakable.
        const int row=hh/2,left=hw*206/326;
        tile(0,0,206,99,hx,hy,left,row);
        tile(520,0,120,99,hx+left,hy,hw-left,row);
        tile(206,0,314,99,hx,hy+row,hw,hh-row);
    }

}
inline void draw(int win, const FrmImage& pip, const FrmImage& panel, const FrmImage& up, const FrmImage& down,
    const FrmImage& lampUp, const FrmImage& lampDown, const FrmImage& previewHud, const FrmImage& previewMap, int selected, int opened, int count, bool shoulder, bool stick) {
    const int black=_colorTable[0], green=_colorTable[992], bright=_colorTable[32747];
    windowFill(win,0,0,640,480,black);
    pipScreen(win,pip,kTopX,0,400,ctrAdvancedControls().enhancedVisuals&&ctrAdvancedControls().enhancedContrast);
    // Draw directly on the original CRT, with a safe inset for its curves.
    // No opaque rectangle may overlap the bezel.
    label(win,kTopX+30,31,340,15,"PIP-BOY 2000 / FIELD MANUAL",bright,true);
    windowFill(win,kTopX+30,48,340,1,green);
    label(win,kTopX+30,52,340,15,pages[opened].title,green,true);
    bool hasCard=false;
    if(opened==0) {
        if(ctrTouchPlay()) hasCard=drawTouchPlayCard(win,kTopX+222,79,previewHud,previewMap);
        if(!hasCard) {
            // All presets have a layout picture, even before entering gameplay.
            presetPreview(win,ctrControlPreset(),kTopX+252,76,112,116,previewHud,previewMap);
            label(win,kTopX+252,194,112,11,ctrAlternativeControls()?"GAME BOTTOM":"GAME TOP",green,true);
            hasCard=true;
        }
    } else hasCard=drawCard(win,opened,kTopX+279,79,89,112);
    const char* touchGeneral[]={(!ctrDirectMovement()&&ctrTouchControlsSwapped())?(ctrTouchSquarePad()?"Touch pad: Camera":"Touch stick: Camera"):(ctrTouchSquarePad()?"Touch pad: Cursor":"Touch stick: Cursor"),ctrDirectMovement()?"Circle Pad: Move character":ctrTouchControlsSwapped()?"Circle Pad: Cursor":"Circle Pad: Camera",ctrDirectMovement()?"D-pad / ABXY: Pan camera":"C-stick / D-pad: Pan camera","R: Interact / L: Mode","INTERACT / ACTION: R / L","Red switch by weapon: Hands","DIRECT: Circle Pad movement","AUTO RUN: Run when able"};
    static const char* alternativeGeneral[] = {"Circle Pad: Pan camera", "Touch: Move / interact", "R / L: Left / right-click", "D-pad: HUD select / menu cursor", "A: Confirm; B: Cancel", "X: Inventory; Y: Pip-Boy", "START: Options / back", "Gameplay: Bottom screen"};
    for(int i=0;i<8;++i) {
        const char* line=pages[opened].lines[i];
        if(opened==kPageCount-1) {
            if(i==0) line=shoulder?"ZL / ZR: Zoom out / in":"ZL: Switch interface focus";
            if(i==1) line=shoulder?"Shoulder zoom: ENABLED":"Shoulder zoom: DISABLED";
            if(i==2) line=stick?"C-stick: Pan gameplay / map":"C-stick: Move cursor / scroll";
            if(i==3) line=stick?"C-stick panning: ENABLED":"C-stick panning: DISABLED";
            if(i==6 && !stick) line="SELECT + Up/Down: Zoom";
        }
        if (ctrTouchPlay() && opened == 0) line=touchGeneral[i];
        if (opened==6 && ctrTouchPlay() && i==7) line="DIRECT / AUTO RUN: Touch switches";
        if (opened==6 && !ctrTouchPlay()) {
            if(i==4) line="Always Run: Open Options";
            if(i==5) line="Choose Preferences";
            if(i==6) line="Set Running to Always";
            if(i==7) line="Select DONE to save.";
        }
        if (ctrTouchPlay() && opened == 1) {
            static const char* combat[]={"Red TARGET / LOG above HP","PREV / NEXT: Cycle enemies","RELOAD: Reload active weapon","AIM then R: Choose body part","R / INTERACT: Attack or move","Yellow lamps: AP cost preview","TURN: Finish your turn","CMBT: Try to end combat"};
            line=combat[i];
        }
        if (ctrTouchPlay() && opened == 3) {
            static const char* inv[]={"Tap INV to open inventory","Tap item: Floating action icons","Tap icon: Perform item action","Drag item: Move or equip","Tap outside: Close action menu","Top screen: Item details","Loot / barter: Tap or drag","Tap DONE to close inventory"};
            line=inv[i];
        }
        if (opened==6 && i==3) line="Control Settings: Cursor speed";
        if (ctrTouchPlay() && opened == 6 && i==4) line="DIRECT: Circle Pad moves";
        if (ctrTouchPlay() && opened == 6 && i==5) line="DIRECT: ABXY pan; touch cursor";
        if (ctrTouchPlay() && opened == 6 && i==6) line="SWAP: Used when DIRECT is off";
        if (ctrTouchPlay() && opened == 5) {
            if(i==0) line="Tap CHA for character stats";
            if(i==4) line="Tap PIP for the Pip-Boy";
        }

        if (ctrTouchPlay() && opened == kPageCount-1 && i==4) line="Touch: Gameplay controls";
        if (ctrTouchPlay() && opened == kPageCount-1 && i==5) line=ctrDirectMovement()?"Circle Pad: Move character":ctrTouchControlsSwapped()?"Circle Pad: Cursor":"Circle Pad: Camera";
        if (ctrAlternativeControls() && opened == 0) line = alternativeGeneral[i];
        if (ctrAlternativeControls() && opened == 1 && i == 1) line = "Tap a tile to move.";
        if (ctrAlternativeControls() && opened == 1 && i == 3) line = "D-pad then A: Weapon button";
        if (ctrAlternativeControls() && opened == 1 && i == 6) line = "D-pad then A: END TURN";
        if (ctrAlternativeControls() && opened == 2 && i == 0) line = "Circle Pad: Pan map";
        if (ctrAlternativeControls() && opened == 2 && i == 1) line = "D-pad: Select map buttons";
        if (ctrAlternativeControls() && opened == 2 && i == 5) line = "Touch: Existing map controls";
        if (ctrAlternativeControls() && opened == 3 && i == 0) line = "X: Open inventory";
        if (ctrAlternativeControls() && opened == 3 && i == 1) line = "Circle Pad / D-pad: Cursor";
        if (ctrAlternativeControls() && opened == 3 && i == 2) line = "A: Pick up item";
        if (ctrAlternativeControls() && opened == 3 && i == 3) line = "A again: Place item";
        if (ctrAlternativeControls() && opened == 3 && i == 4) line = "B: Cancel held item / back";
        if (ctrAlternativeControls() && opened == 3 && i == 7) line = "L: Switch item action mode";
        if (ctrAlternativeControls() && opened == 5 && i == 4) line = "Y: Open Pip-Boy";
        if (ctrAlternativeControls() && opened == 5 && i == 5) line = "Circle Pad / D-pad: Cursor";
        if (ctrAlternativeControls() && opened == kPageCount-1 && i == 4) line = "A: Confirm focused button";
        if (ctrAlternativeControls() && opened == kPageCount-1 && i == 5) line = "Circle Pad: Pan camera";
        if (ctrAlternativeControls() && opened == kPageCount-1 && i == 6) line = "D-pad: Select menu buttons";
        label(win,kTopX+30,70+i*17,hasCard?(opened==0?(ctrTouchPlay()?184:218):244):340,16,line,green);
    }
    windowFill(win,kTopX+30,207,340,1,green);
    // Physical buttons on metal casing, with the original Pip-Boy red
    // switches. No CRT artwork or green display on the touchscreen.
    controlPanel(win,panel);
    label(win,kBottomX+12,kBottomY+10,296,16,ctrTouchPlay()?"TOUCH PLAY":ctrAlternativeControls()?"ALTERNATIVE CONTROLS":"CLASSIC CONTROLS",_colorTable[18979],true);
    for(int i=0;i<=count;++i) {
        const auto r=choiceRect(i,count); const bool sel=i==selected;
        settingsPlate(win,sel && validImage(down)?down:up,kBottomX+r.x,kBottomY+r.y,r.w,r.h);
        const auto& lamp=sel && validImage(lampDown)?lampDown:lampUp;
        if(validImage(lamp)) {
            const int lw=std::min(18,lamp.getWidth());
            const int lh=std::max(1,std::min(18,lw*lamp.getHeight()/lamp.getWidth()));
            buttonArt(win,lamp,kBottomX+r.x+8,kBottomY+r.y+(r.h-lh)/2,lw,lh,false);
        }
        if(sel){
            windowFill(win,kBottomX+r.x+3,kBottomY+r.y+5,2,r.h-10,green);
            windowFill(win,kBottomX+r.x+r.w-5,kBottomY+r.y+5,2,r.h-10,green);
        }
        label(win,kBottomX+r.x+30,kBottomY+r.y+7,r.w-36,16,i==count?"BACK":pages[i].button,sel?green:_colorTable[18979],true);
    }
    label(win,kBottomX+12,kBottomY+219,296,12,ctrTouchPlay()?"TOUCH | TAP PAGE / BACK":ctrAlternativeControls()?"ALT | A: OPEN   B: BACK":"CLASSIC | A: OPEN   B: BACK",bright,true);
    windowRefresh(win); ctr_gfx_invalidate();
}
} // namespace ctr_help

inline void ctrControlsHelpMenu() {
    using namespace ctr_help;
    if (screenGetWidth()!=640 || screenGetHeight()!=480) return;
    const auto previousLayout=ctr_rectMap.main;
    const bool previousPreset=ctrAlternativeControls();
    const auto previousMode=ctr_input.mode;
    const bool hidden=cursorIsHidden();
    int mx,my; mouseGetPosition(&mx,&my);
    const int win=windowCreate(0,0,640,480,_colorTable[0],WINDOW_MODAL|WINDOW_MOVE_ON_TOP);
    if(win<0) return;
    mouseHideCursor();
    ctr_input.mode=DISPLAY_MODE_ADAPT;
    setActiveRectMap(DISPLAY_CONTROLS_HELP);
    ctr_input_sync_help_buttons();
    FrmImage background,panel,up,down,lampUp,lampDown,previewHud,previewMap;
    background.lock(buildFid(OBJ_TYPE_INTERFACE,127,0,0,0));
    panel.lock(buildFid(OBJ_TYPE_INTERFACE,220,0,0,0));
    up.lock(buildFid(OBJ_TYPE_INTERFACE,221,0,0,0));
    down.lock(buildFid(OBJ_TYPE_INTERFACE,222,0,0,0));
    lampUp.lock(buildFid(OBJ_TYPE_INTERFACE,8,0,0,0));
    lampDown.lock(buildFid(OBJ_TYPE_INTERFACE,9,0,0,0));
    previewHud.lock(buildFid(OBJ_TYPE_INTERFACE,16,0,0,0));
    previewMap.lock(buildFid(OBJ_TYPE_INTERFACE,13,0,0,0));
    bool model, shoulder, stick;
    ctr_input_get_new_controls(&model,&shoulder,&stick);
    const int count=model?kPageCount:kPageCount-1;
    int selected=0,opened=0;
    bool done=false;
    u32 previous=ctr_input.frame.kHeld;
    draw(win,background,panel,up,down,lampUp,lampDown,previewHud,previewMap,selected,opened,count,shoulder,stick);
    while(!done && _game_user_wants_to_quit==0) {
        sharedFpsLimiter.mark();
        const int key=inputGetInput();
        const u32 held=ctr_input.frame.kHeld, pressed=held & ~previous;
        previous=held;
        const int oldSelected=selected,oldOpened=opened;
        if(pressed & KEY_DUP) selected=selected>=2?selected-2:selected;
        if(pressed & KEY_DDOWN) selected=std::min(count,selected+2);
        if(pressed & KEY_DLEFT) selected=std::max(0,selected-1);
        if(pressed & KEY_DRIGHT) selected=std::min(count,selected+1);
        if((pressed & KEY_A) || key==KEY_RETURN) { if(selected==count) done=true; else opened=selected; }
        if((pressed & KEY_B) || key==KEY_ESCAPE) done=true;
        int touchX, touchY;
        if(ctr_input_take_help_touch(&touchX,&touchY)) {
            const int choice=touchChoice(touchX,touchY,count);
            if(choice==count) done=true;
            else if(choice>=0) opened=selected=choice;
        }
        // This menu consumes its own touch; do not replay taps in the parent.
        Gesture gesture; while(touch_get_gesture(&gesture)) {}
        if(oldSelected!=selected || oldOpened!=opened) draw(win,background,panel,up,down,lampUp,lampDown,previewHud,previewMap,selected,opened,count,shoulder,stick);
        renderPresent(); sharedFpsLimiter.throttle();
    }
    // Keep the modal active until the closing tap/button is released.
    while(_game_user_wants_to_quit==0 && (ctr_input.frame.kHeld & (KEY_TOUCH|KEY_A|KEY_B|KEY_X))) {
        sharedFpsLimiter.mark(); inputGetInput();
        Gesture gesture; while(touch_get_gesture(&gesture)) {}
        renderPresent(); sharedFpsLimiter.throttle();
    }
    ctr_input_sync_help_buttons();
    background.unlock(); panel.unlock(); up.unlock(); down.unlock(); lampUp.unlock(); lampDown.unlock(); previewHud.unlock(); previewMap.unlock();
    windowDestroy(win);
    ctr_input.mode=previousMode;
    setActiveRectMap(previousPreset != ctrAlternativeControls() && isGameplayRectMap(previousLayout) ? DISPLAY_GUI : previousLayout);
    _mouse_set_position(mx,my);
    if(!hidden) mouseShowCursor();
    ctr_gfx_invalidate();
}

// Separate settings modal, sharing the field manual's original FRM artwork.
inline void ctrControlSettingsMenu() {
    using namespace ctr_help;
    if (screenGetWidth()!=640 || screenGetHeight()!=480) return;
    const auto previousLayout=ctr_rectMap.main;
    const auto previousMode=ctr_input.mode;
    const int previousPreset=ctrControlPreset(); const bool hidden=cursorIsHidden();
    int mx,my; mouseGetPosition(&mx,&my);
    const int win=windowCreate(0,0,640,480,_colorTable[0],WINDOW_MODAL|WINDOW_MOVE_ON_TOP);
    if(win<0) return;
    mouseHideCursor();
    ctr_input.mode=DISPLAY_MODE_ADAPT;
    setActiveRectMap(DISPLAY_CONTROLS_HELP);
    ctr_input_sync_help_buttons();
    FrmImage background,panel,up,down,lampUp,lampDown,rotary,previewHud,previewMap,prefs,sliderOff,sliderOn;
    background.lock(buildFid(OBJ_TYPE_INTERFACE,127,0,0,0));
    panel.lock(buildFid(OBJ_TYPE_INTERFACE,220,0,0,0));
    up.lock(buildFid(OBJ_TYPE_INTERFACE,221,0,0,0));
    down.lock(buildFid(OBJ_TYPE_INTERFACE,222,0,0,0));
    lampUp.lock(buildFid(OBJ_TYPE_INTERFACE,8,0,0,0));
    lampDown.lock(buildFid(OBJ_TYPE_INTERFACE,9,0,0,0));
    rotary.lock(buildFid(OBJ_TYPE_INTERFACE,243,0,0,0));
    previewHud.lock(buildFid(OBJ_TYPE_INTERFACE,16,0,0,0));
    previewMap.lock(buildFid(OBJ_TYPE_INTERFACE,13,0,0,0));
    // Same preference background and inactive/active slider knobs as preferences.cc.
    prefs.lock(buildFid(OBJ_TYPE_INTERFACE,240,0,0,0));
    sliderOff.lock(buildFid(OBJ_TYPE_INTERFACE,241,0,0,0));
    sliderOn.lock(buildFid(OBJ_TYPE_INTERFACE,247,0,0,0));
    int chosen=previousPreset; bool done=false, failed=false;
    bool swapped=ctrTouchControlsSwapped();
    bool square=ctrTouchSquarePad();
    const bool direct=ctrTouchPlay() && ctrDirectMovement();
    int focus=chosen;
    int speed=ctrCursorSpeedPercent(); bool speedDrag=false;
    auto advanced=ctrAdvancedControls();
    bool advancedTab=false, confirmReset=false;
    int tab=0,gameplayFocus=0;
    constexpr Hit tabGameplay{162,3,72,18},tabGraphics{238,3,70,18};
    int graphicsFocus=0;
    auto toggleGraphics=[&](int i)->bool& {return i==0?advanced.enhancedVisuals:i==1?advanced.sharpText:advanced.enhancedContrast;};
    constexpr Hit graphicsRows[]={{12,23,296,33},{12,58,296,33},{12,93,296,33},{12,128,296,33},{12,163,296,33},{12,202,144,24},{164,202,144,24}};
    static_assert(settingsRowsValid(graphicsRows),"Graphics rows must not overlap");
    constexpr int gameplayApply=4,gameplayBack=5;
    constexpr Hit gameplayRows[]={{12,23,296,42},{12,67,296,42},{12,111,296,42},{12,155,296,42},{12,202,144,24},{164,202,144,24}};
    static_assert(settingsRowsValid(gameplayRows),"Gameplay settings must fit the touchscreen without overlap");
    auto toggleGameplay=[&](int i)->bool& {return i==0?advanced.follow:i==1?advanced.rememberZoom:i==2?advanced.achievements:advanced.achievementNotifications;};
    int advancedFocus=0, advancedDrag=-1;
    constexpr Hit tabBasic{12,3,72,18},tabAdvanced{88,3,70,18};
    constexpr Hit advancedRows[]={{12,23,296,51},{12,76,296,51},{12,129,296,51},{12,182,296,18},{12,202,144,24},{164,202,144,24}};
    static_assert(settingsRowsValid(advancedRows),"Advanced settings must fit the touchscreen without overlap");
    const char* advancedNames[]={"TOUCH DEADZONE","CAMERA SPEED","MOVEMENT SENSITIVITY"};
    auto valueAt=[&](int i)->int& {return i==0?advanced.deadzone:i==1?advanced.camera:advanced.movement;};
    auto switchTab=[&](int next){tab=next;advancedTab=next==1;speedDrag=false;advancedDrag=-1;confirmReset=false;};

    constexpr int swapRow=3, styleRow=4, speedRow=5, applyRow=6, backRow=7;
    // Align knob coordinates with the full Preferences panel (10px border,
    // source track 35px below its top). Keep all hit regions inside 320x240.
    constexpr int trackX=22,trackY=184,trackW=276,knobW=21,knobH=12;
    constexpr int sliderLeft=trackX+knobW/2,sliderRight=trackX+trackW-knobW+knobW/2;
    constexpr Hit buttons[]={{12,23,296,28},{12,52,296,28},{12,81,296,28},{12,110,296,18},{12,129,296,18},{12,149,296,51},{12,202,144,24},{164,202,144,24}};
    static_assert(settingsRowsValid(buttons),"Preset settings must fit the touchscreen without overlap");
    const char* names[]={"CLASSIC 3DS","ALTERNATIVE 3DS","TOUCH PLAY","SWAP JOYSTICKS","TOUCH STYLE","CURSOR SPEED","APPLY","BACK"};
    const char* classic[]={"Gameplay: Top screen","Touch: Interface","Circle Pad: Cursor","D-pad: Camera","R / L: Mouse clicks","A: Switch focus"};
    const char* alt[]={"Gameplay: Bottom screen","Touch: Move / interact","Circle Pad: Camera","D-pad: Menu buttons","A: Confirm; B: Back","R / L: Mouse clicks"};
    const char* presetNames[]={"CLASSIC 3DS","ALTERNATIVE 3DS","TOUCH PLAY"};
    auto drawSettings=[&]() {
        const int green=_colorTable[992], bright=_colorTable[32747];
        windowFill(win,0,0,640,480,_colorTable[0]);
        pipScreen(win,background,kTopX,0,400,ctrAdvancedControls().enhancedVisuals&&ctrAdvancedControls().enhancedContrast);
        label(win,kTopX+30,31,340,15,"PIP-BOY 2000 / CONTROL SETTINGS",bright,true);
        windowFill(win,kTopX+30,48,340,1,green);
        label(win,kTopX+30,53,340,15,presetNames[chosen],green,true);
        presetPreview(win,chosen,kTopX+252,74,112,106,previewHud,previewMap,square);
        const char* touch[]={"Gameplay: Top screen",(!direct&&swapped)?(square?"Touch pad: Camera":"Touch stick: Camera"):(square?"Touch pad: Cursor":"Touch stick: Cursor"),direct?"Circle Pad: Move character":swapped?"Circle Pad: Cursor":"Circle Pad: Camera",direct?"ABXY / D-pad: Camera":"C-stick / D-pad: Camera","R: Interact / L: Mode","Tap INTERACT / ACTION"};
        for(int i=0;i<6;++i) label(win,kTopX+30,74+i*18,220,16,(chosen==2?touch:chosen==1?alt:classic)[i],green);
        label(win,kTopX+30,188,340,14,chosen==2?(square?"STYLE: TOUCH PAD / DIRECT / AUTO RUN":"STYLE: JOYSTICK / DIRECT / AUTO RUN"):"Running: Options > Preferences",green);
        label(win,kTopX+30,204,340,12,failed?"SAVE FAILED - CHECK SD CARD":chosen?"Experimental preset":"Original control preset",bright);
        controlPanel(win,panel);
        for(int i=0;i<4;++i) {
            const auto r=i==0?tabBasic:i==1?tabAdvanced:i==2?tabGameplay:tabGraphics; const bool active=tab==i;
            settingsPlate(win,active&&validImage(down)?down:up,kBottomX+r.x,kBottomY+r.y,r.w,r.h);
            label(win,kBottomX+r.x,kBottomY+r.y+3,r.w,12,i==0?"PRESETS":i==1?"ADVANCED":i==2?"GAMEPLAY":"GRAPHICS",active?green:_colorTable[18979],true);
        }
        if(tab==3) {
            pipScreen(win,background,kTopX,0,400,ctrAdvancedControls().enhancedVisuals&&ctrAdvancedControls().enhancedContrast);
            label(win,kTopX+30,31,340,15,"PIP-BOY 2000 / GRAPHICS",bright,true);
            windowFill(win,kTopX+30,48,340,1,green);
            const char* headings[]={"ENHANCED VISUALS","SHARP TEXT","ENHANCED CONTRAST","TEXTURE FILTERING","VISUAL SHARPNESS","SAVE SETTINGS","DISCARD CHANGES"};
            const char* details[][3]={
                {"Optional original-art enhancement.","OFF: standard artwork renderer.","Dialogue fixes always remain active."},
                {"Keep interface text crisp.","Dialogue remains protected.",""},
                {"Darker dialogue and custom CRT glass.","Original artwork and colors retained.",""},
                {"PIXEL / BALANCED / SMOOTH / ULTRA.","Ultra: experimental on New 3DS.","Old 3DS uses balanced fallback."},
                {"Adjust detail versus smoothing.","Left/right changes the strength.","Higher values preserve hard edges."},
                {"Apply edits from all four tabs.","Changes take effect when you exit.",""},
                {"Return without applying edits.","Previously saved settings are retained.",""}};
            label(win,kTopX+30,59,340,18,headings[graphicsFocus],green,true);
            for(int i=0;i<3;++i)label(win,kTopX+30,87+i*19,340,15,details[graphicsFocus][i],green);
            label(win,kTopX+30,177,340,14,"ORIGINAL ART / NATIVE 3DS RESOLUTION",bright,true);
            label(win,kTopX+30,204,340,12,failed?"SAVE FAILED - CHECK SD CARD":"L / R: SWITCH TAB",bright);
            const char* labels[]={"ENHANCED VISUALS","SHARP TEXT","ENHANCED CONTRAST","TEXTURE FILTERING","VISUAL SHARPNESS","APPLY","BACK"};
            for(int i=0;i<7;++i){
                const auto r=graphicsRows[i];const bool active=i==graphicsFocus;
                settingsPlate(win,active&&validImage(down)?down:up,kBottomX+r.x,kBottomY+r.y,r.w,r.h);
                if(i<5){
                    const bool blocked=i>0&&!advanced.enhancedVisuals;
                    const bool on=i<3?toggleGraphics(i):i==3?advanced.textureMode!=0:advanced.visualSharpness>0;
                    if(i<3){auto* out=windowGetBuffer(win)+(kBottomY+r.y+5)*640+kBottomX+r.x+12;
                        ctr_pref_switch::paint(out,640,22,22,rotary,on&&!blocked);}
                    label(win,kBottomX+r.x+40,kBottomY+r.y+9,166,14,labels[i],active?green:_colorTable[18979]);
                    const int sx=kBottomX+r.x+206,sy=kBottomY+r.y+6;
                    windowFill(win,sx,sy,80,22,_colorTable[10570]);windowFill(win,sx+1,sy+1,78,20,_colorTable[0]);
                    char strength[12];snprintf(strength,sizeof(strength),"%d / 4",advanced.visualSharpness);
                    const char* value=blocked?"PAUSED":i==3?ctr_visual::modeName(advanced.textureMode):i==4?strength:on?"ON":"OFF";
                    label(win,sx+2,sy+5,76,14,value,on&&!blocked?green:_colorTable[(27<<10)|(19<<5)|7],true);
                }else label(win,kBottomX+r.x,kBottomY+r.y+6,r.w,12,labels[i],active?green:_colorTable[18979],true);
            }
            label(win,kBottomX+12,kBottomY+228,296,10,"L/R: TAB  D-PAD: ADJUST  A: OK  B: BACK",bright,true);
            windowRefresh(win);ctr_gfx_invalidate();return;
        }
        if(tab==2) {
            pipScreen(win,background,kTopX,0,400,ctrAdvancedControls().enhancedVisuals&&ctrAdvancedControls().enhancedContrast);
            label(win,kTopX+30,31,340,15,"PIP-BOY 2000 / GAMEPLAY",bright,true);
            windowFill(win,kTopX+30,48,340,1,green);
            const char* headings[]={"CAMERA FOLLOW","REMEMBER ZOOM","ACHIEVEMENTS","ACHIEVEMENT NOTICES","SAVE SETTINGS","DISCARD CHANGES"};
            const char* details[][3]={
                {"Smooth follow in exploration and combat.","Manual camera pan takes priority.",""},
                {"Keep the last zoom across restarts.","Off: use the default zoom at launch.",""},
                {"Track new vanilla achievement progress.","Off preserves your existing collection.","Save-based progress may sync on re-enable."},
                {"Show unlock pictures and log messages.","Off: earn achievements silently.","Requires achievements to be enabled."},
                {"Apply edits from all four tabs.","Changes take effect when you exit.",""},
                {"Return without applying edits.","Previously saved settings are retained.",""}};
            label(win,kTopX+30,59,340,18,headings[gameplayFocus],green,true);
            for(int i=0;i<3;++i)label(win,kTopX+30,87+i*19,340,15,details[gameplayFocus][i],green);
            windowFill(win,kTopX+30,148,340,1,green);
            label(win,kTopX+30,158,340,14,"START + R: Quick save",bright);
            label(win,kTopX+30,177,340,14,"START + L: Quick load (confirm)",bright);
            label(win,kTopX+30,204,340,12,failed?"SAVE FAILED - CHECK SD CARD":"L / R: SWITCH TAB",bright);
            const char* labels[]={"CAMERA FOLLOW","REMEMBER ZOOM","ACHIEVEMENTS","NOTIFICATIONS","APPLY","BACK"};
            for(int i=0;i<6;++i) {
                const auto r=gameplayRows[i]; const bool active=i==gameplayFocus;
                settingsPlate(win,active&&validImage(down)?down:up,kBottomX+r.x,kBottomY+r.y,r.w,r.h);
                if(i<gameplayApply) {
                    auto* out=windowGetBuffer(win)+(kBottomY+r.y+9)*640+kBottomX+r.x+14;
                    const bool blocked=i==3&&!advanced.achievements;
                    const bool on=toggleGameplay(i);
                    ctr_pref_switch::paint(out,640,24,24,rotary,on&&!blocked);
                    label(win,kBottomX+r.x+46,kBottomY+r.y+7,174,14,labels[i],active?green:_colorTable[18979]);
                    label(win,kBottomX+r.x+46,kBottomY+r.y+23,174,11,i==0?"Smooth camera":i==1?"Restore last view":i==2?"Track progress":"Unlock popups / log",_colorTable[32747]);
                    // Inset state window, with green ON and amber OFF/PAUSED.
                    const int stateX=kBottomX+r.x+222,stateY=kBottomY+r.y+10;
                    windowFill(win,stateX,stateY,62,22,_colorTable[10570]);
                    windowFill(win,stateX+1,stateY+1,60,20,_colorTable[0]);
                    label(win,stateX+2,stateY+5,58,14,blocked?"PAUSED":on?"ON":"OFF",on&&!blocked?green:_colorTable[(27<<10)|(19<<5)|7],true);
                } else label(win,kBottomX+r.x,kBottomY+r.y+6,r.w,12,labels[i],active?green:_colorTable[18979],true);
            }
            label(win,kBottomX+12,kBottomY+228,296,10,"L/R: TAB  D-PAD: SELECT  A: OK  B: BACK",bright,true);
            windowRefresh(win);ctr_gfx_invalidate();return;
        }
        if(advancedTab) {
            // The existing top CRT becomes a context-sensitive guide, leaving the presets untouched.
            pipScreen(win,background,kTopX,0,400,ctrAdvancedControls().enhancedVisuals&&ctrAdvancedControls().enhancedContrast);
            label(win,kTopX+30,31,340,15,"PIP-BOY 2000 / ADVANCED CONTROLS",bright,true);
            windowFill(win,kTopX+30,48,340,1,green);
            const char* descriptions[][4]={{"Touch joystick and pad only","Smaller: quicker response","Larger: less accidental movement","Default: 15%"},{"Gameplay camera panning","D-pad / Circle Pad / C-stick","Map edge: original maximum rate","Default: 100%"},{"DIRECT mode physical Circle Pad","Higher: less stick travel needed","Walking speed and AP unchanged","Default: 100%"},{"Restore control adjustments","Cursor speed and touch style reset","Current preset and saves retained","Press RESET twice to confirm"},{"Save both control pages","Changes take effect on exit","Existing save files unaffected",""},{"Discard both pages' edits","Return without saving","",""}};
            for(int i=0;i<4;++i) label(win,kTopX+30,68+i*25,340,16,descriptions[advancedFocus][i],green);
            label(win,kTopX+30,204,340,12,failed?"SAVE FAILED - CHECK SD CARD":confirmReset?"CONFIRM RESET: PRESS RESET AGAIN":"L / R: SWITCH TAB",bright);
            for(int i=0;i<6;++i) {
                const auto r=advancedRows[i]; const bool active=i==advancedFocus;
                if(i<3) {
                    settingsSliderPanel(win,prefs,up,kBottomX+r.x,kBottomY+r.y,r.w,r.h);
                    char title[48]; std::snprintf(title,sizeof(title),"%s: %d%%",advancedNames[i],valueAt(i));
                    label(win,kBottomX+r.x+10,kBottomY+r.y+5,r.w-20,12,title,active?green:_colorTable[18979],true);
                    label(win,kBottomX+sliderLeft-22,kBottomY+r.y+22,45,11,i==0?"LOW":"SLOW",_colorTable[18979],true);
                    label(win,kBottomX+sliderRight-22,kBottomY+r.y+22,45,11,i==0?"HIGH":"FAST",_colorTable[18979],true);
                    const int defaultValue=i==0?15:100;
                    const int defaultX=ctr_advanced::position(defaultValue,ctr_advanced::ranges[i],sliderLeft,sliderRight);
                    label(win,kBottomX+defaultX-28,kBottomY+r.y+22,57,11,"DEFAULT",valueAt(i)==defaultValue?green:_colorTable[18979],true);
                    windowFill(win,kBottomX+defaultX,kBottomY+r.y+33,1,2,green);
                    const int knobX=ctr_advanced::position(valueAt(i),ctr_advanced::ranges[i],sliderLeft,sliderRight)-knobW/2;
                    buttonArt(win,advancedDrag==i&&validImage(sliderOn)?sliderOn:sliderOff,kBottomX+knobX,kBottomY+r.y+35,knobW,knobH,false);
                    windowFill(win,kBottomX+knobX+knobW/2-2,kBottomY+r.y+40,5,2,active?green:bright);
                } else {
                    settingsPlate(win,active&&validImage(down)?down:up,kBottomX+r.x,kBottomY+r.y,r.w,r.h);
                    label(win,kBottomX+r.x,kBottomY+r.y+(r.h-12)/2,r.w,12,i==3?(confirmReset?"CONFIRM RESET":"RESET CONTROLS"):i==4?"APPLY":"BACK",active?green:_colorTable[18979],true);
                }
            }
            label(win,kBottomX+12,kBottomY+228,296,10,"L/R: TAB  D-PAD: ADJUST  A: OK  B: BACK",bright,true);
            windowRefresh(win); ctr_gfx_invalidate(); return;
        }
        for(int i=0;i<8;++i) {
            const auto r=buttons[i]; const bool active=i==focus;
            if(i==speedRow) {
                settingsSliderPanel(win,prefs,up,kBottomX+r.x,kBottomY+r.y,r.w,r.h);
                char title[40]; std::snprintf(title,sizeof(title),"CURSOR SPEED: %d%%",speed);
                label(win,kBottomX+r.x+10,kBottomY+r.y+5,r.w-20,12,title,active?green:_colorTable[18979],true);
                // The midpoint of the 50-250% track is NORMAL.
                label(win,kBottomX+sliderLeft-22,kBottomY+r.y+22,45,11,"SLOW",_colorTable[18979],true);
                label(win,kBottomX+ctr_cursor_speed::position(ctr_cursor_speed::normal,sliderLeft,sliderRight)-30,kBottomY+r.y+22,61,11,"NORMAL",_colorTable[18979],true);
                label(win,kBottomX+sliderRight-22,kBottomY+r.y+22,45,11,"FAST",_colorTable[18979],true);
                const int knobX=ctr_cursor_speed::position(speed,sliderLeft,sliderRight)-knobW/2;
                const auto& knob=speedDrag && validImage(sliderOn)?sliderOn:sliderOff;
                buttonArt(win,knob,kBottomX+knobX,kBottomY+trackY,knobW,knobH,false);
                windowFill(win,kBottomX+knobX+knobW/2-2,kBottomY+trackY+5,5,2,active?green:bright);
                continue;
            }
            settingsPlate(win,active && validImage(down)?down:up,kBottomX+r.x,kBottomY+r.y,r.w,r.h);
            const bool setting=i==swapRow||i==styleRow;
            const auto& lamp=(i<3?i==chosen:active) && validImage(lampDown)?lampDown:lampUp;
            if(setting) {
                auto* out=windowGetBuffer(win)+(kBottomY+r.y+2)*640+kBottomX+r.x+10;
                if(!ctr_pref_switch::paint(out,640,14,14,rotary,i==styleRow?square:swapped)) {
                    windowFill(win,kBottomX+r.x+10,kBottomY+r.y+2,14,14,_colorTable[4228]);
                    windowFill(win,kBottomX+r.x+10+((i==styleRow?square:swapped)?8:2),kBottomY+r.y+4,3,10,green);
                }
            } else if(i<3 && validImage(lamp)) {
                const int lw=std::min(18,lamp.getWidth());
                const int lh=std::max(1,std::min(18,lw*lamp.getHeight()/lamp.getWidth()));
                buttonArt(win,lamp,kBottomX+r.x+10,kBottomY+r.y+(r.h-lh)/2,lw,lh,false);
            }
            const char* text=i==swapRow?(chosen!=2?"SWAP (TOUCH ONLY)":swapped?"SWAP JOYSTICKS: ON":"SWAP JOYSTICKS: OFF"):
                i==styleRow?(chosen!=2?"STYLE (TOUCH ONLY)":square?"STYLE: TOUCH PAD":"STYLE: JOYSTICK"):names[i];
            if(i<3) {
                label(win,kBottomX+r.x+32,kBottomY+r.y+4,166,12,text,active?green:_colorTable[18979]);
                label(win,kBottomX+r.x+32,kBottomY+r.y+18,166,10,i==1?"GAME BOTTOM / HUD TOP":"GAME TOP / HUD BOTTOM",_colorTable[32747]);
                presetPreview(win,i,kBottomX+r.x+204,kBottomY+r.y+4,86,r.h-8,previewHud,previewMap,square);
            } else if(setting) label(win,kBottomX+r.x+32,kBottomY+r.y+(r.h-12)/2,r.w-40,12,text,active?green:_colorTable[18979],true);
            else label(win,kBottomX+r.x,kBottomY+r.y+(r.h-12)/2,r.w,12,text,active?green:_colorTable[18979],true);
        }
        label(win,kBottomX+12,kBottomY+228,296,10,"L/R: TAB  D-PAD: ADJUST  A: OK  B: BACK",bright,true);
        windowRefresh(win); ctr_gfx_invalidate();
    };
    auto activate=[&](int choice) {
        if(choice<3) { chosen=choice; focus=choice; failed=false; }
        else if(choice==swapRow) { if(chosen==2) swapped=!swapped; failed=false; }
        else if(choice==styleRow) { if(chosen==2) square=!square; failed=false; }
        else if(choice==speedRow) { /* D-pad left/right or drag to adjust. */ }
        else if(choice==applyRow) { if((chosen==ctrControlPreset()&&swapped==ctrTouchControlsSwapped()&&speed==ctrCursorSpeedPercent()&&square==ctrTouchSquarePad()&&advanced==ctrAdvancedControls()) || ctrSetControlSettings(chosen,swapped,speed,square,advanced)) done=true; else failed=true; }
        else done=true;
    };
    auto activateAdvanced=[&](int i) {
        if(i==3) {
            if(confirmReset) { const auto saved=advanced; advanced={}; advanced.achievements=saved.achievements; advanced.achievementNotifications=saved.achievementNotifications; advanced.enhancedVisuals=saved.enhancedVisuals; advanced.sharpText=saved.sharpText; advanced.enhancedContrast=saved.enhancedContrast; advanced.textureMode=saved.textureMode; advanced.visualSharpness=saved.visualSharpness; speed=ctr_cursor_speed::normal; swapped=false; square=true; confirmReset=false; failed=false; }
            else confirmReset=true;
        } else if(i==4) { confirmReset=false; activate(applyRow); }
        else if(i==5) done=true;
    };
    u32 previous=ctr_input.frame.kHeld;
    drawSettings();
    while(!done && _game_user_wants_to_quit==0) {
        sharedFpsLimiter.mark();
        const int key=inputGetInput();
        const u32 held=ctr_input.frame.kHeld, pressed=held & ~previous; previous=held;
        const auto contains=[](const Hit& r,int px,int py){return px>=r.x && px<r.x+r.w && py>=r.y && py<r.y+r.h;};
        if(pressed & (KEY_L|KEY_R)) {switchTab((tab+((pressed&KEY_R)?1:3))%4); drawSettings(); renderPresent(); sharedFpsLimiter.throttle(); continue;}
        if(tab==3) {
            const auto before=advanced;const int old=graphicsFocus;
            auto adjust=[&](int i,int step){if(!advanced.enhancedVisuals)return;
                if(i==3)advanced.textureMode=(advanced.textureMode+step+4)%4;
                if(i==4)advanced.visualSharpness=std::clamp(advanced.visualSharpness+step,0,4);
                failed=false;};
            auto act=[&](int i){if(i<3){if(i==0||advanced.enhancedVisuals){toggleGraphics(i)=!toggleGraphics(i);failed=false;}}
                else if(i==3)adjust(i,1);else if(i==4){if(advanced.enhancedVisuals){advanced.visualSharpness=(advanced.visualSharpness+1)%5;failed=false;}}
                else if(i==5)activate(applyRow);else done=true;};
            if(pressed&KEY_DUP)graphicsFocus=graphicsFocus>=5?4:std::max(0,graphicsFocus-1);
            if(pressed&KEY_DDOWN)graphicsFocus=graphicsFocus>=5?graphicsFocus:std::min(5,graphicsFocus+1);
            if(graphicsFocus>=5){if(pressed&KEY_DLEFT)graphicsFocus=5;if(pressed&KEY_DRIGHT)graphicsFocus=6;}
            else if(graphicsFocus>=3){if(pressed&KEY_DLEFT)adjust(graphicsFocus,-1);if(pressed&KEY_DRIGHT)adjust(graphicsFocus,1);}
            if((pressed&KEY_A)||key==KEY_RETURN)act(graphicsFocus);
            if((pressed&KEY_B)||key==KEY_ESCAPE)done=true;
            int x,y;if(!done&&ctr_input_take_help_touch(&x,&y)){
                if(contains(tabBasic,x,y))switchTab(0);else if(contains(tabAdvanced,x,y))switchTab(1);else if(contains(tabGameplay,x,y))switchTab(2);
                else for(int i=0;i<7;++i)if(contains(graphicsRows[i],x,y)){graphicsFocus=i;act(i);break;}
            }
            Gesture gesture;while(touch_get_gesture(&gesture)){}
            if(!done&&(tab!=3||old!=graphicsFocus||!(before==advanced)||failed))drawSettings();
            renderPresent();sharedFpsLimiter.throttle();continue;
        }
        if(tab==2) {
            const auto before=advanced;const int old=gameplayFocus;
            auto act=[&](int i){if(i<gameplayApply){if(i!=3||advanced.achievements){toggleGameplay(i)=!toggleGameplay(i);failed=false;}}else if(i==gameplayApply)activate(applyRow);else done=true;};
            if(pressed&KEY_DUP)gameplayFocus=gameplayFocus>=gameplayApply?gameplayApply-1:std::max(0,gameplayFocus-1);
            if(pressed&KEY_DDOWN)gameplayFocus=gameplayFocus>=gameplayApply?gameplayFocus:std::min(gameplayApply,gameplayFocus+1);
            if(gameplayFocus>=gameplayApply) {if(pressed&KEY_DLEFT)gameplayFocus=gameplayApply;if(pressed&KEY_DRIGHT)gameplayFocus=gameplayBack;}
            if((pressed&KEY_A)||key==KEY_RETURN)act(gameplayFocus);
            if((pressed&KEY_B)||key==KEY_ESCAPE)done=true;
            int x,y;if(!done&&ctr_input_take_help_touch(&x,&y)) {
                if(contains(tabBasic,x,y))switchTab(0);else if(contains(tabAdvanced,x,y))switchTab(1);else if(contains(tabGraphics,x,y))switchTab(3);
                else for(int i=0;i<6;++i)if(contains(gameplayRows[i],x,y)){gameplayFocus=i;act(i);break;}
            }
            Gesture gesture;while(touch_get_gesture(&gesture)){}
            if(!done&&(tab!=2||old!=gameplayFocus||!(before==advanced)||failed))drawSettings();
            renderPresent();sharedFpsLimiter.throttle();continue;
        }
        if(advancedTab) {
            const auto oldAdvanced=advanced; const int oldAF=advancedFocus,oldAD=advancedDrag; const bool oldReset=confirmReset,oldFailure=failed;
            if(pressed & KEY_DUP) advancedFocus=advancedFocus>=4?3:std::max(0,advancedFocus-1);
            if(pressed & KEY_DDOWN) advancedFocus=advancedFocus>=4?advancedFocus:std::min(4,advancedFocus+1);
            if(advancedFocus!=3) confirmReset=false;
            if(advancedFocus<3) {
                const auto range=ctr_advanced::ranges[advancedFocus];
                if(pressed & KEY_DLEFT) valueAt(advancedFocus)=ctr_advanced::normalize(valueAt(advancedFocus)-range.step,range);
                if(pressed & KEY_DRIGHT) valueAt(advancedFocus)=ctr_advanced::normalize(valueAt(advancedFocus)+range.step,range);
            } else if(advancedFocus>=4) {
                if(pressed & KEY_DLEFT) advancedFocus=4;
                if(pressed & KEY_DRIGHT) advancedFocus=5;
            }
            if((pressed & KEY_A)||key==KEY_RETURN) activateAdvanced(advancedFocus);
            if((pressed & KEY_B)||key==KEY_ESCAPE) done=true;
            if(!done && (held & KEY_TOUCH)) {
                touchPosition pos; hidTouchRead(&pos);
                if(pressed & KEY_TOUCH) for(int i=0;i<3;++i) if(contains(advancedRows[i],pos.px,pos.py)) advancedDrag=i;
                if(advancedDrag>=0) {advancedFocus=advancedDrag;confirmReset=false;valueAt(advancedDrag)=ctr_advanced::fromPosition(pos.px,ctr_advanced::ranges[advancedDrag],sliderLeft,sliderRight);}
            } else advancedDrag=-1;
            int x,y;
            if(!done && ctr_input_take_help_touch(&x,&y) && advancedDrag<0 && oldAD<0) {
                if(contains(tabBasic,x,y)) switchTab(0);
                else if(contains(tabGameplay,x,y)) switchTab(2);
                else if(contains(tabGraphics,x,y)) switchTab(3);
                else for(int i=0;i<6;++i) if(contains(advancedRows[i],x,y)) {
                    advancedFocus=i; if(i!=3)confirmReset=false;
                    if(i<3) valueAt(i)=ctr_advanced::fromPosition(x,ctr_advanced::ranges[i],sliderLeft,sliderRight);
                    else activateAdvanced(i);
                    break;
                }
            }
            Gesture gesture; while(touch_get_gesture(&gesture)) {}
            if(!done && (tab!=1 || !(oldAdvanced==advanced) || oldAF!=advancedFocus || oldAD!=advancedDrag || oldReset!=confirmReset || oldFailure!=failed)) drawSettings();
            renderPresent(); sharedFpsLimiter.throttle(); continue;
        }
        const int oldFocus=focus; const int oldChosen=chosen; const bool oldFailed=failed; const bool oldSwapped=swapped; const bool oldSquare=square;
        const int oldSpeed=speed; const bool oldDrag=speedDrag;
        if(pressed & KEY_DUP) focus=focus>=applyRow?speedRow:std::max(0,focus-1);
        if(pressed & KEY_DDOWN) focus=focus>=applyRow?focus:std::min(applyRow,focus+1);
        if(focus==speedRow) {
            if(pressed & KEY_DLEFT) speed=ctr_cursor_speed::normalize(speed-ctr_cursor_speed::increment);
            if(pressed & KEY_DRIGHT) speed=ctr_cursor_speed::normalize(speed+ctr_cursor_speed::increment);
        } else if(focus==styleRow && chosen==2) {
            if(pressed & KEY_DLEFT) square=false;
            if(pressed & KEY_DRIGHT) square=true;
        } else if(focus>=applyRow) {
            if(pressed & KEY_DLEFT) focus=applyRow;
            if(pressed & KEY_DRIGHT) focus=backRow;
        }
        if((pressed & KEY_A) || key==KEY_RETURN) activate(focus);
        if((pressed & KEY_B) || key==KEY_ESCAPE) done=true;
        int x,y;
        // Capture only presses that start in the slider row. Native samples
        // keep it draggable even if SDL does not emit motion events.
        if(!done && (held & KEY_TOUCH)) {
            touchPosition pos; hidTouchRead(&pos);
            if((pressed & KEY_TOUCH) && contains(buttons[speedRow],pos.px,pos.py)) speedDrag=true;
            if(speedDrag) {focus=speedRow;speed=ctr_cursor_speed::fromPosition(pos.px,sliderLeft,sliderRight);}
        } else speedDrag=false;
        if(!done && ctr_input_take_help_touch(&x,&y) && !speedDrag && !oldDrag) {
            if(contains(tabAdvanced,x,y)) switchTab(1);
            else if(contains(tabGameplay,x,y)) switchTab(2);
                else if(contains(tabGraphics,x,y)) switchTab(3);
            else for(int i=0;i<8;++i) {
                if(!contains(buttons[i],x,y)) continue;
                focus=i;
                if(i==speedRow) {
                    speed=ctr_cursor_speed::fromPosition(x,sliderLeft,sliderRight);
                    speedDrag=(held & KEY_TOUCH)!=0;
                } else activate(i);
                break;
            }
        }
        Gesture gesture; while(touch_get_gesture(&gesture)) {}
        if(!done && (tab!=0 || oldFocus!=focus || oldChosen!=chosen || oldFailed!=failed || oldSwapped!=swapped || oldSquare!=square || oldSpeed!=speed || oldDrag!=speedDrag)) drawSettings();
        renderPresent(); sharedFpsLimiter.throttle();
    }
    while(_game_user_wants_to_quit==0 && (ctr_input.frame.kHeld & (KEY_TOUCH|KEY_A|KEY_B))) {
        sharedFpsLimiter.mark(); inputGetInput(); Gesture gesture; while(touch_get_gesture(&gesture)) {}
        renderPresent(); sharedFpsLimiter.throttle();
    }
    ctr_input_sync_help_buttons();
    background.unlock(); panel.unlock(); up.unlock(); down.unlock(); lampUp.unlock(); lampDown.unlock(); rotary.unlock(); previewHud.unlock(); previewMap.unlock(); prefs.unlock(); sliderOff.unlock(); sliderOn.unlock();
    windowDestroy(win); ctr_input.mode=previousMode;
    setActiveRectMap(previousPreset != ctrControlPreset() && isGameplayRectMap(previousLayout) ? DISPLAY_GUI : previousLayout);
    _mouse_set_position(mx,my); if(!hidden) mouseShowCursor(); ctr_gfx_invalidate();
}
} // namespace fallout
#endif
