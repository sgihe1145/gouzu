// Local-only integration test. Only the test library has the TURN server enabled.
#include "net.h"
#include <thread>
#include <iostream>
#include <cassert>
using namespace raid;
static std::string onlyRelay(std::string code){
    constexpr int variant=sodium_base64_VARIANT_URLSAFE_NO_PADDING;
    unsigned char bytes[6000];
    size_t n=0;
    assert(code.size()>5);
    assert(!sodium_base642bin(bytes,sizeof bytes,code.data()+5,code.size()-5,nullptr,&n,nullptr,variant));
    std::string filtered((char*)bytes,crypto_box_PUBLICKEYBYTES);
    std::istringstream lines(std::string((char*)bytes+filtered.size(),n-filtered.size()));
    std::string line;
    while(std::getline(lines,line)){
        if(line.find("a=candidate:")==0&&line.find(" typ relay")==std::string::npos)continue;
        filtered+=line+"\n";
    }
    assert(filtered.find(" typ relay")!=std::string::npos);
    char out[8200];
    return code.substr(0,5)+sodium_bin2base64(out,sizeof out,(const unsigned char*)filtered.data(),filtered.size(),variant);
}
int main(){
    juice_server_credentials_t login{"loopback","temporary-test",12};
    juice_server_config_t cfg{};
    cfg.bind_address=cfg.external_address="127.0.0.1";
    cfg.realm="localhost";cfg.credentials=&login;cfg.credentials_count=1;
    cfg.max_allocations=12;
    std::unique_ptr<juice_server_t,decltype(&juice_server_destroy)> server(juice_server_create(&cfg),juice_server_destroy);
    assert(server);
    Route route;assert(route.parse("TURN 127.0.0.1 "+std::to_string(juice_server_get_port(server.get()))+" loopback temporary-test"));
    auto a=route.make(true),b=route.make(false);
    Time end=nowMs()+12000;bool paired=false,gotA=false,gotB=false;
    while(nowMs()<end){
        if(!paired){
            bool mapped=false;
            auto x=a->invitation(mapped),y=b->invitation(mapped);
            if(!x.empty()&&!y.empty()){
                assert(a->accept(onlyRelay(y))&&b->accept(onlyRelay(x)));
                paired=true;
            }
        }else if(a->connected()&&b->connected()){
            a->send({1,3});b->send({2,4});
            for(auto& v:a->drain())gotA|=v==Bytes{2,4};
            for(auto& v:b->drain())gotB|=v==Bytes{1,3};
            if(gotA&&gotB)break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    assert(gotA&&gotB&&a->relayed()&&b->relayed());
    std::cout<<"PASS loopback TURN, relay candidates only, bidirectional encrypted delivery\n";
}
