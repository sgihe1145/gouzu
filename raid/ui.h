// Included after the game's pixel sprite and control drawing helpers.
namespace raid {
using pixel::gold;
using pixel::cyan;
using pixel::black;
using pixel::paper;
using std::to_string;
constexpr uint32_t danger=0xff695a;
constexpr uint32_t colors[]={0xffcd71,0x5af0de,0xff8b9e,0xb6a0ff,0x9ce865};
constexpr const char* roles[]={"风路清弹","突进斩击","时缓控场","远距增伤","烈焰灼烧","全队减伤","破防增幅"};
inline void label(cairo_t* c,const std::string& s,float x,float y,float size,uint32_t rgb=paper,float a=1){
    draw_text(c,s,x,y,size,rgb,a,700,1,-1,-1,true);
}
inline void bar(cairo_t* c,float x,float y,float w,float h,float ratio,uint32_t color){
    rect(c,x-1,y-1,w+2,h+2,black,.95f);
    rect(c,x,y,w*std::clamp(ratio,0.f,1.f),h,color);
}
inline void tile(cairo_t* c,int a,float x,float y,float w,float h,bool lit=false,uint32_t color=gold){
    bool focusHere=a>=0&&focus==a;
    rect(c,x,y,w,h,lit?0x344655:0x0e1828,.94f);
    rect(c,x,y+h-4,w,4,color,lit||focusHere?1:.45f);
    rect(c,x,y,w,2,color,.4f);
    if(focusHere||lit){
        for(float edge:{x,x+w-4})rect(c,edge,y,4,h,color,focusHere?1:.45f);
        if(focusHere)pixel::kite(c,x+w/2,y,7,color,1);
    }
    if(a>=0)push_hit(x,y,w,h,HA_RAID,a);
}
inline void button(cairo_t* c,int a,float x,float y,float w,const std::string& s,bool lit=false,uint32_t color=gold){
    tile(c,a,x,y,w,56,lit,color);
    label(c,s,x+w/2,y+12,21,color);
}
inline std::string network(){
    return !route.host.empty()?"直连优先 · TURN 备用":!route.stun.empty()?"公网打洞":"局域网";
}
inline void showChoice(cairo_t* c){
    pixel::shade(c,0,0,1280,720,.45f,.94f);
    Enemy e;e.type=ET_REN;e.phaseId=BOSS_REN_1;e.animT=g.time;e.facing=-1;
    cairo_save(c);cairo_translate(c,307,443);cairo_scale(c,2.15,2.15);
    drawRenSprite(c,e,0,0,1,0);cairo_restore(c);
    label(c,"联 机 讨 伐",300,69,39,gold);
    label(c,"任禹翰   /   白焰王座",300,480,28);
    label(c,"2 — 5 人    ·    七位角色不可重复",300,543,20,cyan);
    label(c,"持续攻击破防，双人连携，靠近倒地队友救援",300,584,18);
    ui_panel(c,571,72,638,570,.94f,gold,6);
    if(online){
        if(match.pending()){
            label(c,match.requested=="-"?"正在创建房间":"正在加入 "+match.requested,890,244,30,gold);
            auto left=(match.channel?openLimit:20000)-(nowMs()-match.created);
            label(c,"正在连接 "+routeName(match.routeIndex),890,324,21,cyan);
            label(c,"第 "+to_string(match.failures+1)+" 次尝试　剩余 "+to_string(std::max<Time>(0,(left+999)/1000))+" 秒",890,373,18);
        }else if(typing){
            label(c,"输入房间号",890,102,26,gold);
            for(int i=0;i<6;i++){
                float x=654+i*82;
                rect(c,x,166,63,72,black,.84f);
                rect(c,x,235,63,3,i==int(digits.size())?cyan:gold,.9f);
                if(i<int(digits.size()))label(c,digits.substr(i,1),x+32,174,39,paper);
            }
            for(int i=0;i<10;i++)button(c,Digit+(i+1)%10,621+i%5*109,279+i/5*84,94,to_string((i+1)%10));
            button(c,Erase,621,459,158,"退格");
            button(c,PasteNumber,795,459,166,"粘贴房号");
            button(c,Submit,978,459,174,"加入",digits.size()==6,cyan);
            label(c,"输入房主分享的六位数字即可",889,560,19);
        }else{
            label(c,"在线组队",890,126,32,gold);
            button(c,CreateRoom,620,218,253,"创建房间",true);
            button(c,JoinRoom,899,218,253,"输入房间号",true,cyan);
            label(c,"房主创建房间，将房间号发给队友",890,319,22);
            label(c,"队友自动入座，开战后停止加入",890,364,19,cyan);
            if(publicRelay())button(c,Direct,620,405,540,preferDirect?
                "自动直连 · 开战后与对方互见 IP · 点击关闭":"仅服务器中继 · 点击开启直连",preferDirect,cyan);
            else label(c,endpoint.access=="-"?"服务器中继  ·  无需公网 IP 或 UDP 打洞":"自定义服务  ·  直连将交换网络地址",890,421,16);
            label(c,checkChannel?"正在检测 "+routeName(checkRoute)+"…":stunCheck?"正在检测公网映射…":
                endpoint.origin.empty()?"未配置服务 · 请先导入服主提供的地址":publicRelay()?routeName(preferredRoute)+" · 输入六位房间号即可加入":"已导入自定义房间服务",891,488,18,gold);
            button(c,Service,620,539,185,"自定义服务");
            button(c,CheckNetwork,819,539,155,(stunCheck||checkChannel)?"取消检测":"网络自测",bool(stunCheck||checkChannel),cyan);
            button(c,Mode,988,539,164,"手动连接",false,cyan);
        }
        button(c,Leave,32,639,143,match.pending()?"取消":"返回");
        return;
    }
    label(c,"手动连接",891,110,30);
    button(c,CreateRoom,619,182,253,"创建房间",true);
    button(c,JoinRoom,899,182,253,"加入房间",true,cyan);
    label(c,"先选线路，再建房或加入。双方需使用同一版游戏。",886,262,18);
    button(c,Toggle,619,324,300,network(),false,cyan);
    button(c,Import,937,324,215,"粘贴网络配置");
    label(c,"点击左侧切换局域网或公网打洞",886,409,19,gold);
    label(c,"公网通过 STUN 获取地址，受限网络可导入中继。",886,451,18);
    label(c,"TURN 主机 端口 临时用户名 临时密码",886,495,17,cyan);
    button(c,Mode,728,545,314,"返回在线组队",true,cyan);
    button(c,Leave,32,639,143,"返回");
}
inline void showLobby(cairo_t* c,Room& r){
    Time now=nowMs();
    rect(c,0,0,1280,720,black,.74f);
    draw_text(c,"白焰王座",60,29,33,gold,1,800);
    draw_text(c,(r.host?"房主  /  ":"队员  /  ")+(match.active()?routeName(match.routeIndex):network()),247,43,18,cyan,1,600);
    if(match.active())label(c,"房间  "+match.code,690,29,31,gold);
    label(c,to_string(r.count())+" / 5   集结",966,39,21);
    button(c,Leave,1082,24,144,"离开房间");
    for(int i=0;i<seats;i++){
        int id=r.team[i];float x=60+i*235;
        bool me=id&&i==r.local;
        tile(c,r.host&&i?Seat+i:-1,x,112,218,185,r.host&&seat==i,colors[i]);
        label(c,to_string(i+1)+"P"+(i?"":" · 房主")+(me?" · 你":""),x+109,120,18,colors[i]);
        std::string status;
        if(id){
            drawHeroSprite(c,heroes[id-1],x+109,223,i<3?1:-1,g.time,false,2.5f,1,false,0,0);
            label(c,HEROES[heroes[id-1]].name,x+109,231,21);
            int j=r.host?i:0;
            if((r.host&&!i)||(!r.host&&!me&&i))status="已入队";
            else status=!r.peers[j].fresh(now)?"连接中断":
                std::string(r.peers[j].relay?"中继  ":"直连  ")+to_string(r.peers[j].rtt)+" ms";
        }else{
            label(c,"+",x+109,165,40,colors[i],.6f);
            auto& p=r.peers[i];
            status=r.host&&!p.identity.empty()?(p.link->failed()?"失败 · 重置重试":"正在连接"):"等待队友";
        }
        if(r.host&&!id&&!match.tags[i].empty())status="正在连接";
        label(c,status,x+109,264,16,colors[i]);
    }
    if(match.active()){
        if(r.host){
            button(c,CopyCode,60,322,266,"复制房间号",false,cyan);
            button(c,ResetSeat,348,322,244,"移除 "+to_string(seat+1)+"P",false,danger);
            button(c,Start,957,322,261,match.starting?"正在锁房":"开始讨伐",r.count()>=2);
        }else label(c,r.local?"已加入  ·  选定角色后等待房主出发":"正在连接房主",640,333,22,cyan);
        label(c,!match.status.empty()?match.status:r.host?"分享六位房间号即可邀请好友，点击上方席位可以管理队员":"队伍集结后，由房主发起讨伐",640,402,19);
    }else if(r.host){
        button(c,CopyCode,60,322,247,"复制 "+to_string(seat+1)+"P 邀请码");
        button(c,PasteCode,324,322,235,"粘贴 "+to_string(seat+1)+"P 回码",false,cyan);
        button(c,ResetSeat,576,322,202,"重置此席位",false,danger);
        button(c,Start,957,322,261,"开始讨伐",r.count()>=2);
        label(c,"点击上方空位，单独发码给一名好友，再粘贴他的回码。换一个席位继续邀请。",640,402,19);
    }else{
        button(c,PasteCode,288,322,332,"粘贴房主邀请码",false,cyan);
        button(c,CopyCode,660,322,332,"复制我的回码");
        auto& p=r.peers[0];
        label(c,r.local?(p.fresh(now)?"已加入，选定角色后等待房主出发":"房主连接中断，请等待恢复或重新加入"):
              p.link->failed()?"连接失败，尝试切换公网或配置中继后重新入房":"粘贴房主发来的邀请，再将你的回码发给房主。",640,402,19);
    }
    for(int k=1;k<=choices;k++){
        float x=60+(k-1)*168;
        auto it=std::find(r.team.begin(),r.team.end(),k);
        bool used=it!=r.team.end(),mine=used&&it-r.team.begin()==r.local;
        uint32_t color=mine?cyan:used?0x8791a2:gold;
        tile(c,Pick+k,x,464,151,163,mine,color);
        drawHeroSprite(c,heroes[k-1],x+75,542,1,g.time,false,2.15f,1,false,0,0);
        label(c,HEROES[heroes[k-1]].name,x+75,551,20,color);
        label(c,roles[k-1],x+75,589,17,paper);
        if(used)label(c,to_string(1+it-r.team.begin())+"P",x+25,471,16,color);
    }
    if(now>=noticeUntil)label(c,"每人控制一位角色   /   选中即生效   /   不消耗剧情道具",640,655,18,cyan);
}
#include "effects.h"
inline void drawParty(cairo_t* c,const Room& room){
    const World& w=room.world;
    int local=room.local;
    auto now=nowMs();
    auto b=w.boss;
    if(w.chapter){
        cairo_save(c);cairo_translate(c,0,182-.78*206);cairo_scale(c,1,.78);
        if(w.sun>0){
            rect(c,64,166,84,80,cyan,.18f);
            rect_o(c,64,166,84,80,cyan,2);
            bar(c,67,248,78,4,w.sun/3.6f,cyan);
        }
        drawZonesFloor(c,280,w.seconds(),w.fields);
        drawZonesAir(c,280,w.seconds(),w.fields);
        cairo_restore(c);
    }
    Enemy e;e.type=ET_REN;e.animT=w.seconds();e.phaseId=BOSS_REN_1+w.phase()-1;e.facing=w.player[w.focus].p.x<w.boss.x?-1:1;
    e.hp=w.hp;e.maxHp=w.maximum;
    cairo_save(c);cairo_translate(c,b.x,b.y);cairo_scale(c,.82,.82);
    drawRenSprite(c,e,0,0,1,w.flash*5);cairo_restore(c);
    cairo_save(c);cairo_rectangle(c,54,56,532,245);cairo_clip(c);
    if(!w.chapter)warnings(c,w);
    else{
        cairo_translate(c,0,182-.78*206);cairo_scale(c,1,.78);
        for(auto& f:w.art)drawFxEntityPixel(c,f,280,w.seconds());
    }
    cairo_restore(c);
    if(w.assist>0&&w.starter>=0){
        auto p=w.player[w.starter].p;
        line(c,p.x,p.y-16,b.x,b.y-19,cyan,2,.84f);
        circ_o(c,p.x,p.y-14,21,cyan,2);
    }
    if(w.linkFx>0){
        float u=1-w.linkFx/.64f;
        for(int seat:{w.starter,w.partner}){
            Vec p=w.player[seat].p;
            Vec d=polar(seat==w.starter?.55f:-.55f);
            auto col=colors[seat];
            Vec x=b-d*95,y=b+d*95;
            line(c,x.x,x.y-22,y.x,y.y-22,col,17*(1-u),.78f);
            line(c,x.x,x.y-22,y.x,y.y-22,paper,6*(1-u),1);
            auto path=b+d*((seat==w.starter?1:-1)*(u*190-95));
            drawHeroSprite(c,w.hero(seat),path.x,path.y,seat==w.starter?1:-1,g.time,true,1.7f,1-u,true,col,.25f);
            line(c,p.x,p.y-14,b.x,b.y-22,col,2,1-u);
        }
        circ_o(c,b.x,b.y-22,85*u,cyan,3,1-u);
        glow_radial(c,b.x,b.y-22,110,paper,.95f*(1-u));
    }
    if(w.mark>0)for(int j=0;j<4;j++){
        auto x=b+polar(j*pi/2+.78f)*37;pixel::kite(c,x.x,x.y-19,3,cyan,.94f);
    }
    if(w.wind>0)for(int j=0;j<3;j++){
        float a=w.seconds()*6+j*2;
        ell_arc(c,b.x,b.y-4-j*9,36+j*4,7+j,a,a+2.8f,w.burn>0?danger:cyan,2,.85f);
    }
    if(w.burn>0||w.slow>0||w.weak>0)ell(c,b.x,b.y,39,9,w.burn>0?danger:cyan,.5f);
    for(int i=0;i<seats;i++)if(w.team[i]){
        const auto& f=w.player[i];auto p=room.display(i,now);
        auto hero=w.hero(i);bool live=f.hp>0;
        auto color=colors[i];auto fx=HEROES[hero].color;
        if(live)heroFX(c,w,i,p,i==local,!room.host&&i==local&&w.chapter&&!room.paused?&room.prediction:nullptr);
        if(w.shield>0&&live)circ_o(c,p.x,p.y-13,22,cyan,1,.9f);
        if(i==local){ell(c,p.x,p.y+1,16,5,color,.81f);pixel::kite(c,p.x,p.y-48,4,color,1);}
        if(!live){
            circ_o(c,p.x,p.y,39,cyan,1,.8f);
            rect(c,p.x-8,p.y-16,16,5,cyan);rect(c,p.x-2,p.y-22,5,16,cyan);
        }else drawHeroSprite(c,hero,p.x,p.y,p.x<b.x?1:-1,w.seconds(),f.walking,1.35,f.evade>0?.56f:1,false,0,f.hit*2);
        bar(c,p.x-14,p.y+5,28,2,live?f.hp/100:f.revive/1.5f,live?color:cyan);
        label(c,to_string(i+1)+"P",p.x,p.y-44,9,color);
    }
    for(auto& s:w.shots){
        if(w.chapter){
            Projectile p{};p.x=s.p.x;p.y=s.p.y+10;p.kind=ProjKind(s.kind);
            p.fromPlayer=s.kind<PK_ENEMY_BULLET;p.radius=p.fromPlayer?7:5;
            p.color=p.fromPlayer?cyan:danger;
            drawProjectilePixel(c,p,0,w.seconds());continue;
        }
        circ(c,s.p.x,s.p.y,5.5f,0x8e2132);
        pixel::kite(c,s.p.x,s.p.y,6,danger,1);
        pixel::kite(c,s.p.x,s.p.y,3,paper,1);
    }
}
inline void showBattle(cairo_t* c,Room& r){
    auto& w=r.world;auto& mine=w.player[r.local];
    rect(c,0,0,1280,720,black,.42f);
    cairo_save(c);cairo_scale(c,2,2);
    rect(c,57,67,526,231,black,.46f);
    for(int y:{67,297})line(c,57,y,583,y,gold,1,.65f);
    for(int x:{57,583})line(c,x,67,x,297,gold,1,.65f);
    for(int i=0;i<=10;i++)for(int j=0;j<=5;j++)pixel::kite(c,60+i*52,67+46*j,1.6,gold,.44f);
    drawParty(c,r);cairo_restore(c);
    pixel::shade(c,0,0,1280,134,1,.3f);
    static constexpr const char* phaseNames[]={"王权","烛龙","完全版审判","王座崩塌"};
    label(c,w.chapter?"任禹翰 · "+std::string(phaseNames[w.chapter-1]):"任禹翰   /   "+to_string(w.phase())+" 阶",122,18,w.chapter?19:22,gold);
    bar(c,238,22,711,14,w.white/w.maximum,paper);
    rect(c,238,22,711*w.hp/w.maximum,14,0xe04e59);
    for(int j=1;j<10;j++)rect(c,238+j*71,22,2,14,black,.8f);
    label(c,to_string(int(std::ceil(100*w.hp/w.maximum)))+"%",1001,14,19);
    bar(c,238,42,711,4,w.weak>0?w.weak/3.3f:w.poise,w.weak>0?cyan:gold);
    label(c,to_string(int(w.seconds()))+" 秒",1099,14,19,gold);
    button(c,Leave,1157,7,109,r.host?"回房":"离开");
    if(r.stream){
        int direct=0;
        for(auto& p:r.peers)direct+=p.fast.live(nowMs());
        std::string path=r.host?"UDP "+to_string(direct)+"/"+to_string(w.size-1):
            (direct?"UDP  ":"中继  ")+to_string(r.peers[0].rtt)+" ms";
        label(c,path,1103,67,15,cyan);
    }
    std::string hint;
    if(w.assist>0){
        hint=w.starter<0?"破防  /  两人先后按连携":
            w.starter==r.local?"已发起连携  /  等待队友":to_string(w.starter+1)+"P 发起连携  /  立即接招";
        bar(c,502,97,276,5,w.assist/(w.starter<0?3.3f:1.6f),cyan);
    }else if(w.linkFx>0)hint="合击  /  逆鳞碎裂";
    else if(w.weak>0)hint="破防  /  全力进攻";
    else if(w.countAlive()<w.size)hint="靠近倒地队友 1.5 秒救援";
    else if(w.sun>0)hint="烛龙白焰  /  一人进入左侧蓝色掩体";
    else if(w.chapter==4&&w.guard)hint="逆鳞  /  村正连斩后开大，或两人接力破防";
    else if(w.chapter==3&&w.guard&&w.slow>0)hint="时间零  /  趁时间恢复前近身连斩";
    else if(w.chapter&&w.warning>0&&w.action>=0){
        static constexpr const char* moves[]={"王权 · 重压","扇形刃雨","王权 · 震地","烛龙吐息","白焰坠落","焰潮","完全版 · 审判","昆古尼尔","王座崩塌"};
        hint=moves[w.action];
    }
    else if(!w.chapter&&w.warning>0){
        const char* moves[]={"王权 · 重压","扇形刃雨","烛龙 · 贯穿","白焰 · 火雨","逆鳞 · 横斩"};
        hint=moves[w.pattern];
    }
    if(!hint.empty())label(c,hint,640,57,22,w.warning>0?gold:cyan);
    if(mine.finisher>0||mine.power>0||mine.perfect>0){
        int id=w.hero(r.local);
        label(c,mine.finisher>0?HEROES[id].skills[2].name:mine.perfect>0?"完美闪避":HEROES[id].skills[0].name,213,66,20,HEROES[id].color);
    }
    pixel::shade(c,0,590,1280,130,.12f,.98f);
    float x=g.joyHeld?g.joyOriginX:113,y=g.joyHeld?g.joyOriginY:626;
    if(g.input.last==Device::Touch||g.joyHeld){
        circ(c,x,y,64,black,.54f);circ_o(c,x,y,63,paper,2,.75f);
        circ(c,x+g.joyX*48,y+g.joyY*48,20,cyan,.6f);
    }
    int j=0;
    for(int i=0;i<seats;i++)if(w.team[i]){
        float px=204+117*j++;
        label(c,to_string(i+1)+"P "+HEROES[w.hero(i)].name,px+55,611,17,colors[i]);
        bar(c,px+4,643,103,5,w.player[i].hp/100,colors[i]);
        if(i==r.local)bar(c,px+4,655,103,4,mine.energy/90,cyan);
    }
    label(c,"你  /  "+to_string(r.local+1)+"P    "+roles[w.team[r.local]-1]+"    体力 "+to_string(int(mine.energy))+" / 90",484,673,18,cyan);
    auto key=[&](int x,int k,HitAction a,int arg,const std::string& s,bool ready){
        uint32_t rgb=ready?gold:0xb3bfd6;
        circ(c,x,649,49,black,.87f);circ_o(c,x,649,48,rgb,2);
        label(c,s,x,626,19,rgb);
        label(c,action_prompt(k),x,654,14,paper);
        draw_ui_hit_circle(x,649,51,a,arg);
    };
    if(w.assist>0){
        bool ready=w.starter!=r.local;
        circ(c,1193,516,49,black,.9f);
        circ_o(c,1193,516,48,cyan,3);
        label(c,ready?"连携":"待接",1193,490,21,cyan);
        label(c,action_prompt(K_S2),1193,521,15,paper);
        if(ready)draw_ui_hit_circle(1193,516,52,HA_SKILL,2);
    }
    key(851,K_DODGE,HA_DODGE,0,"闪避",mine.energy>=30);
    key(965,K_S1,HA_SKILL,1,mine.cd>0?to_string(int(ceilf(mine.cd)))+" 秒":"战技",mine.cd<=0);
    key(1079,K_S3,HA_SKILL,3,w.chapter?(mine.ultCd>0?to_string(int(ceilf(mine.ultCd)))+" 秒":"绝技"):(mine.charge>=100?"绝技":to_string(int(mine.charge))+"%"),w.chapter?mine.ultCd<=0:mine.charge>=100);
    key(1193,K_ATTACK,HA_BASIC,0,"攻击",true);
    if(w.victory||r.paused){
        ui_panel(c,331,261,618,181,.96f,gold,6);
        std::string result=w.victory==1?"王座崩裂":w.seconds()>=600?"白焰吞城":"全队倒下";
        const auto since=match.outage?match.outage:r.host?r.stalled:-1;
        std::string reason=match.outage?"正在重连中继":r.missing?to_string(r.missing+1)+"P 连接中断":"失去房主连接";
        std::string grace="连接恢复后自动继续";
        if(since>0){
            int remaining=int(std::clamp<Time>((12999-(nowMs()-since))/1000,0,12));
            grace=(match.outage?"自动重连剩余 ":"等待队友剩余 ")+to_string(remaining)+" 秒";
        }
        label(c,w.victory?result:reason,640,285,32,gold);
        label(c,w.victory?"用时 "+to_string(int(w.seconds()))+" 秒    /    破防 "+to_string(w.breaks)+" 次":"战斗已暂停，等待网络恢复",640,344,20);
        label(c,w.victory?(r.host?"点击右上角回房，再次挑战":"等待房主回房，或从右上角离开"):grace,640,391,18,cyan);
    }
}
inline void draw(cairo_t* c){
    pixel::scene(c,SC_THRONE);
    if(!room)showChoice(c);
    else if(!room->fight)showLobby(c,*room);
    else showBattle(c,*room);
    if(nowMs()<noticeUntil){
        float y=fighting()?480:656;
        rect(c,193,y-6,895,43,black,.96f);
        label(c,message,640,y,20,gold);
    }
}
}
