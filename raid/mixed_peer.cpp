// Cross-ABI test process. The Python driver forwards only the HTTP request/response.
// ICE, the encrypted data channel and the game all run in each platform binary.
#include "online.h"
#include "test_player.h"
#ifdef __ANDROID__
// Standalone static Bionic executables require 64-byte aligned ELF TLS.
__thread unsigned char test_tls __attribute__((aligned(64),used))=1;
#endif
#include <iostream>
#include <thread>
#ifdef TEST_RAID_RELAY
#ifdef _WIN32
#include <windows.h>
#endif
#include "desktop_http.h"
#include "desktop_stream.h"
#endif
using namespace raid;

static std::string relayHTTP(const std::string&,const std::string& body){
    std::cout<<"POST "<<body<<std::endl;
    std::string line;
    if(!std::getline(std::cin,line))return {};
    if(!line.empty()&&line.back()=='\r')line.pop_back();
    std::replace(line.begin(),line.end(),'|','\n');
    return line;
}
int main(int argc,char** argv){
    if(argc!=3)return 2;
    juice_set_log_level(JUICE_LOG_LEVEL_NONE);
    post=relayHTTP;
#ifdef TEST_RAID_RELAY
    openChannel=desktopChannel;
#else
    endpoint.origin="https://test.invalid";
#endif
    const int size=std::stoi(argv[2]);
    std::unique_ptr<Room> r;
    match.begin(argv[1]);
    auto start=nowMs();
    bool announced=false,started=false,checked=false;
    int result=1;
    while(nowMs()-start<175000){
        auto error=match.pump(r);
        if(!error.empty()){std::cerr<<"FAIL "<<error<<std::endl;break;}
        if(r){
            if(!announced){
                std::cerr<<"JOIN "<<match.code<<std::endl;announced=true;
            }
            if(r->host&&r->count()==size&&!started&&r->peers[size-1].fresh(nowMs())){match.start(*r);started=true;}
            r->poll(nowMs(),r->fight&&r->world.frame>=125?bot(r->world,r->local):Input{{1,0},fire|skill});
            if(!checked&&r->fight&&r->world.frame>=120){
                bool ok=r->count()==size&&!r->paused;
                for(int i=0;i<size;i++){
                    ok&=r->world.player[i].cd>0;
                    for(int j=0;j<i;j++)ok&=r->team[j]!=r->team[i];
                    if(i!=r->local&&(r->host||!i))ok&=r->peers[i].fresh(nowMs());
                }
                std::cerr<<(ok?"PASS":"FAIL")<<" seat="<<r->local<<" count="<<r->count()
                         <<" frame="<<r->world.frame<<std::endl;
                if(!ok)break;
                checked=true;
            }
            if(checked&&r->fight&&r->world.victory){
                std::cerr<<"END "<<r->world.frame<<" "<<r->world.victory<<" "<<r->world.breaks<<std::endl;
                result=0;
                if(r->host){
                    auto end=nowMs()+500;
                    while(nowMs()<end){
                        r->poll(nowMs(),{});
                        std::this_thread::sleep_for(std::chrono::milliseconds(8));
                    }
                }
                break;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(8));
    }
    match.end();http.stop();
    return result;
}
