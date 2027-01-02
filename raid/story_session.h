// Host-only adapter to the original campaign functions in game.cpp.
namespace raid {
struct CampaignScope {
    StorySession& s;
    CampaignScope(StorySession& session,World& w):s(session){
        std::swap(g,s.game);s.view=&w;live=&s;
    }
    ~CampaignScope(){s.select(-1);s.view=nullptr;live=nullptr;std::swap(g,s.game);}
};
#include "hunt_logic.h"
#include "field_aid.h"
static void nextPhase(World& w){
    if(w.chapter){
        if(w.dropLife>0){w.dropLife=0;live->nextDrop=9;}
        if(w.enhanced){
            w.cut=World::cutLength;
            g.texts.clear();g.slowmoT=0;
            live->nextDrop=std::max(7.f,live->nextDrop);
        }else each_target([]{g.sharedHp=std::min(100.f,g.sharedHp+18);sync_shared_hp();});
    }
    ++w.chapter;
    live->redSeat=-1;g.redQteActive=false;g.redQteEnemyId=-1;g.redQteCd=6.f;
    g.stageIdx=w.stage();g.sceneId=w.scene();
    w.second=-1;w.echo=0;w.caller=-1;w.counter=0;live->nextEcho=3.3f;live->lastCaster=-1;
    g.fxs.clear();
    spawn_boss_phase(w.phaseId());
    auto& e=g.enemies.front();
    e.y=206;
    float scaling=w.size*(.87f+.055f*w.size);
    if(w.expanded){
        int close=0;
        for(int j=0;j<seats;j++)if(w.team[j]&&(w.hero(j)==H_CSJ||w.hero(j)==H_LJZ||w.hero(j)==H_QYD))++close;
        // Melee teams need more recovery after contact. Every composition can
        // invite a boss strike and let a partner punish the recovery.
        if(!close||close==w.size)scaling*=.94f;
        scaling*=1+.065f*w.tier;
        if(w.hunt!=Throne)scaling*=w.size==2?1.09f:1.19f;
    }
    if(w.enhanced){
        float allies=w.size-2;
        scaling*=1+.027f*allies+.022f*w.tier;
        if(w.hunt==Throne)scaling*=1.10f+.032f*allies;
        if(w.cut)e.spawnT=.32f;
    }
    e.maxHp=std::min(16000.f,e.maxHp*scaling);
    w.white=w.maximum=w.hp=e.lossHp=e.hp=e.maxHp;
    w.boss=screenPoint(e.x,e.y);
    w.guard=true;w.assist=w.linkFx=w.weak=w.poise=0;
    w.starter=w.partner=-1;
}
static void relayStrike(World& w,Enemy& e,int i){
    if(w.detailed){
        if(cur_hero().cd[1]>0||w.linkFx>0)return;
        if(w.assist<=0){w.starter=-1;w.assist=1.6f;}
    }
    if(w.assist<=0||w.starter==i)return;
    if(w.starter<0||!w.alive(w.starter)){
        w.starter=i;w.assist=std::min(w.assist,1.6f);return;
    }
    w.partner=i;w.linkFx=.64f;w.assist=0;
    // A real second player supplies the follow-up. No roster swap or global pause.
    if(!e.duel.broken&&(!w.detailed||w.weak>0)){
        if(w.hunt==Thunder&&w.chapter==2)exposeCable(w,e);
        else break_guard(e);
    }
    if(w.detailed){
        for(int j:{w.starter,i}){
            auto& h=g.heroes[w.hero(j)];
            const auto& build=w.builds[j];
            live->select(j);
            h.cd[1]=h.cdMax[1]=std::max(8.f,chain_cooldown()-(build.path==2&&build.rank?1.8f+.32f*build.rank:0));
            h.invuln=std::max(h.invuln,.45f);
        }
    }
    live->select(i);
    g.castingSkill=w.detailed;
    combo_execute_edge(w.hero(w.starter),w.hero(i),w.detailed?1:0);
    g.castingSkill=false;
    float aid=6;
    for(int j:{w.starter,i})if(w.builds[j].path==2&&w.builds[j].rank)aid+=1.5f+.35f*w.builds[j].rank;
    if(w.enhanced)aid*=1-.12f*(w.size-2);
    for(int j=0;j<seats;j++)if(w.alive(j)){
        live->select(j);heal_active(aid);
    }
    live->select(i);
}
static void playerStep(World& w,const Orders& in,int i,float dt){
    live->select(i);
    auto& p=w.player[i];auto& h=cur_hero();
    g.hurtInvuln=std::max(0.f,g.hurtInvuln-dt);
    g.joyX=in[i].direction.x;g.joyY=in[i].direction.y;
    g.input.rx=in[i].aim.x;g.input.ry=in[i].aim.y;
    auto b=in[i].buttons;
    auto& boss=g.enemies.front();
    const auto& build=w.builds[i];
    float previousHp=boss.hp;
    const bool targeted=g.redQteActive&&live->redSeat==i;
    const bool pendingRed=g.redQteActive;
    g.redQteActive=targeted;
    if((b&roll)&&!g.dodging&&g.stamina>=DODGE_COST){
        p.dashStart={g.playerX,g.playerY};
        do_dodge();
        if(g.dodging){
            p.dashAge=0;
            if(build.rank&&build.path==1){
                h.cd[0]=std::max(0.f,h.cd[0]-.48f-.065f*build.rank);
                g.stamina=std::min(MAX_STAMINA,g.stamina+3+.55f*build.rank);
            }
        }
        if(targeted&&!g.redQteActive){
            p.perfect=PERFECT_DODGE_SLOWMO;
            p.castStart=p.dashStart;p.finisher=1.65f;live->redSeat=-1;
        }
    }
    if(!targeted)g.redQteActive=pendingRed;
    Vec start{g.playerX,g.playerY};
    float old=h.cd[0];
    if(b&skill)cast_skill(0);
    if(h.cd[0]>old||(p.recast>0&&g.story.recastT<=0&&(b&skill))){
        p.power=.42f;p.castStart=start;
        if(g.active==H_CSJ&&boss.phaseId==BOSS_REN_1&&
           dist2(g.playerX,g.playerY,boss.x,boss.y)<100)break_guard(boss);
    }
    if((b&ultimate)&&h.cd[2]<=0){
        cast_skill(2);
        if(h.cd[2]>0){p.finisher=1.65f;p.castStart=start;}
    }
    if(b&chain)relayStrike(w,boss,i);
    if((b&fire)&&h.atkCd<=0){
        float before=boss.hp;
        basic_attack();
        p.swing=.21f;p.contact=boss.hp<before;
    }
    if(p.power>=.42f||p.finisher>=1.65f)live->lastCaster=i;
    if(boss.hp<previousHp||(b&fire&&p.contact&&p.swing>=.21f)||
       ((b&chain)&&w.linkFx>=.63f))answer(w,boss,i);
    move_fighter(dt);
    update_story_combat(dt);
    p.attack=h.atkCd;p.combo=h.comboStep;p.cd=h.cd[0];p.ultCd=h.cd[2];
    p.charge=100*std::clamp(1-h.cd[2]/std::max(.01f,h.cdMax[2]),0.f,1.f);
    p.walking=g.playerMoving;
    g.input.rx=g.input.ry=0;
}
static void exportScene(World& w,const Enemy& e){
    w.hp=std::max(0.f,e.hp);w.boss=screenPoint(e.x,e.y);
    w.guard=!e.duel.broken;
    w.sun=w.hunt==Throne&&w.chapter==2&&w.guard?std::max(0.f,3.6f-e.duel.age):0;
    w.slow=g.timeZeroT;w.flash=e.flash;w.mark=e.scanT;w.burn=e.burnT;w.shield=g.barrierT;
    w.opening=e.openingT;w.feeders=e.feeders;w.exposed=e.exposed;
    w.mirrorHero=e.mirrorHero;w.mirrorCount=e.mirrorCount;
    w.score=e.score;w.punish=e.recover;
    w.action=e.act;w.warning=e.score.left;
    w.redTarget=g.redQteActive?live->redSeat:-1;w.redTime=g.redQteActive?g.redQteT:0;
    w.spawn=e.spawnT;w.guardPulse=e.duel.pulse;w.guardStep=e.duel.step;
    w.executing=e.actStep;w.actTime=e.actT;w.overclock=g.overclockT;
    if(e.act>=0&&e.act<=8&&!e.actStep){
        constexpr float lead[]={.65f,.55f,.72f,.95f,.55f,.65f,.9f,.4f,.3f};
        w.warning=std::max(0.f,lead[e.act]-e.actT);
    }
    if(w.hunt!=Throne&&e.act>=13&&e.act<=22&&!e.actStep){
        constexpr float times[]={.56f,.72f,.62f,.85f,.42f,.65f,.88f,.65f,.32f,.72f};
        w.warning=std::max(0.f,times[e.act-13]-e.actT);
    }
    w.numbers.clear();
    if(w.expanded)for(auto& t:g.texts)if(t.kind)w.numbers.push_back(t);
    w.shots.clear();w.fields.clear();w.art.clear();
    // Always send hostile entities before cosmetic detail. Projectiles and
    // delayed floor attacks are drawn by the campaign renderers on both ends.
    for(bool friendly:{false,true}){
        for(auto& p:g.projs)if(!p.dead&&p.delay<=0&&p.fromPlayer==friendly&&w.shots.size()<80)
            w.shots.push_back({screenPoint(p.x,p.y),{},p.kind,p.angle!=0?p.angle:std::atan2(p.vy,p.vx)});
        for(auto& z:g.zones)if(!z.dead&&z.fromPlayer==friendly&&w.fields.size()<12)
            w.fields.push_back(z);
    }
    for(bool important:{true,false}){
        for(auto it=g.fxs.rbegin();it!=g.fxs.rend()&&w.art.size()<24;++it){
            const auto& f=*it;
            if(f.dead||f.delay>0||f.kind==FXK_TEXT||f.kind==FXK_AFTERIMAGE)continue;
            bool priority=f.kind==FXK_LINE_WARN||f.kind==FXK_CIRCLE_WARN||f.kind==FXK_BEAM;
            if(important==priority)w.art.push_back(f);
        }
    }
}
static void stepCampaign(StoryPtr& ptr,World& w,const Orders& in){
    if(w.victory)return;
    if(!ptr)ptr=std::make_shared<StorySession>();
    auto& s=*ptr;
    CampaignScope scope(s,w);
    constexpr float dt=1.f/60;
    if(!w.frame){
        if(w.enhanced)g.rngState^=w.hostSeed;
        g.state=GS_PLAY;g.sharedMaxHp=100;g.arenaL=344;g.arenaR=856;
        g.tutorialDone=true;g.camX=280;
        for(int i=0;i<seats;i++)if(w.team[i]){
            auto& a=s.actors[i];a.active=w.hero(i);a.build=w.builds[i];
            a.playerX=w.player[i].p.x+280;a.playerY=310;
            g.roster[g.rosterCount++]=a.active;
        }
        nextPhase(w);
    }else if(!g.enemies.front().alive)nextPhase(w);
    ++w.frame;
    auto& e=g.enemies.front();
    // Authoritative ticks stop on disconnect. No presentation callback may
    // grant healing or advance the combat clock.
    if(w.cut){
        if(--w.cut==0&&w.recovered<w.chapter){
            w.recovered=w.chapter;
            for(int j=0;j<seats;j++)if(w.alive(j)){
                s.select(j);heal_active(16-2*(w.size-2));
                g.hurtInvuln=std::max(.72f,g.hurtInvuln);
                w.player[j].hp=g.sharedHp;w.player[j].immune=g.hurtInvuln;
            }
            s.select(-1);
        }
        exportScene(w,e);return;
    }
    g.time+=dt;g.stageClock+=dt;
    float before=e.hp;
    for(auto t:{&w.assist,&w.linkFx,&w.weak})*t=std::max(0.f,*t-dt);
    if(!w.countAlive()){w.victory=2;return;}
    if(!w.alive(w.focus)||w.frame%240==0){
        do w.focus=(w.focus+1)%seats;while(!w.alive(w.focus));
    }
    // Advance team buffs and each unique hero's skill clock exactly once.
    if(w.detailed){
        // One targeted red judgement at a time. Never change the shared clock.
        if(s.redSeat>=0&&!w.alive(s.redSeat)){
            s.redSeat=-1;g.redQteActive=false;red_qte_schedule_next();
        }
        int target=s.redSeat;
        if(target<0){
            target=s.lastRed;
            do target=(target+1)%seats;while(!w.alive(target));
        }
        s.select(target);
        update_red_qte(dt);
        if(g.redQteActive)s.lastRed=s.redSeat=target;
        else s.redSeat=-1;
    }
    s.select(w.focus);
    update_combat_timers(dt);
    for(int i=0;i<seats;i++)if(w.team[i]){
        auto& p=w.player[i];
        s.actors[i].recoveryCd=std::max(0.f,s.actors[i].recoveryCd-dt);
        for(float* t:{&p.perfect,&p.power,&p.finisher,&p.swing})*t=std::max(0.f,*t-dt);
        p.dashAge=std::min(1.f,p.dashAge+dt);
        if(!w.alive(i))continue;
        s.select(i);
        if(i!=w.focus){
            g.riposteT=std::max(0.f,g.riposteT-dt);
            g.gravitySlowT=std::max(0.f,g.gravitySlowT-dt);
            if(!g.dodging)g.stamina=std::min(MAX_STAMINA,g.stamina+dt*stamina_rate());
            g.dodgeIFrames=std::max(0.f,g.dodgeIFrames-dt);
            if((g.hasteT=std::max(0.f,g.hasteT-dt))<=0)g.haste=0;
        }
        if(g.sharedHp>0)playerStep(w,in,i,dt);
    }
    s.select(w.focus);
    if(w.expanded&&w.hunt==Thunder){
        // The two outside feeders power the secondary barrage. Never refill
        // it after both are cut. Duos have one fewer responder for revives.
        if(w.chapter==2&&!e.gridLive())e.barrageCd=1.5f;
        else if(w.size==2&&e.barrageCd>0)e.barrageCd+=dt*enemy_speed_scale()*.12f;
    }
    if(w.enhanced&&e.barrageCd>0&&e.act<0&&!e.score.shape)
        e.barrageCd+=dt*enemy_speed_scale()*(.075f-.044f*(w.size-2)-.014f*w.tier);
    huntPattern(w,e,in,dt);
    update_enemy(e,dt);
    update_projectiles(dt);update_zones(dt);
    if(e.alive&&w.weak<=0&&w.linkFx<=0&&e.spawnT<=.35f){
        // Damage or hits against the final locked guard open a team counter.
        w.poise+=std::max(0.f,before-e.hp)/(w.maximum*.29f);
        if(boss_floor(e)>0&&e.hp<=boss_floor(e)+.01f)w.poise+=dt*.55f;
        if(w.poise>=1){
            w.poise=0;++w.breaks;w.assist=w.weak=3.3f;
            w.starter=w.partner=-1;e.stunT=std::max(e.stunT,.6f);
        }
    }
    s.select(-1);
    for(int i=0;i<seats;i++)if(w.team[i]){
        auto& a=s.actors[i];auto& p=w.player[i];
        p.p=screenPoint(a.playerX,a.playerY);p.hp=a.sharedHp;
        p.evade=a.dodgeT;p.immune=std::max(a.dodgeIFrames,a.hurtInvuln);
        p.touch=g.heroes[a.active].touch;
        p.hit=g.heroes[a.active].hitFlash;p.energy=a.stamina;
        p.facing=a.playerFacing;p.chainCd=g.heroes[a.active].cd[1];
        p.wind=a.story.wind;p.recast=a.story.recastT;p.haste=a.haste;p.blood=a.story.bloodT;
    }
    for(int i=0;i<seats;i++)if(w.team[i]&&!w.alive(i)){
        auto& p=w.player[i];bool aid=false;
        for(int j=0;j<seats;j++)if(w.alive(j)&&distance(p.p,w.player[j].p)<39)aid=true;
        auto& n=s.actors[i].rescues;
        float effort=w.expanded&&w.size>=3?std::min(3,n)*.22f:0.f;
        if(w.enhanced&&w.size>=4)effort+=.08f*std::min(n,4);
        // A player hit during a rescue loses contact until they recover.
        if(w.tier>=2&&w.size>=3&&aid){
            aid=false;
            for(int j=0;j<seats;j++)if(w.alive(j)&&g.heroes[w.hero(j)].hitFlash<=0&&
                distance(p.p,w.player[j].p)<39)aid=true;
        }
        p.revive=std::clamp(p.revive+(aid?dt/(1+effort):-2*dt),0.f,1.5f);
        if(p.revive>=1.5f){
            s.select(i);g.sharedHp=p.hp=58-6*w.size-10*effort;++n;g.hurtInvuln=1.6f;
            p.revive=0;sync_shared_hp();s.select(-1);
        }
    }
    drop_step(s,w,e,dt);
    update_fx_entities(dt);update_particles(dt);update_texts(dt);update_ghosts(dt);
    exportScene(w,e);
    w.white=std::max(w.hp,w.white-w.maximum*dt*.09f);
    if(!e.alive&&w.chapter==w.chapters())w.victory=1;
    else if(!w.countAlive()||w.seconds()>=600)w.victory=2;
}
static const bool bindCampaign=[](){storyStep=stepCampaign;return true;}();
}
