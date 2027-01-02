#pragma once
// World units. Preview, collision and replay all use this construction.
struct AttackScore {
    enum Shape { Rest, Breath, Sweep, Return, Mirror, Thunder, Chase, Cleave, Lunge, Seal };
    int shape=0,beat=0,side=1;
    float angle=0,left=0,wind=0;
    bool arc()const{return shape==Cleave;}
    bool rush()const{return shape==Lunge;}
    float reach()const{return rush()?122.f:82.f;}
    int beats()const{
        switch(shape){
        case Sweep:return 5;
        case Return:return 7;
        case Mirror:case Chase:case Cleave:case Thunder:return 2;
        default:return 1;
        }
    }
    float delay()const{
        if(!beat)return rush()?.8f:arc()?.67f:shape==Chase?.74f:.63f;
        return arc()?.52f:shape==Chase?.65f:shape==Mirror?.43f:shape==Thunder?.46f:.135f;
    }
    unsigned color()const{
        if(shape==Chase||shape==Thunder)return 0x69dcff;
        if(shape==Mirror)return 0xa2ffda;
        return arc()||rush()?0xff7959:0xffc061;
    }
    template<class F>void paths(int n,F visit)const{
        auto ray=[&](float across,float delta){
            float dx=std::cos(angle),dy=std::sin(angle);
            visit(-dy*across,dx*across,angle+delta);
        };
        switch(shape){
        case Sweep:ray(0,side*(n-2)*.29f);break;
        case Return:ray(0,side*(1.5f-std::abs(n-3))*.36f);break;
        case Breath:for(int i=-2;i<=2;i++)ray(0,i*.31f);break;
        case Mirror:
            for(int s:{-1,1})ray(s*51,-s*(n?.69f:.31f));
            break;
        case Chase:for(int i=-1;i<=1;i++)ray(0,i*.38f);break;
        case Thunder:
            // Parallel rails leave an actual corridor at point blank too.
            for(int i=-2;i<=2;i++)if(i!=(n?side:0))ray(i*39,0);
            break;
        case Seal:
            for(int i:{-3,-2,-1,1,2,3})ray(0,i*.43f);
            break;
        default:ray(0,0);
        }
    }
};
