static void ell_arc(cairo_t*,float,float,float,float,float,float,uint32_t,float,float);
static void draw_attack_score(cairo_t* c,const Enemy& e,float x,float y){
    const auto& s=e.score;
    if(!e.alive||e.spawnT>0)return;
    if(e.recover>0&&e.boss){
        for(int d:{-1,1})pixel::shard(c,x+d*26,y-11,-d*11,0,3,0x9effd4,.85f);
    }
    if(!s.shape)return;
    float t=1-std::clamp(s.left/std::max(.01f,s.wind),0.f,1.f);
    unsigned co=s.color();
    if(s.arc()){
        float angle=acosf(.42f);
        for(int i=0;i<17;++i){
            float a=s.angle-angle+2*angle*i/16;
            line(c,x,y,x+s.reach()*cosf(a),y+s.reach()*sinf(a),co,3,.13f);
        }
        ell_arc(c,x,y,s.reach(),s.reach(),s.angle-angle,s.angle+angle,co,1,.85f);
        ell_arc(c,x,y,s.reach()-3,s.reach()-3,s.angle-angle,s.angle-angle+2*angle*t,0xffecbc,2,.95f);
    }else{
        int end=s.shape==AttackScore::Return||s.shape==AttackScore::Sweep?s.beats():s.beat+1;
        for(int n=s.beat;n<end;n++)s.paths(n,[&](float u,float v,float a){
            float X=x+u,Y=y+v,dx=cosf(a),dy=sinf(a);
            float r=s.rush()?s.reach():n==s.beat?173:80;
            if(s.rush()){
                float ex=clampf(e.x+dx*r,g.arenaL+10,g.arenaR-10)-g.camX;
                float ey=clampf(e.y+dy*r,g.arenaT+10,g.arenaB-10);
                line(c,X,Y,ex,ey,co,44,.16f);
                for(int d:{-1,1})line(c,X-d*dy*22,Y+d*dx*22,ex-d*dy*22,ey+d*dx*22,co,1,.93f);
                circ_o(c,ex,ey,22,co,1,.73f);
            }
            for(int j=10;j<r;j+=12)
                line(c,X+dx*j,Y+dy*j,X+dx*(j+6),Y+dy*(j+6),co,n==s.beat?2:1,n==s.beat?.74f:.33f);
            if(n==s.beat)pixel::shard(c,X+dx*r*t,Y+dy*r*t,dx*10,dy*10,3,0xfff2cd);
        });
    }
    float dx=cosf(s.angle),dy=sinf(s.angle);
    pixel::kite(c,x+dx*19,y+dy*19-20,3+t*4,co);
    if(s.beats()>1)for(int i=0;i<s.beats();i++)rect(c,x+(i-s.beats()*.5f)*6,y-53,4,3,i==s.beat?0xfff6df:co,i<s.beat?.24f:1);
}
