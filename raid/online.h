#pragma once
#include "net.h"
#include "endpoint.h"
#include <thread>
#include <condition_variable>

namespace raid {
using Post=std::string(*)(const std::string&,const std::string&);
inline Post post=nullptr;
struct Endpoint{
    std::string origin,access="-";
    bool set(const std::string& text){
        std::istringstream ss(text);std::string url,key,other;
        if(!(ss>>url)||url.size()>250)return false;
        if(ss>>key){if(key.size()>128||ss>>other)return false;}else key="-";
        if(url.back()=='/')url.pop_back();
        auto split=url.find("://");
        if(split==std::string::npos)return false;
        auto host=url.substr(split+3);
        if(host.empty()||host.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:-")!=std::string::npos)return false;
        if(url.substr(0,split)!="https"){
#if !defined(_WIN32) && !defined(__ANDROID__)
            if(url.substr(0,split)!="http"||host.rfind("127.0.0.1:",0)!=0)return false;
#else
            return false;
#endif
        }
        origin=url;access=key;return true;
    }
    Endpoint(){
        auto cfg=std::getenv("GOUZU_ROOMS");
        set(cfg?cfg:GOUZU_ROOMS_DEFAULT);
    }
};
// A single worker owns HTTP. Neither network timeouts nor DNS run on the game thread.
class Mailbox{
    struct Task{std::string origin,body;Post send;unsigned generation;bool discard;};
    std::thread worker;
    std::deque<Task> jobs;
    std::mutex lock;
    std::condition_variable cv;
    std::string answer;
    unsigned generation=0;
    bool done=false,quit=false;
    void run(){
        std::unique_lock<std::mutex> guard(lock);
        for(;;){
            cv.wait(guard,[&]{return quit||!jobs.empty();});
            if(quit)return;
            auto job=std::move(jobs.front());jobs.pop_front();
            guard.unlock();
            std::string result;
            try{result=job.send(job.origin,job.body);}catch(...){}
            guard.lock();
            if(!job.discard&&generation==job.generation){
                answer=std::move(result);done=true;
            }
        }
    }
public:
    void submit(const Endpoint& e,const std::string& body,bool discard=false){
        std::lock_guard<std::mutex> guard(lock);
        if(!worker.joinable()){quit=false;worker=std::thread([this]{run();});}
        jobs.push_back({e.origin,body,post,generation,discard});cv.notify_one();
    }
    bool read(std::string& out){
        std::lock_guard<std::mutex> guard(lock);
        if(!done)return false;
        out=std::move(answer);done=false;return true;
    }
    void cancel(){
        std::lock_guard<std::mutex> guard(lock);
        generation++;done=false;answer.clear();
        jobs.erase(std::remove_if(jobs.begin(),jobs.end(),[](auto& t){return !t.discard;}),jobs.end());
        if(jobs.size()>3)jobs.pop_front();
    }
    void stop(){
        {std::lock_guard<std::mutex> guard(lock);quit=true;jobs.clear();cv.notify_one();}
        if(worker.joinable())worker.join();
    }
    ~Mailbox(){stop();}
};
inline Mailbox http;
inline Endpoint endpoint;
// Never forward a custom room address or key to a different operator.
inline bool publicRelay(){return endpoint.origin==GOUZU_ROOMS_DEFAULT&&endpoint.access=="-";}
enum RelayRoute : unsigned { Beijing=0, Cloud=1, Gate=2, RouteCount=3 };
inline unsigned preferredRoute=Beijing;
inline std::string relayOrigin(unsigned route){
    if(!publicRelay())return endpoint.origin;
    return route==Beijing?GOUZU_ROOMS_DEFAULT:route==Cloud?GOUZU_ROOMS_CLOUD:GOUZU_ROOMS_GATE;
}
inline std::string routeName(unsigned route){
    if(!publicRelay())return "自定义服务";
    return route==Beijing?"北京中继":route==Cloud?"Cloudflare 中继":"Cloudflare 备用入口";
}
inline unsigned nextRoute(unsigned route,bool inRoom){
    if(!publicRelay())return route;
    if(!inRoom)return (route+1)%RouteCount;
    // Never send a seat's reconnection key to a different room service.
    return route==Beijing?Beijing:route==Cloud?Gate:Cloud;
}
inline std::string relayError(unsigned code){
    std::string why=code==12007?"域名解析失败":code==12002?"连接超时":
        code==12029?"无法连接服务器":code==12175?"证书验证失败":
        code==12030?"连接断开":code>=100&&code<600?"HTTP 握手失败":
        code?"系统网络错误":"中继未响应";
    if(code)why+=" ("+std::to_string(code)+")";
    return why+" · 可更换网络或导入备用地址";
}
constexpr Time dialLimit=4000,openLimit=13500;
inline std::string describe(const std::string& s){
    if(s=="ERR FULL")return "房间已满，最多五人";
    if(s=="ERR LOCKED")return "队伍已出发或房主离线";
    if(s=="ERR MISSING")return "未找到房间，请核对六位房间号";
    if(s=="ERR RATE"||s=="ERR BUSY")return "请求较多，请稍后再试";
    if(s=="ERR ACCESS")return "服务需要有效的内测配置";
    if(s=="ERR EXPIRED")return "房间已失效或席位被移除";
    return "房间服务连接失败，请检查网络和服务地址";
}
struct Match{
    std::string token,requested,code,status;
    std::string tags[seats],reply[seats];
    bool dropping[seats]{};
    unsigned seq=0,failures=0;
    bool waiting=false,retired=false,starting=false,locking=false;
    Time next=0,created=0;
    int slot=0;
    Channel channel;
    Time lastPacket=0,lastPing=0,retryAt=0,outage=0;
    unsigned routeIndex=0,lastError=0;
    bool ready=false,missedBeijing=false,missedCloud=false;
    void newToken(){
        unsigned char secret[24];char key[49];
        randombytes_buf(secret,sizeof secret);
        token=sodium_bin2hex(key,sizeof key,secret,sizeof secret);
    }
    bool advance(bool inRoom){
        auto next=nextRoute(routeIndex,inRoom);
        if(!inRoom && (next==Beijing?missedBeijing:missedCloud))return false;
        if((routeIndex==Beijing)!=(next==Beijing))newToken();
        routeIndex=next;connect();return true;
    }
    void connect(){
        if(channel)channel->closed=true;
        channel=std::make_shared<Stream>();ready=false;
        channel->autoProxyFirst=(routeIndex==Gate) != bool(failures%2);
        lastPing=lastPacket=nowMs();
        channel->command("G39 "+token+" "+(code.empty()?requested:code));
        openChannel(channel,relayOrigin(routeIndex));
    }
    std::string pumpStream(std::unique_ptr<Room>& r){
        auto now=nowMs();
        for(;;){
            auto b=channel->take(true);
            if(b.empty())break;
            lastPacket=now;
            if(b[0]=='S'){
                if(!r||r->host||b.size()<21||b[5]!=slot)continue;
                if(r->autoDirect&&r->peers[0].fast.collect(b))continue;
                r->receiveState(b,now);continue;
            }
            if(b[0]>=1&&b[0]<seats){
                if(!r||!r->host||b.size()!=23||dropping[b[0]])continue;
                auto& peer=r->peers[b[0]];
                Bytes data(b.begin()+1,b.end());
                if(r->directAllowed(b[0])&&peer.fast.collect(data))continue;
                if(r->receiveInput(b[0],data,now))peer.relay=peer.connected=true;
                continue;
            }
            std::string text(b.begin(),b.end());
            if(text=="ERR MISSING"&&publicRelay()&&!r&&requested!="-"){
                if(routeIndex==Beijing)missedBeijing=true;else missedCloud=true;
                if((missedBeijing&&missedCloud)||now-created>=openLimit)return describe(text);
                routeIndex=routeIndex==Beijing?Cloud:Beijing;
                newToken();connect();return {};
            }
            if(text.rfind("ERR ",0)==0)return describe(text);
            if(text.rfind("OK ",0)==0){
                std::istringstream ss(text.substr(3));std::string actual;int id;
                if(!(ss>>actual>>id)||actual.size()!=6||actual.find_first_not_of("0123456789")!=std::string::npos||
                   id<0||id>=seats||(id==0)!=(requested=="-")||(id&&actual!=requested)||
                   (r&&(id!=slot||actual!=code)))return "房间已失效，请重新建房";
                if(!r){
                    r=std::make_unique<Room>();r->host=id==0;
                    r->autoDirect=publicRelay()&&preferDirect;
                    if(r->autoDirect)r->route.stun="stun.cloudflare.com";
                    if(r->host)r->team[0]=1;
                    slot=id;code=actual;
                }
                if(publicRelay())preferredRoute=routeIndex;
                ready=true;lastError=0;failures=0;outage=retryAt=0;status.clear();r->stream=channel;
                if(!r->host)r->peers[0].connected=r->peers[0].relay=true;
                else channel->command(r->fight||starting?"LOCK":"BACK");
            }else if(r&&r->host&&text.size()==6&&text.substr(0,5)=="LEFT "&&text[5]>='1'&&text[5]<='4'){
                const int i=text[5]-'0';
                if(!r->fight)r->resetPeer(i);
                dropping[i]=false;
            }else if(r&&r->host&&text=="LOCKED"&&starting){
                starting=false;
                if(!r->launch(now)){
                    channel->command("BACK");status="至少两人入队，所有队友在线才能出发";
                }
            }
        }
        // Mobile handovers can fail synchronously. Keep retrying for the
        // room's grace period even when several dials fail within a second.
        if(auto err=channel->error.load())lastError=err;
        if(!r&&now-created>=openLimit)return relayError(lastError);
        if(outage&&now-outage>=12000)return "网络中断超过 12 秒 · 请重新加入房间";
        if(!channel->running()||now-lastPacket>=(ready?5500:dialLimit)){
            if(!retryAt){
                channel->closed=true;ready=false;
                if(r&&!outage)outage=lastPacket;
                retryAt=now+std::min(1500u,350u*++failures);
            }
            status="正在重新连接中继…";
            if(now>=retryAt){
                retryAt=0;
                if(!advance(bool(r)))return describe("ERR MISSING");
            }
        }else if(ready&&now-lastPing>2200){
            channel->command("PING");lastPing=now;
        }
        if(r&&!r->host&&!r->local&&now-created>20000)return "房主没有响应，请重新加入";
        return {};
    }
    bool active()const{return !token.empty();}
    bool pending()const{return active()&&code.empty();}
    void end(){
        if(!active())return;
        if(channel){channel->command("LEAVE");channel->closed=true;}
        else {http.cancel();http.submit(endpoint,"LEAVE "+token,true);}
        *this=Match{};
    }
    void begin(std::string target){
        if(!post||endpoint.origin.empty()||sodium_init()<0)throw std::runtime_error("service");
        newToken();requested=target;
        created=nowMs();
        if(openChannel&&endpoint.access=="-"){routeIndex=publicRelay()&&target=="-"?preferredRoute:unsigned(Beijing);connect();}
    }
    void kick(Room& r,int i){
        if(i<=0||i>=seats||r.fight||!r.host)return;
        if(channel){
            if(ready&&r.team[i]){
                dropping[i]=true;channel->command("DROP "+std::to_string(i));r.resetPeer(i);
            }
            return;
        }
        dropping[i]=true;reply[i].clear();r.resetPeer(i);next=0;
    }
    std::string command(Room& r){
        auto gen=std::to_string(++seq);
        if(!r.host){
            auto& p=r.peers[0];bool mapped=false;
            if(p.identity.empty()&&reply[0].empty())reply[0]=p.link->invitation(mapped);
            return "GUEST "+token+" "+gen+" "+(!p.identity.empty()?"ACK":reply[0].empty()?"-":reply[0]);
        }
        locking=starting;
        std::string body="HOST "+token+" "+gen+(r.fight||locking?" 1":" 0");
        for(int i=1;i<seats;i++)if(!tags[i].empty()&&(dropping[i]||!reply[i].empty()))
            body+=" "+std::to_string(i)+" "+tags[i]+" "+(dropping[i]?"DROP":reply[i]);
        return body;
    }
    void syncHost(Room& r,std::istringstream& ss){
        std::string id[seats],offer[seats];int i;
        while(ss>>i){
            if(i<1||i>=seats||!id[i].empty()||!(ss>>id[i]>>offer[i])||id[i].size()!=16)
                throw std::invalid_argument("seat");
        }
        if(r.fight)return;
        for(i=1;i<seats;i++){
            auto& p=r.peers[i];
            if(tags[i]!=id[i]){
                if(!p.identity.empty())r.resetPeer(i);
                tags[i]=id[i];reply[i].clear();dropping[i]=false;
            }
            if(id[i].empty()||dropping[i])continue;
            if(offer[i]=="ACK"){
                reply[i].clear();
                if(p.identity.empty()||p.link->failed())kick(r,i);
            }else if(offer[i]!="-"){
                bool mapped=false;auto local=p.link->invitation(mapped);
                if(local.empty())continue;
                if(p.identity.empty()&&!r.pair(i,offer[i])){kick(r,i);continue;}
                reply[i]=local;
            }
        }
        if(locking&&starting){
            starting=false;next=0;
            for(i=1;i<seats;i++)if(!tags[i].empty()&&!r.team[i]){
                status="还有队友正在连接，请稍候";return;
            }
            if(!r.launch(nowMs()))status="至少两人在线才能出发";
        }
    }
    // On a service outage keep established P2P gameplay alive.
    std::string pump(std::unique_ptr<Room>& r){
        if(!active()||retired)return {};
        if(channel)return pumpStream(r);
        Time now=nowMs();
        std::string text;
        if(waiting&&http.read(text)){
            waiting=false;
            std::istringstream ss(text);
            std::string result;ss>>result;
            if(result!="OK"){
                if(text.empty()&&++failures<4){next=now+900;status="正在重连房间服务";return {};}
                if(r&&r->count()>=2&&text!="ERR EXPIRED"){
                    status="房间服务暂不可用，现有队员仍可战斗";starting=false;next=now+6000;return {};
                }
                if(r&&r->count()>=2&&(r->host||r->fight)){
                    retired=true;status="房间号失效，重新邀请需另建房间";return {};
                }
                return describe(text);
            }
            failures=0;status.clear();
            if(!r){
                std::string line;
                if(!(ss>>code>>slot)||code.size()!=6||code.find_first_not_of("0123456789")!=std::string::npos||
                   slot<0||slot>=seats||(requested=="-")!=(slot==0)||(slot&&requested!=code))return describe("");
                Route config;
                std::getline(ss,line);
                while(std::getline(ss,line))if(!line.empty()){
                    if(line=="DIRECT")status="中继暂不可用，尝试直连";
                    else if(!config.parse(line))return describe("");
                }
                r=std::make_unique<Room>();r->create(!slot,config);next=0;
            }else if(r->host)syncHost(*r,ss);
            else{
                std::string invite;ss>>invite;
                if(invite!="-"&&r->peers[0].identity.empty()&&!r->pair(0,invite))return "配对失败，请重新加入";
                if(!r->local&&r->peers[0].link->failed())return "直连失败，请配置中继后重试";
            }
        }
        if(!r&&now-created>20000)return describe("");
        if(r&&!r->host&&!r->local&&now-created>32000)return "连接房主超时，请重试或启用中继";
        if(!waiting&&now>=next){
            http.submit(endpoint,r?command(*r):"OPEN "+token+" "+requested+" "+endpoint.access);
            waiting=true;
            next=now+(!r?1000:r->fight?5000:r->host?850:r->local?4500:650);
        }
        return {};
    }
    void start(Room& r){
        if(channel){
            if(!ready||starting)return;
            if(r.count()<2){status="至少两人在线才能出发";return;}
            starting=true;channel->command("LOCK");return;
        }
        if(!active()||retired||failures){if(!r.launch(nowMs()))status="至少两人在线才能出发";return;}
        if(!starting){starting=true;next=0;}
    }
};
inline Match match;
}
