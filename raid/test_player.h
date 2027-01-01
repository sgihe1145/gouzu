#pragma once
#include "world.h"

namespace raid {
static Input bot(const World& w,int i){
    Input in{};if(!w.team[i])return in;
    auto& p=w.player[i];
    Vec goal=w.boss+polar(2*pi*i/seats)*63;
    in.buttons=fire|ultimate;
    if(w.assist>0)in.buttons|=chain;
    if(p.cd<=0&&(w.weak>0||w.warning<=0))in.buttons|=skill;
    if(w.warning>0){
        if(w.pattern==Crown&&i<w.pads)goal=w.pad(i);
        if(w.pattern==Scale)goal=w.boss+Vec{i%2?60.f:-60.f,0};
        if((w.pattern==Flame||w.pattern==Cross)&&w.warning<.18f)in.buttons|=roll;
    }
    if(w.warning<=0){
        for(int j=0;j<seats;j++)if(!w.alive(j)){goal=w.player[j].p;break;}
        for(auto& shot:w.shots)if(distance(shot.p,p.p)<20&&p.immune<=0)in.buttons|=roll;
    }
    if(distance(goal,p.p)>7)in.direction=(goal-p.p).unit();
    return in;
}
}
