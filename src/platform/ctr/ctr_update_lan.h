#pragma once
#include "ctr_update_core.h"
#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#ifdef __3DS__
#include <3ds.h>
#include <malloc.h>
#endif

namespace fallout { namespace ctr_update {
// A single HTTP/1.0 request to the explicitly configured private test server.
// Each step makes at most a few nonblocking socket calls; no network worker
// or blocking connect/receive/join is needed. No redirects or chunked encoding.
class LanRequest {
    enum class Phase { Idle, Connect, Send, Receive, Done, Failed };
    Phase phase=Phase::Idle;
    int fd=-1;
#ifdef __3DS__
    u32* socBuffer=nullptr;
    bool socReady=false;
#endif
    std::string request,header;
    size_t sent=0;
    unsigned limit=0,expected=0,received=0;
    bool headersDone=false;
    uint64_t started=0,deadlineMs=0,lastActivity=0;
    void closeSocket(){
        if(fd>=0){close(fd);fd=-1;}
#ifdef __3DS__
        if(socReady){socExit();socReady=false;}
        if(socBuffer){free(socBuffer);socBuffer=nullptr;}
#endif
    }
    void fail(const char* why){error=why;phase=Phase::Failed;closeSocket();}
    static bool pending(){return errno==EAGAIN||errno==EWOULDBLOCK||errno==EINPROGRESS||errno==EALREADY||errno==EINTR;}
    bool parseHeader(){
        auto end=header.find("\r\n");if(end==std::string::npos)return false;
        const std::string status=header.substr(0,end);
        if(status.rfind("HTTP/1.0 200 ",0)!=0&&status.rfind("HTTP/1.1 200 ",0)!=0)return false;
        bool length=false;size_t pos=end+2;
        while(pos<header.size()){
            end=header.find("\r\n",pos);if(end==std::string::npos)return false;
            if(end==pos)break;
            std::string line=header.substr(pos,end-pos);pos=end+2;
            auto colon=line.find(':');if(colon==std::string::npos)return false;
            std::string key=line.substr(0,colon),value=line.substr(colon+1);
            for(char& c:key)if(c>='A'&&c<='Z')c+=32;
            while(!value.empty()&&(value.front()==' '||value.front()=='\t'))value.erase(0,1);
            while(!value.empty()&&(value.back()==' '||value.back()=='\t'))value.pop_back();
            if(key=="content-length"){if(length||!number(value,expected,limit))return false;length=true;}
            if(key=="transfer-encoding"||(key=="content-encoding"&&value!="identity"))return false;
        }
        return length;
    }
    template<class Sink> void body(const unsigned char* p,size_t n,Sink sink){
        if(n>expected-received){fail("Invalid response length");return;}
        if(n&&!sink(p,unsigned(n))){fail("SD write or size error");return;}
        received+=unsigned(n);
        if(received==expected){phase=Phase::Done;closeSocket();}
    }
public:
    std::string error;
    LanRequest()=default;
    LanRequest(const LanRequest&)=delete;
    LanRequest& operator=(const LanRequest&)=delete;
    ~LanRequest(){closeSocket();}
    bool active() const {return phase==Phase::Connect||phase==Phase::Send||phase==Phase::Receive;}
    bool ok() const {return phase==Phase::Done;}
    unsigned progress() const {return received;}
    void cancel(){if(active())fail("Cancelled");}
    bool start(const std::string& url,unsigned maxBytes,uint64_t now,uint64_t maxTime){
        closeSocket();phase=Phase::Idle;error.clear();request.clear();header.clear();sent=0;expected=received=0;headersDone=false;
        limit=maxBytes;started=lastActivity=now;deadlineMs=maxTime;
        const auto slash=url.find('/',7);if(slash==std::string::npos){fail("Invalid test URL");return false;}
        const std::string base=url.substr(0,slash),path=url.substr(slash);
        if(!testBase(base)||(path!="/update-manifest.txt"&&path!="/fallout2-ce.cia"&&path!="/fallout2-ce.3dsx")){fail("Invalid test URL");return false;}
        unsigned a,b,c,d,p;std::sscanf(base.c_str(),"http://%u.%u.%u.%u:%u",&a,&b,&c,&d,&p);
#ifdef __3DS__
        constexpr unsigned BufferSize=1024*1024;
        socBuffer=static_cast<u32*>(memalign(0x1000,BufferSize));
        if(!socBuffer){fail("No memory for network service");return false;}
        if(R_FAILED(socInit(socBuffer,BufferSize))){fail("Socket service unavailable");return false;}
        socReady=true;
#endif
        fd=socket(AF_INET,SOCK_STREAM,0);if(fd<0){fail("Cannot open socket");return false;}
        const int flags=fcntl(fd,F_GETFL,0);
        if(flags<0||fcntl(fd,F_SETFL,flags|O_NONBLOCK)<0){fail("Cannot enable nonblocking socket");return false;}
        sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_port=htons(uint16_t(p));addr.sin_addr.s_addr=htonl((a<<24)|(b<<16)|(c<<8)|d);
        request="GET "+path+" HTTP/1.0\r\nHost: "+base.substr(7)+"\r\nConnection: close\r\nAccept-Encoding: identity\r\nUser-Agent: Fallout2-3DS-Updater/2\r\n\r\n";
        if(connect(fd,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))==0)phase=Phase::Send;
        else if(pending())phase=Phase::Connect;
        else {fail("Server unreachable");return false;}
        return true;
    }
    template<class Sink> void step(uint64_t now,Sink sink){
        if(!active())return;
        if(now-started>=deadlineMs||now-lastActivity>=5000){fail("Network timeout - check Wi-Fi / server");return;}
        if(phase==Phase::Connect){
            pollfd item{};item.fd=fd;item.events=POLLOUT;
            const int n=poll(&item,1,0);
            if(n<0){if(!pending())fail("Connection failed");return;}
            if(n==0)return;
            if(item.revents&(POLLERR|POLLHUP|POLLNVAL)){fail("Server unreachable");return;}
            if(!(item.revents&POLLOUT))return;
#ifndef __3DS__
            int err=0;socklen_t len=sizeof(err);if(getsockopt(fd,SOL_SOCKET,SO_ERROR,&err,&len)<0||err){fail("Server unreachable");return;}
#endif
            // libctru has historically returned stale SO_ERROR after connect.
            // On 3DS POLLOUT without error is followed by a nonblocking send.
            phase=Phase::Send;lastActivity=now;
        }
        if(phase==Phase::Send){
            const auto n=send(fd,request.data()+sent,request.size()-sent,0);
            if(n<0){if(!pending())fail("Request failed");return;}
            if(n==0){fail("Connection closed");return;}
            sent+=size_t(n);lastActivity=now;
            if(sent==request.size())phase=Phase::Receive;
            return;
        }
        if(phase!=Phase::Receive)return;
        std::array<unsigned char,8192> buf{};
        const auto n=recv(fd,buf.data(),buf.size(),0);
        if(n<0){if(!pending())fail("Download interrupted");return;}
        if(n==0){fail("Incomplete response");return;}
        lastActivity=now;
        if(headersDone){body(buf.data(),size_t(n),sink);return;}
        // Bound header size independently of the payload.
        size_t i=0;
        for(;i<size_t(n);++i){
            header+=char(buf[i]);
            if(header.size()>4096){fail("Response header too large");return;}
            if(header.size()>=4&&header.compare(header.size()-4,4,"\r\n\r\n")==0){
                if(!parseHeader()){fail("Invalid HTTP response / server error");return;}
                headersDone=true;++i;break;
            }
        }
        if(headersDone)body(buf.data()+i,size_t(n)-i,sink);
    }
};
}}
