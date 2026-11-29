#define main alpha7ArchiveMain
#include "alpha7_archive_test.cc"
#undef main
namespace fallout { bool alpha8TestEnabled = false; }
static unsigned long calls = 0;
extern "C" int __real_inflate(z_streamp, int);
extern "C" int __wrap_inflate(z_streamp z, int mode) {
    ++calls;
    return __real_inflate(z, mode);
}
int main(int argc,char** argv) {
    assert(argc==2);
    // All Alpha 7 archive regression cases, with Alpha 8 enabled on its fast path.
    alpha8TestEnabled = true;
    assert(alpha7ArchiveMain(argc, argv)==0);
    std::mt19937 rng(2918);
    Entry e{"map.bin",{}, {},true,0};
    e.data.resize(125123);
    for(auto& b:e.data) b=rng()%256;
    Entry t{"text.txt",{}, {},true,0};
    for(int i=0;i<2000;++i) { t.data.push_back('a'); t.data.push_back('\r'); t.data.push_back('\n'); t.data.push_back('b'); t.data.push_back('\r'); }
    std::vector<Entry> entries{e,t}; archive(argv[1],entries);
    unsigned long oldCalls=0,newCalls=0;
    alpha7TestEnabled=true;
    for(bool fast:{false,true}) {
        alpha8TestEnabled=fast;
        DBase* db=dbaseOpen(argv[1]); assert(db);
        DFile* a=dfileOpen(db,"map.bin","rb"); assert(a);
        calls=0;
        for(size_t i=0;i<e.data.size();++i) { assert(dfileReadChar(a)==e.data[i]); assert(dfileTell(a)==long(i+1)); }
        assert(dfileReadChar(a)==EOF);
        (fast?newCalls:oldCalls)=calls;
        assert(dfileSeek(a,0,SEEK_SET)==0);
        // Mix small reads, block reads, and repeated backwards/forwards seeks.
        for(int i=0;i<1000;++i) {
            size_t start=rng()%e.data.size(); size_t n=std::min<size_t>(1+rng()%9500,e.data.size()-start);
            assert(dfileSeek(a,start,SEEK_SET)==0); std::vector<unsigned char> bytes(n);
            assert(dfileRead(bytes.data(),1,n,a)==n);
            assert(std::equal(bytes.begin(),bytes.end(),e.data.begin()+start));
            assert(dfileTell(a)==long(start+n));
        }
        dfileClose(a);
        if (fast) {
            a=dfileOpen(db,"map.bin","rb"); assert(a);
            failOutput=true;
            assert(dfileReadChar(a)==e.data[0]);
            failOutput=false;
            assert(a->outputBuffer==nullptr && a->outputAttempted);
            std::vector<unsigned char> rest(e.data.size()-1);
            assert(dfileRead(rest.data(),1,rest.size(),a)==rest.size());
            assert(std::equal(rest.begin(),rest.end(),e.data.begin()+1));
            dfileClose(a);
        }
        DFile* text=dfileOpen(db,"text.txt","rt"); assert(text);
        std::string result; int c; while((c=dfileReadChar(text))!=EOF) result+=char(c);
        std::string expected; for(int i=0;i<2000;++i) expected+="a\nb\r";
        assert(result==expected); dfileRewind(text); assert(dfileReadChar(text)=='a'); dfileClose(text);
        dbaseClose(db);
    }
    assert(newCalls<oldCalls/10);
    printf("PASS: short reads, logical offsets, 2000 mixed random seeks, CRLF, rewind and output allocation fallback\n");
    printf("Actual inflate calls in a 125123-byte one-byte-read synthetic test: %lu -> %lu\n",oldCalls,newCalls);
    return 0;
}
