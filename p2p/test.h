#pragma once
#include <thread>
#include <iostream>
#include <fstream>
#include <chrono>

namespace coop {
inline void require(bool ok,const char* name){
    if(!ok)throw std::runtime_error(name);
}
inline void checks(){
    start();
    float startHp=g.sharedHp;
    Projectile p{};p.fromPlayer=false;p.kind=PK_ENEMY_BULLET;
    p.x=ally.x;p.y=ally.y;p.ttl=1;p.dmg=8;
    add_projectile(p);step(0,0);
    require(g.sharedHp<startHp&&ally.hurt>0&&g.hurtInvuln<=0,"guest hit isolation");
    start();
    step(0,Dodge);p.x=ally.x;p.y=ally.y;
    add_projectile(p);step(0,0);
    require(ally.immune>0&&g.sharedHp==startHp&&g.stamina==MAX_STAMINA,"guest dodge");
    start();
    for(int i=0;i<80;++i)step(Attack,Attack);
    auto b=snapshot(80);
    unsigned tick=0;int end=0;
    require(display(b,tick,end)&&tick==80,"decode");
    for(size_t n=0;n<b.size();++n)require(!display(Bytes(b.begin(),b.begin()+n),tick,end),"truncated image");
    while(g.projs.size()<100)g.projs.push_back(p);
    std::vector<Bytes> parts;
    split(snapshot(81),4,[&](const Bytes& d){parts.push_back(d);});
    Assembly a;
    require(parts.size()>1,"split");
    for(size_t j=parts.size()-1;j>0;--j)require(!a.receive(parts[j],tick,end),"partial image");
    require(a.receive(parts[0],tick,end)&&tick==81,"reassembly");
    require(!a.receive(parts[0],tick,end),"duplicate");
    Commands cmd;
    Writer i;i.byte('I');i.word(5);i.word(1);i.byte(Attack);i.byte(0);i.byte(Dodge);i.byte(0);
    require(!cmd.receive(i.b,10)&&cmd.receive(i.b,2)&&cmd.edges==Dodge,"age and redundancy");
    cmd.edges=0;
    require(!cmd.receive(i.b,2)&&!cmd.edges,"replay");
    i.b[4]=6;i.b[11]=0;i.b[12]=Dodge;
    require(cmd.receive(i.b,2)&&!cmd.edges,"repeated edge");
    start();
    for(int f=0;f<3600&&!result();++f){
        auto steer=[](float x,float y){
            auto target=nearest_enemy(x,y,600);
            if(!target)return 0u;
            float dx=target->x-x,dy=target->y-y;
            return (dx>25?Right:dx<-25?Left:0u)|(dy>18?Down:dy<-18?Up:0u);
        };
        auto buttons=Attack|(f%60==0?Skill:0u);
        step(steer(g.playerX,g.playerY)|buttons,buttons);
    }
    require(result()==1&&g.waveStep==1&&g.stageKills==14,"two waves");
    std::cout<<"PASS two waves, 14 kills, guest damage, dodge, snapshot bounds, reorder, replay, stale input\n";
}
inline int64_t nowMs(){
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
inline void autoPair(Link& link,bool host){
    int64_t deadline=nowMs()+15000;
    std::string local,remote;bool mapped=false;
    while((local=link.invitation(mapped)).empty()){
        require(nowMs()<deadline,"candidate gathering timed out");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    require(!link.accept(local)&&!link.accept("bad"),"reject invalid invitation");
    std::cout<<local<<std::endl;
    require(bool(std::getline(std::cin,remote))&&link.accept(remote),"accept invitation");
    start();
    Session session(link,host);session.stopAt=240;
    float x1=g.playerX,x2=ally.x,hp=g.sharedHp;
    unsigned seen=0;
    bool dodged=false,skill=false,saved=false;
    int64_t connected=-1,atEnd=-1;
    deadline=nowMs()+20000;
    while(nowMs()<deadline){
        auto now=nowMs();
        if(connected<0&&session.active)connected=now;
        auto age=connected<0?0:now-connected;
        bool cut=!host&&age>=1800&&age<2600;
        unsigned press=0;
        if(age>450&&!(seen&1)){press=Dodge;seen|=1;}
        if(age>1150&&!(seen&2)){press=Skill;seen|=2;}
        if(age>2100&&!(seen&4)){press=Dodge;seen|=4;}
        unsigned move=age<380?(host?Right:Left):age>2750&&age<3450?Right:0u;
        session.poll(now,move|Attack,press,cut);
        dodged|=g.stamina<85&&ally.stamina<85;
        skill|=g.heroes[H_QYD].cd[0]>0&&g.heroes[H_LPY].cd[0]>0;
        if(age>=3700&&!saved&&std::getenv("LAB_SHOT")){
            render_game_to_png(std::getenv("LAB_SHOT"));saved=true;
        }
        if(session.frame==240&&atEnd<0)atEnd=now;
        if(atEnd>=0&&now-atEnd>=350){
            auto state=snapshot(session.frame);
            unsigned char hash[crypto_generichash_BYTES];
            crypto_generichash(hash,sizeof hash,state.data(),state.size(),nullptr,0);
            char digest[sizeof hash*2+1];
            sodium_bin2hex(digest,sizeof digest,hash,sizeof hash);
            std::cout<<"state="<<digest<<" ";
            std::cout<<"role="<<(host?"host":"guest")<<" srflx="<<mapped<<" tick="<<session.frame
                <<" rx="<<session.received<<" pauses="<<session.pauses<<" resumes="<<session.resumes
                <<" both_dodged="<<dodged<<" both_cast="<<skill<<" kills="<<g.stageKills
                <<" hp="<<g.sharedHp<<" x1="<<g.playerX<<" x2="<<ally.x<<std::endl;
            require(session.frame>140&&session.received>25&&session.pauses&&session.resumes&&
                    dodged&&skill&&g.playerX!=x1&&ally.x!=x2&&(g.stageKills||g.sharedHp<hp),"pair assertions");
            return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
    }
    throw std::runtime_error("no direct connection");
}
}
