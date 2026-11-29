#include <cassert>
#include <vector>
#include <algorithm>
#include <random>
#include "art.cc"
namespace fallout {
static bool failAllocation = false;
static int reads = 0;
void* internal_malloc(size_t n) { return failAllocation ? nullptr : malloc(n); }
void internal_free(void* p) { free(p); }
size_t fileRead(void* p, size_t s, size_t n, File* f) { ++reads; return fread(p,s,n,f->file); }
long fileTell(File* f) { return ftell(f->file); }
int fileSeek(File* f, long p, int o) { return fseek(f->file,p,o); }
}
int main() {
    using namespace fallout;
    std::mt19937 rng(29);
    for (int trial=0; trial<2000; ++trial) {
        Art a{}; a.frameCount=2+rng()%9;
        std::vector<unsigned char> raw;
        std::vector<int> offsets;
        int unique=1+rng()%6;
        auto put16=[&](int v){raw.push_back(v>>8);raw.push_back(v);};
        auto put32=[&](int v){raw.push_back(v>>24);raw.push_back(v>>16);raw.push_back(v>>8);raw.push_back(v);};
        for(int r=0;r<unique;++r){
            offsets.push_back(raw.size());
            for(int f=0;f<a.frameCount;++f){
                int w=1+rng()%20,h=1+rng()%20;
                put16(w);put16(h);put32(w*h);put16(-3);put16(7);
                for(int i=0;i<w*h;++i)raw.push_back(rng());
            }
        }
        std::shuffle(offsets.begin(),offsets.end(),rng);
        for(int r=0;r<6;++r)a.dataOffsets[r]=offsets[r%unique];
        a.dataSize=raw.size(); int capacity=artGetDataSize(&a); assert(capacity>0);
        std::vector<unsigned char> fast(capacity), slow(capacity);
        memcpy(fast.data(),&a,sizeof(a));memcpy(slow.data(),&a,sizeof(a));
        File f{};f.file=tmpfile();assert(f.file);
        unsigned char header[62]{};fwrite(header,1,62,f.file);fwrite(raw.data(),1,raw.size(),f.file);
        fseek(f.file,62,SEEK_SET);reads=0;failAllocation=false;
        assert(artReadPayload(fast.data(),capacity,&f)==0);assert(reads==1);
        fseek(f.file,62,SEEK_SET);reads=0;failAllocation=true;
        assert(artReadPayload(slow.data(),capacity,&f)==0);assert(reads>=4);
        assert(fast==slow);fclose(f.file);
        assert(artDecodeBufferedPayload(fast.data(),capacity,raw.data(),0)==-5);
        // Malformed frame header is rejected, not copied past the buffer.
        std::fill(raw.begin(),raw.end(),0);
        assert(artDecodeBufferedPayload(fast.data(),capacity,raw.data(),raw.size())==-5);
    }
    puts("PASS: 2000 randomized multi-frame FRMs; identical decoded data; one bulk read; allocation fallback; invalid frame rejection");
}
