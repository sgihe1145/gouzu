#pragma once
#include "core.h"
#include <array>
#include "progression.h"

namespace raid {
constexpr int seats=5,choices=7;
constexpr int heroes[]={H_QYD,H_CSJ,H_LJZ,H_LPY,H_WMQ,H_HZX,H_FZX};
constexpr unsigned fire=1,roll=2,skill=4,ultimate=8,chain=16;
constexpr unsigned edgeMask=roll|skill|ultimate|chain;
constexpr float pi=3.14159265f;
struct Vec{
    float x=0,y=0;
    Vec operator+(Vec b)const{return {x+b.x,y+b.y};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y};}
    Vec operator*(float f)const{return {x*f,y*f};}
    float len()const{return std::hypot(x,y);}
    Vec unit()const{return *this*(1/std::max(1.f,len()));}
};
inline Vec polar(float a){return {std::cos(a),std::sin(a)};}
inline float distance(Vec x,Vec y){return (x-y).len();}
inline float segment(Vec p,Vec a,Vec b){
    Vec v=b-a,w=p-a;
    return distance(p,a+v*std::clamp((v.x*w.x+v.y*w.y)/std::max(1.f,v.x*v.x+v.y*v.y),0.f,1.f));
}
struct Input{Vec direction;unsigned buttons=0;Vec aim{};};
inline Vec arenaPoint(Vec p){return {p.x+280,206+(p.y-182)/.78f};}
constexpr float partyCamera=392;
struct Fighter{
    Contact touch;
    Vec p,velocity;
    int facing=1,haste=0;
    float chainCd=0,dashAge=1,recast=0,wind=0,blood=0;
    Vec dashStart{},castStart{};
    float hp=100,energy=90,evade=0,immune=0,hit=0,revive=0;
    float attack=0,cd=0,charge=0,swing=0,power=0;
    int combo=0,scars=0;
    float finisher=0,perfect=0,ultCd=0;
    bool contact=false;
    bool walking=false;
};
struct Bolt{Vec p,v;int kind=PK_ENEMY_ORB;float angle=0;};
enum Move{Gravity,Volley,Rush,Flame,Slash};
using Team=std::array<int,seats>; // zero denotes an empty seat, otherwise 1-based choice
using Orders=std::array<Input,seats>;
struct World{
    bool enhanced=false;
    AttackScore score;
    float punish=0,dropLife=0;
    uint64_t hostSeed=0;
    static constexpr int cutLength=102;
    int cut=0,recovered=0,second=-1;
    Vec extra{},drop{};
    bool split()const{return second>=0&&echo>0&&echo<6;}
    bool crossed()const{return tier>=2&&!split();}
    int collector()const{
        if(dropLife<=0||dropLife>12.6f)return -1;
        int best=-1;
        for(int i=0;i<seats;i++)if(alive(i)&&player[i].hp<99.95f&&
                distance(arenaPoint(player[i].p),drop)<21&&
                (best<0||player[i].hp<player[best].hp))best=i;
        return best;
    }
    bool canAnswer(int i)const{
        return !cut&&i>=0&&i<seats&&starter>=0&&starter<seats&&starter!=i&&
               assist>0&&alive(starter)&&alive(i)&&player[i].chainCd<=0&&linkFx<=0;
    }
    int chapter=0,action=-1;
    int hunt=Throne,tier=0;
    Build builds[seats];
    int caller=-1,echo=0,feeders=0,mirrorHero=-1,mirrorCount=0;
    bool exposed=false;
    float counter=0,opening=0;
    Vec lock{},follow{};
    int phaseId()const{
        if(hunt==Mirror)return chapter==1?BOSS_ZHANG_CAVE:BOSS_ZHANG_GLACIER;
        if(hunt==Thunder)return chapter==1?BOSS_LINLI_1:BOSS_LINLI_2;
        return BOSS_REN_1+chapter-1;
    }
    int chapters()const{return hunt==Throne?4:2;}
    int scene()const{return hunt==Throne?SC_THRONE:hunt==Mirror&&chapter==1?SC_MANOR_CAVE:SC_GLACIER_GATE;}
    int stage()const{return hunt==Throne?(chapter<=2?4:5):hunt==Mirror&&chapter==1?MANOR+2:SNOWLINE;}
    bool detailed=false,expanded=false;
    std::vector<FloatText> numbers;
    int redTarget=-1,guardStep=0;
    float redTime=0,overclock=0,spawn=0,guardPulse=0,actTime=0;
    bool executing=false;
    bool guard=false;
    float sun=0;
    std::vector<Zone> fields;
    std::vector<Fx> art;
    Team team{};
    Fighter player[seats];
    Vec target[seats],boss{320,182};
    std::vector<Bolt> shots;
    int size=0,turn=0,frame=0,victory=0,breaks=0;
    float hp=0,maximum=0,warning=0,interval=0,weak=0,impact=0,burn=0,slow=0;
    float shield=0,poise=0,mark=0,wind=0,flash=0,white=0,angle=0;
    // Normal attacks build stagger. Nobody has to occupy a particular spot.
    int starter=-1,partner=-1,rays=2;
    float assist=0,linkFx=0;
    Move pattern=Gravity;
    int phase()const{return chapter?chapter:hp>maximum*.68f?1:hp>maximum*.34f?2:3;}
    int hero(int i)const{return heroes[team[i]-1];}
    bool alive(int i)const{return team[i]&&player[i].hp>0;}
    int countAlive()const{int n=0;for(int i=0;i<seats;i++)n+=alive(i);return n;}
    float seconds()const{return frame/60.f;}
    Vec from,to;
    int focus=0;
    float staggerLimit()const{return 275.f*size;}
    Vec ray(int i)const{return polar(angle+(i-(rays-1)*.5f)*.29f);}
    void stagger(float amount){
        if(weak>0||linkFx>0)return;
        poise+=amount/staggerLimit();
        if(poise<1)return;
        poise=0;++breaks;weak=assist=3.3f;starter=partner=-1;
        warning=impact=0;interval=3.45f;shots.clear();++turn;
    }
    void begin(Team roster){
        *this=World{};
        team=roster;
        for(int id:team)size+=id!=0;
        maximum=hp=white=(2390+126*size)*size+220;
        interval=1.6f;
        int j=0;
        for(int i=0;i<seats;i++)if(team[i]){
            player[i].p={320+float(j++*65-(size-1)*32),263};
        }
    }
    void hurt(int i,float damage){
        auto& p=player[i];
        if(!alive(i))return;
        if(p.immune>0){
            if(p.evade>.035f&&p.perfect<=0){
                p.perfect=.44f;p.charge=std::min(100.f,p.charge+14);
                p.energy=std::min(90.f,p.energy+15);
            }
            return;
        }
        p.hp=std::max(0.f,p.hp-damage*(shield>0?.56f:1.f));
        p.hit=.36f;p.immune=.46f;
        if(p.hp==0)p.revive=p.evade=0;
    }
    void strike(int i,float damage){
        auto& p=player[i];
        float k=weak>0?1.38f:1.f;
        if(mark>0&&hero(i)!=H_FZX)k*=1.18f;
        stagger(damage);
        hp=std::max(0.f,hp-damage*k);flash=.09f;
        p.charge=std::min(100.f,p.charge+damage*.26f);
    }
    void prepare(){
        static constexpr Move seq[][6]={
            {Volley,Slash,Gravity,Slash,Volley,Rush},
            {Rush,Flame,Volley,Slash,Gravity,Flame},
            {Slash,Rush,Volley,Gravity,Flame,Rush}};
        pattern=seq[phase()-1][turn%6];rays=phase()==3?5:3;
        focus=(focus+1)%seats;
        for(int j=0;j<seats&&!alive(focus);j++)focus=(focus+1)%seats;
        if(pattern==Slash){
            for(int i=0;i<seats;i++)if(alive(i)&&distance(player[i].p,boss)<distance(player[focus].p,boss))focus=i;
        }
        for(int i=0;i<seats;i++)target[i]=player[i].p;
        from=boss;Vec aim=target[focus]-boss;
        angle=std::atan2(aim.y,aim.x);if(angle<0)angle+=2*pi;
        to=from+polar(angle)*std::min(235.f,aim.len()+54);
        to.x=std::clamp(to.x,92.f,548.f);to.y=std::clamp(to.y,127.f,269.f);
        warning=(pattern==Rush?.91f:pattern==Slash?.64f:pattern==Flame?1.05f:.79f)-.045f*(phase()-1);
    }
    bool threatened(Vec p)const{
        Vec d=p-from;
        switch(pattern){
            case Rush:return segment(p,from,to)<21;
            case Slash:return d.len()<=96&&(d.len()<15||d.x*std::cos(angle)+d.y*std::sin(angle)>=.16f*d.len());
            case Gravity:return distance(p,target[focus])<=61;
            case Flame:
                for(int i=0;i<seats;i++)if(alive(i)&&distance(p,target[i])<=33)return true;
                return false;
            default:return false;
        }
    }
    void resolve(){
        if(pattern==Volley){
            for(int k=0;k<rays&&shots.size()<44;k++){
                Vec d=ray(k);shots.push_back({boss+d*12,d*(126.f+phase()*13)});
            }
        }else{
            for(int i=0;i<seats;i++)if(alive(i)&&threatened(player[i].p))
                hurt(i,pattern==Gravity?18:pattern==Rush?27:23);
            if(pattern==Rush)boss=to;
        }
        impact=.38f;warning=0;++turn;
        interval=1.27f-phase()*.16f;
    }
    void act(int i,Input in,float dt){
        auto& p=player[i];
        for(auto t:{&p.immune,&p.hit,&p.attack,&p.cd,&p.swing,&p.power,&p.finisher,&p.perfect})*t=std::max(0.f,*t-dt);
        Vec d=in.direction.unit();int id=hero(i);
        if((in.buttons&roll)&&p.evade<=0&&p.energy>=30){
            p.energy-=30;p.evade=.18f;p.immune=.34f;
            p.velocity=(d.len()>.1f?d:(p.p-boss).unit())*448;
        }
        p.walking=d.len()>.05f;
        if(p.evade>0){p.p=p.p+p.velocity*dt;p.evade-=dt;}
        else{
            p.energy=std::min(90.f,p.energy+24*dt);
            p.p=p.p+d*(HEROES[id].speed*dt*(id==H_CSJ?1+.05f*std::min(p.combo,3):1.f));
        }
        p.p.x=std::clamp(p.p.x,68.f,572.f);p.p.y=std::clamp(p.p.y,78.f,287.f);
        float dist=distance(p.p,boss);
        bool ranged=id==H_LPY||id==H_FZX||id==H_HZX;
        if((in.buttons&fire)&&p.attack<=0&&p.evade<=.07f){
            p.attack=HEROES[id].atkInterval;p.swing=.21f;
            p.contact=dist<=(ranged?HEROES[id].atkRange:92);
            if(p.contact){
                ++p.combo;
                float damage=HEROES[id].atkInterval*(ranged?18:24);
                if((id==H_QYD||id==H_LPY)&&p.combo%3==0)damage*=1.55f;
                if(id==H_FZX&&p.combo%3==0)mark=1.25f;
                if(id==H_LJZ&&slow>0)p.scars=std::min(3,p.scars+1);
                strike(i,damage);
            }
        }
        if((in.buttons&skill)&&p.cd<=0){
            p.power=.46f;p.cd=7;
            float damage=37;
            if(id==H_QYD){
                auto old=shots.size();
                shots.erase(std::remove_if(shots.begin(),shots.end(),[&](Bolt s){return segment(s.p,p.p,boss)<35;}),shots.end());
                if(old!=shots.size())p.combo+=2-p.combo%3;
            }else if(id==H_CSJ){
                p.p=boss+(p.p-boss).unit()*42;p.immune=.42f;damage=mark>0?62:49;
            }else if(id==H_LJZ){slow=2.55f;damage=28;}
            else if(id==H_LPY){damage+=std::min(18.f,dist*.09f);}
            else if(id==H_WMQ){burn=4;damage=wind>0?48:22;}
            else if(id==H_HZX){shield=2.4f;wind=3.2f;damage=burn>0?51:25;}
            else if(id==H_FZX){mark=5;damage=18;stagger(38);}
            strike(i,damage);
        }
        if((in.buttons&chain)&&assist>0){
            if(starter<0){
                starter=i;assist=std::min(assist,1.6f);
            }else if(starter!=i&&alive(starter)){
                partner=i;linkFx=.64f;assist=0;shots.clear();
                hp=std::max(0.f,hp-70-size*12);
                flash=.14f;
                for(int j=0;j<seats;j++)if(alive(j))player[j].hp=std::min(100.f,player[j].hp+6);
                p.immune=player[starter].immune=.45f;
            }
        }
        if((in.buttons&ultimate)&&p.charge>=100){
            p.finisher=1.f;p.immune=.55f;
            float damage=116;
            switch(id){
                case H_QYD:case H_CSJ:{
                    auto d=(boss-p.p).unit();p.p=boss+d*37;
                    p.p.x=std::clamp(p.p.x,68.f,572.f);p.p.y=std::clamp(p.p.y,78.f,287.f);
                    damage=id==H_CSJ?137:128;break;}
                case H_LJZ:shots.clear();slow=std::max(slow,1.6f);break;
                case H_LPY:damage=138;break;
                case H_WMQ:damage=wind>0?159:117;burn=5;break;
                case H_HZX:shield=4;wind=5;damage=burn>0?145:104;break;
                case H_FZX:mark=6;damage=88;stagger(85);break;
            }
            strike(i,damage);p.charge=0;
        }
    }
    void step(const Orders& in){
        if(victory)return;
        ++frame;
        constexpr float dt=1.f/60;
        for(auto t:{&weak,&impact,&burn,&slow,&shield,&wind,&mark,&flash,&assist,&linkFx})*t=std::max(0.f,*t-dt);
        if(assist>0&&starter>=0&&!alive(starter))starter=-1;
        if(burn>0||wind>0)hp=std::max(0.f,hp-dt*(burn>0&&wind>0?21:burn>0?7:5));
        for(int i=0;i<seats;i++)if(player[i].scars&&slow<=0){
            if(alive(i))strike(i,player[i].scars*11);
            player[i].scars=0;
        }
        white=std::max(hp,white-maximum*dt*.07f);
        for(int i=0;i<seats;i++)if(alive(i))act(i,in[i],dt);
        if(hp<=0){victory=1;return;}
        for(int i=0;i<seats;i++)if(team[i]&&!alive(i)){
            auto& p=player[i];bool aid=false;
            for(int j=0;j<seats;j++)if(alive(j)&&distance(p.p,player[j].p)<39)aid=true;
            p.revive=std::clamp(p.revive+(aid?dt:-dt*2),0.f,1.5f);
            if(p.revive>=1.5f){p.hp=58-6*size;p.immune=2.0f-.12f*size;p.revive=0;}
        }
        float bossDt=dt*(slow>0?.42f:1.f);
        if(warning>0){
            if(pattern==Gravity)for(int i=0;i<seats;i++)if(alive(i)&&player[i].evade<=0){
                auto d=target[focus]-player[i].p;
                if(d.len()<82)player[i].p=player[i].p+d.unit()*(bossDt*34);
            }
            if((warning-=bossDt)<=0)resolve();
        }else if((interval-=bossDt)<=0)prepare();
        else if(weak<=0&&impact<=0){
            float nearest=10000;Vec v;
            for(int i=0;i<seats;i++)if(alive(i)){
                auto d=player[i].p-boss;
                if(d.len()<nearest){nearest=d.len();v=d;}
            }
            if(nearest>49)boss=boss+v.unit()*(bossDt*(43+phase()*9));
        }
        boss.y=std::max(127.f,boss.y);
        for(auto& s:shots){
            s.p=s.p+s.v*bossDt;
            for(int i=0;i<seats;i++)if(alive(i)&&distance(s.p,player[i].p)<12){
                hurt(i,11+size+phase()*2);s.p.x=-100;break;
            }
        }
        shots.erase(std::remove_if(shots.begin(),shots.end(),[](Bolt s){return s.p.x<48||s.p.x>592||s.p.y<48||s.p.y>310;}),shots.end());
        if(!countAlive()||seconds()>=600)victory=2;
    }
};
}
