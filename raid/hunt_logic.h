// Raid-only cooperation on top of the original enemy AI. Coordinates below
// are in campaign space. A telegraph stays attached to its original cast.
static void exposeCable(World& w,Enemy& e){
    if(!e.gridLive())return;
    --e.feeders;e.exposed=false;
    e.stunT=std::max(e.stunT,.58f);
    fx_beam(e.x,e.y-20,g.arenaR-10,92,.29f,0x81f8ff,6);
    if(!e.gridLive()){break_guard(e);e.openingT=4;}
    w.echo=0;w.counter=0;
}
static void answer(World& w,Enemy& e,int i){
    if(!w.echo||!w.alive(i))return;
    bool other=i!=w.caller;
    if(w.echo==6){
        if(!other&&w.countAlive()>1)return;
        if(w.hunt==Thunder&&w.chapter==2)exposeCable(w,e);
        else{
            if(!e.duel.broken)break_guard(e);
            e.openingT=std::max(2.f,e.openingT);
            w.echo=0;w.counter=0;
        }
    }else if(other&&w.hunt==Mirror&&
            (g.timeZeroT>0||w.player[i].perfect>0||w.linkFx>0)){
        // A second rhythm beats the body even if the eye saw the attack.
        e.openingT=2.8f;e.stunT=1;w.echo=0;w.counter=0;
        if(!e.duel.broken)break_guard(e);
        fx_ring(e.x,e.y,.34f,0xffdb71,70);
    }
}
static void huntPattern(World& w,Enemy& e,const Orders& moves,float dt){
    if(!w.expanded||!e.alive||e.spawnT>0)return;
    auto& s=*live;
    if(w.hunt==Thunder&&w.chapter==1&&e.duel.step&&!e.duel.broken){
        for(int j=0;j<seats;j++)if(w.alive(j)){
            s.select(j);
            if(g.story.pureT>0){break_guard(e);break;}
        }
        s.select(w.focus);
    }
    s.nextEcho-=dt;
    if(!w.echo){
        if(s.nextEcho>0||w.redTime>0||e.stunT>0)return;
        if(w.hunt==Throne&&!w.tier&&(!w.enhanced||w.chapter<2))return;
        if(w.enhanced&&(e.score.shape||e.act>=0))return;
        int target=w.focus;
        if(w.hunt==Mirror){
            // Sample a real cast first, then fall back to the last attacker's sword.
            if(s.lastCaster>=0&&w.alive(s.lastCaster))target=s.lastCaster;
            else if(s.nextEcho> -1.2f)return;
        }
        s.lastCaster=-1;
        w.caller=target;
        int hero=w.hero(target);
        w.echo=w.hunt==Throne?5:w.hunt==Thunder?4:hero==H_HZX?2:hero==H_WMQ?3:1;
        s.select(target);w.lock={g.playerX,g.playerY};s.select(w.focus);
        w.follow={e.x,e.y};
        w.counter=w.echo==4?1.15f:.92f;
        s.nextEcho=(w.hunt==Throne?11.f:8.f)+.35f*(5-w.size);
        w.second=-1;
        if(w.enhanced){
            s.nextEcho-=.45f*(w.size-2)+.3f*w.tier;
            if(w.countAlive()>=3&&(w.size>=4||(w.size==3&&w.tier>=2&&w.chapter>1))){
                // Lock a different lane, never stack both marks on a rescue.
                for(int k=1;k<seats;k++){
                    int j=(target+k)%seats;
                    if(!w.alive(j))continue;
                    s.select(j);Vec q{g.playerX,g.playerY};s.select(w.focus);
                    if(distance(q,w.lock)<67)continue;
                    w.second=j;w.extra=q;w.counter+=.12f;break;
                }
            }
        }
        audio_sfx(SFX_BLIP);return;
    }
    w.counter-=dt;
    if(w.counter>0)return;
    if(w.echo==6){w.echo=0;w.counter=0;return;}
    Vec a=w.follow,b=w.lock;
    bool slash=w.echo==1||w.echo==5;
    bool escaped=false;
    for(int j=0;j<seats;j++)if(w.alive(j)){
        s.select(j);
        Vec p{g.playerX,g.playerY};
        bool hit=slash?segment(p,a,b)<19:distance(p,b)<(w.echo==2?74:52);
        if(w.split())hit|=distance(p,w.extra)<35;
        if(w.crossed()&&slash)hit|=segment(p,{a.x,b.y},{b.x,a.y})<15;
        if(w.crossed()&&!slash)hit|=distance(p,a)<39;
        if(j==w.caller)escaped=!hit||g.dodgeIFrames>0||g.dodging;
        if(hit){
            if(w.echo==2&&!g.dodging){g.playerX=clampX((g.playerX+b.x)*.5f);g.playerY=clampY((g.playerY+b.y)*.5f);}
            if(w.echo==5&&!g.dodging)g.gravitySlowT=.85f;
            // Advanced groups can rotate the rescue role. A clean dodge or
            // partner counter prevents the boss from pinning the rescuer down.
            if(w.tier>=2&&!g.dodging&&g.dodgeIFrames<=0&&g.hurtInvuln<=0&&cur_hero().invuln<=0){
                if(w.hunt==Throne)g.gravitySlowT=1.35f;
                else if(w.hunt==Thunder)g.stamina=std::max(0.f,g.stamina-12);
                else {e.mirrorHero=g.active;e.mirrorCount=3;e.mirrorT=2.2f;}
            }
            take_damage(16.f+w.tier*2,e.x);
        }
    }
    s.select(w.focus);
    const int color=w.hunt==Thunder?0x85eaff:w.echo==3?0xff8745:0xffda7d;
    if(slash){
        fx_beam(a.x,a.y,b.x,b.y,.24f,color,13);
        if(w.crossed())fx_beam(a.x,b.y,b.x,a.y,.24f,color,11);
    }else{
        fx_beam(b.x,30,b.x,b.y,.28f,color,14);
        fx_ring(b.x,b.y,.32f,color,w.echo==2?74:52);
        if(w.crossed())fx_ring(a.x,a.y,.32f,color,39);
    }
    if(w.split()){
        fx_beam(w.extra.x,45,w.extra.x,w.extra.y,.25f,color,11);
        fx_ring(w.extra.x,w.extra.y,.29f,color,35);
    }
    w.second=-1;
    // Dodging the attempted copy/strike gives another player time to punish.
    if(escaped||!w.alive(w.caller)){
        w.echo=6;w.counter=w.tier==3?1.4f:2.1f;
        if(w.hunt==Thunder&&w.chapter==2)e.exposed=true;
    }else {w.echo=0;w.counter=0;}
}
