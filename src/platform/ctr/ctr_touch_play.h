#ifndef FALLOUT_CTR_TOUCH_PLAY_H
#define FALLOUT_CTR_TOUCH_PLAY_H
#include <algorithm>
namespace fallout::ctr_touch {
struct Box { int x,y,w,h; constexpr bool contains(int px,int py) const {return px>=x && py>=y && px<x+w && py<y+h;} };
enum Action { None=-1, Stick, Hud, EndTurn, EndCombat, DirectToggle, RunToggle, Inventory, Map, Character, Pip, Skills, Options, Hands, Interact, ActionMode, PrevTarget, NextTarget, ReloadWeapon, AimWeapon, ToggleCombatLog };
inline constexpr int cx=184, cy=175, radius=38;
inline constexpr int inputRadius=33;
inline constexpr Box controlPad{cx-radius,cy-radius,2*radius+1,2*radius+1};
inline constexpr int padDelta(int delta) { return std::clamp(delta,-inputRadius,inputRadius); }
struct HudTile { Box src, dst; int previewArt = -1; Action action = Hud; };
enum HudTileIndex { WeaponTile = 1, CombatTile = 3, StatsTile = 4 };
inline constexpr HudTile hudTiles[]={
    {{0,380,206,100},{0,0,196,103}},     // live message log
    {{260,380,200,100},{6,141,137,73}}, // weapon and action points
    {{218,386,22,21},{237,143,23,23},6,Hands},  // original red hand switch
    {{580,418,57,58},{250,13,67,76}},   // TURN and END
    {{460,380,60,100},{197,0,50,102}},   // HP and AC
    {{523,386,22,21},{279,143,23,23},6,Skills},  // Skilldex
    {{210,441,34,34},{258,177,23,23},18,Options}, // Options
};
// Equal-width navigation keys and a common bottom switch/action row.
// Renderer and input both consume these rectangles.
struct CommandButton { Box dst; Action action; const char* label; };
inline constexpr CommandButton commandButtons[]={
    {{8,110,70,26},Inventory,"INV"},
    {{86,110,70,26},Map,"MAP"},
    {{164,110,70,26},Character,"CHA"},
    {{242,110,70,26},Pip,"PIP"},
    {{208,216,52,22},Interact,"INTERACT"},
    {{264,216,52,22},ActionMode,"ACTION"},
};
// Targeting overlays the log; the red toggle occupies the unused space above HP.
inline constexpr Box combatToggle{198,2,48,17};
inline constexpr CommandButton combatButtons[]={
    {{3,79,45,23},PrevTarget,"PREV"},{{51,79,45,23},NextTarget,"NEXT"},
    {{99,79,45,23},ReloadWeapon,"RELOAD"},{{147,79,46,23},AimWeapon,"AIM"},
};
inline constexpr bool combatCommand(Action a){return a>=PrevTarget&&a<=AimWeapon;}
inline constexpr Box directToggle{4,216,98,22}, runToggle{106,216,98,22};
inline bool hudSource(int x,int y,int& sx,int& sy) {
    for(const auto& t:hudTiles) if(t.dst.contains(x,y)) {
        sx=t.src.x+(x-t.dst.x)*t.src.w/t.dst.w;
        sy=t.src.y+(y-t.dst.y)*t.src.h/t.dst.h;
        return true;
    }
    return false;
}
inline constexpr bool controlContains(int x,int y,bool square) {
    if(!controlPad.contains(x,y))return false;
    const int dx=x-cx,dy=y-cy;
    return square || dx*dx+dy*dy<=radius*radius;
}
inline Action hit(int x,int y,bool square=true,bool combat=false,bool overlay=true) {
    if(x<0||x>=320||y<0||y>=240)return None;
    if(combat&&combatToggle.contains(x,y))return ToggleCombatLog;
    if(combat&&overlay){
        for(const auto& b:combatButtons)if(b.dst.contains(x,y))return b.action;
        if(hudTiles[0].dst.contains(x,y))return None;
    }
    if(directToggle.contains(x,y))return DirectToggle;
    if(runToggle.contains(x,y))return RunToggle;
    for(const auto& button:commandButtons) if(button.dst.contains(x,y)) return button.action;
    int sx,sy;
    if(hudTiles[CombatTile].dst.contains(x,y)) {
        if(hudSource(x,y,sx,sy)&&sx>=590&&sx<628) {
            if(sy>=423&&sy<445)return EndTurn;
            if(sy>=445&&sy<467)return EndCombat;
        }
        return None;
    }
    if(controlContains(x,y,square))return Stick;
    for(const auto& tile:hudTiles) {
        if(&tile!=&hudTiles[StatsTile] && tile.dst.contains(x,y)) return tile.action;
    }
    return None;
}
// Visual feedback is separate from release-time action dispatch.
inline Action pressedAction(bool owned,Action capture,int x,int y,int hudX,int hudY,bool combat,bool square=true,bool overlay=true) {
    if(!owned || capture!=hit(x,y,square,combat,overlay))return None;
    if(capture==ToggleCombatLog)return combat?capture:None;
    if(capture==EndTurn || capture==EndCombat || combatCommand(capture))return combat?capture:None;
    if(capture==Hud){
        int sx,sy;
        return hudX>=267&&hudX<455&&hudY>=406&&hudY<473&&hudSource(x,y,sx,sy)
            && sx>=267&&sx<455&&sy>=406&&sy<473?Hud:None;
    }
    return capture==Stick?None:capture;
}
inline constexpr int pressedFid(Action a) {
    switch(a) {
    case Inventory:return 46; case Map:case Interact:case ActionMode:return 10;
    case Character:return 56; case Pip:return 58;
    case Skills:case Hands:return 7; case Options:return 17;
    case EndTurn:return 106; case EndCombat:return 108;
    default:return -1;
    }
}
inline Box projectBox(const HudTile& tile,Box src) {
    const auto& a=tile.src;const auto& b=tile.dst;
    auto ceilScale=[](int n,int dst,int size){return (n*dst+size-1)/size;};
    const int x=ceilScale(src.x-a.x,b.w,a.w),y=ceilScale(src.y-a.y,b.h,a.h);
    return {b.x+x,b.y+y,ceilScale(src.x+src.w-a.x,b.w,a.w)-x,
        ceilScale(src.y+src.h-a.y,b.h,a.h)-y};
}
inline Box hudPressBox(Action a) {
    if(a==Hud)return projectBox(hudTiles[WeaponTile],{267,406,188,67});
    if(a==EndTurn || a==EndCombat)return projectBox(hudTiles[CombatTile],{590,a==EndTurn?423:445,38,22});
    for(const auto& tile:hudTiles)if(tile.action==a && a!=None)return tile.dst;
    return {0,0,0,0};
}
inline bool hudPress(Action a) {return a==Hud||a==Hands||a==Skills||a==Options||a==EndTurn||a==EndCombat;}
inline int cursorStep(int delta,int divisor,int deadZone) {
    if(delta>=-deadZone&&delta<=deadZone)return 0;
    const int step=delta/divisor;
    return step==0?(delta>0?1:-1):step;
}
struct Axes {int x,y;};
struct Routing {Axes cursor, camera;};
inline Routing route(bool swapped,int circleX,int circleY,int touchX,int touchY,int divisor,int deadzone=10) {
    const Axes physical{cursorStep(circleX,divisor,16),cursorStep(circleY,divisor,16)};
    const Axes virtualStick{cursorStep(touchX,8,deadzone),cursorStep(touchY,8,deadzone)};
    const auto direction=[](int d,int zone){return d>zone?1:d< -zone?-1:0;};
    return swapped?Routing{physical,{direction(touchX,deadzone),direction(touchY,deadzone)}}:
        Routing{virtualStick,{direction(circleX,24),direction(circleY,24)}};
}
// Direct movement uses the Circle Pad and leaves the touch stick on cursor duty.
inline Routing routeTouch(bool swapped,bool direct,int circleX,int circleY,int touchX,int touchY,int divisor,int deadzone=10) {
    if(direct) return route(false,0,0,touchX,touchY,divisor,deadzone);
    return route(swapped,circleX,circleY,touchX,touchY,divisor,deadzone);
}
}
#endif
