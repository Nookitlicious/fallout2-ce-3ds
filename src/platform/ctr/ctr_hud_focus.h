#ifndef FALLOUT_CTR_HUD_FOCUS_H
#define FALLOUT_CTR_HUD_FOCUS_H
#include <stdint.h>
#include <cmath>
namespace fallout { namespace ctr_hud {
struct Focus {
    int left=0, top=0, right=0, bottom=0;
    bool round=false, active=false;
    bool operator==(const Focus& o) const {
        return active==o.active && (!active || (left==o.left && top==o.top && right==o.right && bottom==o.bottom && round==o.round));
    }
};
inline bool valid(const Focus& f, int w, int h) {
    // Only original HUD rows; no highlight can touch the gameplay field.
    return f.active && f.left>=206 && f.top>=380 && f.right<w && f.bottom<h &&
        f.right-f.left>=6 && f.bottom-f.top>=6;
}
inline void paint(uint8_t* pixels, int pitch, int width, int height, const Focus& f) {
    if (!pixels || pitch < width*3 || !valid(f,width,height)) return;
    const float cx=(f.left+f.right)*.5f, cy=(f.top+f.bottom)*.5f;
    const float rx=(f.right-f.left)*.5f-1.f, ry=(f.bottom-f.top)*.5f-1.f;
    for (int y=f.top+1;y<f.bottom;++y) for(int x=f.left+1;x<f.right;++x) {
        bool edge;
        if (f.round) {
            const float dx=(x-cx)/rx, dy=(y-cy)/ry;
            const float outer=dx*dx+dy*dy;
            const float ix=(x-cx)/(rx-1.f), iy=(y-cy)/(ry-1.f);
            edge=outer<=1.f && ix*ix+iy*iy>=1.f;
        } else {
            // Chamfered corners fit the bevel on the original metal plates.
            const int dx=x-f.left, ex=f.right-x, dy=y-f.top, ey=f.bottom-y;
            const int a=dx<ex?dx:ex, b=dy<ey?dy:ey;
            edge=(a==1 && b>=3)||(b==1 && a>=3)||(a==2 && b==2);
        }
        if (edge) {
            uint8_t* p=pixels+y*pitch+x*3;
            // GPU_RGB8 staging byte order is B,G,R. Keep the original button face.
            p[0]=74; p[1]=210; p[2]=111;
        }
    }
}
} }
#endif
