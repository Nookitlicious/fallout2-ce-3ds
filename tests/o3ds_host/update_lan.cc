// Host transport test driver: run against a private IPv4 HTTP test server.
#include "ctr_update_lan.h"
#include <cassert>
#include <chrono>
#include <csignal>
#include <thread>
#include <iostream>
using namespace fallout::ctr_update;
static uint64_t now(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(int argc,char** argv){
    assert(argc==4);std::signal(SIGPIPE,SIG_IGN);
    std::string mode=argv[2],expected=argv[3],body;
    LanRequest r;const auto begin=now();
    r.start(std::string(argv[1])+"/update-manifest.txt",FeedLimit,begin,8000);
    while(r.active()){
        auto t=now();if(mode=="cancel"&&t-begin>=100){r.cancel();break;}
        if(mode=="timeout"&&t-begin>=100)t=begin+8000;
        r.step(t,[&](const unsigned char* p,unsigned n){body.append(reinterpret_cast<const char*>(p),n);return true;});
        assert(now()-begin<2000);std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    if(mode=="ok"){assert(r.ok());assert(body==expected);}
    else {assert(!r.ok());assert(r.error.find(expected)!=std::string::npos);}
    std::cout<<mode<<": "<<(r.ok()?"success":r.error)<<" ("<<now()-begin<<" ms)\n";
}
