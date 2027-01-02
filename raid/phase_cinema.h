// All motion, cuts and wipes sample one host tick. No local timer, random
// number, audio callback or completion handler can advance this performance.
static void transformation(cairo_t* c,const World& w){
    const float t=1-w.cut/float(World::cutLength);
    auto ease=[&](float a,float b){
        float u=std::clamp((t-a)/(b-a),0.f,1.f);return u*u*(3-2*u);
    };
    float in=ease(0,.12f),open=ease(.31f,.62f),out=ease(.80f,1);
    float impact=std::max(0.f,1-std::abs(t-.38f)*11);
    bool king=w.hunt==Throne,glass=w.hunt==Mirror;
    unsigned ink=glass?0x88ebf1:!king?0x95bdff:w.chapter==3?0xff6565:w.chapter==4?0xd7b1ff:0xffb047;
    const char* title=glass?"冰川镜瞳":!king?"雷海斩线":w.chapter==2?"烛龙":w.chapter==3?"完全版 · 审判":"王座崩塌";
    // The scene surface has already been composited onto the game framebuffer.
    auto* p=cairo_create(g_sceneSurf);
    cairo_set_antialias(p,CAIRO_ANTIALIAS_NONE);
    rect(p,0,0,640,360,black);
    float zoom=1.22f+.34f*ease(0,.38f)-.55f*ease(.38f,.99f);
    pixel::scene(p,w.scene(),320-320*zoom,164-180*zoom,640*zoom,360*zoom);
    rect(p,0,0,640,360,black,.58f);
    pixel::shade(p,0,0,640,360,.08f,.92f);
    float x=320+34*(1-open)-34*open,y=king?268:259;
    glow_radial(p,x,150,172,ink,.42f+impact*.44f);
    Enemy e;e.type=king?ET_REN:glass?ET_ZHANG_MIRROR:ET_LINLI;
    e.phaseId=w.phaseId();e.spawnT=0;e.boss=e.alive=true;e.facing=-1;e.hp=e.maxHp=1;e.feeders=3;
    if(t<.38f)e.phaseId=king?w.phaseId()-1:glass?BOSS_ZHANG_CAVE:BOSS_LINLI_1;
    e.animT=2.1f*t+.7f*open;e.act=t<.34f?-1:1;e.actStep=t>.46f;
    auto pose=[&](float u,float v,float scale,int dir){
        cairo_save(p);cairo_translate(p,roundf(u),roundf(v));cairo_scale(p,scale*dir,scale);
        drawEnemyEntity(p,e,0,0,e.animT);cairo_restore(p);
    };
    if(king){
        // White fire rises, judgement drives the lances down, then the
        // fractured crown falls away in the last cut.
        circ(p,x,160,74+open*40,black,.47f);
        for(int k=0;k<24;k++){
            float a=k*pi/12+open*.55f,rad=74+open*40;
            ell_arc(p,x,160,rad,rad,a,a+.21f,ink,k%3?1:3,.85f);
            Vec d=polar(a);
            if(k%3==0)pixel::kite(p,x+rad*d.x,160+rad*d.y,4,ink);
        }
        for(int j=0;j<16;j++){
            float u=22+j*40,seed=float(j*37%17)/17;
            if(w.chapter==2){
                float h=75+180*open+30*sinf(t*15+j);
                pixel::shard(p,u,314,52,-h,20+seed*15,ink,.26f);
                pixel::shard(p,u,313,37,-h*.72f,8,paper,.68f);
            }else if(w.chapter==3){
                float v=-60+open*(210+seed*180);
                pixel::shard(p,u+80,v-300,-116,300,5,ink,.83f);
                pixel::shard(p,u+80,v-300,-116,300,1,paper);
            }else{
                float v=86+75*seed+open*open*(190-120*seed);
                pixel::shard(p,u,v,open*(u-320)*.25f,-90-40*seed,13,ink,.68f);
                pixel::kite(p,u,v,9,black);
            }
        }
    }else if(glass){
        for(int d:{-1,1})for(int j=1;j<=2;j++){
            float u=x+d*(96*j+28*open);
            cairo_save(p);
            cairo_move_to(p,u-37,36);cairo_line_to(p,u+57,36);
            cairo_line_to(p,u+22,301);cairo_line_to(p,u-72,301);cairo_close_path(p);cairo_clip(p);
            rect(p,0,0,640,360,ink,.31f);
            pose(u-6,y+18*(j-1),3.4f,-d);
            rect(p,0,0,640,360,0x112941,.55f);
            cairo_restore(p);
            line(p,u-37,36,u-72,301,ink,1,.86f);
        }
    }else{
        for(int d:{-1,1})for(int k=0;k<3;k++){
            float u=x+d*(102+k*72)*(.55f+open*.55f);
            float v=74+51*k;
            line(p,u,0,u,v,black,5);
            pixel::kite(p,u,v,7,ink);
            pixel::fork(p,u,v,x,157,3*t+k,.94f);
            if(t>.38f)pixel::fork(p,u,v,u+d*94,311,7*t+k,.75f);
        }
    }
    float scale=king?1.42f:glass?3.55f:2.55f;
    float push=.49f*ease(.03f,.38f)-.49f*open;
    pose(x,y+64*push-10*sinf(pi*open),scale*(1+push),1);
    if(glass){
        float eye=x-5*scale*(1+push),v=y+64*push-10*sinf(pi*open)-31*scale*(1+push);
        line(p,eye-116*open,v,eye+116*open,v,gold,1,.95f);
        pixel::kite(p,eye,v,5+impact*11,paper);
    }
    for(int j=0;j<65;j++){
        float u=fmodf(113*j+66*t+640,640),v=fmodf(71*j+(glass?1:-1)*(40+j%4*34)*t+360,360);
        rect(p,u,v,j%3+1,j%4+1,j%3?ink:paper,.74f);
    }
    rect(p,0,0,640,360,ink,.21f*impact);
    float bars=33*in*(1-out);
    rect(p,0,0,640,bars,black);rect(p,0,360-bars,640,bars,black);
    cairo_destroy(p);
    pixel::blit(c,g_sceneSurf,0,0,1280,720,in*(1-out));
    float alpha=ease(.4f,.52f)*(1-out),tx=995+90*(1-alpha);
    if(alpha>0){
        pixel::slash(c,tx-176,495,352,92,23,black,alpha*.90f);
        line(c,tx-136,495,tx+136,495,ink,2,alpha);
        label(c,title,tx,512,34,ink,alpha);
    }
}
