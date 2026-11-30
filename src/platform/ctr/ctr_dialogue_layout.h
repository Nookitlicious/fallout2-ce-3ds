#ifndef FALLOUT_CTR_DIALOGUE_LAYOUT_H
#define FALLOUT_CTR_DIALOGUE_LAYOUT_H
#include <algorithm>
#include <string>
#include <cstddef>
#include <vector>
namespace fallout::ctr_dialogue {
struct Box { int x,y,w,h; };
inline constexpr Box History{78,66,376,226};
inline constexpr Box HistoryText{100,84,332,190};
// Clean original FRM artwork, before any text is drawn. Keep the complete
// rounded glass and its bezel, then reflow glyphs at the destination size.
inline constexpr Box HistoryArtwork{72,58,392,384};
inline constexpr Box ResponseArtwork{120,328,407,144};
inline constexpr int lineGap=3;
// One source pixel per bottom-screen pixel, with a six-pixel outer margin.
inline constexpr Box Responses{164,300,312,174};
inline constexpr Box ResponsesScreen{4,2,312,174}; // top-origin
inline constexpr int responseInset=16, responseTop=26, footerY=140;
inline constexpr int prevEvent=1400,nextEvent=1401,choiceEvent=1500;
inline constexpr int responseWidth=Responses.w-2*responseInset;
inline constexpr bool fits(Box b,int w,int h){
    return b.x>=0&&b.y>=0&&b.w>0&&b.h>0&&b.x<=w&&b.y<=h&&b.w<=w-b.x&&b.h<=h-b.y;
}
// Nearest-neighbour resampling of the artwork only. Fonts are drawn after
// the copy, never resampled with the CRT background. Source and destination
// are distinct engine buffers.
inline bool copyArtwork(const unsigned char* src,int sw,int sh,Box crop,
    unsigned char* dest,int dw,int dh,Box target){
    if(!src||!dest||!fits(crop,sw,sh)||!fits(target,dw,dh))return false;
    for(int y=0;y<target.h;++y){
        const auto* row=src+(crop.y+y*crop.h/target.h)*sw+crop.x;
        auto* out=dest+(target.y+y)*dw+target.x;
        for(int x=0;x<target.w;++x)out[x]=row[x*crop.w/target.w];
    }
    return true;
}
inline constexpr int responseStep(int height){return height+2;}
inline constexpr int responseRows(int height){return height>0?std::max(1,(footerY-responseTop-2)/responseStep(height)):1;}
struct ResponseLine {int option; std::string text;};
struct ResponsePage {int first,count;};
// Keep whole choices together when possible; long choices remain scrollable.
inline std::vector<ResponsePage> responsePages(const std::vector<ResponseLine>& lines,int capacity){
    std::vector<ResponsePage> pages;capacity=std::max(1,capacity);
    const int n=static_cast<int>(lines.size());
    for(int at=0;at<n;){
        int end=std::min(n,at+capacity);
        if(end<n&&lines[end-1].option==lines[end].option){
            int split=end;while(split>at&&lines[split-1].option==lines[end].option)--split;
            if(split>at)end=split;
        }
        pages.push_back({at,end-at});at=end;
    }
    return pages;
}
inline constexpr int pageLines(int fontHeight) {return fontHeight>0?std::max(1,HistoryText.h/(fontHeight+lineGap)):1;}
inline constexpr int maxScroll(int lines,int visible){return std::max(0,lines-visible);}
inline constexpr int tone(int rgb,int numerator,int denominator){return ((((rgb>>10)&31)*numerator/denominator)<<10)|((((rgb>>5)&31)*numerator/denominator)<<5)|((rgb&31)*numerator/denominator);}
// Read-only wrap, preserving long unbroken words and explicit newlines.
// Returns the next byte offset, never skips a non-space character.
template<class Width> inline std::size_t nextLine(const std::string& text,std::size_t start,int width,Width measure,std::string& line){
    line.clear(); const auto n=text.size(); if(start>=n)return n;
    std::size_t end=start,space=start;
    while(end<n&&text[end]!='\n'&&text[end]!='\r'){
        const auto candidate=text.substr(start,end-start+1);
        if(measure(candidate.c_str())>width&&end>start)break;
        if(text[end]==' '||text[end]=='\t')space=end+1;
        ++end;
        if(measure(candidate.c_str())>width)break;
    }
    if(end<n&&text[end]!='\n'&&text[end]!='\r'&&space>start&&space<end)end=space;
    line=text.substr(start,end-start);
    while(!line.empty()&&(line.back()==' '||line.back()=='\t'))line.pop_back();
    if(end<n&&(text[end]=='\r'||text[end]=='\n')){if(text[end++]=='\r'&&end<n&&text[end]=='\n')++end;}
    else while(end<n&&(text[end]==' '||text[end]=='\t'))++end;
    return end;
}
}
#endif
