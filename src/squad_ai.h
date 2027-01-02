// Once a tell is visible its direction stays fixed. Companions wait for a
// turn instead of all aiming at the player on the same frame.
static bool squad_step(Enemy& e,float dt,float d,float dx,float dy){
    e.recover=std::max(0.f,e.recover-dt);
    if(e.stance){
        e.prep-=dt;
        if(e.stance==2){
            float t=std::clamp(1-e.prep/.23f,0.f,1.f);
            e.x=lerpf(e.rewindX,e.aimX,t);e.y=lerpf(e.rewindY,e.aimY,t);
            if(dist2(e.x,e.y,g.playerX,g.playerY)<28){
                take_damage(e.dmg*1.12f,e.x);
                e.prep=0;
            }
        }
        if(e.prep>0)return true;
        if(e.stance==1){
            e.rewindX=e.x;e.rewindY=e.y;e.stance=2;e.prep=.23f;
            return true;
        }
        if(e.stance==5){
            for(auto& friendUnit:g.enemies)if(friendUnit.id==e.wardId&&friendUnit.alive){
                friendUnit.ward=3;
                if(e.type==ET_REDSCARF){
                    // The captain covers an advancing blade. Its charge is still committed.
                    friendUnit.recover=0;
                    friendUnit.attackCd=0;
                }
                fx_ring(friendUnit.x,friendUnit.y,.36f,0x8de8c0,28);
            }
            e.recover=5.3f;
        }else if(e.stance==2)e.recover=1.95f;
        else{
            bool hammer=e.stance==3||e.stance==7;
            float reach=e.stance==7?72.f:hammer?63.f:49.f;
            float front=dx*e.dirX+dy*e.dirY;
            if(d<reach&&front>0&&front>d*(hammer?.26f:.48f))
                take_damage(e.dmg*(hammer?1.23f:.86f),e.x);
            auto slash=makeFx(FXK_SLASH,e.x+e.dirX*19,e.y+e.dirY*19,.21f,hammer?0xffbe60:0xff6f69,reach*.78f);
            slash.angle=atan2f(e.dirY,e.dirX);slash.arc=hammer?2.6f:2.1f;slash.z=11;
            add_fx(slash);
            if(e.stance==4&&g.stageIdx>=PART_TWO){
                e.stance=6;e.prep=.44f;
                return true;
            }
            e.recover=hammer?1.85f:1.25f;
        }
        e.guard=0;e.stance=0;
        return true;
    }

    bool support=e.type==ET_POISON;
    bool captain=e.type==ET_REDSCARF&&e.variant==1&&g.stageIdx>=TOWERS;
    if(!support&&e.type!=ET_HEAVY&&e.type!=ET_MUTANT&&e.type!=ET_REDSCARF)return false;
    if(e.state!=0&&support)return false;
    e.facing=dx>=0?1:-1;
    int busy=0;
    Enemy* target=nullptr;
    for(auto& ally:g.enemies)if(ally.alive&&ally.id!=e.id&&!ally.boss){
        busy+=ally.stance!=0;
        if((support||captain)&&ally.type!=ET_POISON&&ally.spawnT<=0&&ally.ward<=0&&
           dist2(ally.x,ally.y,e.x,e.y)<190&&(!target||ally.hp>target->hp))target=&ally;
    }
    bool ready=e.recover<=0 && busy<(g.stageIdx<PART_TWO?1:g.stageIdx>=MANOR?3:2);
    if(support||(captain&&ready&&target&&d>64)){
        if(!ready||!target)return false; // isolated poison guards still fight in melee
        e.wardId=target->id;e.stance=5;e.prep=1.05f;
        return true;
    }
    bool rush=e.type==ET_MUTANT,shield=e.type==ET_HEAVY;
    if(ready&&d<(rush?145:shield?57:45)){
        e.dirX=dx/d;e.dirY=dy/d;
        if(rush){
            e.stance=1;e.prep=.65f;
            e.aimX=clampX(e.x+e.dirX*(d+24));e.aimY=clampY(e.y+e.dirY*(d+24));
        }else{
            e.stance=shield?3:4;e.prep=shield?.92f:.47f;
            e.guardHits=0;e.guard=shield?1:0;
        }
    }else if(d>32&&e.recover<.82f){
        float step=e.speed*dt;
        // Only later groups try to flank a target already facing a shield.
        float side=g.stageIdx>=TOWERS&&busy&&!shield&&d>70?((e.id&1)?.54f:-.54f):0;
        e.x=clampX(e.x+(dx-side*dy)/d*step);
        e.y=clampY(e.y+(dy+side*dx)/d*step*.76f);
    }
    return true;
}
