#pragma once
#include "ctr_update_core.h"
#include <curl/curl.h>
#include <functional>

namespace fallout { namespace ctr_update {
// No automatic redirects: every next URL is checked before any request.
inline bool publicManifestUrl(const std::string& s) {
    return s == "https://raw.githubusercontent.com/Nookitlicious/fallout2-ce-3ds/mod-support/docs/update-manifest.txt";
}
inline bool publicAssetUrl(const std::string& s) {
    const std::string prefix="https://github.com/Nookitlicious/fallout2-ce-3ds/releases/download/";
    if(s.compare(0,prefix.size(),prefix)!=0)return false;
    auto path=s.substr(prefix.size());auto slash=path.find('/');if(slash==std::string::npos)return false;
    const auto tag=path.substr(0,slash),name=path.substr(slash+1);
    return !tag.empty()&&tag.size()<=64&&tag.front()!='.'&&tag.find("..") == std::string::npos&&tag.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-_")==std::string::npos&&(name=="fallout2-ce.cia"||name=="fallout2-ce.3dsx");
}
inline bool safeHttpsUrl(const std::string& s){
    return s.size()<=4096&&s.rfind("https://",0)==0&&s.find_first_of("\r\n\t \\") == std::string::npos;
}
using HttpsSink=std::function<bool(const unsigned char*,unsigned)>;
using HttpsTick=std::function<bool(unsigned)>;
struct HttpsContext {
    CURL* easy;
    unsigned limit,received=0,discarded=0;
    const HttpsSink& sink;
    const HttpsTick& tick;
    bool rejected=false,cancelled=false;
    static size_t write(char* p,size_t size,size_t count,void* opaque){
        auto& c=*static_cast<HttpsContext*>(opaque);size_t n=size*count;long code=0;
        if(curl_easy_getinfo(c.easy,CURLINFO_RESPONSE_CODE,&code)!=CURLE_OK)return 0;
        if(code!=200){if(n>8192-c.discarded){c.rejected=true;return 0;}c.discarded+=unsigned(n);return n;}
        if(n>c.limit-c.received||!c.sink(reinterpret_cast<const unsigned char*>(p),unsigned(n))){c.rejected=true;return 0;}
        c.received+=unsigned(n);return n;
    }
    static int progress(void* opaque,curl_off_t,curl_off_t,curl_off_t,curl_off_t){
        auto& c=*static_cast<HttpsContext*>(opaque);if(!c.tick(c.received)){c.cancelled=true;return 1;}return 0;
    }
};
// Caller owns curl_global_init and the socket service. Invoke only in the
// explicit Updates screen: the 3DS port of curl has synchronous DNS.
inline bool httpsTransfer(std::string url,unsigned limit,const char* ca,const HttpsSink& sink,const HttpsTick& tick,std::string& error,
    const std::function<bool(const std::string&)>& initialAllowed,const std::function<bool(const std::string&)>& redirectAllowed,long timeoutMs){
    if(!safeHttpsUrl(url)||!initialAllowed(url)){error="Invalid HTTPS update URL";return false;}
    for(int hop=0;hop<3;++hop){
        if(!tick(0)){error="Cancelled";return false;}
        CURL* easy=curl_easy_init();if(!easy){error="Cannot initialize HTTPS";return false;}
        HttpsContext ctx{easy,limit,0,0,sink,tick};
        // Treat a failed security-relevant option as fatal, not a fallback.
        bool configured=true;
#define F2_CURL_OPT(opt,val) do { if(curl_easy_setopt(easy,opt,val)!=CURLE_OK) configured=false; } while(0)
        F2_CURL_OPT(CURLOPT_URL,url.c_str());
        F2_CURL_OPT(CURLOPT_PROTOCOLS_STR,"https");
        F2_CURL_OPT(CURLOPT_FOLLOWLOCATION,0L);
        F2_CURL_OPT(CURLOPT_PROXY,"");
        F2_CURL_OPT(CURLOPT_SSL_VERIFYPEER,1L);
        F2_CURL_OPT(CURLOPT_SSL_VERIFYHOST,2L);
        F2_CURL_OPT(CURLOPT_SSLVERSION,CURL_SSLVERSION_TLSv1_2);
        F2_CURL_OPT(CURLOPT_CAINFO,ca);
        F2_CURL_OPT(CURLOPT_NOSIGNAL,1L);
        F2_CURL_OPT(CURLOPT_IPRESOLVE,CURL_IPRESOLVE_V4);
        F2_CURL_OPT(CURLOPT_HTTP_VERSION,CURL_HTTP_VERSION_1_1);
        F2_CURL_OPT(CURLOPT_USERAGENT,"Fallout2-3DS-Updater/3");
        F2_CURL_OPT(CURLOPT_CONNECTTIMEOUT_MS,8000L);
        F2_CURL_OPT(CURLOPT_TIMEOUT_MS,timeoutMs);
        F2_CURL_OPT(CURLOPT_LOW_SPEED_LIMIT,1L);
        F2_CURL_OPT(CURLOPT_LOW_SPEED_TIME,8L);
        F2_CURL_OPT(CURLOPT_MAXFILESIZE_LARGE,static_cast<curl_off_t>(std::max(limit,8192u)));
        F2_CURL_OPT(CURLOPT_WRITEFUNCTION,&HttpsContext::write);
        F2_CURL_OPT(CURLOPT_WRITEDATA,&ctx);
        F2_CURL_OPT(CURLOPT_NOPROGRESS,0L);
        F2_CURL_OPT(CURLOPT_XFERINFOFUNCTION,&HttpsContext::progress);
        F2_CURL_OPT(CURLOPT_XFERINFODATA,&ctx);
#undef F2_CURL_OPT
        if(!configured){curl_easy_cleanup(easy);error="HTTPS configuration failed";return false;}
        CURLcode result=curl_easy_perform(easy);long code=0;char* next=nullptr;
        curl_easy_getinfo(easy,CURLINFO_RESPONSE_CODE,&code);curl_easy_getinfo(easy,CURLINFO_REDIRECT_URL,&next);
        std::string target=next?next:"";curl_easy_cleanup(easy);
        if(result!=CURLE_OK){error=ctx.cancelled?"Cancelled":ctx.rejected?"Invalid response size or SD write":curl_easy_strerror(result);return false;}
        if(code==200){if(!ctx.received){error="Empty HTTPS response";return false;}return true;}
        if((code==301||code==302||code==303||code==307||code==308)&&!ctx.received&&safeHttpsUrl(target)&&redirectAllowed(target)){url=std::move(target);continue;}
        error="HTTP "+std::to_string(code);if(code>=300&&code<400)error+=" / blocked redirect";return false;
    }
    error="Too many HTTPS redirects";return false;
}
}}
