#include "ctr_update_https.h"
#include <cassert>
#include <iostream>
using namespace fallout::ctr_update;
int main(int argc,char** argv){
    assert(publicManifestUrl("https://raw.githubusercontent.com/Nookitlicious/fallout2-ce-3ds/mod-support/docs/update-manifest.txt"));
    assert(publicAssetUrl("https://github.com/Nookitlicious/fallout2-ce-3ds/releases/download/v3.0-beta1.1/fallout2-ce.cia"));
    assert(!publicAssetUrl("https://github.com/Nookitlicious/fallout2-ce-3ds/releases/download/../fallout2-ce.cia"));
    assert(!publicAssetUrl("https://github.com/Nookitlicious/fallout2-ce-3ds/releases/download/v1/fallout2-ce.cia?x=1"));
    assert(!safeHttpsUrl("http://github.com/a"));assert(!safeHttpsUrl("https://a/\r\nx"));
    assert(!releaseRedirect("https://release-assets.githubusercontent.com.evil/a"));
    assert(argc==6);assert(curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK);
    std::string base=argv[1],path=argv[2],mode=argv[4],body,error;
    unsigned limit=mode=="limit"?3:8192;
    bool ok=httpsTransfer(base+path,limit,argv[3],[&](const unsigned char* p,unsigned n){body.append(reinterpret_cast<const char*>(p),n);return true;},[&](unsigned){return mode!="cancel";},error,[&](const std::string& u){return u==base+path;},[&](const std::string& u){return u==base+"/ok";},3000L);
    curl_global_cleanup();
    if(mode=="ok"){if(!ok)std::cerr<<error<<"\n";assert(ok);assert(body==argv[5]);}else{assert(!ok);assert(error.find(argv[5])!=std::string::npos);}
    std::cout<<mode<<": "<<(ok?body:error)<<"\n";
}
