#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <sstream>
#include <utility>
namespace fallout { namespace ctr_update {
#ifndef CTR_UPDATE_BUILD
#define CTR_UPDATE_BUILD 30112
#endif
inline constexpr unsigned Build = CTR_UPDATE_BUILD; // Monotonic public updater build.
inline constexpr unsigned FeedLimit = 8192;
inline constexpr unsigned MaxAsset = 32u*1024u*1024u;
struct Asset { unsigned size=0; std::string hash; };
struct Manifest { unsigned build=0; std::string tag; Asset cia, homebrew; };
inline bool number(const std::string& s,unsigned& n,unsigned limit) {
    if(s.empty()||s.size()>10)return false; n=0;
    for(char c:s){if(c<'0'||c>'9'||n>limit/10|| (n==limit/10&&unsigned(c-'0')>limit%10))return false;n=n*10+unsigned(c-'0');}return n>0;
}
inline bool hashValid(const std::string& s){return s.size()==64&&s.find_first_not_of("0123456789abcdef")==std::string::npos;}
inline bool parse(const std::string& s,Manifest& out){
    if(s.size()>1024||s.find('\0')!=std::string::npos)return false;
    std::istringstream in(s);std::string magic,b,t,c,h,x,y,extra; Manifest m;
    if(!(in>>magic>>b>>t>>c>>h>>x>>y)||in>>extra||magic!="F2CTR1"||!number(b,m.build,999999999)||t.empty()||t.size()>64||t.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-_")!=std::string::npos||t.find("..")!=std::string::npos||t[0]=='.'||!number(c,m.cia.size,MaxAsset)||!number(x,m.homebrew.size,MaxAsset)||!hashValid(h)||!hashValid(y))return false;
    m.tag=t;m.cia.hash=h;m.homebrew.hash=y;out=m;return true;
}
struct Feed { Manifest manifest; std::string notes; };
inline bool parseFeed(const std::string& data,Feed& out){
    if(data.size()>FeedLimit||data.find('\0')!=std::string::npos)return false;
    const auto e=data.find('\n');Feed f;
    if(!parse(data.substr(0,e),f.manifest))return false;
    if(e!=std::string::npos)for(size_t i=e+1;i<data.size();++i){unsigned char c=data[i];if(c=='\r')continue; if(c=='\n'||(c>=32&&c<=126))f.notes+=char(c);else return false;}
    out=std::move(f);return true;
}
inline bool testBase(const std::string& s){
    unsigned a,b,c,d,p;int used=0;
    if(std::sscanf(s.c_str(),"http://%u.%u.%u.%u:%u%n",&a,&b,&c,&d,&p,&used)!=5||used!=int(s.size())||a>255||b>255||c>255||d>255||p==0||p>65535)return false;
    char canonical[64];std::snprintf(canonical,sizeof(canonical),"http://%u.%u.%u.%u:%u",a,b,c,d,p);
    return s==canonical&&(a==10||(a==172&&b>=16&&b<=31)||(a==192&&b==168));
}
inline bool releaseRedirect(const std::string& s){return s.rfind("https://release-assets.githubusercontent.com/",0)==0||s.rfind("https://objects.githubusercontent.com/",0)==0;}
// Small streaming SHA-256: no extra crypto service, full-file allocation or dependencies.
struct Sha256 {
    uint32_t h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    uint8_t block[64]={};size_t used=0;uint64_t bytes=0;
    static uint32_t r(uint32_t n,unsigned k){return (n>>k)|(n<<(32-k));}
    void transform(){
        static constexpr uint32_t k[]={0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
        uint32_t w[64];for(int i=0;i<16;++i)w[i]=uint32_t(block[4*i])<<24|uint32_t(block[4*i+1])<<16|uint32_t(block[4*i+2])<<8|block[4*i+3];
        for(int i=16;i<64;++i){uint32_t a=w[i-15],b=w[i-2];w[i]=w[i-16]+(r(a,7)^r(a,18)^(a>>3))+w[i-7]+(r(b,17)^r(b,19)^(b>>10));}
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],z=h[7];
        for(int i=0;i<64;++i){uint32_t t=z+(r(e,6)^r(e,11)^r(e,25))+((e&f)^(~e&g))+k[i]+w[i],q=(r(a,2)^r(a,13)^r(a,22))+((a&b)^(a&c)^(b&c));z=g;g=f;f=e;e=d+t;d=c;c=b;b=a;a=t+q;}
        h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=z;
    }
    void add(const void* ptr,size_t n){auto* p=static_cast<const uint8_t*>(ptr);bytes+=n;while(n){auto take=std::min(n,64-used);std::memcpy(block+used,p,take);used+=take;p+=take;n-=take;if(used==64){transform();used=0;}}}
    std::string finish(){const uint64_t bits=bytes*8;uint8_t one=128,zero=0;add(&one,1);while(used!=56)add(&zero,1);uint8_t length[8];for(int i=0;i<8;++i)length[i]=uint8_t(bits>>(56-i*8));add(length,8);char buf[65];for(int i=0;i<8;++i)std::snprintf(buf+i*8,9,"%08lx",static_cast<unsigned long>(h[i]));return buf;}
};
}}
