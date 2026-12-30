#pragma once
#include "arena.h"
#include "link.h"
#include <array>

namespace coop {
// No ABI-dependent structs, pointers or strings on the wire. Coordinates use
// quarter pixels, timers use milliseconds. Every image is independently usable.
struct Writer{
    Bytes b;
    void byte(unsigned n){b.push_back(n&255);}
    void half(unsigned n){byte(n>>8);byte(n);}
    void word(unsigned n){half(n>>16);half(n);}
    void pos(float x){half(unsigned(std::clamp(int(std::round(x*4))+32768,0,65535)));}
    void timer(float t){half(unsigned(std::clamp(int(std::round(t*1000)),0,65535)));}
};
struct Reader{
    const Bytes& b;
    size_t i=0;
    unsigned byte(unsigned max=255){
        if(i==b.size()||b[i]>max)throw std::invalid_argument("invalid packet");
        return b[i++];
    }
    unsigned half(){unsigned n=byte();return (n<<8)|byte();}
    unsigned word(){unsigned n=half();return (n<<16)|half();}
    float pos(){return (int(half())-32768)*.25f;}
    float timer(){return half()*.001f;}
};
inline Bytes snapshot(unsigned tick){
    Writer w;
    w.word(tick);w.byte(result());w.byte(g.waveStep);w.byte(unsigned(g.stageKills));
    w.pos(g.sharedHp);w.pos(g.sharedMaxHp);
    auto actor=[&](){
        w.pos(g.playerX);w.pos(g.playerY);w.pos(g.stamina);
        w.byte((g.playerFacing>0)|(g.playerMoving<<1)|(g.dodging<<2));
        w.timer(g.dodgeIFrames);w.timer(g.hurtInvuln);
        w.timer(cur_hero().cd[0]);w.timer(cur_hero().hitFlash);
    };
    actor();
    {AsPartner switchToGuest;actor();}
    w.byte(g.story.attacker+1);w.timer(g.story.attackT);w.pos(g.story.attackAngle*100);
    unsigned count=0;
    for(auto& e:g.enemies)if(e.alive)++count;
    if(count>32||g.projs.size()>255)throw std::length_error("factory limits exceeded");
    w.byte(count);
    for(auto& e:g.enemies)if(e.alive){
        w.byte(e.type);w.byte(e.variant);w.half(e.id);w.pos(e.x);w.pos(e.y);
        w.pos(e.hp);w.pos(e.maxHp);w.pos(e.radius);w.byte(e.facing>0);w.byte(e.state);
        w.timer(e.stateT);w.timer(e.spawnT);w.timer(e.flash);w.timer(e.animT);
    }
    w.byte(g.projs.size());
    for(auto& p:g.projs){
        w.byte(p.kind);w.byte(p.fromPlayer);w.pos(p.x);w.pos(p.y);w.pos(p.z);
        w.pos(p.vx);w.pos(p.vy);w.pos(p.radius);w.word(p.color);w.timer(p.age);
    }
    // Keep telegraphs and attack arcs. Local sparks, dust and text stay local.
    size_t at=w.b.size();w.byte(0);
    for(int pass=0;pass<2;++pass)for(auto& f:g.fxs){
        if(w.b[at]>=32)break;
        bool warning=f.kind==FXK_LINE_WARN||f.kind==FXK_CIRCLE_WARN;
        if(warning!=(pass==0))continue;
        if(f.dead||f.delay>0||f.kind==FXK_TEXT||f.kind==FXK_AFTERIMAGE)continue;
        ++w.b[at];
        w.byte(f.kind);w.byte(std::clamp(f.hero,0,int(HERO_COUNT)-1));
        w.pos(f.x);w.pos(f.y);w.pos(f.z);w.pos(f.x2);w.pos(f.y2);
        w.pos(f.radius);w.pos(f.radius2);w.pos(f.angle*100);w.pos(f.arc*100);
        w.pos(f.a);w.timer(f.t);w.timer(f.life);w.word(f.color);
    }
    return std::move(w.b);
}
inline bool display(const Bytes& b,unsigned& tick,int& outcome){
    Reader r{b};
    // Parse into temporary objects. An incomplete snapshot cannot half-update
    // a rendered frame, and a guest never runs update_game or writes a save.
    try{
        unsigned time=r.word(),end=r.byte(2),wave=r.byte(1),kills=r.byte(20);
        float hp=r.pos(),maxHp=r.pos();
        if(time<tick||maxHp<=0||hp<0||hp>maxHp)return false;
        struct Pose{Partner p;float cd,flash;};
        auto actor=[&](){
            Pose a;auto& p=a.p;
            p.x=r.pos();p.y=r.pos();p.stamina=r.pos();
            unsigned flags=r.byte(7);p.facing=flags&1?1:-1;
            p.moving=flags&2;p.dodging=flags&4;
            p.immune=r.timer();p.hurt=r.timer();p.anim=time/60.f;
            a.cd=r.timer();a.flash=r.timer();
            return a;
        };
        auto one=actor(),two=actor();
        int attacker=int(r.byte(HERO_COUNT))-1;
        float attack=r.timer(),angle=r.pos()*.01f;
        std::vector<Enemy> mobs(r.byte(32));
        for(auto& e:mobs){
            unsigned kind=r.byte();
            if(kind!=ET_MERC&&kind!=ET_SNIPER)return false;
            e.type=EnemyType(kind);e.variant=r.byte(2);e.id=r.half();
            e.x=r.pos();e.y=r.pos();e.hp=r.pos();e.maxHp=r.pos();e.radius=r.pos();
            if(e.maxHp<=0||e.radius<=0)return false;
            e.facing=r.byte(1)?1:-1;e.state=r.byte();e.stateT=r.timer();e.spawnT=r.timer();
            e.flash=r.timer();e.animT=r.timer();
        }
        std::vector<Projectile> shots(r.byte());
        for(auto& p:shots){
            p.kind=ProjKind(r.byte(PK_ENEMY_SPEAR));p.fromPlayer=r.byte(1);
            p.x=r.pos();p.y=r.pos();p.z=r.pos();p.vx=r.pos();p.vy=r.pos();
            p.radius=r.pos();p.color=int(r.word()&0xffffff);p.age=r.timer();
        }
        std::vector<Fx> fx(r.byte(32));
        for(auto& f:fx){
            f.kind=FxKind(r.byte(FXK_SIGIL));f.hero=r.byte(HERO_COUNT-1);
            if(f.kind==FXK_TEXT||f.kind==FXK_AFTERIMAGE)return false;
            f.x=r.pos();f.y=r.pos();f.z=r.pos();f.x2=r.pos();f.y2=r.pos();
            f.radius=r.pos();f.radius2=r.pos();f.angle=r.pos()*.01f;f.arc=r.pos()*.01f;
            f.a=r.pos();f.t=r.timer();f.life=std::max(.001f,r.timer());f.color=r.word()&0xffffff;
        }
        if(r.i!=b.size())return false;
        tick=time;outcome=end;g.waveStep=wave;g.stageKills=kills;
        g.sharedHp=hp;g.sharedMaxHp=maxHp;g.time=g.sceneT=time/60.f;
        g.enemies.swap(mobs);g.projs.swap(shots);g.fxs.swap(fx);
        g.story.attacker=attacker;g.story.attackT=attack;g.story.attackAngle=angle;
        g.playerX=one.p.x;g.playerY=one.p.y;g.stamina=one.p.stamina;
        g.playerFacing=one.p.facing;g.playerMoving=one.p.moving;g.dodging=one.p.dodging;
        g.dodgeIFrames=one.p.immune;g.hurtInvuln=one.p.hurt;g.playerAnimT=one.p.anim;
        ally=two.p;
        g.heroes[H_QYD].cd[0]=one.cd;g.heroes[H_QYD].hitFlash=one.flash;
        g.heroes[H_LPY].cd[0]=two.cd;g.heroes[H_LPY].hitFlash=two.flash;
        return true;
    }catch(const std::invalid_argument&){return false;}
}

constexpr unsigned chunk=1080,maxParts=8;
template<class Send> void split(const Bytes& b,unsigned seq,Send send){
    unsigned n=(b.size()+chunk-1)/chunk;
    if(!n||n>maxParts)throw std::length_error("snapshot too large");
    for(unsigned i=0;i<n;i++){
        Writer w;w.byte('S');w.word(seq);w.byte(i);w.byte(n);
        w.b.insert(w.b.end(),b.begin()+i*chunk,b.begin()+std::min(b.size(),size_t(i+1)*chunk));
        send(w.b);
    }
}
struct Assembly{
    struct Frame{unsigned seq=0,n=0;Bytes part[maxParts];};
    Frame buffer[4];
    unsigned last=0;
    bool receive(const Bytes& b,unsigned& tick,int& end){
        if(b.size()<8||b.size()>chunk+7||b[0]!='S')return false;
        Reader r{b,1};
        unsigned seq=r.word(),i=r.byte(),n=r.byte();
        if(i>=n||n>maxParts||seq<=last||(i+1<n&&b.size()!=7+chunk))return false;
        auto& f=buffer[seq%4];
        if(f.seq>seq)return false;
        if(seq!=f.seq){f=Frame{};f.seq=seq;f.n=n;}
        if(f.n!=n||!f.part[i].empty())return false;
        f.part[i].assign(b.begin()+7,b.end());
        Bytes merged;
        for(unsigned j=0;j<n;j++){
            if(f.part[j].empty())return false;
            merged.insert(merged.end(),f.part[j].begin(),f.part[j].end());
        }
        if(!display(merged,tick,end))return false;
        last=seq;
        return true;
    }
};
}
