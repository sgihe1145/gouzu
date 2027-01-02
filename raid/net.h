#pragma once
#include "world.h"
#include "../p2p/codec.h"
#include <memory>
#include <sstream>
#include "stream.h"

namespace raid{
using coop::Bytes;
using coop::Writer;
using coop::Reader;
using coop::Link;
using Time=int64_t;
inline Time nowMs(){
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
struct Route{
    std::string stun,host,user,secret;
    int port=3478,stunPort=3478,alternate=0;
    bool parse(const std::string& line){
        std::istringstream stream(line);std::string mode,addr,u,p,extra;int n=0;
        if(!(stream>>mode>>addr>>n)||addr.size()>240||n<1||n>65535)return false;
        if(mode=="TURN"&&(stream>>u>>p)&&!(stream>>extra)&&u.size()<=128&&p.size()<=200){
            host=addr;user=u;secret=p;port=n;
            // Cloudflare advertises both UDP listeners for the same short-lived credentials.
            alternate=host=="turn.cloudflare.com"&&port==3478?443:0;
            return true;
        }
        if(mode=="STUN"&&!(stream>>extra)){stun=addr;stunPort=n;return true;}
        return false;
    }
    std::unique_ptr<Link> make(bool owner)const{
        juice_turn_server_t servers[]={
            {host.c_str(),user.c_str(),secret.c_str(),uint16_t(port)},
            {host.c_str(),user.c_str(),secret.c_str(),uint16_t(alternate)}
        };
        return std::make_unique<Link>(owner,stun.c_str(),uint16_t(stunPort),
                                      host.empty()?nullptr:servers,alternate?2:1);
    }
};
inline void put(Writer& w,Vec v){w.pos(v.x);w.pos(v.y);}
inline Vec get(Reader& r){return {r.pos(),r.pos()};}
#include "story_wire.h"
inline void pack(Writer& w,const World& a){
    w.word(a.frame);w.byte(a.victory);w.byte(a.pattern);w.byte(a.focus);put(w,a.from);put(w,a.to);
    w.byte(a.rays);w.byte(a.starter+1);w.byte(a.partner+1);
    w.timer(a.assist);w.timer(a.linkFx);
    w.half(a.breaks);w.half(a.turn);put(w,a.boss);
    for(auto x:{a.hp,a.maximum,a.white})w.half(unsigned(std::ceil(x*4)));
    for(auto x:{a.warning,a.weak,a.impact,a.slow,a.burn,a.shield,a.poise,a.mark,a.wind,a.flash,a.angle})w.timer(x);
    for(int i=0;i<seats;i++)if(a.team[i]){
        auto& p=a.player[i];
        put(w,a.target[i]);put(w,p.p);
        w.half(unsigned(std::ceil(p.hp*4)));w.pos(p.energy);
        for(auto x:{p.evade,p.hit,p.revive,p.cd,p.swing,p.power,p.perfect,p.finisher})w.timer(x);
        w.byte(int(p.charge));w.byte(p.walking);w.byte(p.combo%6);w.byte(p.scars);w.byte(p.contact);
    }
    w.byte(a.shots.size()|(a.chapter?128:0));
    for(auto& s:a.shots){put(w,s.p);if(a.chapter)w.byte(s.kind);}
    if(a.chapter)packStory(w,a);
}
inline void unpack(Reader& r,World& a){
    a.frame=r.word();if(a.frame<0||a.frame>36000)throw std::invalid_argument("tick");
    a.victory=r.byte(2);a.pattern=Move(r.byte(4));a.focus=r.byte(seats-1);a.from=get(r);a.to=get(r);
    a.rays=r.byte(5);a.starter=int(r.byte(seats))-1;a.partner=int(r.byte(seats))-1;
    a.assist=r.timer();a.linkFx=r.timer();
    if(a.rays<2||a.linkFx>0&&(a.starter<0||a.partner<0||a.starter==a.partner))throw std::invalid_argument("assist");
    a.breaks=r.half();a.turn=r.half();a.boss=get(r);
    a.hp=r.half()*.25f;a.maximum=r.half()*.25f;a.white=r.half()*.25f;
    if(a.maximum<1||a.hp>a.maximum||a.white>a.maximum)throw std::invalid_argument("hp");
    for(auto x:{&a.warning,&a.weak,&a.impact,&a.slow,&a.burn,&a.shield,&a.poise,&a.mark,&a.wind,&a.flash,&a.angle})*x=r.timer();
    for(int i=0;i<seats;i++)if(a.team[i]){
        auto& p=a.player[i];a.target[i]=get(r);p.p=get(r);
        p.hp=r.half()*.25f;p.energy=r.pos();
        if(p.hp>100||p.energy<0||p.energy>90)throw std::invalid_argument("player");
        for(auto x:{&p.evade,&p.hit,&p.revive,&p.cd,&p.swing,&p.power,&p.perfect,&p.finisher})*x=r.timer();
        p.charge=r.byte(100);p.walking=r.byte(1);p.combo=r.byte(5);p.scars=r.byte(3);p.contact=r.byte(1);
    }
    unsigned count=r.byte();bool story=count&128;count&=127;
    if(count>(story?80:44))throw std::invalid_argument("shots");
    a.shots.resize(count);for(auto& s:a.shots){s.p=get(r);if(story)s.kind=r.byte(PK_ENEMY_SPEAR);}
    if(story)unpackStory(r,a);
}

#include "fastpath.h"
constexpr unsigned profileMessage=1u<<26;
struct Peer{
    Build build;
    int profileHero=0,rewardHero=-1;
    bool enhanced=false;
    FastPath fast;
    std::unique_ptr<Link> link;
    std::string identity;
    Time last=-1;
    unsigned rx=0,action=0,held=0;
    int rtt=0;
    Input input;
    bool connected=false,relay=false;
    bool fresh(Time t)const{return last>=0&&t-last<850;}
};
#include "prediction.h"
struct Room{
    int selection=Throne,awardHero=-1,lastWin=0;
    bool updatedHost=false;
    unsigned won=0,claimed=0;
    Build mine;
    bool claim(SaveData& save){
        if(!won||won==claimed||awardHero<0||awardHero>=HERO_COUNT)return false;
        claimed=won;
        save.orbs[awardHero]=std::min(65535,save.orbs[awardHero]+1);
        save.crests[awardHero]|=1<<lastWin;
        return true;
    }
    void settle(){
        if(!host||!fight||!world.expanded||world.victory!=1||settled)return;
        settled=true;lastWin=world.hunt;awardHero=world.hero(0);++won;
        for(int i=1;i<seats;i++)if(team[i])peers[i].rewardHero=world.hero(i);
    }
    bool settled=false;
    Prediction prediction;
    bool heldFire=false;
    unsigned shortFire=0;
    Vec pendingAim{};
    bool host=false,fight=false,paused=false;
    int local=0,missing=0;
    Team team{};
    World world;
    StoryPtr session;
    bool classic=false,autoDirect=false,allowHostDirect=false;
    bool directAllowed(int seat)const{
        return autoDirect&&stream&&fight&&team[seat]&&
               (host?(peers[seat].action&directProtocol)!=0:allowHostDirect&&world.chapter>0);
    }
    void fastChannels(Time now){
        for(int i=0;i<seats;++i)if((i!=0)==host&&directAllowed(i)){
            auto& path=peers[i].fast;
            path.tick(host,i,stream,route,now);
            if(!path.transport)continue;
            for(const auto& b:path.transport->drain()){
                if(b.size()==1){
                    if(b[0]=='?')path.transport->send(Bytes{'!'});
                    if(b[0]=='!')path.lastEcho=now;
                    continue;
                }
                if(host)receiveInput(i,b,now);else receiveState(b,now);
            }
        }
    }
    bool supportsStory()const{
        if(!storyStep)return false;
        for(int i=1;i<seats;i++)if(team[i]&&!(peers[i].action&storyProtocol))return false;
        return true;
    }
    Peer peers[seats];
    Route route;
    Channel stream;
    unsigned serial=0,barrier=0,revision=1,want=0,pending=0,history[3]{},confirmed=0;
    Time lastSend=-1000,lastTick=-1,stalled=-1;
    Time sentAt[64]{};
    // Keep authoritative hit positions intact. Smooth small network steps
    // for remote actors only, snapping on rejoin, dodge or teleport.
    Vec visual[seats]{};
    Time blendStart=-1;
    Vec display(int i,Time now)const{
        auto p=world.player[i].p;
        if(!host&&local==i&&world.chapter&&!paused&&world.alive(i))return prediction.position(p);
        if(host||local==i||paused||blendStart<0)return p;
        float u=std::clamp(float(now-blendStart)/45,0.f,1.f);
        return visual[i]+(p-visual[i])*u;
    }
    void measure(Peer& p,unsigned ack,Time now){
        if(ack==0||ack>serial||serial-ack>=64)return;
        Time elapsed=now-sentAt[ack%64];
        if(elapsed<0||elapsed>3000)return;
        p.rtt=p.rtt?(3*p.rtt+int(elapsed))/4:int(elapsed);
    }
    double remainder=0;
    int count()const{int n=0;for(int c:team)n+=c!=0;return n;}
    bool choose(int seat,int choice){
        if(fight||!team[seat]||choice<1||choice>choices)return false;
        if(team[seat]==choice)return true;
        if(std::find(team.begin(),team.end(),choice)!=team.end())return false;
        team[seat]=choice;return true;
    }
    void create(bool owner,const Route& config){
        host=owner;route=config;local=0;
        if(host)team[0]=1;
        for(int i=0;i<seats;i++)if((i!=0)==host)peers[i].link=route.make(host);
    }
    bool pair(int slot,const std::string& invite){
        auto& p=peers[slot];
        if(fight||!p.link||!p.identity.empty()||invite.size()<48)return false;
        std::string identity=invite.substr(5,42);
        for(auto& other:peers)if(other.identity==identity)return false;
        if(!p.link->accept(invite))return false;
        p.identity=identity;return true;
    }
    void resetPeer(int i){
        if(!host||fight||!i)return;
        if(stream){peers[i]=Peer{};team[i]=0;return;}
        auto link=route.make(true);
        peers[i]=Peer{};peers[i].link=std::move(link);team[i]=0;
    }
    void clearInput(){
        prediction.reset();pendingAim={};heldFire=false;shortFire=0;
        pending=0;std::fill_n(history,3,0u);remainder=0;
        for(auto& p:peers){p.input={};p.held=0;}
    }
    bool launch(Time now){
        if(!host||fight||count()<2)return false;
        for(int i=1;i<seats;i++)if(team[i]&&!peers[i].fresh(now))return false;
        classic=supportsStory();session.reset();
        world.begin(team);
        world.hostSeed=uint64_t(now);
        world.detailed=classic;
        for(int i=1;i<seats;i++)if(team[i]&&!(peers[i].action&detailProtocol))world.detailed=false;
        world.expanded=world.detailed;
        for(int i=1;i<seats;i++)if(team[i]&&!(peers[i].action&growthProtocol))world.expanded=false;
        if(selection!=Throne&&!world.expanded)return false;
        world.enhanced=world.expanded;
        for(int i=1;i<seats;i++)if(team[i]&&!peers[i].enhanced)world.enhanced=false;
        settled=false;
        if(world.expanded){
            world.hunt=selection;int total=0;
            for(int i=0;i<seats;i++)if(team[i]){
                auto& b=world.builds[i];
                if(!i)b=mine;
                else if(peers[i].profileHero==team[i])b=peers[i].build;
                total+=b.strength();
            }
            world.tier=std::min(3,total/(world.size*10));
        }
        fight=true;paused=false;missing=0;barrier=serial;lastTick=now;
        clearInput();return true;
    }
    void back(){
        if(stream)stream->command("BACK");
        session.reset();
        fight=false;paused=false;missing=0;stalled=-1;barrier=serial;clearInput();
    }
    Bytes state(int slot)const{
        Writer w;w.byte('S');w.word(serial);w.byte(slot);
        w.byte(fight);w.byte(missing);w.word(peers[slot].action&~(autoDirect?0u:directProtocol));w.word(peers[slot].rx);
        for(int c:team)w.byte(c);
        if(fight)pack(w,world);
        if((peers[slot].action&growthProtocol)&&(!fight||world.expanded)){
            w.byte(selection);w.word(won);w.byte(lastWin);w.byte(peers[slot].rewardHero+1);
        }
        return std::move(w.b);
    }
    bool receiveState(const Bytes& b,Time now){
        auto& p=peers[0];
        try{
            Reader r{b};if(r.byte()!='S')return false;
            unsigned seq=r.word();if(seq<=p.rx)return false;
            int slot=r.byte(seats-1);
            bool battle=r.byte(1);int gap=r.byte(seats-1);
            unsigned response=r.word(),ack=r.word();
            Team lineup{};unsigned used=0;
            for(int& c:lineup){
                c=r.byte(choices);
                if(c&&(used&(1u<<c)))return false;
                used|=1u<<c;
            }
            if(!slot||!lineup[slot]||!lineup[0])return false;
            World copy;
            if(battle){copy.begin(lineup);unpack(r,copy);}
            unsigned reward=0;int awarded=-1,hunt=0,previous=0;
            bool modern=r.i<b.size();
            if(modern){
                hunt=r.byte(2);reward=r.word();previous=r.byte(2);awarded=int(r.byte(HERO_COUNT))-1;
            }
            if(r.i!=b.size())return false;
            updatedHost=modern;selection=hunt;
            if(modern&&reward>won){won=reward;awardHero=awarded;lastWin=previous;}
            if(battle){
                for(int i=0;i<seats;i++){
                    Vec to=copy.player[i].p,from=display(i,now);
                    visual[i]=fight&&!paused&&!gap&&team==lineup&&distance(to,from)<18?from:to;
                }
                blendStart=now;
            }
            if(fight!=battle||gap||paused||bool(copy.cut)!=bool(world.cut))clearInput();
            else if(battle){
                if(!copy.alive(slot)||copy.chapter!=world.chapter)prediction.reset();
                else if(ack&&ack<=serial&&serial-ack<64)prediction.acknowledge(sentAt[ack%64]);
            }
            allowHostDirect=(response&directProtocol)!=0;measure(p,ack,now);confirmed=response&~(storyProtocol|directProtocol|detailProtocol|growthProtocol);local=slot;team=lineup;fight=battle;missing=gap;paused=gap;
            if(battle)world=std::move(copy);
            p.rx=seq;p.last=now;return true;
        }catch(const std::invalid_argument&){return false;}
    }
    Bytes controls(Input in){
        if(!fight&&updatedHost&&local&&team[local]){
            Writer lobby;lobby.byte('I');lobby.word(serial);lobby.word(peers[0].rx);
            lobby.word(revision|profileMessage|growthProtocol|detailProtocol|storyProtocol|(autoDirect?directProtocol:0));lobby.byte(want);
            auto n=mine.encode()|(uint64_t(team[local])<<48)|(1ull<<51);
            lobby.word(n>>32);lobby.word(n);return std::move(lobby.b);
        }
        Writer w;w.byte('I');w.word(serial);w.word(peers[0].rx);w.word(revision|(storyStep?(storyProtocol|detailProtocol|growthProtocol):0)|(autoDirect?directProtocol:0));w.byte(want);
        // In detailed fights only, use the seven unused bits above held fire.
        // Zero = auto-target. The 22-byte relay contract is unchanged.
        unsigned angle=0;
        if(fight&&world.detailed&&in.aim.len()>.01f)
            angle=1+(int(std::lround(std::atan2(in.aim.y,in.aim.x)*(127/(2*pi))))+127)%127;
        put(w,in.direction);w.byte((in.buttons&fire)|(angle<<1));
        history[2]=history[1];history[1]=history[0];history[0]=pending&edgeMask;pending=0;
        for(auto x:history)w.byte(x);
        return std::move(w.b);
    }
    bool receiveInput(int slot,const Bytes& b,Time now){
        if(b.size()!=22||b.front()!='I')return false;
        Reader r{b,1};auto& p=peers[slot];
        unsigned seq=r.word(),ack=r.word(),request=r.word(),choice=r.byte();
        if(seq<=p.rx||ack>serial||choice>choices||(!stream&&serial-ack>16&&ack!=0))return false;
        if(request&profileMessage){
            if(!(request&growthProtocol)||!team[slot])return false;
            uint64_t n=uint64_t(r.word())<<32;n|=r.word();
            request&=~profileMessage;
            if(!fight){
                if(request>p.action){if(choice)choose(slot,choice);p.action=request;}
                p.enhanced=(n>>51)&1;p.build=Build::decode(n);p.profileHero=int(n>>48&7);
            }
            measure(p,ack,now);p.rx=seq;p.last=now;return true;
        }
        Vec move=get(r),aim{};unsigned buttons=r.byte();
        if(fight&&world.detailed&&buttons>1){
            aim=polar(((buttons>>1)-1)*(2*pi/127));buttons&=fire;
        }
        if(std::abs(move.x)>1||std::abs(move.y)>1||buttons>1)return false;
        unsigned edges=0;
        for(unsigned j=0;j<3;j++){
            unsigned flags=r.byte();if(flags&~edgeMask)return false;
            if(seq>j&&seq-j>p.rx)edges|=flags;
        }
        if(!team[slot]){
            if(fight)return false;
            for(int c=1;c<=choices;c++)if(std::find(team.begin(),team.end(),c)==team.end()){team[slot]=c;break;}
        }
        if(request>p.action){if(choice)choose(slot,choice);p.action=request;}
        if(fight&&!paused&&!world.cut&&ack>barrier&&serial-ack<=16){
            if(p.input.buttons&&aim.len()==0)aim=p.input.aim;
            p.input={move,buttons|edges|p.input.buttons,aim};
            p.held=buttons;
        }
        measure(p,ack,now);p.rx=seq;p.last=now;
        return true;
    }
    void poll(Time now,Input in){
        if(stream&&fight&&autoDirect)fastChannels(now);
        for(int i=0;i<seats;i++){
            auto& p=peers[i];if(!p.link||p.identity.empty())continue;
            bool up=p.link->connected();
            if(up&&(!p.connected||serial%30==0))p.relay=p.link->relayed();
            p.connected=up;
            for(auto& packet:p.link->drain()){
                if(host)receiveInput(i,packet,now);else receiveState(packet,now);
            }
        }
        if(world.cut)in={};
        bool firstAttack=!heldFire&&(in.buttons&fire);
        heldFire=in.buttons&fire;
        if(fight&&!paused){
            shortFire|=in.buttons&fire;
            if(in.buttons)pendingAim=in.aim;
            if((shortFire||pending)&&!in.buttons)in.aim=pendingAim;
        }
        if(host&&fight&&!world.victory){
            int gap=0;
            for(int i=1;i<seats;i++)if(team[i]&&!peers[i].fresh(now)){gap=i;break;}
            if(gap||paused){
                clearInput();barrier=serial;
                if(stalled<0)stalled=now;
                missing=gap;paused=gap;
                if(!gap)stalled=-1;
                else if(now-stalled>=12000){
                    back();
                    for(int i=1;i<seats;i++)if(team[i]&&!peers[i].fresh(now)){
                        if(stream)stream->command("DROP "+std::to_string(i));
                        resetPeer(i);
                    }
                }
            }else{
                pending|=in.buttons&edgeMask;
                remainder+=std::clamp<Time>(now-lastTick,0,100)*.06;
                while(remainder>=1&&!world.victory){
                    Orders moves{};moves[0]={in.direction,(in.buttons&fire)|shortFire|pending,in.aim};pending=shortFire=0;
                    for(int i=1;i<seats;i++)if(team[i]){
                        auto& p=peers[i];if(now-p.last<160)moves[i]=p.input;
                        p.input.buttons=p.held;
                    }
                    if(classic)storyStep(session,world,moves);else world.step(moves);
                    if(world.cut)barrier=serial;
                    settle();remainder-=1;
                }
            }
        }
        lastTick=now;
        if(!host){
            if(peers[0].last>=0&&!peers[0].fresh(now)){paused=true;clearInput();}
            if(fight&&!paused){
                pending|=in.buttons&edgeMask;
                if(world.chapter&&!world.cut)prediction.advance(world,local,now,in);
            }
        }
        // Five seats must stay under the relay's 150 messages/second limit.
        int spacing=stream&&!fight?160:host?34:pending||firstAttack?14:27;
        if(now-lastSend<spacing)return;
        lastSend=now;++serial;sentAt[serial%64]=now;
        if(host){
            for(int i=1;i<seats;i++)if(peers[i].connected&&team[i]){
                if(!stream)peers[i].link->send(state(i));
                else if(directAllowed(i))peers[i].fast.send(stream,state(i),now);
                else stream->send(state(i));
            }
        }else if(peers[0].connected){
            in.buttons|=shortFire;shortFire=0;
            auto packet=controls(fight&&!paused?in:Input{});
            if(!stream)peers[0].link->send(packet);
            else if(directAllowed(0)&&local>0&&allowHostDirect)peers[0].fast.send(stream,std::move(packet),now);
            else stream->send(std::move(packet));
        }
    }
};
}
