static int score_shape(const Enemy& e){
    using A=AttackScore;
    int n=e.barrageCount%3;
    switch(e.phaseId){
    case BOSS_WYVERN:return n==1?A::Sweep:A::Breath;
    case BOSS_ZHANG_1:return n?A::Lunge:A::Sweep;
    case BOSS_ZHANG_2:return n==2?A::Return:A::Cleave;
    case BOSS_REN_1:return n==1?A::Cleave:A::Seal;
    case BOSS_REN_2:return n==1?A::Breath:A::Sweep;
    case BOSS_REN_3:return n==1?A::Lunge:A::Cleave;
    case BOSS_REN_4:return n==1?A::Return:n?A::Cleave:A::Lunge;
    case BOSS_OPTIC_GUARD:return n==1?A::Mirror:A::Seal;
    case BOSS_BLIND_BEAST:return A::Lunge;
    case BOSS_ZHANG_CAVE:return n==1?A::Cleave:A::Mirror;
    case BOSS_ZHANG_GLACIER:return n==1?A::Mirror:n?A::Lunge:A::Return;
    case BOSS_LINLI_1:return n==1?A::Sweep:A::Chase;
    case BOSS_LINLI_2:return n==1?A::Chase:A::Thunder;
    default:return A::Breath;
    }
}
static void aim_beat(Enemy& e){
    auto& s=e.score;
    s.angle=atan2f(g.playerY-e.y,g.playerX-e.x);
    e.facing=g.playerX<e.x?-1:1;
    s.left=s.wind=s.delay();
#ifdef GOUZU_RAID
    // Older clients know the line-warning effect but not the score extension.
    if(raid::live&&!raid::live->view->enhanced){
        auto ray=[&](float x,float y,float a){
            float length=s.arc()||s.rush()?s.reach():210;
            fx_linewarn(e.x+x,e.y+y,e.x+x+length*cosf(a),e.y+y+length*sinf(a),
                        s.left,s.color(),s.rush()?22:3);
        };
        if(s.arc())for(int j=-1;j<=1;j++)ray(0,0,s.angle+j*1.135f);
        else if(s.rush())ray(0,0,s.angle);
        else if(s.shape==AttackScore::Sweep||s.shape==AttackScore::Return)
            for(int n=0;n<s.beats();n++)s.paths(n,ray);
        else s.paths(s.beat,ray);
    }
#endif
}
static void rhythm_step(Enemy& e,float dt){
    auto& s=e.score;
    if(!s.shape){
        s.shape=score_shape(e);s.side=(e.barrageCount++%2)?-1:1;
        aim_beat(e);
        return;
    }
    s.left-=dt;
    if(s.left>0)return;
    float x=e.x,y=e.y,dx=cosf(s.angle),dy=sinf(s.angle);
    if(s.arc()||s.rush()){
        float tx=clampX(x+dx*s.reach()),ty=clampY(y+dy*s.reach());
        each_target([&]{
            float a=g.playerX-x,b=g.playerY-y,r=hypotf(a,b);
            bool hit=s.rush()?segment_dist(g.playerX,g.playerY,x,y,tx,ty)<22:
                r<s.reach()&&a*dx+b*dy>=r*.42f;
            if(hit)take_damage(s.rush()?18:14,x);
        });
        if(s.rush()){
            fx_beam(x,y-10,tx,ty-10,.18f,s.color(),9);
            e.x=tx;e.y=ty;
        }else{
            auto f=makeFx(FXK_SLASH,x,y,.23f,s.color(),s.reach());
            f.angle=s.angle;f.arc=2.27f;f.z=11;f.a=s.beat?-1:1;add_fx(f);
        }
    }else{
        s.paths(s.beat,[&](float u,float v,float a){
            Projectile p;p.fromPlayer=false;p.kind=PK_ENEMY_ORB;
            p.x=x+u;p.y=y+v;p.z=14;
            float speed=s.shape==AttackScore::Chase?274:225;
            p.vx=speed*cosf(a);p.vy=speed*sinf(a);
            p.dmg=s.shape==AttackScore::Thunder?9:7;p.radius=5;p.color=s.color();p.ttl=3.15f;
            add_projectile(p);
        });
    }
    if(++s.beat>=s.beats()){
        // Short punish window. Do not mark the story guard as broken.
        e.attackCd=std::max(e.attackCd,.25f);
        e.barrageCd=.94f;
        e.recover=s.arc()||s.rush()?.86f:.56f;
        s={};
    }else if(s.shape==AttackScore::Chase||s.arc()){
        aim_beat(e); // one new committed direction, never steer mid-flight
    }else s.left=s.wind=s.delay();
}
