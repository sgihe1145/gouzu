// Same coordinates and timing as huntPattern. These cues are rebuilt from
// the snapshot, so even a full particle budget cannot erase the next strike.
static void huntFloor(cairo_t* c){
    if(!view)return;
    auto& w=view->w;
    if(!w.expanded)return;
    Vec offset{g.camX,0},a=w.follow-offset,b=w.lock-offset,h=arenaPoint(w.boss)-offset;
    if(w.hunt==Thunder&&w.chapter==2){
        for(int k=0;k<2;k++){
            float x=g.arenaR-g.camX-12,y=82+29*k;
            rect(c,x-10,y-6,19,14,0x192538);
            rect_o(c,x-10,y-6,19,14,0x94aeca,1);
            if(w.feeders>=k+2){
                line(c,x,y,h.x,h.y-22,0x152336,4,.8f);
                pixel::fork(c,x,y,h.x,h.y-22,g.time+k,.78f);
                rect(c,x-6,y-2,12,5,w.exposed?0xffb766:0x85edff);
            }else line(c,x-5,y+4,x+5,y-4,0xdb5861,2);
        }
    }
    if(!w.echo)return;
    if(w.echo==6){
        for(int side:{-1,1})pixel::shard(c,h.x+side*38,h.y-18,-side*15,0,4,0x75fadc,.9f);
        return;
    }
    unsigned co=w.echo==4?0x69dfff:w.echo==3?0xff8652:w.echo==2?0x80facc:0xffcb63;
    float t=std::clamp(1-w.counter/((w.echo==4?1.15f:.92f)+(w.split()?.12f:0.f)),0.f,1.f);
    auto beam=[&](Vec p,Vec q,float radius){
        line(c,p.x,p.y,q.x,q.y,co,2*radius,.17f);
        auto d=q-p;
        Vec n=Vec{-d.y,d.x}.unit()*radius;
        for(int s:{-1,1})line(c,p.x+n.x*s,p.y+n.y*s,q.x+n.x*s,q.y+n.y*s,co,1,.9f);
        line(c,p.x,p.y,p.x+t*d.x,p.y+t*d.y,co,2);
    };
    auto field=[&](Vec pt,float r){
        circ(c,pt.x,pt.y,r,co,.13f);
        circ_o(c,pt.x,pt.y,r,co,1,.83f);
        ell_arc(c,pt.x,pt.y,r-3,r-3,-1.57f,-1.57f+t*6.28f,co,3,.96f);
        for(int j=0;j<6;j++){
            Vec d=polar(j*pi/3+2*t)*(r*(1-t));
            pixel::kite(c,pt.x+d.x,pt.y+d.y,3,co);
        }
    };
    if(w.split()){
        Vec q=w.extra-offset;
        field(q,35);
        pixel::kite(c,q.x,q.y-40,5,co);
    }
    if(w.echo==1||w.echo==5){
        beam(a,b,19);if(w.crossed())beam({a.x,b.y},{b.x,a.y},15);
    }else{
        field(b,w.echo==2?74:52);if(w.crossed())field(a,39);
    }
}
