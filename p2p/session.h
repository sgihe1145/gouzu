#pragma once
#include "wire.h"
namespace coop {
struct Commands {
    unsigned latest=0,held=0,edges=0;
    // The host's own recent snapshot ID is a freshness token independent
    // of the client's clock. A stale client must resync before it can steer.
    bool receive(const Bytes& b,unsigned sent){
        if(b.size()!=13||b[0]!='I')return false;
        Reader r{b,1};
        unsigned seq=r.word(),ack=r.word(),buttons=r.byte();
        if(seq<=latest||!ack||ack>sent||sent-ack>5||buttons>31)return false;
        unsigned next=0;
        for(unsigned j=0;j<3;j++){
            unsigned flags=r.byte();
            if(flags&~(Dodge|Skill))return false;
            if(seq<=j||seq-j<=latest)continue;
            next|=flags;
        }
        latest=seq;
        held=buttons;edges|=next;
        return true;
    }
};
struct Session{
    Link& link;
    bool host;
    Assembly assembly;
    Commands commands;
    unsigned frame=0,serial=0,events[3]{},pending=0,received=0,pauses=0,resumes=0;
    int outcome=0;
    int64_t lastRx=-1,lastSend=-1,lastRun=-1;
    double remainder=0;
    bool active=false,started=false;
    unsigned stopAt=0; // test fixture only, hold the final frame for both peers
    Session(Link& l,bool h):link(l),host(h){}
    void poll(int64_t now,unsigned held,unsigned pressed,bool outage=false){
        bool online=link.connected()&&!outage;
        for(auto& b:link.drain()){
            if(!online)continue;
            bool ok=host?commands.receive(b,serial):assembly.receive(b,frame,outcome);
            if(ok){lastRx=now;++received;}
        }
        bool fresh=online&&lastRx>=0&&now-lastRx<300;
        if(active&&!fresh)++pauses;
        if(!active&&fresh&&started)++resumes;
        if(!fresh||!active){
            commands.edges=pending=0;
            std::fill_n(events,3,0u);
            remainder=0;
        }else pending|=pressed&(Dodge|Skill);
        if(fresh)started=true;
        if(host&&active&&fresh&&!outcome){
            remainder+=std::clamp<int64_t>(now-lastRun,0,80)*.06;
            while(remainder>=1&&!outcome&&(!stopAt||frame<stopAt)){
                bool valid=now-lastRx<120;
                step((held&31)|pending,valid?commands.held|commands.edges:0);
                ++frame;remainder-=1;outcome=result();
                commands.edges=pending=0;
            }
        }
        active=fresh;lastRun=now;
        if(!online||(!host&&!fresh))return;
        if(lastSend>=0&&now-lastSend<(host?50:32))return;
        lastSend=now;
        if(host){
            split(snapshot(frame),++serial,[&](const Bytes& part){link.send(part);});
        }else{
            events[2]=events[1];events[1]=events[0];events[0]=pending;pending=0;
            Writer w;w.byte('I');w.word(++serial);w.word(assembly.last);w.byte(held&31);
            for(auto e:events)w.byte(e);
            link.send(w.b);
        }
    }
};
}
