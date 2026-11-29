#ifndef FALLOUT_CTR_CONTROLS_HELP_H
#define FALLOUT_CTR_CONTROLS_HELP_H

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
    {"DIALOGUE", "DIALOGUE", {"Talk with interaction cursor.", "Touch a response to choose it.", "Read the NPC reply on top.", "Tap REVIEW for dialogue log.", "D-pad Up/Down: Scroll review", "B: Close dialogue review", "Tap BARTER when available.", "Use speech to avoid some fights."}},
    {"CHARACTER & PIP-BOY", "CHARACTER", {"Touch CHAR for character stats.", "D-pad Up/Down: Scroll", "R / L: Left / right-click", "A / B: Confirm / close dialogs", "Touch PIP to open Pip-Boy.", "Circle Pad / D-pad: Cursor", "A / R: Select Pip-Boy entry", "Touch the displayed buttons."}},
    {"BEGINNER TIPS", "BEGINNER TIPS", {"Talk to people for quests.", "Save often in multiple slots.", "L: Switch cursor modes", "Use the skill menu for actions.", "Pip-Boy shows quest progress.", "Keep enough AP to move.", "You can avoid some fights.", "Options > Controls: This guide"}},
    {"MODS & INSTALL", "MODS & INSTALL", {"Mods are downloaded separately.", "Use the GitHub install guide.", "Et Tu / Nevada / Sonora: games", "UPU: Fallout 2 enhancements", "Install each in its own profile.", "Select mod, then relaunch.", "Profiles keep separate saves.", "Some PC mods are incompatible."}},
    {"ADVANCED SETTINGS", "ADVANCED", {"Options > Control Settings", "L / R: Change settings tab", "PRESETS: Choose Touch Play", "Knob: Joystick / Touch Pad", "Cursor: 50 / 150 / 250%", "ADVANCED: Deadzone / camera", "Movement: DIRECT sensitivity", "RESET twice; APPLY to save"}},
    {"GAMEPLAY OPTIONS", "GAMEPLAY", {"Hold START, then tap R: Save", "Hold START, then tap L: Load", "Confirm before quick load", "GAMEPLAY: Camera follow", "Manual pan overrides follow", "Remember Zoom: Last zoom", "Unlocks: Top-right picture", "Menus queue unlock popups"}},
    {"NEW 3DS CONTROLS", "NEW 3DS", {"", "", "", "", "A still switches focus.", "Circle Pad still moves cursor.", "D-pad overrides C-stick.", "Settings: ddraw.ini"}},
};
inline constexpr int kPageCount = sizeof(pages)/sizeof(pages[0]);
inline constexpr int kTopX = 120, kBottomX = 160, kBottomY = 240;
struct Hit { int x,y,w,h; };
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
inline void pipScreen(int win,const FrmImage& pip,int x,int y,int w) {
    // Original pipboy.cc defines the CRT content at (254,46), 374x410.
    // Crop (240,20)..(640,480), preserving 14/12px horizontal and
    // 26/24px vertical borders. Content then occupies y=26..215.
    windowFill(win,x,y,w,240,_colorTable[10570]);
    if(!validImage(pip) || pip.getWidth()!=640 || pip.getHeight()!=480) {
        windowFill(win,x+14,y+26,w-26,190,_colorTable[0]);
        return;
    }
    auto* dst=windowGetBuffer(win); const auto* src=pip.getData();
    for(int j=0;j<240;++j) for(int i=0;i<w;++i)
        dst[(y+j)*640+x+i]=src[(20+insetAxis(j,240,460,26,24))*640+240+insetAxis(i,w,400,14,12)];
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
inline bool drawTouchPlayCard(int win, int x, int y) {
    using namespace ctr_touch;
    constexpr int width = 146;
    constexpr int panelHeight = 90;
    constexpr int sourceTop = 0;
    const int panelY = y+16;
    const auto scaleX=[](int value) { return value*width/320; };
    const auto scaleY=[](int value) { return (value-sourceTop)*panelHeight/(240-sourceTop); };
    FrmImage casing;
    if (!casing.lock(buildFid(OBJ_TYPE_INTERFACE, 220, 0, 0, 0)) || !validImage(casing)) return false;
    buttonArt(win,casing,x,panelY,width,panelHeight,false);
    for (const auto& tile : hudTiles) {
        const int fid = &tile==&hudTiles[WeaponTile] ? 32 : tile.previewArt;
        if (fid<0) continue;
        FrmImage image;
        if (image.lock(buildFid(OBJ_TYPE_INTERFACE,fid,0,0,0))) {
            const auto& box = tile.dst;
            buttonArt(win,image,x+scaleX(box.x),panelY+scaleY(box.y),
                scaleX(box.x+box.w)-scaleX(box.x),scaleY(box.y+box.h)-scaleY(box.y),false);
        }
    }
    FrmImage commandPlate;
    commandPlate.lock(buildFid(OBJ_TYPE_INTERFACE,221,0,0,0));
    for(const auto& command:commandButtons) {
        const Box& b=command.dst;
        const int bx=x+scaleX(b.x),by=panelY+scaleY(b.y);
        const int bw=scaleX(b.x+b.w)-scaleX(b.x),bh=scaleY(b.y+b.h)-scaleY(b.y);
        buttonArt(win,commandPlate,bx,by,bw,bh,false);
        label(win,bx,by,bw,bh,command.label,_colorTable[32747],true);
    }
    const int rim = _colorTable[16912], well = _colorTable[4228], cap = _colorTable[10570];
    const int previewRadius = scaleX(radius);
    const int previewRadiusY = radius*panelHeight/240;
    auto* dst = windowGetBuffer(win);
    for (int row=-previewRadiusY; row<=previewRadiusY; ++row) {
        for (int col=-previewRadius; col<=previewRadius; ++col) {
            const int scaledRow = row*previewRadius/previewRadiusY;
            const int distance = scaledRow*scaledRow+col*col;
            if (ctrTouchSquarePad() || distance<=previewRadius*previewRadius) {
                dst[(panelY+scaleY(cy)+row)*640+x+scaleX(cx)+col] =
                    ctrTouchSquarePad() ? ((std::abs(col)==previewRadius || std::abs(row)==previewRadiusY)?rim:_colorTable[132]) : distance>(previewRadius-2)*(previewRadius-2) ? rim : distance<36 ? cap : well;
            }
        }
    }
    const int amber = _colorTable[(28<<10)|(21<<5)|8];
    label(win,x,y,width,14,"TOUCH PLAY",amber,true);
    label(win,x+scaleX(directToggle.x),panelY+scaleY(directToggle.y),scaleX(directToggle.w),10,"DIRECT",amber,true);
    label(win,x+scaleX(runToggle.x),panelY+scaleY(runToggle.y),scaleX(runToggle.w),10,"AUTO RUN",amber,true);
    const auto combatBox=hudTiles[CombatTile].dst;
    label(win,x+scaleX(combatBox.x),panelY+scaleY(combatBox.y),scaleX(combatBox.w),scaleY(combatBox.h),"TURN / END",amber,true);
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
    const int metal=_colorTable[10570],black=_colorTable[0],green=_colorTable[992];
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
        using namespace ctr_touch;
        windowFill(win,hx,hy,hw,hh,metal);
        auto scaled=[&](const Box& b){return Box{hx+b.x*hw/320,hy+b.y*hh/240,(b.x+b.w)*hw/320-b.x*hw/320,(b.y+b.h)*hh/240-b.y*hh/240};};
        for(const auto& t:hudTiles){const auto b=scaled(t.dst);tile(t.src.x,t.src.y-380,t.src.w,t.src.h,b.x,b.y,b.w,b.h);}
        for(const auto& key:commandButtons){const auto b=scaled(key.dst);if(b.w>0&&b.h>0)buttonArt(win,mapFace,b.x,b.y,b.w,b.h,false);}
        for(const auto& t:{directToggle,runToggle}){const auto b=scaled(t);if(b.w>0&&b.h>0)windowFill(win,b.x,b.y,b.w,b.h,black);}
        const int r=std::max(1,radius*hh/240),mx=hx+cx*hw/320,my=hy+cy*hh/240;
        auto* out=windowGetBuffer(win);
        for(int j=-r;j<=r;++j)for(int i=-r;i<=r;++i)if(square || i*i+j*j<=r*r)
            out[(my+j)*640+mx+i]=square?(std::max(std::abs(i),std::abs(j))==r?metal:_colorTable[132]):i*i+j*j<=r*r/4?metal:_colorTable[4228];
    }else {
        // Classic and Alternative both have the real two-row HUD, but on
        // opposite screens. The gameplay schematic makes this unmistakable.
        const int row=hh/2,left=hw*206/326;
        tile(0,0,206,99,hx,hy,left,row);
        tile(520,0,120,99,hx+left,hy,hw-left,row);
        tile(206,0,314,99,hx,hy+row,hw,hh-row);
    }
    // A tiny green status strip makes the HUD visible at thumbnail size.
    windowFill(win,hx+1,hy+1,std::max(1,hw/3),1,green);
}
inline void draw(int win, const FrmImage& pip, const FrmImage& panel, const FrmImage& up, const FrmImage& down,
    const FrmImage& lampUp, const FrmImage& lampDown, const FrmImage& previewHud, const FrmImage& previewMap, int selected, int opened, int count, bool shoulder, bool stick) {
    const int black=_colorTable[0], green=_colorTable[992], bright=_colorTable[32747];
    windowFill(win,0,0,640,480,black);
    pipScreen(win,pip,kTopX,0,400);
    // Draw directly on the original CRT, with a safe inset for its curves.
    // No opaque rectangle may overlap the bezel.
    label(win,kTopX+30,31,340,15,"PIP-BOY 2000 / FIELD MANUAL",bright,true);
    windowFill(win,kTopX+30,48,340,1,green);
    label(win,kTopX+30,52,340,15,pages[opened].title,green,true);
    bool hasCard=false;
    if(opened==0) {
        if(ctrTouchPlay()) hasCard=drawTouchPlayCard(win,kTopX+222,79);
        if(!hasCard) {
            // All presets have a layout picture, even before entering gameplay.
            presetPreview(win,ctrControlPreset(),kTopX+252,76,112,116,previewHud,previewMap);
            label(win,kTopX+252,194,112,11,ctrAlternativeControls()?"GAME BOTTOM":"GAME TOP",green,true);
            hasCard=true;
        }
    } else hasCard=drawCard(win,opened,kTopX+279,79,89,112);
    const char* touchGeneral[]={(!ctrDirectMovement()&&ctrTouchControlsSwapped())?"Touch stick: Camera":"Touch stick: Cursor",ctrDirectMovement()?"Circle Pad: Move character":ctrTouchControlsSwapped()?"Circle Pad: Cursor":"Circle Pad: Camera",ctrDirectMovement()?"D-pad / ABXY: Pan camera":"C-stick / D-pad: Pan camera","R: Interact / L: Mode","INTERACT / ACTION: R / L","Red switch by weapon: Hands","DIRECT: Circle Pad movement","AUTO RUN: Run when able"};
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
        buttonArt(win,sel && validImage(down)?down:up,kBottomX+r.x,kBottomY+r.y,r.w,r.h,false);
        const auto& lamp=sel && validImage(lampDown)?lampDown:lampUp;
        if(validImage(lamp)) {
            const int lw=std::min(18,lamp.getWidth());
            const int lh=std::max(1,std::min(18,lw*lamp.getHeight()/lamp.getWidth()));
            buttonArt(win,lamp,kBottomX+r.x+8,kBottomY+r.y+(r.h-lh)/2,lw,lh,false);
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
    constexpr Hit tabGameplay{212,3,96,18};
    constexpr Hit gameplayRows[]={{12,38,296,55},{12,103,296,55},{12,202,144,24},{164,202,144,24}};
    auto toggleGameplay=[&](int i)->bool& {return i==0?advanced.follow:advanced.rememberZoom;};
    int advancedFocus=0, advancedDrag=-1;
    constexpr Hit tabBasic{12,3,96,18},tabAdvanced{112,3,96,18};
    constexpr Hit advancedRows[]={{12,23,296,51},{12,76,296,51},{12,129,296,51},{12,182,296,18},{12,202,144,24},{164,202,144,24}};
    const char* advancedNames[]={"TOUCH DEADZONE","CAMERA SPEED","MOVEMENT SENSITIVITY"};
    auto valueAt=[&](int i)->int& {return i==0?advanced.deadzone:i==1?advanced.camera:advanced.movement;};
    auto switchTab=[&](int next){tab=next;advancedTab=next==1;speedDrag=false;advancedDrag=-1;confirmReset=false;};

    constexpr int swapRow=3, styleRow=4, speedRow=5, applyRow=6, backRow=7;
    // Align knob coordinates with the full Preferences panel (10px border,
    // source track 35px below its top). Keep all hit regions inside 320x240.
    constexpr int trackX=22,trackY=184,trackW=276,knobW=21,knobH=12;
    constexpr int sliderLeft=trackX+knobW/2,sliderRight=trackX+trackW-knobW+knobW/2;
    constexpr Hit buttons[]={{12,23,296,28},{12,52,296,28},{12,81,296,28},{12,110,296,18},{12,129,296,18},{12,149,296,51},{12,202,144,24},{164,202,144,24}};
    const char* names[]={"CLASSIC 3DS","ALTERNATIVE 3DS","TOUCH PLAY","SWAP JOYSTICKS","TOUCH STYLE","CURSOR SPEED","APPLY","BACK"};
    const char* classic[]={"Gameplay: Top screen","Touch: Interface","Circle Pad: Cursor","D-pad: Camera","R / L: Mouse clicks","A: Switch focus"};
    const char* alt[]={"Gameplay: Bottom screen","Touch: Move / interact","Circle Pad: Camera","D-pad: Menu buttons","A: Confirm; B: Back","R / L: Mouse clicks"};
    const char* presetNames[]={"CLASSIC 3DS","ALTERNATIVE 3DS","TOUCH PLAY"};
    auto drawSettings=[&]() {
        const int green=_colorTable[992], bright=_colorTable[32747];
        windowFill(win,0,0,640,480,_colorTable[0]);
        pipScreen(win,background,kTopX,0,400);
        label(win,kTopX+30,31,340,15,"PIP-BOY 2000 / CONTROL SETTINGS",bright,true);
        windowFill(win,kTopX+30,48,340,1,green);
        label(win,kTopX+30,53,340,15,presetNames[chosen],green,true);
        presetPreview(win,chosen,kTopX+252,74,112,106,previewHud,previewMap,square);
        const char* touch[]={"Gameplay: Top screen",(!direct&&swapped)?(square?"Touch pad: Camera":"Touch stick: Camera"):(square?"Touch pad: Cursor":"Touch stick: Cursor"),direct?"Circle Pad: Move character":swapped?"Circle Pad: Cursor":"Circle Pad: Camera",direct?"ABXY / D-pad: Camera":"C-stick / D-pad: Camera","R: Interact / L: Mode","Tap INTERACT / ACTION"};
        for(int i=0;i<6;++i) label(win,kTopX+30,74+i*18,220,16,(chosen==2?touch:chosen==1?alt:classic)[i],green);
        label(win,kTopX+30,188,340,14,chosen==2?(square?"STYLE: TOUCH PAD / DIRECT / AUTO RUN":"STYLE: JOYSTICK / DIRECT / AUTO RUN"):"Running: Options > Preferences",green);
        label(win,kTopX+30,204,340,12,failed?"SAVE FAILED - CHECK SD CARD":chosen?"Experimental preset":"Original control preset",bright);
        controlPanel(win,panel);
        for(int i=0;i<3;++i) {
            const auto r=i==0?tabBasic:i==1?tabAdvanced:tabGameplay; const bool active=tab==i;
            settingsPlate(win,active&&validImage(down)?down:up,kBottomX+r.x,kBottomY+r.y,r.w,r.h);
            label(win,kBottomX+r.x,kBottomY+r.y+3,r.w,12,i==0?"PRESETS":i==1?"ADVANCED":"GAMEPLAY",active?green:_colorTable[18979],true);
        }
        if(tab==2) {
            pipScreen(win,background,kTopX,0,400);
            label(win,kTopX+30,31,340,15,"PIP-BOY 2000 / GAMEPLAY",bright,true);
            windowFill(win,kTopX+30,48,340,1,green);
            const char* lines[]={"START + R: Quick save","START + L: Quick load (confirm)","Hold START first, then shoulder.","Camera follow: exploration / combat","Camera follow: smooth viewport pan","Remember last zoom across restarts"};
            for(int i=0;i<6;++i)label(win,kTopX+30,65+i*23,340,16,lines[i],green);
            const char* labels[]={"CAMERA FOLLOW","REMEMBER ZOOM","APPLY","BACK"};
            for(int i=0;i<4;++i) {
                const auto r=gameplayRows[i]; const bool active=i==gameplayFocus;
                settingsPlate(win,active&&validImage(down)?down:up,kBottomX+r.x,kBottomY+r.y,r.w,r.h);
                if(i<2) {
                    auto* out=windowGetBuffer(win)+(kBottomY+r.y+8)*640+kBottomX+r.x+14;
                    ctr_pref_switch::paint(out,640,28,28,rotary,toggleGameplay(i));
                    char title[48];std::snprintf(title,sizeof(title),"%s: %s",labels[i],toggleGameplay(i)?"ON":"OFF");
                    label(win,kBottomX+r.x+48,kBottomY+r.y+15,r.w-55,14,title,active?green:_colorTable[18979]);
                } else label(win,kBottomX+r.x,kBottomY+r.y+6,r.w,12,labels[i],active?green:_colorTable[18979],true);
            }
            label(win,kBottomX+12,kBottomY+228,296,10,"L/R: TAB  D-PAD: SELECT  A: OK  B: BACK",bright,true);
            windowRefresh(win);ctr_gfx_invalidate();return;
        }
        if(advancedTab) {
            // The existing top CRT becomes a context-sensitive guide, leaving the presets untouched.
            pipScreen(win,background,kTopX,0,400);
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
                    const int knobX=ctr_advanced::position(valueAt(i),ctr_advanced::ranges[i],sliderLeft,sliderRight)-knobW/2;
                    buttonArt(win,advancedDrag==i&&validImage(sliderOn)?sliderOn:sliderOff,kBottomX+knobX,kBottomY+r.y+35,knobW,knobH,false);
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
            } else if(validImage(lamp)) {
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
            } else label(win,kBottomX+r.x+32,kBottomY+r.y+(r.h-12)/2,r.w-40,12,text,active?green:_colorTable[18979],true);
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
            if(confirmReset) { advanced={}; speed=ctr_cursor_speed::normal; swapped=false; square=true; confirmReset=false; failed=false; }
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
        if(pressed & (KEY_L|KEY_R)) {switchTab((tab+((pressed&KEY_R)?1:2))%3); drawSettings(); renderPresent(); sharedFpsLimiter.throttle(); continue;}
        if(tab==2) {
            const auto before=advanced;const int old=gameplayFocus;
            auto act=[&](int i){if(i<2)toggleGameplay(i)=!toggleGameplay(i);else if(i==2)activate(applyRow);else done=true;};
            if(pressed&KEY_DUP)gameplayFocus=gameplayFocus>=2?1:std::max(0,gameplayFocus-1);
            if(pressed&KEY_DDOWN)gameplayFocus=gameplayFocus>=2?gameplayFocus:std::min(2,gameplayFocus+1);
            if(gameplayFocus>=2) {if(pressed&KEY_DLEFT)gameplayFocus=2;if(pressed&KEY_DRIGHT)gameplayFocus=3;}
            if((pressed&KEY_A)||key==KEY_RETURN)act(gameplayFocus);
            if((pressed&KEY_B)||key==KEY_ESCAPE)done=true;
            int x,y;if(!done&&ctr_input_take_help_touch(&x,&y)) {
                if(contains(tabBasic,x,y))switchTab(0);else if(contains(tabAdvanced,x,y))switchTab(1);
                else for(int i=0;i<4;++i)if(contains(gameplayRows[i],x,y)){gameplayFocus=i;act(i);break;}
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
