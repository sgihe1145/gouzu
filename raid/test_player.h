#pragma once
#include "world.h"

namespace raid {
static Input bot(const World& w,int i){
    Input in{};if(!w.team[i])return in;
    auto& p=w.player[i];
    Vec goal=w.boss+polar(2*pi*i/seats)*63;
    in.buttons=fire|ultimate;
    if(w.assist>0)in.buttons|=chain;
    if(w.redTarget==i&&w.redTime<.55f)in.buttons|=roll;
    if(p.cd<=0&&(w.weak>0||w.warning<=0))in.buttons|=skill;
    if(w.warning>0){
        if(w.threatened(p.p)&&w.warning<.18f)in.buttons|=roll;
    }
    if(w.warning<=0){
        for(int j=0;j<seats;j++)if(w.team[j]&&!w.alive(j)){goal=w.player[j].p;break;}
        for(auto& shot:w.shots)if(distance(shot.p,p.p)<20&&p.immune<=0)in.buttons|=roll;
    }
    if(w.echo>0&&w.echo<6&&w.counter<.16f&&w.counter>.09f)in.buttons|=roll;
    if(w.chapter){
        if(w.sun>0&&w.focus==i)goal={109,182};
        if(w.action==6&&w.warning>0&&w.warning<.22f)in.buttons|=roll;
        if(w.action==3&&w.warning>0&&w.warning<.22f)in.buttons|=roll;
        if(w.frame<50)in.buttons=0;
    }
    if(distance(goal,p.p)>7)in.direction=(goal-p.p).unit();
    return in;
}
}
