#include <cassert>
#include <vector>
#include <string>
#include "art.cc"
namespace fallout {
char _cd_path_base[COMPAT_MAX_PATH]{};
void* internal_malloc(size_t size) { return malloc(size); }
void internal_free(void* p) { free(p); }
static int opens=0, closes=0;
static bool rejectAllocation=false, missingLocalized=false, badLocalized=false, badBase=false, nested=false;
static std::vector<unsigned char> sample(bool broken) {
    std::vector<unsigned char> b(62+16,0);
    b[3]=4; b[5]=10; b[9]=1; b[61]=16;
    b[63]=2; b[65]=2; b[69]=broken?5:4;
    b[74]=11; b[75]=22; b[76]=33; b[77]=44;
    return b;
}
File* fileOpen(const char* path,const char*) {
    ++opens;
    bool loc=std::string(path).find("art\\english\\") == 0;
    if (loc && missingLocalized) return nullptr;
    auto b=sample(loc?badLocalized:badBase);
    FILE* f=tmpfile(); assert(f); assert(fwrite(b.data(),1,b.size(),f)==b.size()); rewind(f);
    File* stream=new File{}; stream->file=f; return stream;
}
int fileClose(File* f) { ++closes; int rc=fclose(f->file); delete f; return rc; }
size_t fileRead(void* p,size_t size,size_t count,File* f) {
    if(nested){ nested=false; CacheEntry* handle=nullptr; assert(artLock(1,&handle)); }
    return fread(p,size,count,f->file);
}
int fileGetSize(File* f) { long pos=ftell(f->file); fseek(f->file,0,SEEK_END); long n=ftell(f->file); fseek(f->file,pos,SEEK_SET); return n; }
long fileTell(File* f) {return ftell(f->file);}
int fileSeek(File* f,long p,int o) {return fseek(f->file,p,o);}
bool cacheLock(Cache*,int fid,void** data,CacheEntry** handle) {
    static CacheEntry entry{};
    static std::vector<unsigned char> bufs[2];
    *data=nullptr; *handle=nullptr; int size;
    if(artCacheGetFileSizeImpl(fid,&size)!=0 || rejectAllocation) return false;
    auto& buf=bufs[fid&1]; buf.assign(size,0);
    if(artCacheReadDataImpl(fid,&size,buf.data())!=0) return false;
    *data=buf.data(); *handle=&entry; return true;
}
}
int main(){
    using namespace fallout;
    char names[26]="a.frm"; strcpy(names+13,"b.frm");
    gArtListDescriptions[OBJ_TYPE_ITEM].fileNames=names; gArtListDescriptions[OBJ_TYPE_ITEM].fileNamesLength=2;
    CacheEntry* handle=nullptr;
    Art* a=artLock(0,&handle); assert(a && opens==1 && closes==1);
    auto* pixels=artGetFrameData(a,0,0); assert(pixels && pixels[0]==11 && pixels[3]==44);
    assert(activeArtRead==nullptr);
    rejectAllocation=true; assert(!artLock(0,&handle)); assert(opens==2 && closes==2); rejectAllocation=false;
    badBase=true; assert(!artLock(0,&handle)); assert(opens==3 && closes==3); badBase=false;
    gArtLanguageInitialized=true; strcpy(gArtLanguage,"english");
    missingLocalized=true; a=artLock(0,&handle); assert(a && opens==5 && closes==4); missingLocalized=false;
    badLocalized=true; a=artLock(0,&handle); assert(a && opens==7 && closes==6); badLocalized=false;
    nested=true; a=artLock(0,&handle); assert(a && opens==9 && closes==8); assert(activeArtRead==nullptr);
    puts("PASS: one-open FRM load, identical pixels, allocation-failure cleanup, malformed FRM rejection, localized fallback, nested reads");
}
