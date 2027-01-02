// Animation is reconstructed locally from compact action timers on every client.
inline void warnings(cairo_t* c,const World& w){
    if(w.warning<=0&&w.impact<=0)return;
    const bool hit=w.warning<=0;
    float t=hit?1-w.impact/.38f:1-std::min(1.f,w.warning);
    auto a=w.from;
    if(w.pattern==Slash){
        if(hit)pixel::sweep(c,pixel::Cinder,a.x,a.y-9,98,w.angle,1,t);
        else {
            cairo_save(c);cairo_translate(c,a.x,a.y);cairo_rotate(c,w.angle);
            cairo_move_to(c,0,0);cairo_arc(c,0,0,96,-1.41,1.41);cairo_close_path(c);
            cairo_set_source_rgba(c,1,.24,.32,.24);cairo_fill(c);
            ell_arc(c,0,0,96,96,-1.41,1.41,danger,2,.9f);
            ell_arc(c,0,0,96*t,96*t,-1.41,1.41,paper,1,.85f);cairo_restore(c);
        }
    }else if(w.pattern==Rush){
        auto b=w.to;
        line(c,a.x,a.y,b.x,b.y,danger,42,hit?(1-t)*.55f:.26f);
        line(c,a.x,a.y,b.x,b.y,hit?paper:gold,hit?11*(1-t)+1:2,1);
        for(int j=0;j<4;j++){
            auto q=a+(b-a)*std::fmod(t*2+j*.25f,1.f);
            pixel::kite(c,q.x,q.y,4,paper,.85f);
        }
    }else if(w.pattern==Volley){
        if(!hit)for(int j=0;j<w.rays;j++){
            auto b=a+w.ray(j)*270;line(c,a.x,a.y,b.x,b.y,danger,3,.37f);
            pixel::kite(c,a.x+w.ray(j).x*t*45,a.y+w.ray(j).y*t*45,4,gold,1);
        }
    }else{
        bool gravity=w.pattern==Gravity;
        for(int i=0;i<seats;i++)if(gravity?i==w.focus:w.alive(i)){
            auto p=w.target[i];float r=gravity?61:33;
            auto col=gravity?0xbd90ff:danger;
            circ(c,p.x,p.y,r,col,hit?(1-t)*.63f:.18f);
            circ_o(c,p.x,p.y,r,col,2,.88f);
            if(!hit)circ_o(c,p.x,p.y,r*t,paper,1,.8f);
            else for(int j=0;j<13;j++){
                auto d=polar(j*2.4f)*(r*(j%5)*.21f);
                pixel::shard(c,p.x+d.x,p.y+d.y,3,-(21+j%4*10)*(1-t),4,j%3?col:paper,1-t);
            }
        }
    }
}
inline void heroFX(cairo_t* c,const World& w,int i,Vec p,bool local,const Prediction* preview){
    auto f=w.player[i];
    if(preview){
        auto now=nowMs();
        if(preview->swingEnd>now)f.swing=(preview->swingEnd-now)*.001f;
        if(preview->rollEnd>now)f.evade=(preview->rollEnd-now)*.001f;
    }
    int id=w.hero(i);
    unsigned color=HEROES[id].color;
    Vec b=w.boss+Vec{0,-19};p.y-=14;
    auto d=(b-p).unit();float a=std::atan2(d.y,d.x);
    float alpha=local?1:.78f;
    if(f.evade>0||f.perfect>0)for(int k=1;k<=3;k++)
        drawHeroSprite(c,id,p.x-d.x*k*8,p.y+14-d.y*k*8,d.x>0?1:-1,w.seconds(),true,1.35f,.42f/k,true,f.perfect>0?gold:color,0);
    if(f.perfect>0)pixel::fracture(c,p.x,p.y,1-f.perfect/.44f,.76f,a,gold);
    if(f.scars)for(int j=0;j<f.scars;j++)pixel::shard(c,b.x-20+j*6,b.y+15,24,-34,1.8f,gold,1);
    bool ult=f.finisher>0,cast=ult||f.power>0;
    if(!cast&&f.swing<=0)return;
    float t=std::clamp(1-(ult?f.finisher:cast?f.power/.46f:f.swing/.21f),0.f,1.f);
    float r=std::clamp(distance(b,p),26.f,90.f);
    if(!cast&&!f.contact)b=p+d*std::min(distance(b,p),HEROES[id].atkRange);
    if(id==H_QYD||id==H_LJZ||id==H_WMQ||id==H_CSJ){
        auto blade=id==H_QYD?pixel::Gale:id==H_LJZ?pixel::Steel:id==H_WMQ?pixel::Cinder:pixel::Claw;
        if(!cast)pixel::sweep(c,blade,p.x,p.y,r,a,f.combo%2?1:-1,t,.85f,alpha);
        if(!cast&&id==H_QYD&&f.contact&&f.combo%3==0)pixel::sweep(c,blade,p.x,p.y,r,a+.16f,-1,t,.95f,alpha);
        if(cast){
            int count=ult?(id==H_CSJ?8:5):2;
            for(int j=0;j<count;j++){
                float u=(t-.63f*j/count)*(ult?2.55f:1.4f);
                if(u<0||u>1)continue;
                float ang=a+j*2.45f;auto origin=b-polar(ang)*(ult?63:41);
                if(id==H_CSJ||id==H_QYD){
                    auto echo=origin+polar(ang)*u*82;
                    drawHeroSprite(c,id,echo.x,echo.y+12,cosf(ang)>0?1:-1,w.seconds(),true,1.36f,.58f*(1-u),true,color,.15f);
                }
                pixel::sweep(c,blade,origin.x,origin.y,ult?89:57,ang,j%2?1:-1,u,.84f,alpha);
            }
            if(id==H_LJZ)for(int k=0;k<12;k++){
                auto z=b+polar(k*pi/6)*(47+t*16);
                pixel::kite(c,z.x,z.y,k%3?2:4,gold,1-t);
            }
        }
    }else if(id==H_LPY){
        int n=ult?5:1;
        for(int k=0;k<n;k++){
            auto q=ult?b+polar(k*2*pi/5+t*2)*74:p;
            float u=std::min(1.f,t*1.4f);
            auto ball=q+(b-q)*u;ball.y-=std::sin(u*pi)*(cast?37:14);
            if(ult)pixel::kite(c,q.x,q.y,8,color,1-t);
            pixel::shard(c,ball.x,ball.y,(q.x-ball.x)*.55f,(q.y-ball.y)*.55f,5,color,alpha);
            circ(c,ball.x,ball.y,cast||f.combo%3==0?8:5,color,alpha);
            circ_o(c,ball.x,ball.y,5,paper,1.5f,alpha);
            ell(c,ball.x,ball.y,1.5f,5,0x40355f,alpha);
        }
    }else if(id==H_HZX){
        if(!cast)pixel::sweep(c,pixel::Tide,p.x+(b.x-p.x)*t,p.y+(b.y-p.y)*t,22,a,1,t,.95f,alpha);
        else for(int j=0;j<5;j++)pixel::sweep(c,w.burn>0?pixel::Cinder:pixel::Tide,b.x,b.y+25-j*12,32+j*11,t*6+j*1.7f,1,t,.54f,alpha);
    }else{
        for(int j=0;j<(ult?4:1);j++){
            auto q=ult?b+polar(t*2+j*pi/2)*78:p;
            if(ult){pixel::kite(c,q.x,q.y,9,color,alpha);pixel::kite(c,q.x,q.y,4,paper,alpha);}
            pixel::fork(c,q.x,q.y,b.x,b.y,t*14+j,alpha*(1-t));
        }
    }
    if(cast||f.contact)pixel::fracture(c,b.x,b.y,std::max(0.f,t-.24f)*1.32f,ult?1.3f:cast?.82f:.45f,a,color);
}
