// Local-only integration test. Only the test library has the TURN server enabled.
#include "turn_test.h"
#include <thread>
#include <iostream>
#include <cassert>
using namespace raid;
int main(){
    juice_server_credentials_t login{"loopback","temporary-test",12};
    juice_server_config_t cfg{};
    cfg.bind_address=cfg.external_address="127.0.0.1";
    cfg.realm="localhost";cfg.credentials=&login;cfg.credentials_count=1;
    cfg.max_allocations=12;
    std::unique_ptr<juice_server_t,decltype(&juice_server_destroy)> server(juice_server_create(&cfg),juice_server_destroy);
    assert(server);
    Route route;assert(route.parse("TURN 127.0.0.1 "+std::to_string(juice_server_get_port(server.get()))+" loopback temporary-test"));
    Route cf;
    assert(cf.parse("TURN turn.cloudflare.com 3478 test test")&&cf.alternate==443);
    assert(cf.parse("TURN turn.cloudflare.com 443 test test")&&!cf.alternate);
    assert(!route.alternate);
    allowedPort=route.port;
    // Simulate the primary listener being blocked. The real server is on the second port.
    route.alternate=route.port;route.port=route.port==3478?443:3478;
    auto a=route.make(true),b=route.make(false);
    Time end=nowMs()+12000;bool paired=false,gotA=false,gotB=false;
    while(nowMs()<end){
        if(!paired){
            bool mapped=false;
            auto x=a->invitation(mapped),y=b->invitation(mapped);
            if(!x.empty()&&!y.empty()){
                assert(a->accept(relayOnly(y))&&b->accept(relayOnly(x)));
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
    std::cout<<"PASS loopback TURN with primary blocked, relay candidates only, bidirectional encrypted delivery\n";
}
