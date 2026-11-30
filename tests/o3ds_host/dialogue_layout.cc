#include "platform/ctr/ctr_dialogue_layout.h"
#include <cassert>
#include <cstdio>
using namespace fallout::ctr_dialogue;
int main(){
    static_assert(History.w*240-History.h*400<1000 && History.h*400-History.w*240<1000);
    static_assert(HistoryText.x>=History.x && HistoryText.y>=History.y && HistoryText.x+HistoryText.w<=History.x+History.w && HistoryText.y+HistoryText.h<=History.y+History.h);
    for(int h=1;h<=HistoryText.h-lineGap;++h)assert(pageLines(h)*(h+lineGap)<=HistoryText.h);
    for(int n=0;n<500;++n)for(int visible=1;visible<100;++visible)assert(maxScroll(n,visible)>=0&&maxScroll(n,visible)<=n);
    for(int c=0;c<32768;++c)for(int level:{2,3})assert(tone(c,level,5)>=0&&tone(c,level,5)<32768);
    auto measure=[](const char* p){return int(std::string(p).size())*5;};
    for(const auto& text:{std::string("The only way I know to create a Garden of Eden is through plain old hard work."),std::string(899,'x'),std::string("A\r\nB\n\nC"),std::string("  one two three     four  ")}){
        for(int width=5;width<=400;++width){std::string line,result,expected;size_t at=0;
            while(at<text.size()){auto next=nextLine(text,at,width,measure,line);assert(next>at&&next<=text.size());assert(measure(line.c_str())<=width);for(char c:line)if(c!=' '&&c!='\r'&&c!='\n')result+=c;at=next;}
            for(char c:text)if(c!=' '&&c!='\r'&&c!='\n')expected+=c;
            assert(result==expected);
        }
    }
    static_assert(fits(ResponseArtwork,640,480)&&fits(HistoryArtwork,640,480));
    static_assert(HistoryText.x>=History.x+12&&HistoryText.y>=History.y+12);
    static_assert(responseInset>=12&&responseTop>=20&&footerY<Responses.h-20);
    // Art is copied without touching surrounding pixels or sampling outside
    // the source rectangle, including the two actual dialogue crop sizes.
    std::vector<unsigned char> source(640*480),dest(640*480,0xa5);
    for(int y=0;y<480;++y)for(int x=0;x<640;++x)source[y*640+x]=(x*11+y*7)%251;
    for(auto crop:{ResponseArtwork,HistoryArtwork}){
        for(auto target:{Responses,History}){
            std::fill(dest.begin(),dest.end(),0xa5);
            assert(copyArtwork(source.data(),640,480,crop,dest.data(),640,480,target));
            for(int y=0;y<480;++y)for(int x=0;x<640;++x){
                const bool inside=x>=target.x&&y>=target.y&&x<target.x+target.w&&y<target.y+target.h;
                assert(dest[y*640+x]==(inside?source[(crop.y+(y-target.y)*crop.h/target.h)*640+crop.x+(x-target.x)*crop.w/target.w]:0xa5));
            }
        }
    }
    assert(!copyArtwork(source.data(),640,480,{-1,0,10,10},dest.data(),640,480,History));
    assert(!copyArtwork(source.data(),640,480,ResponseArtwork,dest.data(),640,480,{0,0,641,480}));
    static_assert(Responses.w==ResponsesScreen.w&&Responses.h==ResponsesScreen.h);
    static_assert(Responses.x+Responses.w<=640&&Responses.y+Responses.h<=480);
    static_assert(ResponsesScreen.y+ResponsesScreen.h==176);
    for(int h=5;h<=30;++h){
        const int rows=responseRows(h);assert(responseTop+rows*responseStep(h)<=footerY-2);
        for(int seed=0;seed<200;++seed){
            std::vector<ResponseLine> lines;
            for(int i=0;i<30;++i)for(int j=0;j<1+(seed*31+i*17)%45;++j)lines.push_back({i,"choice"});
            const auto pages=responsePages(lines,rows);int at=0;
            for(const auto& page:pages){assert(page.first==at&&page.count>0&&page.count<=rows);at+=page.count;}
            assert(at==static_cast<int>(lines.size()));
        }
    }
    std::puts("PASS: history geometry, scroll limits, palette range, lossless wrapping and response pagination");
}
