// Explicit integration test for an owned WSS service. This is not part of normal builds.
#include "online.h"
#include "desktop_http.h"
#include "desktop_stream.h"
#include "test_player.h"
#include <iostream>
using namespace raid;
namespace {
int activeSeat=-1;
bool blockedPrimary=false,usedBackup=false;
Time blockedUntil[seats]{};
void dial(Channel s,const std::string& origin){
    if(nowMs()<blockedUntil[activeSeat]){s->failed=true;return;}
    // Force 2P to join through the other entry, with a host on the primary.
    if(publicRelay()&&activeSeat==1&&!blockedPrimary&&origin==GOUZU_ROOMS_DEFAULT){
        blockedPrimary=true;s->failed=true;return;
    }
    if(activeSeat==1&&origin==GOUZU_ROOMS_GATE)usedBackup=true;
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
            check(blockedPrimary&&usedBackup,"secondary entry was not used");
            std::cout<<"PASS 2P joined via backup after primary failed"<<std::endl;
        }
        Room& host=*group[0].room;
        group[0].m.start(host);
        until([&]{return host.fight&&host.world.frame>=180;},12000,"fight did not start");
        std::cout<<"PASS five seats, locked battle"<<std::endl;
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
        },150000,"battle did not finish");
        for(auto& c:group){
            const auto& w=c.room->world;
            check(w.frame==host.world.frame&&w.victory==host.world.victory&&w.breaks==host.world.breaks,"different outcome");
        }
        std::cout<<"PASS same final frame "<<host.world.frame<<" result "<<host.world.victory
                 <<" staggers "<<host.world.breaks<<" elapsed "<<nowMs()-start<<" ms"<<std::endl;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}
}
