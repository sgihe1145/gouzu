#pragma once
// Included in namespace raid. Only the host owns a live campaign simulation.
// Clients receive a bounded view, never Game internals or save data.
struct StorySession;
using StoryPtr=std::shared_ptr<StorySession>;
inline void (*storyStep)(StoryPtr&,World&,const Orders&)=nullptr;
constexpr unsigned growthProtocol=1u<<27;
constexpr unsigned detailProtocol=1u<<28;
constexpr unsigned storyProtocol=1u<<30;
inline Vec screenPoint(float x,float y){return {x-280,182+(y-206)*.78f};}
inline void packStory(Writer& w,const World& a){
    w.byte(a.chapter);w.byte(a.action+1);w.timer(a.sun);w.byte(unsigned(a.guard)|(a.detailed?2:0)|(a.expanded?4:0)|(a.enhanced?8:0));
    if(a.enhanced){
        const auto& s=a.score;
        w.byte(s.shape);w.byte(s.beat|(s.side<0?8:0));
        w.pos(s.angle*600);w.timer(s.left);w.timer(a.punish);w.timer(a.dropLife);put(w,a.drop);
        w.byte(a.cut);w.byte(a.recovered);w.byte(a.second+1);put(w,a.extra);
    }
    if(a.enhanced)for(int i=0;i<seats;i++)if(a.team[i]){
        const auto& h=a.player[i].touch;
        w.byte(h.serial*8+h.weight);w.byte((h.face<0?128:0)|std::min(127,int(h.age*240)));
    }
    for(int i=0;i<seats;i++)if(a.team[i])w.timer(a.player[i].ultCd);
    if(a.expanded){
        w.byte(a.hunt);w.byte(a.tier);w.byte(a.caller+1);w.byte(a.echo);
        w.byte(a.feeders);w.byte(a.exposed);w.byte(a.mirrorHero+1);w.byte(std::min(8,a.mirrorCount));
        w.timer(a.counter);w.timer(a.opening);put(w,a.lock);put(w,a.follow);
    }
    if(a.detailed){
        w.byte(a.redTarget+1);w.timer(a.redTime);w.timer(a.overclock);
        w.timer(a.spawn);w.timer(a.guardPulse);w.byte(a.guardStep);w.timer(a.actTime);w.byte(a.executing);
        for(int i=0;i<seats;i++)if(a.team[i]){
            auto& p=a.player[i];
            w.byte((p.facing<0?1:0)|(std::clamp(p.haste,0,7)<<1)|(int(p.wind)<<4));
            w.timer(p.chainCd);w.timer(p.recast);w.timer(p.blood);
            w.byte(std::min(255,int(p.dashAge*240)));
            put(w,p.dashStart);put(w,p.castStart);
        }
        // Keep delayed attacks and damage zones ahead of purely visual shot rotation.
        bool angles=w.b.size()+a.shots.size()+a.fields.size()*17+3<=1150;
        w.byte(angles);
        if(angles)for(auto& s:a.shots)w.byte(int(std::round(s.angle*(128/pi))));
    }
    // WSS relay allows 1160 bytes. Reserve space for dangerous areas and
    // warnings before adding optional weapon effects. Each snapshot stands alone.
    auto count=w.b.size();w.byte(0);
    for(const auto& z:a.fields){
        if(w.b.size()+17+2>1150)break;
        w.byte(z.kind);w.pos(z.x);w.pos(z.y);w.pos(z.radius);
        w.timer(z.age);w.timer(z.ttl);w.timer(z.delay);w.word(z.color);++w.b[count];
    }
    if(a.expanded){
        auto n=w.b.size();w.byte(0);
        for(auto it=a.numbers.rbegin();it!=a.numbers.rend()&&w.b[n]<6&&w.b.size()+9<=1150;++it){
            const auto& t=*it;
            w.byte(t.kind|(t.lane<<3));w.pos(t.x);w.pos(t.y);
            w.half(std::min(65535,int(std::lround(t.amount))));w.byte(int(t.life*250));++w.b[n];
        }
    }
    count=w.b.size();w.byte(0);
    for(auto& f:a.art){
        if(w.b.size()+27>1150)break;
        w.byte(f.kind);w.pos(f.x);w.pos(f.y);w.pos(f.x2);w.pos(f.y2);
        w.timer(f.t);w.timer(f.life);w.pos(f.radius);w.pos(f.angle*64);
        w.pos(f.arc*32);w.pos(f.a);w.word(f.color);w.byte(std::clamp(f.hero,0,int(HERO_COUNT)-1));
        ++w.b[count];
    }
}
inline void unpackStory(Reader& r,World& a){
    a.chapter=r.byte(4);if(!a.chapter)throw std::invalid_argument("phase");
    a.action=int(r.byte(23))-1;a.sun=r.timer();unsigned flags=r.byte(15);a.enhanced=flags&8;
    if(a.enhanced){
        auto& s=a.score;s.shape=r.byte(AttackScore::Seal);int bits=r.byte(15);
        s.beat=bits&7;s.side=bits&8?-1:1;s.angle=r.pos()/600;
        s.left=r.timer();s.wind=s.delay();a.punish=r.timer();a.dropLife=r.timer();a.drop=get(r);
        a.cut=r.byte(World::cutLength);a.recovered=r.byte(4);
        a.second=int(r.byte(seats))-1;a.extra=get(r);
    }
    if(a.enhanced)for(int i=0;i<seats;i++)if(a.team[i]){
        auto& h=a.player[i].touch;
        int b=r.byte(),d=r.byte();h.serial=b>>3;h.weight=std::min(4,b&7);
        h.age=(d&127)/240.f;h.face=d&128?-1:1;
    }
    a.expanded=flags&4;a.guard=flags&1;a.detailed=flags&2;
    for(int i=0;i<seats;i++)if(a.team[i])a.player[i].ultCd=r.timer();
    if(a.expanded){
        a.hunt=r.byte(2);a.tier=r.byte(3);a.caller=int(r.byte(seats))-1;a.echo=r.byte(6);
        a.feeders=r.byte(3);a.exposed=r.byte(1);a.mirrorHero=int(r.byte(HERO_COUNT))-1;a.mirrorCount=r.byte(8);
        a.counter=r.timer();a.opening=r.timer();a.lock=get(r);a.follow=get(r);
        if(a.chapter>a.chapters()||(a.caller>=0&&!a.team[a.caller]))throw std::invalid_argument("hunt");
    }
    if(a.detailed){
        a.redTarget=int(r.byte(seats))-1;a.redTime=r.timer();a.overclock=r.timer();
        if(a.redTarget>=0&&!a.team[a.redTarget])throw std::invalid_argument("red target");
        a.spawn=r.timer();a.guardPulse=r.timer();a.guardStep=r.byte();a.actTime=r.timer();a.executing=r.byte(1);
        for(int i=0;i<seats;i++)if(a.team[i]){
            auto& p=a.player[i];unsigned bits=r.byte();
            p.facing=(bits&1)?-1:1;p.haste=(bits>>1)&7;p.wind=(bits>>4)&3;
            p.chainCd=r.timer();p.recast=r.timer();p.blood=r.timer();
            p.dashAge=r.byte()/240.f;p.dashStart=get(r);p.castStart=get(r);
        }
        if(r.byte(1))for(auto& s:a.shots)s.angle=r.byte()*(pi/128);
    }
    a.fields.resize(r.byte(24));
    for(auto& z:a.fields){
        z.kind=ZoneKind(r.byte(ZK_ELEC_FIELD));z.x=r.pos();z.y=r.pos();
        z.radius=std::clamp(r.pos(),1.f,320.f);z.age=r.timer();z.ttl=r.timer();z.delay=r.timer();z.color=r.word();
    }
    if(a.expanded){
        a.numbers.resize(r.byte(6));
        for(auto& t:a.numbers){
            int info=r.byte(31);t.kind=info&7;t.lane=info>>3;
            if(!t.kind||t.kind>N_HEAL)throw std::invalid_argument("number");
            t.x=r.pos();t.y=r.pos();t.amount=r.half();t.life=r.byte(160)*.004f;t.maxLife=.64f;
        }
    }
    a.art.resize(r.byte(32));
    for(auto& f:a.art){
        f.kind=FxKind(r.byte(FXK_SIGIL));f.x=r.pos();f.y=r.pos();f.x2=r.pos();f.y2=r.pos();
        f.t=r.timer();f.life=std::max(.001f,r.timer());f.radius=std::clamp(r.pos(),0.f,600.f);
        f.angle=r.pos()/64;f.arc=r.pos()/32;f.a=r.pos();f.color=r.word();f.hero=r.byte(HERO_COUNT-1);
    }
}
