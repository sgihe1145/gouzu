#pragma once
#include "core.h"
#include <array>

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
struct Input{Vec direction;unsigned buttons=0;};
struct Fighter{
    Vec p,velocity;
    float hp=100,energy=90,evade=0,immune=0,hit=0,revive=0;
    float attack=0,cd=0,charge=0,swing=0,power=0;
    int combo=0;
    bool walking=false;
};
struct Bolt{Vec p,v;};
enum Move{Crown,Flame,Cross,Scale};
using Team=std::array<int,seats>; // zero denotes an empty seat, otherwise 1-based choice
using Orders=std::array<Input,seats>;
struct World{
    Team team{};
    Fighter player[seats];
    Vec target[seats],boss{320,182};
    std::vector<Bolt> shots;
    int size=0,turn=0,frame=0,victory=0,pads=0,occupied=0,breaks=0;
    float hp=0,maximum=0,warning=0,interval=0,weak=0,impact=0,burn=0,slow=0;
    float shield=0,hold=0,flash=0,white=0,angle=0;
    // A broken formation grants a single assist, independent of hero debuffs.
    int starter=-1,partner=-1,rays=2;
    float assist=0,linkFx=0;
    Move pattern=Crown;
    int phase()const{return hp>maximum*.68f?1:hp>maximum*.34f?2:3;}
    int hero(int i)const{return heroes[team[i]-1];}
    bool alive(int i)const{return team[i]&&player[i].hp>0;}
    int countAlive()const{int n=0;for(int i=0;i<seats;i++)n+=alive(i);return n;}
    float seconds()const{return frame/60.f;}
    Vec pad(int i)const{
        float a=angle+2*pi*i/std::max(1,pads);
        return {320+122*std::cos(a),182+77*std::sin(a)};
    }
    Vec ray(int i)const{return polar(angle+i*pi/rays)*360;}
    void begin(Team roster){
        *this=World{};
        team=roster;
        for(int id:team)size+=id!=0;
        maximum=hp=white=(2160+135*size)*size+220;
        interval=1.6f;
        int j=0;
        for(int i=0;i<seats;i++)if(team[i]){
            player[i].p={320+float(j++*65-(size-1)*32),263};
        }
    }
    void hurt(int i,float damage){
        auto& p=player[i];
        if(!alive(i)||p.immune>0)return;
        p.hp=std::max(0.f,p.hp-damage*(shield>0?.56f:1.f));
        p.hit=.36f;p.immune=.46f;
        if(p.hp==0)p.revive=p.evade=0;
    }
    void strike(int i,float damage){
        auto& p=player[i];
        float k=weak>0?1.65f:warning>0&&pattern==Crown?.22f:phase()==3?.74f:1.f;
        hp=std::max(0.f,hp-damage*k);flash=.09f;
        p.charge=std::min(100.f,p.charge+damage*.26f);
    }
    void burst(int n,float speed){
        for(int k=0;k<n&&shots.size()<44;k++){
            Vec d=polar(angle+2*pi*k/n);
            shots.push_back({boss+d*27,d*speed});
        }
    }
    void prepare(){
        const Move sequence[]={Crown,Flame,Cross,Scale,Cross,Flame,Scale};
        rays=phase()+1;pattern=sequence[turn%7];angle=std::fmod(turn*1.17f,pi);
        pads=std::max(2,std::min(3,size-1));
        hold=0;occupied=0;
        warning=(pattern==Crown?3.15f:pattern==Scale?2.45f:1.52f)-.13f*(phase()-1);
        for(int i=0;i<seats;i++)target[i]=player[i].p;
        if(pattern==Scale)boss={320+72*std::cos(angle*2),180+35*std::sin(angle*2)};
    }
    void resolve(){
        if(pattern==Crown||pattern==Scale){
            bool success=hold>=(pattern==Crown?.45f:.38f);
            if(success){
                ++breaks;weak=3.3f;assist=3.3f;starter=partner=-1;shots.clear();boss={320,182};
                for(int i=0;i<seats;i++)if(alive(i))player[i].hp=std::min(100.f,player[i].hp+(size==2?8:5));
            }else{
                for(int i=0;i<seats;i++)hurt(i,phase()==3?40:32);
                burst(13+size,105);
            }
        }else{
            for(int i=0;i<seats;i++)if(alive(i)){
                Vec p=player[i].p;
                if(pattern==Flame){
                    for(int k=0;k<seats;k++)if(team[k]&&distance(p,target[k])<=44)hurt(i,39);
                }else{
                    for(int k=0;k<rays;k++)if(segment(p,boss-ray(k),boss+ray(k))<16)hurt(i,34);
                }
            }
            burst(8+size+2*phase(),87+phase()*16);
        }
        impact=.38f;warning=0;turn++;
        interval=weak>0?3.4f:1.5f-phase()*.22f;
    }
    void act(int i,Input in,float dt){
        auto& p=player[i];
        for(auto t:{&p.immune,&p.hit,&p.attack,&p.cd,&p.swing,&p.power})*t=std::max(0.f,*t-dt);
        Vec d=in.direction.unit();int id=hero(i);
        if((in.buttons&roll)&&p.evade<=0&&p.energy>=30){
            p.energy-=30;p.evade=.18f;p.immune=.34f;
            p.velocity=(d.len()>.1f?d:(p.p-boss).unit())*448;
        }
        p.walking=d.len()>.05f;
        if(p.evade>0){p.p=p.p+p.velocity*dt;p.evade-=dt;}
        else{
            p.energy=std::min(90.f,p.energy+24*dt);
            p.p=p.p+d*(HEROES[id].speed*dt);
        }
        p.p.x=std::clamp(p.p.x,68.f,572.f);p.p.y=std::clamp(p.p.y,78.f,287.f);
        float dist=distance(p.p,boss);
        bool ranged=id==H_LPY||id==H_FZX||id==H_HZX;
        if((in.buttons&fire)&&p.attack<=0&&p.evade<=.07f){
            p.attack=HEROES[id].atkInterval;p.swing=.16f;
            if(dist<=(ranged?320:92)){
                ++p.combo;
                float damage=HEROES[id].atkInterval*(ranged?18:24);
                if((id==H_QYD||id==H_LPY)&&p.combo%3==0)damage*=1.55f;
                if(id==H_FZX&&p.combo%3==0&&weak<=0)weak=.22f;
                strike(i,damage);
            }
        }
        if((in.buttons&skill)&&p.cd<=0){
            p.power=.46f;p.cd=7;
            float damage=37;
            if(id==H_QYD){
                shots.erase(std::remove_if(shots.begin(),shots.end(),[&](Bolt s){return segment(s.p,p.p,boss)<35;}),shots.end());
            }else if(id==H_CSJ){
                p.p=boss+(p.p-boss).unit()*42;p.immune=.42f;damage=49;
            }else if(id==H_LJZ){slow=2.55f;damage=28;}
            else if(id==H_LPY){damage+=std::min(18.f,dist*.09f);}
            else if(id==H_WMQ){burn=4;damage=22;}
            else if(id==H_HZX){shield=2.4f;damage=25;}
            else if(id==H_FZX){weak=std::max(weak,1.6f);damage=18;}
            strike(i,damage);
        }
        if((in.buttons&chain)&&assist>0){
            if(starter<0){
                starter=i;assist=std::min(assist,1.6f);
            }else if(starter!=i&&alive(starter)){
                partner=i;linkFx=.64f;assist=0;shots.clear();
                hp=std::max(0.f,hp-70-size*12);
                flash=.14f;
                p.immune=player[starter].immune=.45f;
            }
        }
        if((in.buttons&ultimate)&&p.charge>=100){
            p.power=.75f;p.immune=.45f;
            if(id==H_LJZ)shots.clear();
            if(id==H_HZX)shield=4;
            strike(i,119);p.charge=0;
        }
    }
    void step(const Orders& in){
        if(victory)return;
        ++frame;
        constexpr float dt=1.f/60;
        for(auto t:{&weak,&impact,&burn,&slow,&shield,&flash,&assist,&linkFx})*t=std::max(0.f,*t-dt);
        if(assist>0&&starter>=0&&!alive(starter))starter=-1;
        if(burn>0)hp=std::max(0.f,hp-dt*7);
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
            occupied=0;
            if(pattern==Crown){
                for(int k=0;k<pads;k++)for(int i=0;i<seats;i++)
                    if(alive(i)&&distance(pad(k),player[i].p)<=30)occupied|=1<<k;
            }else if(pattern==Scale){
                for(int i=0;i<seats;i++)if(alive(i)){
                    Vec v=player[i].p-boss;
                    if(std::abs(v.x)>=26&&v.len()<100)occupied|=v.x<0?1:2;
                }
            }
            int need=pattern==Crown?(1<<pads)-1:3;
            if(occupied==need)hold+=dt;
            else if(hold<(pattern==Crown?.45f:.38f))hold=0;
            if((warning-=bossDt)<=0)resolve();
        }else if((interval-=bossDt)<=0)prepare();
        for(auto& s:shots){
            s.p=s.p+s.v*bossDt;
            for(int i=0;i<seats;i++)if(alive(i)&&distance(s.p,player[i].p)<12&&player[i].immune<=0){
                hurt(i,11+size+phase()*2);s.p.x=-100;break;
            }
        }
        shots.erase(std::remove_if(shots.begin(),shots.end(),[](Bolt s){return s.p.x<48||s.p.x>592||s.p.y<48||s.p.y>310;}),shots.end());
        if(!countAlive()||seconds()>=132)victory=2;
    }
};
}
