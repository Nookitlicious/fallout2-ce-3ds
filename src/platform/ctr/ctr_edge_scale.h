#ifndef FALLOUT_CTR_EDGE_SCALE_H
#define FALLOUT_CTR_EDGE_SCALE_H
#include <algorithm>
#include <cstdint>
#include <cstdlib>
namespace fallout::ctr_visual {
// Native-output resampling of original BGR artwork. No new game assets,
// heap allocation, or changes to the source framebuffer.
struct Crop {int x,y,w,h;};
inline constexpr bool validCrop(Crop r,int width,int height) {
    return r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x<=width&&r.y<=height&&r.w<=width-r.x&&r.h<=height-r.y;
}
struct Axis {int lo,hi,f;};
inline Axis axis(int p,int src,int dst) {
    int q=std::clamp(((2*p+1)*src*128)/dst-128,0,(src-1)*256);
    return {q/256,std::min(q/256+1,src-1),q%256};
}
inline int distance(const uint8_t* a,const uint8_t* b) {
    return std::max({std::abs(int(a[0])-b[0]),std::abs(int(a[1])-b[1]),std::abs(int(a[2])-b[2])});
}
inline bool edgeScale(const uint8_t* src,int pitch,int sw,int sh,Crop crop,
        uint8_t* dst,int dp,int dw,int dh,int sharpness) {
    if(!src||!dst||sw<=0||sw>1024||sh<=0||sh>512||pitch<sw*3||dw<=0||dw>400||dh<=0||dh>240||dp<dw*3||!validCrop(crop,sw,sh))return false;
    Axis xs[400];for(int x=0;x<dw;++x)xs[x]=axis(x,crop.w,dw);
    const int threshold=96-16*std::clamp(sharpness,0,4);
    int weights[256];for(int i=0;i<256;++i)weights[i]=i>=threshold?0:((threshold-i)*256)/threshold;
    for(int y=0;y<dh;++y){
        const auto ay=axis(y,crop.h,dh);
        const auto* row0=src+(crop.y+ay.lo)*pitch+crop.x*3;
        const auto* row1=src+(crop.y+ay.hi)*pitch+crop.x*3;
        auto* out=dst+y*dp;
        for(int x=0;x<dw;++x){
            const auto ax=xs[x];const auto* a=row0+ax.lo*3;const auto* b=row0+ax.hi*3;
            const auto* c=row1+ax.lo*3;const auto* d=row1+ax.hi*3;
            const auto* n=ay.f<128?(ax.f<128?a:b):(ax.f<128?c:d);
            // At a strong local edge, avoid blending across the boundary.
            // In a low-contrast region, bilinear interpolation reduces stair steps.
            const int edge=std::max({distance(a,b),distance(a,c),distance(b,d),distance(c,d)});
            const int w=weights[edge];
            for(int k=0;k<3;++k){
                const int top=a[k]*(256-ax.f)+b[k]*ax.f;
                const int bottom=c[k]*(256-ax.f)+d[k]*ax.f;
                const int smooth=(top*(256-ay.f)+bottom*ay.f+32768)>>16;
                out[x*3+k]=uint8_t((smooth*w+n[k]*(256-w)+128)>>8);
            }
        }
    }
    return true;
}
}
#endif
