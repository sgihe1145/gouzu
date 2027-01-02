// Called only by the authoritative simulation after all seats have moved.
// Never consume a pickup during prediction, rendering, or packet receipt.
static bool clear_drop(const World& w,const Enemy& e,Vec at){
    if(distance({e.x,e.y},at)<99||collides_props(at.x,at.y,19))return false;
    if(e.score.shape||e.act>=0||w.echo||g.redQteActive)return false;
    for(auto& z:g.zones)if(!z.dead&&!z.fromPlayer&&distance({z.x,z.y},at)<z.radius+26)return false;
    for(auto& b:g.projs)if(!b.fromPlayer&&!b.dead&&
        segment(at,{b.x,b.y},{b.x+b.vx*.85f,b.y+b.vy*.85f})<34)return false;
    bool accessible=false;
    for(int i=0;i<seats;i++)if(w.alive(i)){
        Vec p=arenaPoint(w.player[i].p);
        if(distance(p,at)<43)return false;
        if(distance(p,at)>176)continue;
        bool safe=true;
        for(auto& z:g.zones)if(!z.dead&&!z.fromPlayer&&segment({z.x,z.y},p,at)<z.radius+12)safe=false;
        for(int k=1;k<8;k++){
            Vec q=p+(at-p)*(k/8.f);
            if(collides_props(q.x,q.y,11)||distance({e.x,e.y},q)<54)safe=false;
        }
        accessible|=safe;
    }
    return accessible;
}
static void drop_step(StorySession& s,World& w,Enemy& e,float dt){
    if(!w.enhanced||!e.alive)return;
    if(w.dropLife<=0){
        s.nextDrop-=dt;
        if(s.nextDrop>0)return;
        s.nextDrop=.7f;
        for(int n=0;n<18;n++){
            Vec q{g.arenaL+55+frand()*(g.arenaR-g.arenaL-110),117+frand()*169};
            if(!clear_drop(w,e,q))continue;
            w.drop=q;w.dropLife=13;break;
        }
        return;
    }
    w.dropLife=std::max(0.f,w.dropLife-dt);
    if(w.dropLife<.001f)w.dropLife=0;
    int i=w.collector();
    if(i>=0){
        s.select(i);heal_active(21-1.5f*(w.size-2));
        w.player[i].hp=g.sharedHp;s.select(-1);
        w.dropLife=0;
        fx_ring(w.drop.x,w.drop.y,.32f,0x79ffd5,29);
    }
    if(!w.dropLife)s.nextDrop=15+1.5f*w.size+frand()*4;
}
