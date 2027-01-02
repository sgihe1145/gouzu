// Link with the game (including game.cpp), unlike the transport-only harness.
#include "net.h"
#include "test_player.h"
#include <cassert>
#include <iostream>
using namespace raid;
int main(int argc,char** argv){
    const std::string mode=argc>1?argv[1]:"base";
    const bool high=mode=="high"||mode=="high-passive",mid=mode=="mid";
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
    {
        Room host,guest;host.host=true;host.selection=Thunder;host.team[0]=1;
        host.serial=guest.serial=1;
        assert(host.receiveInput(1,guest.controls({}),0));
        assert(guest.receiveState(host.state(1),0)&&guest.selection==Thunder);
        guest.mine.rank=6;guest.mine.item[0]=ACC_MIRROR;guest.mine.path=1;
        ++guest.serial;
        assert(host.receiveInput(1,guest.controls({}),1));
        assert(host.launch(2)&&host.world.builds[1].rank==6&&host.world.builds[1].item[0]==ACC_MIRROR);
        assert(host.world.builds[0].rank==0);
        SaveData owner,peer;
        host.world.victory=2;host.settle();assert(!host.claim(owner));
        host.world.victory=1;host.settle();host.settle();
        assert(host.claim(owner)&&!host.claim(owner));
        host.back();++host.serial;
        assert(guest.receiveState(host.state(1),3)&&guest.claim(peer));
        assert(peer.orbs[H_CSJ]==1&&peer.crests[H_CSJ]==4&&owner.orbs[H_QYD]==1);
        ++host.serial;
        assert(guest.receiveState(host.state(1),4)&&!guest.claim(peer));
        std::cout<<"PASS isolated loadouts, defeat, win, lobby catch-up and no duplicate orbs"<<std::endl;
    }
    {
        World w;w.begin({1,2,3,0,0});w.drop=arenaPoint(w.player[0].p);w.dropLife=11;
        w.player[1].p=w.player[0].p;
        assert(w.collector()==-1);w.player[0].hp=87;w.player[1].hp=15;
        assert(w.collector()==1);w.dropLife=0;assert(w.collector()==-1);
        w.starter=0;w.assist=1;w.player[2].chainCd=2;
        assert(w.canAnswer(1)&&!w.canAnswer(0)&&!w.canAnswer(2));
        w.player[1].hp=0;assert(!w.canAnswer(1));
        std::cout<<"PASS pickup priority, single consumption gate and link eligibility"<<std::endl;
    }
    {
        Room host,guest;host.host=true;host.team[0]=1;host.team[1]=2;
        host.peers[1].last=0;host.peers[1].enhanced=true;
        host.peers[1].action=storyProtocol|detailProtocol|growthProtocol|1;
        assert(host.launch(0));auto& w=host.world;
        auto step=[&](){Orders o{};storyStep(host.session,w,o);};
        for(int j=0;j<550&&w.redTarget<0;j++)step();
        assert(w.redTarget==0);while(w.redTarget>=0)step();
        w.drop=arenaPoint(w.player[0].p);w.dropLife=8;
        float hp=w.player[0].hp;assert(hp>0&&hp<90);
        ++host.serial;auto old=host.state(1);assert(guest.receiveState(old,1));
        step();assert(w.dropLife==0&&w.player[0].hp>hp);
        ++host.serial;auto fresh=host.state(1);assert(guest.receiveState(fresh,2));
        guest.receiveState(old,3);guest.receiveState(fresh,4);
        assert(!guest.world.dropLife&&guest.world.player[0].hp>hp);
        std::cout<<"PASS host pickup, late and duplicate snapshots"<<std::endl;
    }
    int completed=0;
    const bool retry=mode=="duo-seeds";
    for(int hunt=retry?2:0;hunt<3;hunt++)
    for(int n=2;n<=(retry?2:5);++n)for(int start=0;start<(retry?32:mode=="rosters"?128:7);++start){
        int lineup[7]{},count=0;
        if(retry){
            lineup[0]=5;lineup[1]=7;
        }else if(mode=="rosters"){
            for(int k=0;k<7;++k)if(start&(1<<k))lineup[count++]=k+1;
            if(count!=n)continue;
        }
        Room host,guest;host.host=true;host.selection=hunt;
        for(int i=0;i<n;i++){
            host.team[i]=retry||mode=="rosters"?lineup[i]:1+(start+i)%7;
            auto& load=i?host.peers[i].build:host.mine;
            if(retry||mode=="rosters"){
                // Nine flex points, distinct from the five chest rewards and max-rank stress test.
                constexpr int gear[][3]={{8,12,13},{0,3,7},{9,10,14}};
                constexpr int ranks[][5]={{1,2,0,6,0},{4,3,0,2,0},{1,0,3,0,5}};
                int route=(host.team[i]-1)%3;
                load.path=route;load.rank=4;load.crests=3;
                std::copy_n(gear[route],3,load.item);
                std::copy_n(ranks[route],5,load.talent);
                host.peers[i].profileHero=host.team[i];
            }
            if(high||mid){
                int route=(start+i)%3;
                constexpr int kits[][3]={{8,13,1},{12,3,7},{10,6,14}};
                load.path=route;load.crests=high?7:1;load.rank=high?9:3;
                for(int j=0;j<(high?3:2);++j)load.item[j]=kits[route][j];
                for(int& lv:load.talent)lv=high?6:1;
                load=Build::decode(load.encode());
                host.peers[i].profileHero=host.team[i];
            }
            host.peers[i].enhanced=true;
            host.peers[i].action=storyProtocol|detailProtocol|growthProtocol|1;host.peers[i].last=0;
        }
        assert(host.launch(retry?start+1:0)&&host.classic);
        auto& w=host.world;size_t peak=0;int visited=0;
        int transitions=0;
        while(!w.victory){
            int cut=w.cut,paid=w.recovered;
            auto seatsBefore=w.player[0];
            Orders o{};
            for(int i=0;i<n;++i)o[i]=bot(w,i);
            if(mode=="--no-dodge"||mode=="high-passive")for(auto& a:o)a.buttons&=~(roll|chain);
            storyStep(host.session,w,o);visited|=1<<(w.chapter-1);
            if(w.cut){
                if(!cut)++transitions;
                assert(w.recovered==paid&&w.player[0].hp==seatsBefore.hp);
            }else if(cut==1){
                assert(w.recovered==w.chapter&&paid<w.chapter);
                float hp=seatsBefore.hp;
                assert(w.player[0].hp==(hp<=0?hp:std::min(100.f,hp+(16-2*(n-2)))));
            }else assert(w.recovered==paid);
            if(w.frame%3==0||w.victory){
                ++host.serial;auto packet=host.state(1);
                peak=std::max(peak,packet.size());
                assert(packet.size()<=1160);
                assert(guest.receiveState(packet,w.frame*16));
                assert(w.hunt==guest.world.hunt&&w.chapter==guest.world.chapter&&w.victory==guest.world.victory);
                assert(guest.world.cut==w.cut&&w.recovered==guest.world.recovered&&w.second==guest.world.second);
                if(w.split())assert(distance(w.extra,guest.world.extra)<.2f);
                assert(std::abs(guest.world.dropLife-w.dropLife)<.002f);
                if(w.dropLife>.001f)assert(distance(w.drop,guest.world.drop)<.2f);
                assert(guest.world.enhanced&&guest.world.expanded&&guest.world.detailed&&guest.world.redTarget==w.redTarget);
                for(int j=0;j<n;j++)assert(guest.world.player[j].facing==w.player[j].facing);
            }
            assert(g.save.resumeBeat==42&&g.playerX==631&&g.state==GS_TITLE);
        }
        if(w.victory==1){
            SaveData rewards;host.settle();assert(host.claim(rewards)&&!host.claim(rewards));
            for(int seat=1;seat<n;seat++){
                Room client;SaveData other;
                assert(client.receiveState(host.state(seat),w.frame*16));
                assert(client.claim(other)&&!client.claim(other)&&other.orbs[w.hero(seat)]==1);
            }
            assert(transitions==w.chapters()-1&&w.recovered==w.chapters());
            ++completed;assert(visited==(hunt==0?15:3));}
        std::cout<<"hunt="<<hunt<<" "<<n<<"p lead="<<start<<" phase="<<w.chapter<<" result="<<w.victory<<" s="<<int(w.seconds())<<" peak="<<peak<<" hp="<<int(w.hp)<<" breaks="<<w.breaks<<std::endl;
    }
    if(mode=="base"||mid||high||mode=="rosters"||retry)assert(completed);
}
