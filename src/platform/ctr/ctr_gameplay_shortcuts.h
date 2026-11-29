#ifndef FALLOUT_CTR_GAMEPLAY_SHORTCUTS_H
#define FALLOUT_CTR_GAMEPLAY_SHORTCUTS_H
#include <algorithm>
namespace fallout::ctr_gameplay {
enum class Action { None, Pause, Save, Load };
struct Result { bool consume; Action action; };
struct Chord {
    bool tracking=false, used=false, blocked=false;
    Result update(bool gameplay,bool start,bool left,bool right,bool canSave) {
        if(blocked) { if(!start&&!left&&!right) blocked=false; return {true,Action::None}; }
        if(!gameplay) { if(tracking) {tracking=false; used=false; blocked=start||left||right;} return {blocked,Action::None}; }
        if(start) {
            if(!tracking) {tracking=true;used=left||right;return {true,Action::None};}
            if(!used&&(left||right)) {used=true;return {true,canSave&&left!=right?(right?Action::Save:Action::Load):Action::None};}
            return {true,Action::None};
        }
        if(tracking) {tracking=false;bool pause=!used;used=false;blocked=left||right;return {true,pause?Action::Pause:Action::None};}
        return {false,Action::None};
    }
};
// Small per-frame crop movements, with proportional easing near the tracking band.
inline constexpr int followStep(unsigned ms,int speed) {
    return std::clamp(int(std::min(ms,50u))*std::clamp(speed,50,150)/320,1,20);
}
// Reserve a single native scroll plus a small margin at the widest zoom.
// The stored zoom value is not changed; disabling follow restores the full crop.
struct FollowViewport {int width,height;};
inline constexpr FollowViewport followViewport(int w,int h) {
    if(w>600){h=h*600/w;w=600;}
    if(h>348){w=w*348/h;h=348;}
    return {w,h};
}
struct FollowAxis {int offset,scroll;};
inline constexpr FollowAxis followAxis(int player,int offset,int viewport,int maxOffset,int nativeStep,int step) {
    const int error=player-(offset+viewport/2);
    const int band=std::max(nativeStep/2,viewport/16);
    const int excess=error>band?error-band:error< -band?error+band:0;
    const int distance=excess<0?-excess:excess;
    // Faster catch-up when running, while remaining gradual near the center.
    const int limit=step+std::min(step,distance/24);
    const int eased=std::min(limit,std::max(1,(distance+3)/4));
    const int next=std::clamp(offset+std::clamp(excess,-eased,eased),0,maxOffset);
    const int residual=error-(next-offset);
    // Rebase the engine BEFORE the crop reaches an edge. A native scroll
    // can be hidden completely whenever the crop has room to compensate.
    const int reserve=std::min(nativeStep+4,maxOffset/2);
    const bool early=maxOffset>=nativeStep+8;
    const bool right=early?next>=maxOffset-reserve&&next>=nativeStep:next==maxOffset;
    const bool left=early?next<=reserve&&maxOffset-next>=nativeStep:next==0;
    const int scroll=right&&excess>0&&(early||residual>band+nativeStep/2)?1:
        left&&excess<0&&(early||residual< -band-nativeStep/2)?-1:0;
    return {next,scroll};
}
}
#endif
