#include "platform/ctr/ctr_visual_filter.h"
#include "platform/ctr/ctr_edge_scale.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace fallout::ctr_visual;
using fallout::ctr_advanced::Values;
int main(){
    unsigned routes=0;
    for(unsigned mask=0;mask<8;++mask)for(int mode=0;mode<4;++mode)for(int detail=0;detail<5;++detail){
        Values v{};v.enhancedVisuals=mask&1;v.sharpText=mask&2;v.enhancedContrast=mask&4;v.textureMode=mode;v.visualSharpness=detail;
        for(auto role:{Role::Artwork,Role::Interface,Role::DialogueText,Role::Movie})for(bool resized:{false,true}){
            const auto f=choose(v,role,resized);
            if(!v.enhancedVisuals||role==Role::Movie)assert(f==Filter::Legacy);
            else if(!resized||!mode||role==Role::DialogueText||(role==Role::Interface&&v.sharpText))assert(f==Filter::Pixel);
            else assert(f==Filter::Hybrid);
            ++routes;
        }
        for(bool n:{false,true})for(bool safe:{false,true})assert(ultra(v,n,safe)==(v.enhancedVisuals&&mode==3&&n&&safe));
        assert(linearWeight(v)<=255);
        if(detail<4){Values next=v;++next.visualSharpness;assert(linearWeight(next)<=linearWeight(v));}
        std::FILE* file=std::tmpfile();assert(file&&fallout::ctr_advanced::writeSettings(file,v));std::rewind(file);
        Values restored;char line[64];while(std::fgets(line,sizeof(line),file))fallout::ctr_advanced::readSetting(restored,line);
        std::fclose(file);assert(restored==v);
    }
    Values legacy;fallout::ctr_advanced::readSetting(legacy,"smooth-textures=1");assert(legacy.textureMode==1);
    static_assert(blendColor(Values{15,100,100,false,true,true,true,true,true,true,1,2})==0x66666666u);
    unsigned blends=0;
    for(unsigned weight:{0u,54u,102u,166u,214u,255u})for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b){
        auto c=blend(a,b,weight);assert(c>=std::min(a,b)&&c<=std::max(a,b));if(a==b)assert(c==a);++blends;
    }
    assert(blend(255,0,102)==102&&blend(0,255,102)==153);
    assert(!scaled(400,240,400,240));assert(scaled(400,240,800,240));
    // Constant colors, native identity, high contrast boundaries, padding and crop safety.
    std::vector<uint8_t> src(640*380*3,37), out(512*256*3,199);
    assert(edgeScale(src.data(),640*3,640,380,{0,0,640,380},out.data(),512*3,400,240,2));
    for(int y=0;y<256;++y)for(int x=0;x<512*3;++x)assert(out[y*512*3+x]==(y<240&&x<400*3?37:199));
    uint8_t pixels[]={0,0,0,255,255,255};uint8_t edge[12]={};
    assert(edgeScale(pixels,6,2,1,{0,0,2,1},edge,12,4,1,2));
    for(int i=0;i<12;++i)assert(edge[i]==(i<6?0:255));
    uint8_t soft[]={30,30,30,60,60,60};uint8_t lo[12]={},hi[12]={};
    assert(edgeScale(soft,6,2,1,{0,0,2,1},lo,12,4,1,0));
    assert(edgeScale(soft,6,2,1,{0,0,2,1},hi,12,4,1,4));
    assert(lo[3]>30&&lo[3]<60&&hi[3]<=lo[3]);
    for(int i=0;i<640*380*3;++i)src[i]=i%251;
    for(int h:{1,2,17,240})for(int w:{1,2,23,400}){
        assert(edgeScale(src.data(),640*3,640,380,{640-w,380-h,w,h},out.data(),512*3,w,h,2));
        for(int y=0;y<h;++y)for(int x=0;x<w*3;++x)assert(out[y*512*3+x]==src[((380-h+y)*640+640-w)*3+x]);
    }
    assert(!edgeScale(src.data(),640*3,640,380,{639,0,2,1},out.data(),512*3,400,240,2));
    assert(!edgeScale(src.data(),640*3,640,380,{0,0,1,1},out.data(),512*3,401,240,2));
    std::printf("PASS: %u graphics routes, %u blends, 160 settings round trips, edge-aware scaler bounds and identity\n",routes,blends);
}
