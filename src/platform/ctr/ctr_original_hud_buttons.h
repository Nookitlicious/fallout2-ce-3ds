#ifndef FALLOUT_CTR_ORIGINAL_HUD_BUTTONS_H
#define FALLOUT_CTR_ORIGINAL_HUD_BUTTONS_H

#include <algorithm>
#include "art.h"
#include "color.h"
#include "ctr_touch_play.h"
#include <initializer_list>

namespace fallout::ctr_original_hud {
// Normal-state FRMs from interface.cc, not the live (possibly pressed) HUD.
inline int normalFid(ctr_touch::Action action) {
    switch(action) {
    case ctr_touch::Inventory: return 47;
    case ctr_touch::Map: return 13;
    case ctr_touch::Character: return 57;
    case ctr_touch::Pip: return 59;
    default: return -1;
    }
}
inline bool usable(const FrmImage& img) {
    return img.isLocked() && img.getWidth()>=12 && img.getHeight()>=12;
}
inline int light(unsigned char pixel) {
    const int rgb=Color2RGB(pixel);
    return (((rgb>>10)&31)+2*((rgb>>5)&31)+(rgb&31))/4;
}
inline int faceTone(const FrmImage& img) {
    if(!usable(img)) return 0;
    int bins[32]={},count=0;
    const int w=img.getWidth(),h=img.getHeight();
    for(int y=4;y<h-4;++y) for(int x=4;x<w-4;++x) {
        const auto p=img.getData()[y*w+x];
        if(p) {++bins[light(p)];++count;}
    }
    // Lower quartile ignores the light lettering in the original FRM.
    int accum=0;
    for(int i=0;i<32;++i) {accum+=bins[i];if(accum>count/4)return i;}
    return 0;
}
// New commands have no shipped INTERACT/ACTION FRM. Reuse the original MAP
// face and bevel, replacing only its lettering region with actual face pixels.
// No synthetic flat background or brown/gray recoloring.
inline unsigned char blankMapPixel(const FrmImage& img,int x,int y,int tone) {
    const int w=img.getWidth(),h=img.getHeight();const auto* p=img.getData();
    const auto original=p[y*w+x];
    if(x<4||x>=w-4||y<4||y>=h-4)return original;
    // Bright ink is replaced with the nearest dark textured sample in the
    // same column or row; retain the unlettered pixels verbatim.
    if(light(original)<=tone+5 && original)return original;
    for(int d=1;d<std::max(w,h);++d) {
        for(int yy:{y-d,y+d}) if(yy>=4&&yy<h-4) {
            const auto v=p[yy*w+x];if(v&&light(v)<=tone+5)return v;
        }
        for(int xx:{x-d,x+d}) if(xx>=4&&xx<w-4) {
            const auto v=p[y*w+xx];if(v&&light(v)<=tone+5)return v;
        }
    }
    return original;
}
inline int axis(int pos,int dst,int src) {
    // Preserve the authentic beveled borders, including in the wide switches.
    const int cap=std::min({4,src/3,dst/3});
    if(pos<cap)return pos;
    if(pos>=dst-cap)return src-(dst-pos);
    return cap+(pos-cap)*(src-2*cap)/(dst-2*cap);
}
inline bool paint(unsigned char* dst,int pitch,int w,int h,const FrmImage& img,
                  bool blank=false,int darken=0) {
    if(!dst||w<=0||h<=0||pitch<w||!usable(img))return false;
    const int sw=img.getWidth(),sh=img.getHeight();
    const int tone=faceTone(img);
    for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
        const int sx=axis(x,w,sw),sy=axis(y,h,sh);
        auto v=blank?blankMapPixel(img,sx,sy,tone):img.getData()[sy*sw+sx];
        if(!v)continue;
        // Some game/mod palettes ship a paler INV face. Only reduce its
        // background brightness if needed; retain the original lettering.
        if(darken>0 && sx>=4 && sx<sw-4 && sy>=4 && sy<sh-4 && light(v)<=tone+6) {
            const int rgb=Color2RGB(v);
            const int r=std::max(0,((rgb>>10)&31)-darken);
            const int g=std::max(0,((rgb>>5)&31)-darken);
            const int b=std::max(0,(rgb&31)-darken);
            v=_colorTable[(r<<10)|(g<<5)|b];
        }
        dst[y*pitch+x]=v;
    }
    return true;
}
} // namespace fallout::ctr_original_hud
#endif
