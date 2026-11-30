#include "platform/ctr/ctr_inventory_info.h"
#include <cassert>
#include <cstdio>
using namespace fallout::ctr_inventory_info;
int main(){
    auto measure=[](const std::string& s){return int(s.size())*8;};
    assert(ellipsize("short",40,measure)=="short");
    assert(ellipsize("longer",40,measure)=="lo...");
    assert(ellipsize("short",40,measure,true)=="sh...");
    assert(ellipsize("long",16,measure)=="..");
    const auto lines=wrap("Sawed-off shotgun\nA shortened barrel and stock.",80,measure);
    assert(lines.front()=="Sawed-off"&&lines[1]=="shotgun");
    assert(wrap("one two\n\nthree",80,measure)==(std::vector<std::string>{"one two","","three"}));
    assert(wrap("abcdefghijklmnop",40,measure)==(std::vector<std::string>{"abcde","fghij","klmno","p"}));
    for(int w=8;w<=384;++w)for(auto& l:wrap("A long description with many words and an extra-long-unbroken-name.",w,measure))assert(measure(l)<=w);
    static_assert(640+Width==1024&&Height==240);
    // Each original edge and all four corners stay inside the source crop.
    for(int dst=17;dst<=384;++dst) {
        int previous=-1;
        for(int x=0;x<dst;++x){
            const int mapped=sliceAxis(x,dst,190,8,8,19,28);
            assert(mapped>=0&&mapped<190&&mapped>=previous);
            if(x<8)assert(mapped<19);
            else if(x>=dst-8)assert(mapped>=162);
            else assert(mapped>=19&&mapped<162);
            previous=mapped;
        }
    }
    ready=true;dirty=false;clear();assert(!ready&&dirty);
    std::puts("PASS: item text wrapping, long words, blank lines, atlas bounds, nine-slice edge mapping and reset");
}
