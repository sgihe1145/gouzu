// Snapshot -> campaign render state. This projection is never used for simulation.
// Each seat is selected just for its own pose and effects, then the local player
// is reselected for post-processing, controller prompts and stamina.
namespace raid {
struct PartyFrame {
    Room& r;
    const World& w;
    Time now=nowMs();
    Game previous;
    Vec pos[seats]{};
    PartyFrame(Room& room):r(room),w(room.world){
        std::swap(g,previous);
        g.hits.swap(previous.hits);
        g.input=previous.input;g.mouseX=previous.mouseX;g.mouseY=previous.mouseY;g.save.controls=previous.save.controls;
        g.save.screenButtons=previous.save.screenButtons;g.save.camera=previous.save.camera;
        g.joyHeld=previous.joyHeld;g.joyX=previous.joyX;g.joyY=previous.joyY;
        g.joyOriginX=previous.joyOriginX;g.joyOriginY=previous.joyOriginY;
        g.state=GS_PLAY;g.stageIdx=w.stage();g.sceneId=w.scene();g.bossPhaseId=w.phaseId();
        g.time=g.sceneT=w.seconds();g.camX=partyCamera;g.arenaL=344;g.arenaR=856;
        g.timeZeroT=w.slow;g.barrierT=w.shield;g.overclockT=w.overclock;
        g.texts=w.numbers;g.fxs=w.art;g.zones=w.fields;
        Enemy e;e.type=w.hunt==Mirror?ET_ZHANG_MIRROR:w.hunt==Thunder?ET_LINLI:ET_REN;
        e.score=w.score;e.recover=w.punish;
        e.boss=true;e.id=1;e.phaseId=w.phaseId();
        e.feeders=w.feeders;e.exposed=w.exposed;e.mirrorHero=w.mirrorHero;e.mirrorCount=w.mirrorCount;
        static const char* names[]={"王权","烛龙","完全版审判","王座崩塌"};
        e.name=std::string("任禹翰 · ")+names[std::clamp(w.chapter,1,4)-1];
        if(w.hunt==Mirror)e.name=w.chapter==1?"张子牧 · 镜瞳":"张子牧 · 冰川镜瞳";
        if(w.hunt==Thunder)e.name=w.chapter==1?"林力 · 因陀罗":"林力 · 雷海斩线";
        e.animT=w.seconds();e.spawnT=w.spawn;e.flash=w.flash;
        e.x=arenaPoint(w.boss).x;e.y=arenaPoint(w.boss).y;
        e.facing=w.player[w.focus].p.x<w.boss.x?-1:1;
        e.act=w.action;e.actStep=w.executing;e.actT=w.actTime;
        e.hp=w.hp;e.lossHp=w.white;e.maxHp=w.maximum;
        e.scanT=w.mark;e.burnT=w.burn;e.openingT=std::max(w.opening,w.weak);
        e.duel.broken=!w.guard;e.duel.age=3.6f-w.sun;e.duel.step=w.guardStep;e.duel.pulse=w.guardPulse;
        g.enemies.push_back(e);
        g.redQteT=w.redTime;g.redQteChargeT=std::max(0.f,.8f-w.redTime);g.redQteEnemyId=e.id;
        for(auto& s:w.shots){
            Projectile p{};Vec xy=arenaPoint(s.p);p.x=xy.x;p.y=xy.y;
            p.kind=ProjKind(s.kind);p.fromPlayer=s.kind<PK_ENEMY_BULLET;
            p.angle=s.angle;p.vx=cosf(s.angle)*350;p.vy=sinf(s.angle)*350;
            p.color=p.fromPlayer?0x94eaff:0xff7046;p.radius=p.fromPlayer?7:5;
            p.suspended=w.slow>0&&p.kind==PK_ENEMY_BULLET;
            g.projs.push_back(p);
        }
        for(int i=0;i<seats;i++)if(w.team[i]){
            pos[i]=arenaPoint(r.display(i,now));
            auto& f=w.player[i];auto& h=g.heroes[w.hero(i)];
            if(w.enhanced){
                h.touch=f.touch;h.touch.target=e.id;h.touch.x=e.x;h.touch.y=e.y;
            }
            h.hp=f.hp;h.hitFlash=f.hit;
            h.cd[0]=f.cd;h.cd[1]=f.chainCd;h.cd[2]=f.ultCd;
            for(int k=0;k<3;k++)h.cdMax[k]=k==1?15.f:HEROES[w.hero(i)].skills[k].cd;
            if(!w.alive(i))continue;
            float age=f.dashAge;
            Vec origin=f.dashStart;
            if(projecting(i)&&r.prediction.rollEnd>now&&age>.4f){
                age=.2f-(r.prediction.rollEnd-now)*.001f;
                origin=arenaPoint(f.p);
            }
            if(age<.43f&&origin.x>0){
                Vec travel=pos[i]-origin;
                for(int j=1;j<=6;j++){
                    float lag=.031f*j,remaining=std::min(.2f,age);
                    float t=std::clamp((age-lag)/std::max(.001f,remaining),0.f,1.f);
                    if(t>=1||age<lag*.45f)continue;
                    Vec point=origin+travel*t;
                    Ghost gh;gh.x=point.x;gh.y=point.y;gh.hero=w.hero(i);gh.facing=f.facing;
                    gh.alpha=(.64f-.068f*j)*(i==r.local?1.f:.72f);
                    gh.mode=1;gh.color=f.perfect>0?0xadfaff:j%2?HEROES[gh.hero].color:HEROES[gh.hero].color2;
                    gh.life=gh.maxLife=.3f;g.ghosts.push_back(gh);
                }
                particles(origin,age,w.hero(i),f.perfect>0?16:8);
            }
            if(f.contact&&f.swing>.04f)particles({e.x,e.y-12},.21f-f.swing,w.hero(i),7);
        }
        if(w.linkFx>0&&w.starter>=0&&w.partner>=0&&w.team[w.starter]&&w.team[w.partner]){
            g.comboHandoffFrom=w.hero(w.starter);g.comboHandoffTo=w.hero(w.partner);
            g.comboHandoffDir=pos[w.starter].x<e.x?1:-1;
            g.comboHandoffX=e.x-48*g.comboHandoffDir;g.comboHandoffY=e.y+8;
            g.comboHandoffT=std::max(0.f,w.linkFx-.34f);
        }
        select(r.local);
    }
    ~PartyFrame(){g.hits.swap(previous.hits);std::swap(g,previous);}
    bool projecting(int i)const{return !r.host&&i==r.local&&!r.paused;}
    void particles(Vec at,float age,int id,int count){
        if(age<0||age>.28f)return;
        for(int j=0;j<count;j++){
            float a=2.4f*j,s=58+(j*31)%118;
            Particle p;p.kind=j%3?2:1;p.vx=cosf(a)*s;p.vy=sinf(a)*s*.66f;
            p.x=at.x+p.vx*age;p.y=at.y+p.vy*age;p.z=8+age*35;
            p.size=1+j%3;p.color=j%3?HEROES[id].color2:0xfff8db;
            p.maxLife=.29f;p.life=p.maxLife-age;g.parts.push_back(p);
        }
    }
    void select(int i){
        auto& f=w.player[i];int id=w.hero(i);
        g.playerX=pos[i].x;g.playerY=pos[i].y;g.active=id;
        g.sharedMaxHp=100;g.sharedHp=f.hp;g.stamina=f.energy;
        g.playerFacing=w.detailed?f.facing:f.p.x<w.boss.x?1:-1;
        g.playerMoving=f.walking;g.playerAnimT=w.seconds();g.haste=f.haste;
        g.dodging=f.evade>0;g.slowmoT=f.perfect;
        Vec d=pos[i]-f.dashStart;
        if(!w.detailed||d.len()<1)d={float(g.playerFacing),0};
        float swing=f.swing;
        if(projecting(i)){
            auto& pred=r.prediction;
            if(pred.rollEnd>now){
                g.dodging=true;d={pred.dash.x,pred.dash.y/.78f};
                if(fabsf(d.x)>100)g.playerFacing=d.x<0?-1:1;
            }
            if(pred.swingEnd>now)swing=(pred.swingEnd-now)*.001f;
        }
        g.dodgeVX=d.x;g.dodgeVY=d.y;
        g.redQteActive=w.redTarget==i&&w.redTime>0;
        auto& a=g.story;a={};a.wind=int(f.wind);a.recastT=f.recast;a.bloodT=f.blood;
        a.attackT=swing>0?swing+.03f:0;a.attacker=id;
        a.dashX=f.castStart.x>0?f.castStart.x:g.playerX;
        a.dashY=f.castStart.x>0?f.castStart.y:g.playerY;
        a.ultimateHero=id;a.ultimateT=f.finisher;
        g.castFxHero=id;
        float ult=std::max(0.f,f.finisher-(w.detailed?1.13f:.48f));
        g.castFxSlot=ult>f.power?2:0;g.castFxT=std::max(ult,f.power);
        if(w.enhanced&&f.touch.age<.16f){
            a.impactT=.16f-f.touch.age;a.striker=id;a.impactX=g.enemies[0].x;a.impactY=g.enemies[0].y;
        }else if(!w.enhanced&&f.contact&&swing>.05f){
            a.impactT=swing-.05f;a.striker=id;a.impactX=g.enemies[0].x;a.impactY=g.enemies[0].y;
        }
        g.pressFx[0]=swing*4.5f;g.pressFx[1]=std::max(0.f,f.power-.17f)*4;
        g.pressFx[2]=w.starter==i||w.partner==i?w.linkFx:0;
        g.pressFx[3]=std::max(0.f,ult-.27f)*4;g.pressFx[4]=g.dodging?1:0;
    }
    void actor(cairo_t* c,int i){
        select(i);
        float x=g.playerX-g.camX,y=g.playerY;
        if(!w.alive(i)){
            circ_o(c,x,y,39,pixel::cyan,1,.8f);
            rect(c,x-8,y-16,16,5,pixel::cyan);rect(c,x-2,y-22,5,16,pixel::cyan);
        }else{
            if(i==r.local)ell(c,x,y,16,5,pixel::gold,.78f);
            drawPlayerPixel(c);
            if(i!=r.local)pixel::cast(c);
        }
        if(g.redQteActive)drawRedQteWorld(c,g.camX,g.time);
        select(r.local);
    }
};
inline PartyFrame* view=nullptr;
#include "hunt_art.h"
}
