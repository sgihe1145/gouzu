#pragma once
// Included inside namespace raid. Keep the authenticated room socket for
// control, handovers and fallback. A UDP path is optional per guest.
constexpr unsigned directProtocol=1u<<29;
inline bool preferDirect=false;
struct FastPath{
    std::unique_ptr<Link> transport;
    std::string local,remote;
    size_t offset=0;
    bool accepted=false,disabled=false;
    Time nextPart=0,lastEcho=-1,nextProbe=0,nextCopy=0;
    bool live(Time now)const{
        return transport&&transport->connected()&&lastEcho>=0&&now-lastEcho<350;
    }
    // Sequence zero is reserved for in-room ICE descriptions. The existing
    // relay routes S to one seat and I to its host. WSS is ordered and reliable.
    bool collect(const Bytes& b){
        if(b.size()<10||b[1]||b[2]||b[3]||b[4])return false;
        if(accepted||disabled)return true;
        size_t off=(unsigned(b[6])<<8)|b[7];
        if(!off)remote.clear();
        if(off!=remote.size()||off>6000||b[8]>1||b[9]>b.size()-10)return true;
        size_t len=b[9];
        if(off+len>6000)return true;
        remote.append(b.begin()+10,b.begin()+10+len);
        if(b[8])complete=true;
        return true;
    }
    bool complete=false;
    void tick(bool host,int seat,Channel socket,const Route& route,Time now){
        if(disabled)return;
        try{
            if(!transport)transport=route.make(host);
            if(local.empty()){
                bool mapped=false;
                local=transport->invitation(mapped);
                if(local.empty())return;
            }
            if(offset<local.size()&&now>=nextPart){
                size_t n=std::min<size_t>(host?240:12,local.size()-offset);
                Bytes part(host?std::max<size_t>(21,n+10):22);
                part[0]=host?'S':'I';part[5]=seat;
                part[6]=offset>>8;part[7]=offset&255;part[8]=offset+n==local.size();part[9]=n;
                std::copy_n(local.begin()+offset,n,part.begin()+10);
                socket->send(std::move(part));offset+=n;
                nextPart=now+(host?220:18);
            }
            if(!accepted&&complete){
                accepted=transport->accept(remote);
                if(!accepted)disabled=true;
            }
            if(accepted&&transport->connected()&&now>=nextProbe){
                transport->send(Bytes{'?'});nextProbe=now+95;
            }
        }catch(...){disabled=true;}
    }
    void send(Channel socket,Bytes b,Time now){
        // Periodic redundant snapshots limit recovery latency on one-way loss.
        if(live(now)&&transport->send(b)&&now<nextCopy)return;
        socket->send(std::move(b));nextCopy=now+180;
    }
};
