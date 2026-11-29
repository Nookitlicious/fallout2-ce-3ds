#ifndef FALLOUT_CTR_TOUCH_PLAY_H
#define FALLOUT_CTR_TOUCH_PLAY_H
#include <algorithm>
namespace fallout::ctr_touch {
struct Box { int x,y,w,h; constexpr bool contains(int px,int py) const {return px>=x && py>=y && px<x+w && py<y+h;} };
enum Action { None=-1, Stick, Hud, EndTurn, EndCombat, DirectToggle, RunToggle, Inventory, Map, Character, Pip, Skills, Options, Hands, Interact, ActionMode };
inline constexpr int cx=263, cy=172, radius=33;
struct HudTile { Box src, dst; int previewArt = -1; Action action = Hud; };
enum HudTileIndex { WeaponTile = 1, CombatTile = 3, StatsTile = 4 };
inline constexpr HudTile hudTiles[]={
    {{0,380,206,100},{0,0,196,103}},     // live message log
    {{260,380,200,100},{46,142,168,76}}, // weapon and action points
    {{218,386,22,21},{12,143,26,24},6,Hands},  // original red hand switch
    {{580,418,57,58},{218,207,94,33}},   // TURN and END
    {{460,380,60,100},{197,0,50,102}},   // HP and AC
    {{523,386,22,21},{12,173,26,22},6,Skills},  // Skilldex
    {{210,441,34,34},{12,198,26,22},18,Options}, // Options
};
// All six command keys share one face and the same hit-test geometry.
struct CommandButton { Box dst; Action action; const char* label; };
inline constexpr CommandButton commandButtons[]={
    {{12,110,65,26},Inventory,"INV"},
    {{89,110,65,26},Map,"MAP"},
    {{166,110,65,26},Character,"CHA"},
    {{243,110,65,26},Pip,"PIP"},
    {{250,10,67,36},Interact,"INTERACT"},
    {{250,55,67,36},ActionMode,"ACTION"},
};
inline constexpr Box directToggle{5,222,98,17}, runToggle{108,222,96,17};
inline bool hudSource(int x,int y,int& sx,int& sy) {
    for(const auto& t:hudTiles) if(t.dst.contains(x,y)) {
        sx=t.src.x+(x-t.dst.x)*t.src.w/t.dst.w;
        sy=t.src.y+(y-t.dst.y)*t.src.h/t.dst.h;
        return true;
    }
    return false;
}
inline Action hit(int x,int y) {
    if(x<0||x>=320||y<0||y>=240)return None;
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
    int dx=x-cx,dy=y-cy;
    if(dx*dx+dy*dy<=radius*radius)return Stick;
    for(const auto& tile:hudTiles) {
        if(&tile!=&hudTiles[StatsTile] && tile.dst.contains(x,y)) return tile.action;
    }
    return None;
}
inline int cursorStep(int delta,int divisor,int deadZone) {
    if(delta>=-deadZone&&delta<=deadZone)return 0;
    const int step=delta/divisor;
    return step==0?(delta>0?1:-1):step;
}
struct Axes {int x,y;};
struct Routing {Axes cursor, camera;};
inline Routing route(bool swapped,int circleX,int circleY,int touchX,int touchY,int divisor) {
    const Axes physical{cursorStep(circleX,divisor,16),cursorStep(circleY,divisor,16)};
    const Axes virtualStick{cursorStep(touchX,8,10),cursorStep(touchY,8,10)};
    const auto direction=[](int d,int zone){return d>zone?1:d< -zone?-1:0;};
    return swapped?Routing{physical,{direction(touchX,10),direction(touchY,10)}}:
        Routing{virtualStick,{direction(circleX,24),direction(circleY,24)}};
}
// Direct movement uses the Circle Pad and leaves the touch stick on cursor duty.
inline Routing routeTouch(bool swapped,bool direct,int circleX,int circleY,int touchX,int touchY,int divisor) {
    if(direct) return route(false,0,0,touchX,touchY,divisor);
    return route(swapped,circleX,circleY,touchX,touchY,divisor);
}
}
#endif
