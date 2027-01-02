#pragma once
#include "online.h"

namespace raid {
enum Action { Open,Leave,CreateRoom,JoinRoom,CopyCode,PasteCode,ResetSeat,Start,Import,Toggle,
              Mode,Service,Submit,Erase,PasteNumber,CheckNetwork,Direct,HuntNext,PathNext,Seat=20,Pick=30,Digit=40 };
inline bool active=false,online=true,typing=false;
inline std::string digits;
inline std::unique_ptr<Room> room;
inline Route route;
inline std::unique_ptr<Link> stunCheck;
inline Channel checkChannel;
inline Time checkStart=0;
inline unsigned checkRoute=0,checkAttempt=0;
inline void probeRelay(){
    if(checkChannel)checkChannel->closed=true;
    checkStart=nowMs();
    checkChannel=std::make_shared<Stream>();
    checkChannel->autoProxyFirst=checkRoute==Gate;
    checkChannel->command("CHECK");
    openChannel(checkChannel,relayOrigin(checkRoute));
}
inline void stopCheck(){
    if(checkChannel){checkChannel->closed=true;checkChannel.reset();}
    stunCheck.reset();checkStart=0;
}
inline int seat=1,focus=CreateRoom;
inline std::string message;
inline Time noticeUntil=0,confirmUntil=0;
inline int confirming=-1;
inline bool confirm(int action,Time t){
    if(confirming==action&&t<=confirmUntil){confirmUntil=0;return true;}
    confirming=action;confirmUntil=t+2500;return false;
}
inline bool (*copyClip)(const std::string&)=nullptr;
inline std::string (*pasteClip)()=nullptr;
inline bool fighting(){return room&&room->fight;}
inline void say(const std::string& s){message=s;noticeUntil=nowMs()+4400;}
inline void syncPage(){
    auto state=fighting()?GS_PLAY:GS_HELP;
    if(g.state!=state){
        release_inputs();g.hits.clear();g.state=state;g.bossActive=fighting();
        noticeUntil=confirmUntil=0;
    }
}
inline void close(){
    stopCheck();
    match.end();typing=false;digits.clear();room.reset();route={};active=false;g.bossActive=false;release_inputs();g.hits.clear();start_title();
}
inline void action(int a){
    if(a==Open){
        active=true;focus=CreateRoom;syncPage();return;
    }
    if(!active)return;
    Time now=nowMs();
    if(a==Leave){
        if(typing||match.pending()){
            match.end();typing=false;digits.clear();noticeUntil=0;focus=CreateRoom;return;
        }
        if(room&&(room->fight?!room->world.victory:room->count()>=2)&&!confirm(Leave,now)){
            say(fighting()&&room->host?"再按一次，结束本局并带全队回房":"再按一次，离开房间");return;
        }
        if(!room){close();return;}
        if(room->host&&fighting()){room->back();match.next=0;syncPage();focus=Start;}
        else{match.end();room.reset();focus=CreateRoom;syncPage();}
        confirmUntil=noticeUntil=0;return;
    }
    if(fighting())return;
    try{
        if(!room){
            if(match.pending())return;
            if(a==CheckNetwork&&online&&!typing){
                if(stunCheck||checkChannel){stopCheck();noticeUntil=0;return;}
                if(openChannel&&endpoint.access=="-"){
                    checkAttempt=0;checkRoute=Beijing;
                    probeRelay();noticeUntil=0;return;
                }
                Route test;test.stun="stun.cloudflare.com";
                stunCheck=test.make(false);checkStart=now;noticeUntil=0;
                return;
            }
            if(stunCheck||checkChannel)stopCheck();
            if(a==Direct){preferDirect=!preferDirect;noticeUntil=0;return;}
            if(a==Mode){online=!online;focus=CreateRoom;noticeUntil=0;return;}
            if(online){
                if(a==Service){
                    if(pasteClip&&endpoint.set(pasteClip()))say("服务地址已导入，本次运行有效");
                    else say("请先复制可信的 HTTPS 服务地址");
                    return;
                }
                if(a==JoinRoom){typing=true;digits.clear();focus=Digit+1;noticeUntil=0;return;}
                if(typing){
                    if(a>=Digit&&a<=Digit+9&&digits.size()<6)digits+=char('0'+a-Digit);
                    if(a==Erase&&!digits.empty())digits.pop_back();
                    if(a==PasteNumber&&pasteClip){
                        auto s=pasteClip();
                        if(s.size()==6&&s.find_first_not_of("0123456789")==std::string::npos)digits=s;
                        else say("剪贴板中需要六位数字");
                    }
                    if(a!=Submit)return;
                    if(digits.size()!=6){say("请输入六位房间号");return;}
                }
                if(a==CreateRoom||a==Submit){
                    if(endpoint.origin.empty()){say("尚未设置房间服务，请先导入服务地址");return;}
                    match.begin(a==CreateRoom?"-":digits);typing=false;focus=Leave;noticeUntil=0;
                }
                return;
            }
            if(a==Toggle){
                bool local=route.stun.empty()&&route.host.empty();route={};
                if(local)route.stun="stun.cloudflare.com";
                noticeUntil=0;
            }else if(a==Import){
                if(!pasteClip||!route.parse(pasteClip()))say("复制配置后再点导入，格式见下方");
                else say("网络配置已载入，仅本次联机有效");
            }else if(a==CreateRoom||a==JoinRoom){
                auto next=std::make_unique<Room>();
                next->create(a==CreateRoom,route);
                room=std::move(next);seat=room->host?1:0;focus=CopyCode;noticeUntil=0;
            }
            return;
        }
        auto& r=*room;
        auto& p=r.peers[seat];
        if(a==HuntNext&&r.host&&!match.starting){r.selection=(r.selection+1)%3;return;}
        if(a==PathNext&&r.team[r.local]){
            int hero=heroes[r.team[r.local]-1];int& path=g.save.orbPath[hero];
            path=(path+1)%3;r.mine=Build::from(g.save,hero);write_save(g.save);return;
        }
        if(a>=Seat+1&&a<Seat+seats&&r.host){seat=a-Seat;noticeUntil=0;}
        if(a>=Pick+1&&a<=Pick+choices){
            int id=a-Pick;
            if(!r.host&&!r.local){say("连入房间后可以选角");return;}
            if(r.team[r.local]==id)return;
            if(std::find(r.team.begin(),r.team.end(),id)!=r.team.end()){say("该角色已被队友选中");return;}
            if(r.host)r.choose(0,id);
            else{r.want=id;++r.revision;}
        }
        if(a==CopyCode&&match.active()){
            say(copyClip&&copyClip(match.code)?"已复制六位房间号":"无法写入剪贴板");return;
        }
        if(a==CopyCode){
            bool mapped=false;
            auto s=p.link->invitation(mapped);
            if(s.empty())say("正在收集网络地址，请稍后再点复制");
            else if(!copyClip||!copyClip(s))say("无法写入剪贴板");
            else if(!mapped&&!route.stun.empty()&&route.host.empty())say("已复制，未取得公网映射。跨网失败时请配置中继");
            else say(r.host?"已复制 "+std::to_string(seat+1)+"P 邀请码，只发给该席位的好友":"已复制回码，发给房主并等他粘贴");
        }else if(a==PasteCode){
            if(!p.identity.empty()){say("本席位已配对，换人请先重置");return;}
            auto s=pasteClip?pasteClip():std::string();
            auto first=s.find_first_not_of(" \r\n\t");
            if(first!=std::string::npos)s=s.substr(first,s.find_last_not_of(" \r\n\t")-first+1);
            if(!r.pair(seat,s))say(r.host?"需要这位队友的回码，请勿重复使用":"请复制房主单独发给你的邀请码");
            else say(r.host?"已收回码，正在连接":"已收邀请，请把你的回码发给房主");
        }else if(a==ResetSeat&&r.host){
            if(r.team[seat]&&!confirm(ResetSeat+100*seat,now)){say("再点一次，移除此队友并更新邀请码");return;}
            if(match.active())match.kick(r,seat);else r.resetPeer(seat);
            confirmUntil=0;say("席位已重置，可重新邀请");
        }else if(a==Start&&r.host){
            for(int i=1;i<seats;i++)if(r.team[i]){
                if(!(r.peers[i].action&growthProtocol)&&r.selection!=Throne){say("新讨伐需要全队更新至 4.0");return;}
                if((r.peers[i].action&growthProtocol)&&r.peers[i].profileHero!=r.team[i]){say("同步装备中，请稍后出发");return;}
            }
            r.mine=Build::from(g.save,heroes[r.team[0]-1]);
            if(match.active())match.start(r);
            else if(!r.launch(now))say("至少两人入队，所有队友在线才能出发");
        }
        syncPage();
    }catch(const std::exception&){say("连接初始化失败，请检查网络或更换线路");}
}
inline bool numberKey(int k,bool down){
    if(!active||!typing)return false;
    if(k>='0'&&k<='9'){if(down)action(Digit+k-'0');return true;}
    if(k==8||k==13){if(down)action(k==8?Erase:Submit);return true;}
    return false;
}
inline void update(float dt){
    g.time+=dt;
    if(fighting()&&g.keyPressed[K_TOGGLE_BTN]){
        g.save.screenButtons=!g.save.screenButtons;
        write_save(g.save);
    }
    if(g.keyPressed[K_CANCEL]){action(Leave);return;}
    if(!fighting()){
        std::vector<int> opts;
        for(auto& h:g.hits)if(h.action==HA_RAID)opts.push_back(h.arg);
        if(!opts.empty()){
            auto it=std::find(opts.begin(),opts.end(),focus);
            int d=(g.keyPressed[K_RIGHT]||g.keyPressed[K_DOWN])-(g.keyPressed[K_LEFT]||g.keyPressed[K_UP]);
            focus=opts[(it-opts.begin()+int(opts.size())+d)%opts.size()];
            if(g.keyPressed[K_CONFIRM]){action(focus);return;}
        }
    }
    if(checkChannel){
        auto data=checkChannel->take(true);
        auto elapsed=nowMs()-checkStart;
        if(std::string(data.begin(),data.end())=="PONG"){
            if(publicRelay())preferredRoute=checkRoute;
            say(routeName(checkRoute)+"可达 · 建连用时 "+std::to_string(elapsed)+" ms");
            stopCheck();
        }else if(!data.empty()||checkChannel->failed||elapsed>=dialLimit){
            if(publicRelay()&&++checkAttempt<RouteCount){checkRoute=nextRoute(checkRoute,false);probeRelay();}
            else {
                say(relayError(checkChannel->error.load()));noticeUntil=nowMs()+15000;
                stopCheck();
            }
        }
    }
    if(stunCheck){
        bool mapped=false;
        stunCheck->invitation(mapped);
        if(mapped||stunCheck->failed()||nowMs()-checkStart>=8500){
            stopCheck();
            say(mapped?"已取得公网映射，可尝试直连":"未取得公网映射，可试局域网或中继");
        }
    }
    if(match.active()){
        bool opening=!room;
        std::string error;
        try{error=match.pump(room);}catch(const std::exception&){error="连接失败，请重新组队";}
        if(!error.empty()){
            match.end();room.reset();syncPage();focus=CreateRoom;say(error);noticeUntil=nowMs()+15000;return;
        }
        if(opening&&room){focus=room->host?Start:Pick+1;seat=room->host?1:0;g.hits.clear();}
        syncPage();
    }
    if(!room)return;
    if(!room->fight&&room->team[room->local])
        room->mine=Build::from(g.save,heroes[room->team[room->local]-1]);
    auto& d=g.input;
    Vec v{g.joyX+d.lx+g.keyDown[K_RIGHT]-g.keyDown[K_LEFT]+d.padHeld[15]-d.padHeld[14],
          g.joyY+d.ly+g.keyDown[K_DOWN]-g.keyDown[K_UP]+d.padHeld[13]-d.padHeld[12]};
    unsigned b=(g.keyPressed[K_ATTACK]||g.keyDown[K_ATTACK]||d.padAttack||d.mouseAttack)?fire:0;
    if(g.keyPressed[K_DODGE])b|=roll;
    if(g.keyPressed[K_S1])b|=skill;
    if(g.keyPressed[K_S3])b|=ultimate;
    if(g.keyPressed[K_S2])b|=chain;
    Vec aim{d.rx,d.ry};
    if((d.mouseAim||d.mouseAttack)&&room->fight&&room->world.chapter){
        Vec p=arenaPoint(room->display(room->local,nowMs()));
        aim={g.mouseX-(160+2*(p.x-partyCamera)),g.mouseY-2*(p.y-14)};
        aim=aim.len()<12?Vec{}:aim.unit();
    }
    d.mouseAim=false;
    auto& w=room->world;
    const int local=room->local;
    bool wasReady=w.canAnswer(local);
    auto player=w.player[local];
    int before=w.victory,cut=w.cut,chapter=w.chapter;
    float fx=w.linkFx,warning=w.warning;
    unsigned response=room->confirmed;
    try{room->poll(nowMs(),{v.unit(),b,aim});}
    catch(const std::exception&){match.end();room.reset();syncPage();say("连接已中断，请重新建房");return;}
    if(room->claim(g.save))write_save(g.save);
    syncPage();
    if(!room->host&&room->confirmed==room->revision&&response!=room->confirmed&&
       room->want&&room->team[room->local]!=int(room->want))say("该角色已被队友选中");
    if(!fighting()||room->paused)return;
    if(w.cut){
        if(chapter!=w.chapter)audio_sfx(SFX_CALL);
        else if(cut>63&&w.cut<=63)audio_sfx(SFX_BOOM);
        return;
    }
    auto& after=w.player[room->local];
    if(!wasReady&&w.canAnswer(room->local))audio_sfx(SFX_CALL);
    if(w.enhanced&&player.touch.serial!=after.touch.serial&&after.touch.age<.16f)
        audio_sfx(touch_sound(w.hero(room->local),after.touch.weight));
    if(!before&&w.victory)audio_sfx(w.victory==1?SFX_CLEAR:SFX_GAMEOVER);
    else if(fx<=0&&w.linkFx>0)audio_sfx(SFX_BOOM);
    else if(warning<=0&&w.warning>0)audio_sfx(SFX_BLIP);
    else if(after.perfect>player.perfect)audio_sfx(SFX_SWITCH);
    else if(after.hp<player.hp)audio_sfx(SFX_HURT);
    else if(after.finisher>player.finisher)audio_sfx(SFX_BOOM);
    else if(after.power>player.power)audio_sfx(SFX_SKILL);
    else if(after.evade>player.evade&&after.evade>0)audio_sfx(SFX_DODGE);
    else if(after.swing>player.swing)audio_sfx(SFX_ATTACK);
}
}
