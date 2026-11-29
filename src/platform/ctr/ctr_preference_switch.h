#ifndef FALLOUT_CTR_PREFERENCE_SWITCH_H
#define FALLOUT_CTR_PREFERENCE_SWITCH_H
#include "art.h"
namespace fallout::ctr_pref_switch {
// prflknbs.frm (243): preferences.cc treats this as two packed 22x25
// images, indexed by the 0/1 preference value.
inline bool paint(unsigned char* dst,int pitch,int w,int h,const FrmImage& img,bool on) {
    if(!dst || w<=0 || h<=0 || !img.isLocked() || img.getWidth()<=0 || img.getHeight()<=0 || img.getWidth()*img.getHeight()<2*22*25) return false;
    const auto* src=img.getData()+(on?22*25:0);
    for(int y=0;y<h;++y) for(int x=0;x<w;++x){
        const auto v=src[(y*25/h)*22+x*22/w];
        if(v) dst[y*pitch+x]=v;
    }
    return true;
}
}
#endif
