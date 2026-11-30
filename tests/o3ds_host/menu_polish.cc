#include "platform/ctr/ctr_controls_help.h"
#include <cassert>
#include <cstdio>
#include <cstring>
namespace fallout {
unsigned char _colorTable[32768];
static unsigned char pixels[640*480];
static unsigned char hudArt[640*99],pipArt[640*480],mapArt[44*22];
FrmImage::FrmImage():_key(nullptr),_data(nullptr),_width(0),_height(0){}
FrmImage::~FrmImage(){}
bool FrmImage::lock(unsigned int fid){_width=fid==1?640:fid==2?640:44;_height=fid==1?99:fid==2?480:22;_data=fid==1?hudArt:fid==2?pipArt:mapArt;std::fill_n(_data,_width*_height,77);_key=reinterpret_cast<CacheEntry*>(1);return true;}
int Color2RGB(Color c){return (c%32)*1057;}
unsigned char* windowGetBuffer(int){return pixels;}
void windowFill(int,int x,int y,int w,int h,int color){assert(w>=0&&h>=0&&x>=0&&y>=0&&x+w<=640&&y+h<=480);for(int j=0;j<h;++j)std::fill_n(pixels+(y+j)*640+x,w,color);}
int fontGetCurrent(){return 101;}void fontSetCurrent(int){}
static int height(){return 7;}static int width(const char* s){return strlen(s)*5;}
FontManagerGetLineHeightProc* fontGetLineHeight=height;FontManagerGetStringWidthProc* fontGetStringWidth=width;
void windowDrawText(int,const char*,int w,int x,int y,int){windowFill(0,x,y,w,7,222);}
}
int main(){using namespace fallout;using namespace ctr_help;for(int i=0;i<32768;++i)_colorTable[i]=i%251;FrmImage hud,empty,map;hud.lock(1);map.lock(3);for(bool hasMap:{false,true})for(bool square:{false,true})for(auto size:{Hit{0,0,144,108},Hit{0,0,68,51},Hit{0,0,22,16}}){std::fill_n(pixels,640*480,255);touchHudPreview(0,40,50,size.w,size.h,hud,hasMap?map:empty,square,true);for(int y=0;y<480;++y)for(int x=0;x<640;++x)if(x<40||x>=40+size.w||y<50||y>=50+size.h)assert(pixels[y*640+x]==255);assert(pixels[50*640+40]==77);}
FrmImage pip;pip.lock(2);std::fill_n(pixels,640*480,255);pipScreen(0,pip,120,0,400);assert(pixels[120]==77);assert(pixels[100*640+320]!=77);assert(pixels[100*640+119]==255);puts("PASS: 99-pixel HUD art crop, both preview styles at three sizes, write bounds, CRT tint and preserved bezel (mock artwork)");}
