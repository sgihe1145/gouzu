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
    {
        Room host,guest;host.host=true;host.team[0]=1;host.team[1]=2;
        host.peers[1].last=0;host.peers[1].action=storyProtocol|1;
        assert(host.launch(0)&&host.classic&&!host.world.detailed);
        host.back();host.peers[1].action|=detailProtocol;
        assert(host.launch(0)&&host.world.detailed);
        guest.fight=guest.world.detailed=true;
        host.serial=guest.serial=guest.peers[0].rx=3;
        auto msg=guest.controls({{},fire,{0,-1}});
        assert(msg.size()==22&&host.receiveInput(1,msg,1));
        assert(host.peers[1].input.aim.y<-.99f&&host.peers[1].input.buttons==fire);
        auto& w=host.world;
        auto tick=[&](unsigned a,unsigned b){
            Orders o{};o[0].buttons=a;o[1].buttons=b;storyStep(host.session,w,o);
        };
        tick(chain,0);assert(w.starter==0&&w.assist>0&&w.linkFx==0);
        tick(chain,0);assert(w.linkFx==0);
        tick(0,chain);assert(w.linkFx>0&&w.player[0].chainCd>14&&w.player[1].chainCd>14);
        for(int i=0;i<550&&w.redTarget<0;i++)tick(0,0);
        assert(w.redTarget==0);
        tick(0,roll);assert(w.redTarget==0);
        tick(roll,0);assert(w.redTarget==-1&&w.player[0].perfect>0&&w.player[0].finisher>0);
        host.back();host.peers[1].last=0;
        assert(host.launch(0));
        for(int i=0;i<550&&w.redTarget<0;i++)tick(0,0);
        assert(w.redTarget==0);
        for(int i=0;i<60&&w.redTime>.025f;i++)tick(0,0);
        float before=w.player[0].hp,other=w.player[1].hp;
        for(int i=0;i<3&&w.redTarget>=0;i++)tick(0,0);
        assert(w.redTarget<0&&w.player[0].hp==std::max(0.f,before-48.f));
        assert(w.player[1].hp==other&&!w.victory);
        std::cout<<"PASS mixed negotiation, manual aim, partner chain, targeted counter and missed judgement"<<std::endl;
    }
    int completed=0;
    for(int n=2;n<=5;++n)for(int start=0;start<7;++start){
        Room host,guest;host.host=true;
        for(int i=0;i<n;i++){
            host.team[i]=1+(start+i)%7;
            host.peers[i].action=storyProtocol|detailProtocol|growthProtocol|1;host.peers[i].last=0;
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
                assert(guest.world.expanded&&guest.world.detailed&&guest.world.redTarget==w.redTarget);
                for(int j=0;j<n;j++)assert(guest.world.player[j].facing==w.player[j].facing);
            }
            assert(g.save.resumeBeat==42&&g.playerX==631&&g.state==GS_TITLE);
        }
        if(w.victory==1){++completed;assert(visited==15);}
        std::cout<<n<<"p lead="<<start<<" phase="<<w.chapter<<" result="<<w.victory<<" s="<<int(w.seconds())<<" peak="<<peak<<" hp="<<int(w.hp)<<" breaks="<<w.breaks<<std::endl;
    }
    if(argc==1)assert(completed);
}
