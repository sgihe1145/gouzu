#include "net.h"
#include <iostream>
#include <thread>
#include <cassert>
using namespace raid;
static void balance(){
    for(int n=2;n<=5;n++)for(int mode=0;mode<3;mode++){
        int wins=0,frames=0,clears=0;
        for(int trial=0;trial<14;trial++){
            Team lineup{};for(int i=0;i<n;i++)lineup[i]=(i+trial)%7+1;
            World w;w.begin(lineup);
            while(!w.victory){
                Orders moves{};
                for(int i=0;i<n;i++){
                    auto& p=w.player[i];auto& m=moves[i];
                    Vec goal=w.boss+polar(2*pi*i/n)*63;
                    m.buttons=fire|ultimate;
                    if(mode==2&&w.assist>0)m.buttons|=chain;
                    if(p.cd<=0&&(w.weak>0||w.warning<=0))m.buttons|=skill;
                    if(mode&&w.warning>0){
                        if(w.threatened(p.p)&&w.warning<.18f&&p.immune<=0){
                            if(mode==2||(trial+i+w.turn)%3)m.buttons|=roll;
                        }
                    }
                    if(mode)for(int j=0;j<n;j++)if(!w.alive(j)&&w.warning<=0){goal=w.player[j].p;break;}
                    if(mode==2)for(auto& s:w.shots)if(distance(s.p,p.p)<20&&p.immune<=0&&w.warning<=0)m.buttons|=roll;
                    if(distance(goal,p.p)>7)m.direction=(goal-p.p).unit();
                }
                w.step(moves);
            }
            frames+=w.frame;wins+=w.victory==1;clears+=w.breaks;
        }
        std::cout<<"team="<<n<<" strategy="<<mode<<" wins="<<wins<<"/14 avgSeconds="<<frames/840<<" avgBreaks="<<clears/14<<std::endl;
    }
}
static void mechanics(){
    World w;w.begin({1,2,3,4,5});w.prepare();
    for(int j=0;j<60;j++)w.step({});
    assert(w.breaks==0&&w.weak==0);
    for(int i=0;i<5;i++)assert(w.player[i].hp==100);
    w.pattern=Rush;w.from={90,182};w.to={530,182};w.warning=.01;
    w.player[0].p={120,182};w.player[1].p={370,182};
    Orders dodge{};dodge[0].buttons=roll;w.step(dodge);
    assert(w.player[0].perfect>0&&w.player[0].hp==100&&w.player[1].hp<100);
    w.strike(0,w.staggerLimit());
    assert(w.weak>0&&w.breaks==1);
    Orders combo{};combo[0].buttons=chain;
    w.step(combo);w.step(combo);
    assert(w.starter==0&&w.partner==-1&&w.linkFx==0);
    combo[1].buttons=chain;w.step(combo);
    assert(w.linkFx>0&&w.partner==1&&w.assist==0);
    float after=w.hp;w.step(combo);assert(w.hp==after);
    w.player[0].hp=0;w.player[1].p=w.player[0].p;
    for(int i=0;i<95;i++)w.step({});
    assert(w.player[0].hp>0);
    for(int k=0;k<300;k++){Orders m{};m[0].buttons=roll;w.step(m);}
    assert(w.player[0].energy<30);
    Room h,c;
    h.host=true;h.team={1,2,3,4,5};h.world.begin(h.team);h.fight=true;h.serial=7;
    h.world.shots.resize(44);
    Bytes b=h.state(4);
    assert(b.size()<1160);
    for(size_t n=0;n<b.size();n++)assert(!c.receiveState(Bytes(b.begin(),b.begin()+n),50));
    assert(c.receiveState(b,50)&&!c.receiveState(b,51)&&c.world.shots.size()==44);
    World example;example.begin({1,2,3,4,5});example.turn=2;example.prepare();
    assert(example.pattern==Gravity);
    example.hp=30;assert(example.rays==3);
    example.stagger(example.staggerLimit());
    assert(example.breaks==1&&example.assist>0);
    combo[1].buttons=0;example.step(combo);
    for(int tick=0;tick<105;tick++)example.step({});
    combo[1].buttons=chain;example.step(combo);
    assert(example.linkFx==0&&example.partner==-1);
    Room timeout;timeout.host=true;timeout.team={1,2,3};
    timeout.peers[1].last=timeout.peers[2].last=500;
    assert(timeout.launch(500));timeout.poll(1600,{});
    assert(timeout.paused);timeout.peers[1].last=13600;
    timeout.poll(13600,{});assert(!timeout.fight&&timeout.team[1]&&!timeout.team[2]);
    c.serial=9;c.pending=roll;
    c.controls({});++c.serial;
    auto msg=c.controls({});
    assert(h.receiveInput(4,msg,100)&&h.peers[4].input.buttons==roll);
    assert(!h.receiveInput(4,msg,101));
    std::cout<<"PASS no pads, rush, perfect dodge, stagger, two-player chain, revive, stamina, malformed/replayed packets, lost dodge, max snapshot "<<b.size()<<" bytes"<<std::endl;
}
static void network(char** ports=nullptr){
    Room h,guest[4];Route route;
    if(ports){
        h.host=true;h.team[0]=1;route.stun="127.0.0.1";
        for(int i=1;i<seats;i++){
            route.stunPort=std::stoi(ports[i-1]);
            h.peers[i].link=route.make(true);guest[i-1].create(false,route);
        }
    }else{
        h.create(true,route);for(auto& c:guest)c.create(false,route);
    }
    bool mapped=false;
    auto start=nowMs();
    for(int i=1;i<=4;i++){
        Room& c=guest[i-1];std::string a,b;
        do{
            a=h.peers[i].link->invitation(mapped);
            b=c.peers[0].link->invitation(mapped);
            std::this_thread::sleep_for(std::chrono::milliseconds(3));
        }while((a.empty()||b.empty())&&nowMs()-start<9000);
        if(ports){
            std::cout<<a<<std::endl<<b<<std::endl;
            std::getline(std::cin,a);std::getline(std::cin,b);
        }
        assert(!c.pair(0,b)&&h.pair(i,b)&&c.pair(0,a));
        if(i<4)assert(!h.pair(i+1,b));
    }
    auto cycle=[&](int skip=-1){
        auto t=nowMs();
        for(int i=0;i<4;i++)if(skip!=i)guest[i].poll(t,{polar(float(i)),fire|skill});
        h.poll(t,{{1,0},fire|skill});
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    };
    while(nowMs()-start<12000&&guest[3].count()!=5)cycle();
    assert(h.count()==5&&guest[3].count()==5);
    for(auto& c:guest){c.want=7;++c.revision;}
    for(int i=0;i<50;i++)cycle();
    assert(std::count(h.team.begin(),h.team.end(),7)==1);
    assert(h.launch(nowMs()));
    for(int i=0;i<240;i++)cycle();
    for(int i=0;i<5;i++)assert(h.world.player[i].cd>0);
    for(int i=0;i<190;i++)cycle(2);
    assert(h.paused&&h.missing==3);
    int hold=h.world.frame;
    for(int i=0;i<20;i++)cycle(2);
    assert(h.world.frame==hold);
    for(int i=0;i<120;i++)cycle();
    assert(!h.paused&&h.world.frame>hold);
    for(int i=0;i<4;i++){
        auto& c=guest[i];assert(c.local==i+1&&c.team==h.team&&c.fight&&!c.paused);
        assert(h.world.frame-c.world.frame<=10);
    }
    h.back();
    for(int i=0;i<75;i++)cycle();
    for(auto& c:guest)assert(!c.fight&&c.team==h.team);
    assert(h.launch(nowMs()));
    for(int i=0;i<75;i++)cycle();
    for(auto& c:guest)assert(c.fight&&c.world.frame<hold&&c.world.frame>0&&c.peers[0].rtt>0);
    std::cout<<"PASS 5 ICE endpoints, 4 encrypted links, unique selection, all skills, dropped 3P, pause and resume, lobby and rematch, frame="<<h.world.frame<<std::endl;
}
int main(int argc,char** argv){
    if(argc==5){juice_set_log_level(JUICE_LOG_LEVEL_NONE);network(argv+1);return 0;}
    mechanics();network();balance();
}
