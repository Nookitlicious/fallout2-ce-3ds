#include "dfile.h"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <strings.h>
#include <vector>
using namespace fallout;
namespace fallout {
bool alpha7TestEnabled = false;
FILE* compat_fopen(const char* p, const char* m) { return fopen(p,m); }
int compat_stricmp(const char* a, const char* b) { return strcasecmp(a,b); }
char* compat_strdup(const char* p) { return strdup(p); }
long getFileSize(FILE* f) { long pos=ftell(f); assert(fseek(f,0,SEEK_END)==0); long n=ftell(f); assert(fseek(f,pos,SEEK_SET)==0); return n; }
}
static bool failLarge = false;
#ifdef O3DS_TEST_ALPHA8
static bool failOutput = false;
#endif
extern "C" void* __real_malloc(size_t);
extern "C" void* __wrap_malloc(size_t size) {
    if (failLarge && size == 32768) return nullptr;
#ifdef O3DS_TEST_ALPHA8
    if (failOutput && size == 4096) return nullptr;
#endif
    return __real_malloc(size);
}
struct Entry { std::string name; std::vector<unsigned char> data, packed; bool compressed; int offset; int declared=0; };
static void word(FILE* f,int n) { assert(fwrite(&n, sizeof(n),1,f)==1); }
static void archive(const char* path,std::vector<Entry>& entries) {
    FILE* f=fopen(path,"wb"); assert(f);
    for (auto& e: entries) {
        e.offset=ftell(f);
        if (e.compressed) {
            uLongf n=compressBound(e.data.size()); e.packed.resize(n);
            assert(compress2(e.packed.data(),&n,e.data.data(),e.data.size(),Z_BEST_SPEED)==Z_OK);
            e.packed.resize(n);
        } else e.packed=e.data;
        assert(fwrite(e.packed.data(),1,e.packed.size(),f)==e.packed.size());
    }
    int start=ftell(f); word(f,entries.size());
    for (auto& e:entries) {
        word(f,e.name.size()); assert(fwrite(e.name.data(),1,e.name.size(),f)==e.name.size());
        assert(fputc(e.compressed,f)!=EOF); word(f,e.declared ? e.declared : e.data.size());
        word(f,e.packed.size()); word(f,e.offset);
    }
    int end=ftell(f); word(f,end-start); word(f,end+8); assert(fclose(f)==0);
}
static void verify(DBase* db,const Entry& e,std::mt19937& rng) {
    DFile* a=dfileOpen(db,e.name.c_str(),"rb"); assert(a);
    assert(dfileGetSize(a)==(long)e.data.size());
    std::vector<unsigned char> out(e.data.size()); size_t pos=0;
    while(pos<out.size()) {
        size_t n=std::min<size_t>(1+rng()%8192,out.size()-pos);
        assert(dfileRead(out.data()+pos,1,n,a)==n); pos+=n;
    }
    assert(out==e.data); assert(dfileTell(a)==(long)e.data.size());
    unsigned char x; assert(dfileRead(&x,1,1,a)==0);
    for(int i=0;i<12;++i) {
        size_t start=rng()%e.data.size(), n=std::min<size_t>(1+rng()%1000,e.data.size()-start);
        assert(dfileSeek(a,start,SEEK_SET)==0);
        assert(dfileRead(out.data(),1,n,a)==n);
        assert(std::equal(out.begin(),out.begin()+n,e.data.begin()+start));
    }
    assert(dfileSeek(a,0,SEEK_SET)==0); assert(dfileReadChar(a)==e.data[0]);
    assert(dfileClose(a)==0);
}
int main(int argc,char** argv) {
    assert(argc==2); std::mt19937 rng(2917);
    std::vector<Entry> entries;
    for(int i=0;i<80;++i) {
        char name[24]; snprintf(name,sizeof(name),"asset%03d.frm",i);
        Entry e{ name,{}, {},i%4!=0,0 }; e.data.resize(1+rng()%95000);
        for(auto& b:e.data) b=(i%3==0)?rng()%5:rng()%256;
        entries.push_back(std::move(e));
    }
    Entry text{"text.txt",{'a','\r','\n','b','\r','c','\n','z'}, {},true,0}; entries.push_back(text);
    Entry broken{"zbad.frm",std::vector<unsigned char>(4000,42),{},true,0,8000}; entries.push_back(broken);
    archive(argv[1],entries);
    unsigned long baselineChunks=0,fastChunks=0;
    for(bool fast:{false,true}) {
        alpha7TestEnabled=fast;
        DBase* db=dbaseOpen(argv[1]); assert(db&&db->entriesLength==(int)entries.size());
        for(size_t i=0;i<entries.size()-2;++i) {
            const auto& e=entries[i]; auto& entry=db->entries[i];
            assert(entry.path==e.name&&entry.dataOffset==e.offset&&entry.dataSize==(int)e.packed.size());
            verify(db,e,rng);
            if(e.compressed) {
                DFile* a=dfileOpen(db,e.name.c_str(),"rb"); assert(a);
                auto cap=a->decompressionBufferCapacity;
                assert(cap==(fast?std::max<size_t>(1024,std::min<size_t>(32768,e.packed.size())):1024));
                auto chunks=(e.packed.size()+cap-1)/cap;
                (fast?fastChunks:baselineChunks)+=chunks;
                DFile* b=dfileOpen(db,e.name.c_str(),"rb"); assert(b);
                assert(dfileReadChar(a)==e.data[0]); assert(dfileReadChar(b)==e.data[0]);
                if(e.data.size()>1) assert(dfileReadChar(a)==e.data[1]);
                assert(dfileClose(a)==0&&dfileClose(b)==0);
            }
        }
        DFile* t=dfileOpen(db,"text.txt","rt"); assert(t);
        std::string out; int c; while((c=dfileReadChar(t))!=EOF) out+=char(c);
        assert(out=="a\nb\rc\nz"); assert(dfileClose(t)==0);
        DFile* bad=dfileOpen(db,"zbad.frm","rb"); assert(bad);
        std::vector<unsigned char> invalid(8000); assert(dfileRead(invalid.data(),1,invalid.size(),bad)==0); dfileClose(bad);
        if(fast) {
            auto it=std::find_if(entries.begin(),entries.end(),[](const Entry& e){return e.compressed&&e.packed.size()>=32768;}); assert(it!=entries.end());
            failLarge=true; DFile* a=dfileOpen(db,it->name.c_str(),"rb"); failLarge=false;
            assert(a&&a->decompressionBufferCapacity==1024);
            std::vector<unsigned char> bytes(it->data.size()); assert(dfileRead(bytes.data(),1,bytes.size(),a)==bytes.size()); assert(bytes==it->data); dfileClose(a);
        }
        assert(dbaseClose(db));
    }
    assert(fastChunks<baselineChunks);
    printf("PASS: 80 binary entries in both paths, random reads/seeks, simultaneous handles, text CRLF, malformed payload and allocation fallback\n");
    printf("Compressed input windows for a full read of each test entry: %lu baseline -> %lu Alpha 7 (calculated from actual capacities)\n",baselineChunks,fastChunks);
    return 0;
}
