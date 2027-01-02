// Draw in the world buffer before hostile shots. Specks follow closed-form
// trajectories so remote clients reconstruct the same pose without RNG.
static void contact_art(cairo_t* c){
    for(int id=0;id<HERO_COUNT;id++){
        const Contact& h=g.heroes[id].touch;
        if(h.age>=h.length())continue;
        float u=h.age/h.length(),a=1-u*u,reach=12+5*h.weight;
        float k=1-(1-u)*(1-u)*(1-u),r=reach*k;
        unsigned co=HEROES[id].color,hot=0xfff6dd;
        cairo_save(c);
        cairo_translate(c,roundf(h.x-g.camX),roundf(h.y-16));
        cairo_scale(c,h.face,1);
        auto cut=[&](float y,float slope,float span){
            pixel::shard(c,-span*.65f,y+slope*span*.65f,span*1.65f,-slope*span*1.65f,3*a,co,a);
            pixel::shard(c,-span*.47f,y+slope*span*.47f,span*1.38f,-slope*span*1.38f,1.4f*a,hot,a);
        };
        switch(id){
        case H_QYD:case H_HZX:
            for(int j=0;j<2;j++)ell_arc(c,r*.25f,0,r+5+j*5,7+r*.53f+j*4,-1.8f+u,1.7f+u,co,2-j,a);
            if(id==H_QYD)cut(0,.58f,r+4);
            else for(int j=-1;j<=1;++j)pixel::shard(c,r*.7f,j*6,-14*a,j*3,1.6f,hot,a);
            break;
        case H_CSJ:
            for(int j=-1;j<=1;j++)cut(j*5,.75f+j*.14f,r+5-j*3);
            break;
        case H_LJZ:
            cut(0,.16f,8+r*1.26f);
            if(k>.48f)cut(1,-1.4f,r*.63f);
            break;
        case H_LPY:case H_LHX:
            for(int j=0;j<2;j++)ell_arc(c,r*.5f-j*5,0,4+r*.43f,6+r*.84f,-2,2,j?hot:co,j?1:3,a);
            for(int j=-1;j<=1;j++)pixel::shard(c,0,0,9+r,j*9,2,co,a);
            break;
        case H_FZX:
            for(int s:{-1,1})for(int t:{-1,1}){
                float b=4+9*a;
                rect(c,b*s-2,b*t,5,1,co,a);rect(c,b*s,b*t-2,1,5,hot,a);
                rect(c,(b+5)*s,b*t,2,2,co,a);
            }
            break;
        default:
            for(int j=-2;j<=2;++j)pixel::shard(c,j*2,3,j*(3+r*.3f),-k*(21-abs(j)*4),3*a,j?co:hot,a);
            if(id==H_WMQ)cut(1,.9f,r);
        }
        if(h.weight>=2)for(int j=0;j<4;j++){
            float p=j*1.5708f+.15f+h.serial*.31f;
            ell_arc(c,0,0,r*1.3f,r,p,p+.87f,h.weight==4?0xffc761:co,2,a*.78f);
        }
        for(int j=0;j<3+h.weight*2;j++){
            float p=(j*2.4f+h.serial)*.91f,d=(r+4)*(1+(j%3)*.22f);
            float x=cosf(p)*d,y=sinf(p)*d;
            pixel::shard(c,x,y+13*u*u,-x*.32f,-y*.28f,1.6f*a,j%2?hot:co,a);
        }
        cairo_restore(c);
    }
}
static void struck_pose(cairo_t* c,Enemy& e){
    const Contact* last=nullptr;
    for(auto& hero:g.heroes){
        auto& h=hero.touch;
        if(h.target==e.id&&h.age<.12f&&(!last||h.age<last->age))last=&h;
    }
    float x=e.x-g.camX;
    if(!last){drawEnemyEntity(c,e,x,e.y,g.time);return;}
    float stop=.009f+.007f*last->weight;
    float recoil=last->face*(1+last->weight*.88f)*(e.boss?.62f:1.f);
    float t=std::max(0.f,last->age-stop)/(.12f-stop);
    Enemy pose=e;
    pose.animT-=std::min(last->age,stop);
    float push=recoil*(1-t)*(1-t);
    cairo_save(c);
    cairo_matrix_t lean{1,0,-push*.017f,1,push*.017f*e.y,0};
    cairo_transform(c,&lean);
    drawEnemyEntity(c,pose,x+push,e.y,g.time);
    cairo_restore(c);
}
