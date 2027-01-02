// Explicit integration test for an owned WSS service. This is not part of normal builds.
#include "online.h"
#include "desktop_http.h"
#include "desktop_stream.h"
#include "test_player.h"
#include <iostream>
using namespace raid;
#ifdef GOUZU_TEST_UDP_LOSS
// Linux test linker wrapper only. Drop the encrypted game datagrams and
// probes without notifying either client or disconnecting the room socket.
static bool dropUDP=false;
static unsigned dropped=0;
extern "C" int __real_juice_send(juice_agent_t*,const char*,size_t);
extern "C" int __wrap_juice_send(juice_agent_t* a,const char* d,size_t n){
    if(dropUDP){++dropped;return 0;}
    return __real_juice_send(a,d,n);
}
#endif
namespace {
int activeSeat=-1;
bool sawBeijing=false;
Time blockedUntil[seats]{};
void dial(Channel s,const std::string& origin){
    if(nowMs()<blockedUntil[activeSeat]){s->failed=true;return;}
    // Integration tests must not silently move traffic to another server.
    if(origin!=endpoint.origin){s->failed=true;return;}
    if(origin==GOUZU_ROOMS_DEFAULT)sawBeijing=true;
    desktopChannel(s,origin);
}
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Client {
    Match m;
    std::unique_ptr<Room> room;
    int previous=0;
    void tick(int i) {
        activeSeat=i;
        auto error=m.pump(room);
        if(!error.empty())throw std::runtime_error("seat "+std::to_string(i+1)+" "+error);
        if(!room)return;
        Room& r=*room;
        if(!r.fight&&std::getenv("GOUZU_LOADOUT")){
            auto& b=r.mine;b.rank=5;b.crests=3;b.path=i%3;
            b.item[0]=8;b.item[1]=3;b.item[2]=13;
            b.talent[0]=3;b.talent[1]=2;b.talent[3]=4;
        }
        r.poll(nowMs(),r.fight?bot(r.world,r.local):Input{});
        if(!r.fight)return;
        check(r.local==i&&r.count()==seats,"roster changed");
        for(int j=0;j<seats;j++)check(r.team[j]==j+1,"hero changed");
        check(r.world.frame>=previous,"fight restarted");
        previous=r.world.frame;
    }
    ~Client(){m.end();}
};
}
int main(int argc,char** argv){
    if(argc!=2||!endpoint.set(argv[1])||endpoint.access!="-"){
        std::cerr<<"Expected one WSS server origin in HTTPS format\n";return 2;
    }
    init_data();
    preferDirect=std::getenv("GOUZU_TEST_DIRECT")!=nullptr;
    openChannel=dial;post=desktopPost;
    try {
        Client group[seats];
        auto start=nowMs();
        auto until=[&](auto condition,int ms,const char* fail){
            auto deadline=nowMs()+ms;
            do{
                for(int i=0;i<seats;i++)if(group[i].m.active())group[i].tick(i);
                if(condition())return;
                std::this_thread::sleep_for(std::chrono::milliseconds(8));
            }while(nowMs()<deadline);
            throw std::runtime_error(fail);
        };
        for(int i=0;i<seats;i++){
            activeSeat=i;
            group[i].m.begin(i?group[0].m.code:"-");
            until([&]{return group[i].m.ready&&group[i].room->local==i;},12000,"join timeout");
        }
        if(publicRelay()){
            check(sawBeijing,"wrong relay");
        }
        Room& host=*group[0].room;
        const char* target=std::getenv("GOUZU_TEST_HUNT");
        if(storyStep){
            host.selection=target?std::clamp(std::atoi(target),0,2):0;
            until([&]{
                for(int j=1;j<seats;j++)if(group[j].room->selection!=host.selection||
                    host.peers[j].profileHero!=host.team[j]||
                    (std::getenv("GOUZU_LOADOUT")&&host.peers[j].build.rank!=5))return false;
                return true;
            },6000,"loadouts did not converge");
        }
        group[0].m.start(host);
        until([&]{return host.fight&&host.world.frame>=180;},12000,"fight did not start");
        if(storyStep)check(host.classic&&host.world.expanded&&host.world.hunt==host.selection&&host.world.chapter>0,"campaign was bypassed");
        std::cout<<"PASS five seats, locked battle"<<std::endl;
        if(preferDirect){
            until([&]{
                for(int i=1;i<seats;i++)if(!host.peers[i].fast.live(nowMs())||
                        !group[i].room->peers[0].fast.live(nowMs()))return false;
                return true;
            },18000,"UDP upgrade failed");
            std::cout<<"PASS 5 seats negotiated UDP"<<std::endl;
            int frame=host.world.frame;
#ifdef GOUZU_TEST_UDP_LOSS
            auto cut=nowMs();dropUDP=true;
            until([&]{
                for(int i=1;i<seats;i++)if(host.peers[i].fast.live(nowMs())||
                        group[i].room->peers[0].fast.live(nowMs()))return false;
                return true;
            },1200,"UDP still advertised after loss");
            check(dropped>0,"UDP loss injection did not run");
            std::cout<<"PASS UDP timeout after "<<nowMs()-cut<<" ms"<<std::endl;
            until([&]{
                for(auto& c:group){
                    check(!c.room->paused&&c.room->fight,"paused on UDP loss");
                    if(c.room->world.frame<frame+110)return false;
                }
                return true;
            },3800,"relay fallback did not advance all seats");
            std::cout<<"PASS five seats via WSS after dropping "<<dropped<<" UDP packets"<<std::endl;
            dropUDP=false;
            until([&]{
                for(int i=1;i<seats;i++)if(!host.peers[i].fast.live(nowMs())||
                    !group[i].room->peers[0].fast.live(nowMs()))return false;
                return true;
            },2500,"no UDP recovery");
            std::cout<<"PASS UDP resumed on all seats"<<std::endl;
            if(std::getenv("GOUZU_TEST_HANDOVER_ONLY"))return 0;
#endif
            for(auto& client:group)client.room->autoDirect=false;
            until([&]{return group[2].room->world.frame>frame+90;},4000,"WSS fallback failed");
            std::cout<<"PASS same battle after returning to WSS"<<std::endl;
        }
        if(storyStep&&std::getenv("GOUZU_CUT_TEST")){
            until([&]{
                for(auto& c:group)if(!c.room->world.cut)return false;
                return true;
            },170000,"missing shared phase");
            check(host.world.enhanced&&!host.world.recovered,"early recovery");
            std::cout<<"PASS simultaneous phase across five seats"<<std::endl;
        }
        for(int slot:{2,0}){
            auto& client=group[slot];
            Time cut=nowMs();auto code=client.m.code;
            blockedUntil[slot]=cut+2400;
            // Abrupt socket loss followed by a short period of immediate network errors.
            // Do not submit LEAVE. All game loops and server timeouts remain live.
            client.m.channel->closed=true;
            until([&]{return host.paused;},4000,"no pause");
            int frame=host.world.frame;
            until([&]{return nowMs()>=cut+2100;},3000,"outage clock");
            check(host.paused&&host.world.frame==frame,"boss moved during outage");
            until([&]{return !host.paused&&host.fight&&client.m.ready&&host.world.frame>frame+15&&
                client.room->world.frame>frame+10&&!client.room->paused;},9500,"resume failed");
            check(client.m.code==code,"room number changed");
            std::cout<<"PASS recovered "<<slot+1<<"P after "<<nowMs()-cut<<" ms at frame "<<frame<<std::endl;
        }
        until([&]{
            for(auto& c:group)if(!c.room->fight||!c.room->world.victory)return false;
            return true;
        },310000,"battle did not finish");
        for(auto& c:group){
            const auto& w=c.room->world;
            if(storyStep){
                check(w.hunt==host.selection,"wrong boss");
                check(w.recovered==host.world.recovered&&!w.cut,"inconsistent phase recovery");
                SaveData save;
                check(c.room->claim(save)==(w.victory==1)&&!c.room->claim(save),"invalid award");
                if(w.victory==1)check(save.orbs[w.hero(c.room->local)]==1,"wrong recipient");
            }
            check(w.frame==host.world.frame&&w.victory==host.world.victory&&w.breaks==host.world.breaks,"different outcome");
        }
        std::cout<<"PASS same final frame "<<host.world.frame<<" result "<<host.world.victory
                 <<" staggers "<<host.world.breaks<<" elapsed "<<nowMs()-start<<" ms"<<std::endl;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}
}
