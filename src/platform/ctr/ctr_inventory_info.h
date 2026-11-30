#ifndef FALLOUT_CTR_INVENTORY_INFO_H
#define FALLOUT_CTR_INVENTORY_INFO_H
#include <array>
#include <string>
#include <vector>
#include <cctype>
#include <algorithm>
namespace fallout::ctr_inventory_info {
// The right-hand spare texture atlas region is 384 x 512. Only its first
// 240 rows are used here; gameplay HUD and inventory information are exclusive.
inline constexpr int Width=384,Height=240;
inline std::array<unsigned char,Width*Height> pixels{};
// Resample the centre of an original FRM while keeping the metal edge caps
// separate. Both source and destination caps are expressed in pixels.
inline constexpr int sliceAxis(int p,int dst,int src,int dl,int dr,int sl,int sr) {
    if(p<dl)return p*sl/dl;
    if(p>=dst-dr)return src-sr+(p-(dst-dr))*sr/dr;
    return sl+(p-dl)*(src-sl-sr)/(dst-dl-dr);
}
inline bool ready=false,dirty=false;
inline void clear(){ready=false;dirty=true;}
// Fit a single line without clipping the last visible glyph. Keep the
// readable prefix when the original text exceeds its panel.
template<class Measure> std::string ellipsize(std::string text,int width,Measure measure,bool force=false) {
    if(!force&&measure(text)<=width)return text;
    std::string dots="...";
    while(!dots.empty()&&measure(dots)>width)dots.pop_back();
    while(!text.empty()&&measure(text+dots)>width)text.pop_back();
    while(!text.empty()&&text.back()==' ')text.pop_back();
    return text+dots;
}
// Wrap by real font measurements, including explicit newlines and long words.
template<class Measure> std::vector<std::string> wrap(const std::string& text,int width,Measure measure) {
    std::vector<std::string> lines;
    std::string line,word;
    auto push=[&]{lines.push_back(line);line.clear();};
    auto flush=[&]{
        if(word.empty())return;
        if(!line.empty()&&measure(line+" "+word)>width)push();
        if(!line.empty())line+=' ';
        for(char ch:word){if(!line.empty()&&measure(line+ch)>width)push();line+=ch;}
        word.clear();
    };
    for(char ch:text){if(ch=='\n'){flush();push();}else if(std::isspace(static_cast<unsigned char>(ch)))flush();else word+=ch;}
    flush();if(!line.empty())push();return lines;
}
}
#endif
