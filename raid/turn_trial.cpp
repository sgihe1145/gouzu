// Linux diagnostic, isolated from production. Compile with --wrap=juice_send.
// Count only game bytes successfully handed to ICE, not TURN framing or billing.
#include "turn_test.h"
#include <iostream>
#include <thread>

using namespace raid;
static int packets,failed,largest;
static uint64_t bytes;
extern "C" int __real_juice_send(juice_agent_t*,const char*,size_t);
extern "C" int __wrap_juice_send(juice_agent_t* a,const char* d,size_t n){
    int result=__real_juice_send(a,d,n);
    if(result==0){++packets;bytes+=n;largest=std::max(largest,int(n));}
    else ++failed;
    return result;
}
static void nap(){std::this_thread::sleep_for(std::chrono::milliseconds(5));}
static int stun(){
    Route route;route.stun="stun.cloudflare.com";
    int mapped=0;
    for(int k=0;k<3;k++){
        auto start=nowMs();
        auto a=route.make(false);
        bool reflected=false;
        while(nowMs()-start<8500){
            if(!a->invitation(reflected).empty()&&reflected)break;
            nap();
        }
        mapped+=reflected;
        std::cout<<"stun.cloudflare.com UDP 3478, libjuice srflx="<<reflected
                 <<" elapsed_ms="<<nowMs()-start<<std::endl;
    }
    return mapped?0:2;
}
static Input bot(const World& w,int i){
    Input in{};if(!w.team[i])return in;
    auto& p=w.player[i];
    Vec goal=w.boss+polar(2*pi*i/seats)*63;
    in.buttons=fire|ultimate;
    if(w.assist>0)in.buttons|=chain;
    if(p.cd<=0&&(w.weak>0||w.warning<=0))in.buttons|=skill;
    if(w.warning>0){
        if(w.pattern==Crown&&i<w.pads)goal=w.pad(i);
        if(w.pattern==Scale)goal=w.boss+Vec{i%2?60.f:-60.f,0};
        if((w.pattern==Flame||w.pattern==Cross)&&w.warning<.18f)in.buttons|=roll;
    }
    if(w.warning<=0){
        for(int j=0;j<seats;j++)if(!w.alive(j)){goal=w.player[j].p;break;}
        for(auto& shot:w.shots)if(distance(shot.p,p.p)<20&&p.immune<=0)in.buttons|=roll;
    }
    if(distance(goal,p.p)>7)in.direction=(goal-p.p).unit();
    return in;
}
static int trial(bool live,bool full=false){
    const std::string username(82,'a'),password(64,'b');
    juice_server_credentials_t creds{username.c_str(),password.c_str(),12};
    std::unique_ptr<juice_server_t,decltype(&juice_server_destroy)> server(nullptr,juice_server_destroy);
    Route routes[seats];
    if(live){
        for(auto& r:routes){
            std::string line;
            if(!std::getline(std::cin,line)||!r.parse(line)||r.host!="turn.cloudflare.com"||
               (r.port!=3478&&r.port!=443))throw std::runtime_error("missing temporary TURN configuration");
            r.alternate=0; // The live diagnostic measures one explicitly requested port.
        }
    }else{
        juice_server_config_t cfg{};
        cfg.bind_address=cfg.external_address="127.0.0.1";
        cfg.realm="localhost";cfg.credentials=&creds;cfg.credentials_count=1;cfg.max_allocations=12;
        server.reset(juice_server_create(&cfg));
        if(!server)throw std::runtime_error("local TURN startup failed");
        for(auto& r:routes){
            if(!r.parse("TURN 127.0.0.1 "+std::to_string(juice_server_get_port(server.get()))+
                        " "+username+" "+password))throw std::runtime_error("route rejected");
        }
    }
    allowedPort=routes[0].port;
    Room party[seats];auto& host=party[0];
    auto start=nowMs();
    for(int i=0;i<seats;i++)party[i].create(!i,routes[i]);
    std::cout<<"mode="<<(live?"Cloudflare":"local loopback")<<" UDP port="<<routes[0].port<<std::endl;
    for(int i=1;i<seats;i++){
        std::string a,b;
        while(nowMs()-start<12000){
            bool mapped=false;
            auto h=host.peers[i].link->invitation(mapped),g=party[i].peers[0].link->invitation(mapped);
            if(!h.empty()&&!g.empty()){
                a=relayOnly(h);b=relayOnly(g);
                if(!a.empty()&&!b.empty())break;
            }
            nap();
        }
        if(a.empty()||b.empty())throw std::runtime_error("TURN allocation unavailable, no direct fallback");
        if(!host.pair(i,b)||!party[i].pair(0,a))throw std::runtime_error("pairing failed");
    }
    auto cycle=[&](){
        auto t=nowMs();
        for(int i=0;i<seats;i++){
            auto& r=party[i];
            r.poll(t,r.fight?bot(r.world,i):Input{});
        }
        nap();
    };
    for(;;){
        if(nowMs()-start>24000)throw std::runtime_error("five-way relay connection timeout");
        cycle();
        bool ready=true;
        for(auto& r:party)ready&=r.count()==5;
        if(ready)break;
    }
    auto verify=[&](){
        for(int i=1;i<seats;i++)
            if(!host.peers[i].link->relayed()||!party[i].peers[0].link->relayed())
                throw std::runtime_error("selected ICE path was not confirmed as relayed");
    };
    verify();
    if(!host.launch(nowMs()))throw std::runtime_error("start failed");
    std::cout<<"4/4 encrypted links selected relay. Setup ms="<<nowMs()-start<<std::endl;
    packets=failed=largest=0;bytes=0;downlink=0;
    start=nowMs();int gaps=0;bool paused=false;
    while(nowMs()-start<(full?145000:30000)&&host.fight&&!host.world.victory){
        cycle();
        if(host.paused&&!paused)++gaps;
        paused=host.paused;
    }
    if(full){
        auto end=nowMs()+2000;
        for(;;){
            if(!host.world.victory||nowMs()>end)throw std::runtime_error("result not synchronized");
            bool matched=true;
            for(auto& r:party)matched&=r.world.victory==host.world.victory&&r.world.frame==host.world.frame;
            if(matched)break;
            cycle();
        }
    }
    auto ms=nowMs()-start;
    auto received=downlink.load();
    verify();
    int worst=0;
    for(int i=1;i<seats;i++){
        if(!party[i].fight||party[i].world.frame<1||!party[i].peers[0].fresh(nowMs()))
            throw std::runtime_error("guest lost battle state");
        worst=std::max(worst,host.world.frame-party[i].world.frame);
    }
    std::cout<<"duration_ms="<<ms<<" frames="<<host.world.frame<<" max_final_guest_lag_frames="<<worst
             <<" result="<<host.world.victory<<" pauses="<<gaps<<" breaks="<<host.world.breaks
             <<" packets="<<packets<<" send_failures="<<failed<<" largest_bytes="<<largest
             <<" encrypted_bytes="<<bytes<<" payload_GB_per_hour="<<bytes*0.0036/ms
             <<" downlink_bytes="<<received<<" downlink_GB_per_hour="<<received*0.0036/ms<<std::endl;
    if(!host.fight||host.paused||gaps||failed||!received||worst>30||ms<29000)
        throw std::runtime_error("interrupted or lagging run");
    return 0;
}
int main(int argc,char** argv){
    juice_set_log_level(JUICE_LOG_LEVEL_NONE);
    try{
        if(argc==2&&std::string(argv[1])=="stun")return stun();
        if(argc==2&&std::string(argv[1])=="local")return trial(false);
        if(argc==2&&std::string(argv[1])=="local-full")return trial(false,true);
        if(argc==2&&std::string(argv[1])=="cloudflare")return trial(true);
        throw std::runtime_error("choose stun, local, local-full or cloudflare");
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<std::endl;return 1;}
}
