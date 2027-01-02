#pragma once
// Visual prediction only. No client advances the boss, grants invulnerability,
// changes an item or applies damage. Drop acknowledged motion on each snapshot.
struct Prediction {
    struct Sample {Time at;Vec delta;};
    std::deque<Sample> samples;
    Vec offset{},dash{};
    Time last=0,rollEnd=0,swingEnd=0,nextAttack=0;
    void reset(){*this=Prediction{};}
    void acknowledge(Time sent){
        while(!samples.empty()&&samples.front().at<=sent)samples.pop_front();
        offset={};
        for(auto& s:samples)offset=offset+s.delta;
    }
    void advance(const World& w,int slot,Time now,Input input){
        auto& p=w.player[slot];
        if(!w.alive(slot)||w.victory){reset();return;}
        float dt=last?std::clamp<Time>(now-last,0,45)*.001f:0;
        last=now;
        Vec d=input.direction.unit();
        if((input.buttons&roll)&&p.energy>=30&&p.evade<=0&&now>=rollEnd){
            if(d.len()<.15f)d={p.p.x<w.boss.x?-1.f:1.f,0};
            float k=1.f/std::max(.01f,d.len());
            dash={600*d.x*k,600*.72f*.78f*d.y*k};rollEnd=now+200;
        }
        if((input.buttons&fire)&&now>=nextAttack){
            swingEnd=now+210;nextAttack=now+Time(HEROES[w.hero(slot)].atkInterval*1000);
        }
        Vec velocity=now<rollEnd?dash:Vec{d.x,d.y*.76f*.78f}*HEROES[w.hero(slot)].speed;
        Vec delta=velocity*dt;
        samples.push_back({now,delta});offset=offset+delta;
        while(!samples.empty()&&(now-samples.front().at>200||samples.size()>48)){
            offset=offset-samples.front().delta;samples.pop_front();
        }
    }
    Vec position(Vec base)const{
        Vec p=base+offset;
        return {std::clamp(p.x,74.f,566.f),std::clamp(p.y,77.48f,286.52f)};
    }
};
