#pragma once
#ifdef __3DS__
#include <3ds.h>
#include <sys/stat.h>
#include "ctr_update_lan.h"
#include "ctr_update_https.h"
#include <utility>
#include "ctr_update_core.h"
namespace fallout { namespace ctr_update {
inline constexpr const char* Directory="sdmc:/3ds/fallout2/updates";
inline constexpr const char* PublicManifest="https://raw.githubusercontent.com/Nookitlicious/fallout2-ce-3ds/mod-support/docs/update-manifest.txt";
inline std::string configuredTest(){
#if CTR_UPDATE_LAN_TEST
    FILE* f=std::fopen("sdmc:/3ds/fallout2/updater-test.txt","rb");if(!f)return {};char b[100]={};const auto n=std::fread(b,1,sizeof(b)-1,f);const bool overflow=!std::feof(f);std::fclose(f);if(overflow)return "invalid";std::string s(b,n);while(!s.empty()&&(s.back()=='\r'||s.back()=='\n'))s.pop_back();return testBase(s)?s:"invalid";
#else
    return {}; // Public builds ignore LAN configuration files.
#endif
}
// Manual HTTPS checks/downloads use verified TLS with an embedded CA bundle.
// Never start a public DNS lookup from the main menu or on exit.
struct PublicNetwork {
    u32* buffer=nullptr;bool soc=false,curl=false;
    bool init(){buffer=static_cast<u32*>(memalign(0x1000,1024*1024));if(!buffer)return false;
        soc=R_SUCCEEDED(socInit(buffer,1024*1024));if(!soc)return false;
        curl=curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK;return curl;}
    ~PublicNetwork(){if(curl)curl_global_cleanup();if(soc)socExit();if(buffer)free(buffer);}
};
template<class Sink,class Tick> bool transfer(std::string url,bool local,unsigned limit,Sink sink,Tick tick,std::string& error){
    if(!local){
        if(!tick(0)){error="Cancelled";return false;}
        PublicNetwork network;if(!network.init()){error="Network service unavailable";return false;}
        const bool manifest=publicManifestUrl(url);
        return httpsTransfer(url,limit,"romfs:/updater-ca.pem",sink,tick,error,
            [manifest](const std::string& u){return manifest?publicManifestUrl(u):publicAssetUrl(u);},
            [manifest](const std::string& u){return !manifest&&releaseRedirect(u);},manifest?12000L:120000L);
    }
    if(!tick(0)){error="Cancelled";return false;}
    LanRequest request;
    request.start(url,limit,osGetTime(),180000);
    while(request.active()){
        if(!tick(request.progress())){request.cancel();break;}
        request.step(osGetTime(),sink);
        if(request.active())svcSleepThread(1000000ULL);
    }
    error=request.error;return request.ok();
}
inline bool exists(const std::string& p){struct stat st{};return stat(p.c_str(),&st)==0;}
template<class Tick> bool download(const Manifest& m,bool cia,const std::string& base,Tick tick,std::string& status){
    const Asset& a=cia?m.cia:m.homebrew;const std::string name=cia?"fallout2-ce.cia":"fallout2-ce.3dsx";
    mkdir(Directory,0777);const std::string path=std::string(Directory)+"/"+m.tag+"-"+name,part=path+".part";
    if(exists(path)){status="Already staged; remove via FBI to retry";return false;}
    std::remove(part.c_str());FILE* f=std::fopen(part.c_str(),"wb");if(!f){status="Cannot create SD update file";return false;}
    Sha256 hash;unsigned count=0;std::array<unsigned char,4> magic{};
    auto sink=[&](const u8* p,unsigned n){if(n>a.size-count)return false;for(unsigned i=0;i<n&&count+i<4;++i)magic[count+i]=p[i];if(std::fwrite(p,1,n,f)!=n)return false;hash.add(p,n);count+=n;return true;};
    const std::string url=base.empty()?"https://github.com/Nookitlicious/fallout2-ce-3ds/releases/download/"+m.tag+"/"+name:base+"/"+name;
    bool ok=transfer(url,!base.empty(),a.size,sink,tick,status);if(std::fclose(f)!=0){ok=false;status="SD write failed";}
    if(ok&&(count!=a.size||hash.finish()!=a.hash||(!cia&&std::memcmp(magic.data(),"3DSX",4)!=0)||(cia&&!(magic[0]==0x20&&magic[1]==0x20&&magic[2]==0&&magic[3]==0)))){status="Size, format or SHA-256 mismatch";ok=false;}
    if(ok&&(exists(path)||std::rename(part.c_str(),path.c_str())!=0)){status="Cannot finalize update file";ok=false;}
    if(!ok){std::remove(part.c_str());return false;}
    status=cia?"Verified CIA - use game EXIT, then FBI":"Verified 3DSX - use game EXIT first";return true;
}

// Main-thread state. A nonblocking socket is advanced by the existing menu
// frame polling; there is no updater thread to join at exit.
inline Feed currentFeed;
inline std::string currentBase,checkStatus="Press CHECK to contact server";
inline bool initialized=false,fresh=false;
inline LanRequest checkRequest;
inline std::string checkData;
inline bool checkInProgress(){return checkRequest.active();}
inline constexpr const char* Cache="sdmc:/3ds/fallout2/updates/notice.txt";
inline bool available(){return initialized&&currentFeed.manifest.build>Build;}
inline void loadNotice(){
    FILE* f=std::fopen(Cache,"rb");if(!f)return;
    char buf[FeedLimit+128];size_t n=std::fread(buf,1,sizeof(buf),f);bool complete=std::feof(f)&&!std::ferror(f);std::fclose(f);
    if(!complete)return;std::string raw(buf,n);auto e=raw.find('\n');
    if(e==std::string::npos||raw.substr(0,e)!=(currentBase.empty()?"public":currentBase))return;
    Feed cached;if(parseFeed(raw.substr(e+1),cached)&&cached.manifest.build>Build){currentFeed=std::move(cached);checkStatus="Cached notice - check before downloading";}
}
inline void saveNotice(const std::string& raw){
    mkdir(Directory,0777);std::string tmp=std::string(Cache)+".tmp";FILE* f=std::fopen(tmp.c_str(),"wb");if(!f)return;
    std::string data=(currentBase.empty()?"public":currentBase)+std::string("\n")+raw;
    bool ok=std::fwrite(data.data(),1,data.size(),f)==data.size();if(std::fclose(f)!=0)ok=false;
    if(ok){std::remove(Cache);if(std::rename(tmp.c_str(),Cache)!=0)std::remove(tmp.c_str());}else std::remove(tmp.c_str());
}
inline void initChannel(){if(initialized)return;currentBase=configuredTest();initialized=true;if(currentBase!="invalid")loadNotice();}
inline bool pollCheck(){
    if(!checkRequest.active())return false;
    checkRequest.step(osGetTime(),[](const unsigned char* p,unsigned n){checkData.append(reinterpret_cast<const char*>(p),n);return true;});
    if(checkRequest.active())return false;
    Feed next;
    if(checkRequest.ok()&&parseFeed(checkData,next)){
        currentFeed=std::move(next);fresh=true;checkStatus=available()?"Update available":"Already up to date";
        if(available())saveNotice(checkData);else std::remove(Cache);
    }else{fresh=false;checkStatus=checkRequest.ok()?"Invalid update manifest":checkRequest.error;}
    checkData.clear();return true;
}
inline void startCheck(){
    initChannel();if(checkRequest.active())return;
    fresh=false;
    if(currentBase=="invalid"){checkStatus="Invalid updater-test.txt";return;}
    if(currentBase.empty()){checkStatus="Press CHECK to contact GitHub";return;}
    checkData.clear();checkStatus="Checking for updates...";
    if(!checkRequest.start(currentBase+"/update-manifest.txt",FeedLimit,osGetTime(),8000))checkStatus=checkRequest.error;
}
template<class Tick> void checkPublic(Tick tick){
    initChannel();if(!currentBase.empty())return;
    fresh=false;std::string raw,error;Feed next;checkStatus="Checking GitHub... B: cancel";
    const bool ok=transfer(PublicManifest,false,FeedLimit,[&](const unsigned char* p,unsigned n){raw.append(reinterpret_cast<const char*>(p),n);return true;},tick,error);
    if(ok&&parseFeed(raw,next)){
        currentFeed=std::move(next);fresh=true;checkStatus=available()?"Update available":"Already up to date";
        if(available())saveNotice(raw);else std::remove(Cache);
    }else checkStatus=ok?"Invalid update manifest":error;
}
inline void startStartupCheck(){static bool attempted=false;if(!attempted){attempted=true;initChannel();if(!currentBase.empty())startCheck();}}
inline void shutdown(){checkRequest.cancel();checkData.clear();}

}}
#endif
