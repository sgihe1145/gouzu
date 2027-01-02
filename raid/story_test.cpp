// Link with the game (including game.cpp), unlike the transport-only harness.
#include "net.h"
#include "test_player.h"
#include <cassert>
#include <iostream>
using namespace raid;
int main(int argc,char**){
    init_data();
    assert(storyStep);
    g.save.resumeBeat=42;g.playerX=631;g.state=GS_TITLE;
    int completed=0;
    for(int n=2;n<=5;++n)for(int start=0;start<7;++start){
        Room host,guest;host.host=true;
        for(int i=0;i<n;i++){
            host.team[i]=1+(start+i)%7;
            host.peers[i].action=storyProtocol|1;host.peers[i].last=0;
        }
        assert(host.launch(0)&&host.classic);
        auto& w=host.world;size_t peak=0;int visited=0;
        while(!w.victory){
            Orders o{};
            for(int i=0;i<n;++i)o[i]=bot(w,i);
            if(argc>1)for(auto& a:o)a.buttons&=~(roll|chain);
            storyStep(host.session,w,o);visited|=1<<(w.chapter-1);
            if(w.frame%3==0||w.victory){
                ++host.serial;auto packet=host.state(1);
                peak=std::max(peak,packet.size());
                assert(packet.size()<=1160);
                assert(guest.receiveState(packet,w.frame*16));
                assert(w.chapter==guest.world.chapter&&w.victory==guest.world.victory);
            }
            assert(g.save.resumeBeat==42&&g.playerX==631&&g.state==GS_TITLE);
        }
        if(w.victory==1){++completed;assert(visited==15);}
        std::cout<<n<<"p lead="<<start<<" phase="<<w.chapter<<" result="<<w.victory<<" s="<<int(w.seconds())<<" peak="<<peak<<" hp="<<int(w.hp)<<" breaks="<<w.breaks<<std::endl;
    }
    if(argc==1)assert(completed);
}
