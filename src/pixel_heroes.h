// 19 格骨架，每格细分为 2×2 像素。每帧脚底锚定在图块的 (24,29)，左右翻转不改变落点。
namespace pixel {
constexpr int poseCount=13, spriteW=48, spriteH=32, footX=24, footY=29;
static cairo_surface_t* sprites[SP_COUNT][poseCount]={};
static void sword(Pen p,int x,int y,int dx,int dy,bool heavy,unsigned steel){
    int n=std::max(abs(dx),abs(dy)),w=heavy?2:1;
    int u=abs(dy)>abs(dx),v=1-u;
    // 从剑尖往回排格，避免斜刃断开。
    for(int layer=0;layer<2;layer++){
        for(int i=n-layer;i>=1;--i){
            int q=x+int(roundf(i*dx/float(n))),r=y+int(roundf(i*dy/float(n)));
            int a=(i>=n-1?0:w)+1-layer;
            p.box(q-u*a,r-v*a,1+2*a*u,1+2*a*v,layer?steel:ink);
            if(layer&&i>=3)p.dot(q+u*a,r+v*a,heavy?0xff5256:0xfffdfa);
        }
    }
    cairo_save(p.c);cairo_scale(p.c,.5,.5);
    p.path(heavy?0xa74446:0x4185b5,{2*x,2*y,2*x+2*dx,2*y+2*dy});
    p.path(heavy?0xff7e3a:0xe6fcff,{2*x+u,2*y+v,2*x+2*dx,2*y+2*dy});
    p.dot(2*x+2*dx,2*y+2*dy,0xffffff);
    cairo_restore(p.c);
    p.box(x-u*(w+1),y-v*(w+1),1+u*(w+1)*2,1+v*(w+1)*2,0xffbd52);
}
static void sprite(Pen p,int id,int frame,bool armed=true){
    const auto d=dye[id];
    bool run=frame>=2&&frame<8,attack=frame>=8&&frame<12,dash=frame==12;
    int i=run?frame-2:0,j=attack?frame-8:0;
    constexpr int lean[]={-1,1,2,1},sink[]={0,1,2,1},step[]={4,2,0,-4,-2,0},lift[]={0,0,0,1,2,1};
    int x=dash?4:run?1:attack?lean[j]:0;
    int y=dash?3:run?-(i%3==0):attack?sink[j]:frame;
    const unsigned shade=darker(d.coat,.62f);
    // 两只短靴交替落地，两帧待机只压低一格。
    for(int k:{1,-1}){
        int a=(i+(k==1?0:3))%6;
        int xx=run?step[a]:k*(attack?4:dash?5:2),yy=run?-lift[a]:0;
        p.box(xx-2,yy-4,4,4,ink);p.box(xx-1,yy-3,2,2,0x3c3856);
        p.box(xx,yy-2,3,2,ink);p.box(xx,yy-2,2,1,k==1?cream:0x858099);
    }
    cairo_save(p.c);cairo_translate(p.c,x,y);
    if(armed&&id==H_QYD)sword(p,-5,-5,-7,attack?-8:run?2:-4,false,0x589ee0);
    if(id==H_LJZ||id==H_LYZ||id==SP_MIAO){
        p.box(-6,-6,11,5,ink);p.box(-5,-5,9,3,shade);p.box(-6,-3,3,1,d.scarf);
    }
    if(id==H_QYD||id==H_WMQ||id==H_HZX||id==SP_HUO){
        int len=run||dash?6:4,flap=(frame%3)-1;
        p.box(-4-len,-8,len+2,3,ink);p.box(-5-len,-8+flap,4,3,ink);
        p.box(-4-len,-7,len,1,d.scarf);p.box(-4-len,-7+flap,2,1,d.scarf);
    }
    p.box(-4,-8,9,6,ink);p.box(-3,-7,7,4,d.coat);p.box(-3,-4,7,1,shade);
    p.box(1,-6,1,3,ink);p.dot(1,-4,0xffce66);
    p.box(-4,-8,9,2,d.scarf);
    // Costumes remain readable even at dialogue scale without nameplates.
    if(id==SP_LIN){
        p.box(-6,-7,13,5,ink);p.box(-5,-7,11,4,0x252035);
        p.box(-3,-7,7,5,0xbc8531);p.box(-3,-6,7,1,0x281d2c);
        p.box(-2,-4,6,1,0x281d2c);p.box(-6,-4,3,3,ink);
        p.box(4,-7,2,5,ink);p.dot(3,-6,cream);
    }else if(id==SP_ZHANG){
        p.box(-5,-8,10,6,0x15172c);
        for(int j=0;j<3;j++)p.box(-4,-8+2*j,9,1,0x38405a);
        p.box(2,-8,1,6,ink);p.dot(3,-6,cream);
        p.box(-3,-3,2,1,0x466c97);
    }else if(id==SP_HUO){
        for(int j=0;j<4;j++)p.box(-3,-7+j,6-j,1,j%2?0x45627b:0x8cc7dc);
        p.box(1,-7,1,5,ink);p.dot(0,-5,cream);
    }
    if(id==H_CSJ){p.box(-1,-6,1,3,cream);p.box(-2,-5,3,1,cream);}
    if(id==H_LPY){p.box(-1,-6,3,1,cream);p.box(1,-6,1,3,cream);}
    if(id==H_LJZ||id==H_LYZ){p.box(0,-7,3,2,cream);p.box(1,-6,1,3,0xbc4141);}
    int ax=run?-4-step[i]/2:-4,ay=run?-6+lift[i]:-6;
    p.box(ax-1,ay,4,4,ink);p.box(ax,ay+1,2,2,id==H_LPY?0xffb576:d.coat);p.box(ax,ay+2,2,1,0xffc179);
    head(p,id);
    const int hx[]={-6,6,7,6},hy[]={-9,-9,-6,-4};
    int a=attack?hx[j]:dash?-6:5,b=attack?hy[j]:run?-5-lift[i]:-5;
    if(armed){
        if(id==H_QYD||id==H_LJZ||id==H_WMQ||id==SP_LIN||id==SP_MIAO){
            constexpr int dx[]={-5,4,12,10},dy[]={-10,-12,-2,3};
            int u=attack?dx[j]:dash?-10:run?10:8,v=attack?dy[j]:dash?1:run?-2:-7;
            bool heavy=id==H_WMQ||id==SP_LIN;
            if(id==SP_LIN){
                sword(p,a+(u<0?-2:2),b+(v<0?-1:0),u,v,true,0x202036);
                p.path(0x70ccff,{a,b,a+u,b+v});p.dot(a+1,b,gold);
            }else sword(p,a+(u<0?-2:2),b+(v<0?-1:0),u,v,heavy,heavy?0x483654:id==H_LJZ?0xffce67:0x86d5ff);
        }else if(id==H_LPY){
            int h=a+4,l=b-2+(run?lift[i]:frame%2);
            p.box(h-2,l-3,5,7,ink);p.box(h-3,l-2,7,5,ink);
            p.box(h-2,l-2,5,5,0x383b56);p.box(h-2,l+1,5,2,0x141326);
            p.box(h-2,l,5,1,0x83778d);p.box(h,l-2,1,5,0x83778d);p.dot(h-1,l-2,cream);
        }else if(id==H_FZX){
            p.box(a+1,b-5,7,6,ink);p.box(a+2,b-4,5,4,0x15638a);
            p.box(a+2,b-4,4,1,0x5ffeff);p.box(a+3,b-2,2,1,0x5ffeff);p.dot(a+6,b-1,cream);
        }else if(id==H_LHX){
            p.box(a,b-4,6,6,ink);p.box(a+1,b-3,4,4,0xb85630);
            p.box(a+1,b-3,4,2,d.scarf);p.box(a+2,b-3,1,3,cream);
        }else if(id==H_LYZ){
            int h=a+4,l=b-1;
            p.box(h-2,l-3,5,4,0xfc4c23);p.box(h-1,l-5,3,6,0xff8a19);
            p.box(h-1,l-2,3,3,0xffdd3d);p.box(h,l-2,1,2,cream);p.dot(h+1-frame%2,l-7,0xffc43a);
        }else if(id==H_CSJ||id==H_HZX){
            for(int n=0;n<3;++n){
                int h=a+2+n,l=b-1+2*n;
                p.path(d.scarf,{h,l,h+3,l-3,h+5,l-3});p.dot(h+3,l-3,cream);
            }
        }
    }
    p.box(a-1,b-1,4,4,ink);p.box(a,b,2,2,0xffc18c);p.box(a,b,2,1,cream);
    cairo_scale(p.c,.5,.5);
    p.box(2*a,2*b,4,1,0xffdc9b);p.box(2*a,2*b+3,4,1,0xc86f51);
    p.box(ax*2,ay*2+2,4,1,lighter(d.coat,.52f));
    if(id==H_LPY&&armed){
        int m=2*(a+4),n=2*(b-2+(run?lift[i]:frame%2));
        p.path(0x783135,{m-4,n-3,m-2,n,m-2,n+3,m-3,n+4});
        p.path(0x783135,{m+5,n-3,m+3,n,m+3,n+3,m+4,n+4});
        p.box(m-3,n-4,2,1,0xfff5ba);
    }
    cairo_restore(p.c);
}
static cairo_surface_t* pose(int id,int f){
    auto& surface=sprites[id][f];
    if(!surface){
        surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,2*spriteW,2*spriteH);
        auto c=cairo_create(surface);
        cairo_scale(c,2,2);cairo_translate(c,footX,footY);cairo_set_antialias(c,CAIRO_ANTIALIAS_NONE);
        sprite({c},id,f);cairo_destroy(c);
    }
    return surface;
}
}
static void drawHeroSprite(cairo_t* c,int hero,float x,float y,int facing,float animT,bool moving,float scale,float alpha,bool ghost,uint32_t tint,float flash){
    if(hero<0||hero>=HERO_COUNT||alpha<=0)return;
    int f=moving?2+int(animT*13)%6:(int(animT*1.8f+hero)&1);
    if(g.state==GS_PLAY&&hero==g.active&&!ghost){
        float age=g.story.attacker==hero?.24f-g.story.attackT:1;
        if(g.castFxT>0&&g.castFxHero==hero)age=.42f+g.castFxSlot*.05f-g.castFxT;
        if(age>=0&&age<.24f)f=age<.036f?8:age<.102f?9:age<.164f?10:11;
        if(g.dodging||g.bronzeT>0)f=12;
    }
    if(ghost)f=12;
    cairo_save(c);cairo_translate(c,roundf(x),roundf(y));
    float s=scale*2.f/1.38f;
    cairo_scale(c,(facing<0?-1:1)*s,s);
    if(!ghost){
        rect(c,-7,-1,15,2,0x05071b,.73f*alpha);rect(c,-5,1,10,1,0x05071b,.4f*alpha);
        if(g.state==GS_PLAY&&g.active==hero)rect(c,-4,1,8,1,HEROES[hero].color,alpha);
    }
    auto image=pixel::pose(hero,f);
    pixel::blit(c,image,-pixel::footX,-pixel::footY,pixel::spriteW,pixel::spriteH,ghost?0:alpha);
    if(ghost||flash>.01f){
        col(c,ghost?tint:0xffefea,alpha*(ghost?1.f:flash));cairo_scale(c,.5,.5);cairo_mask_surface(c,image,-2*pixel::footX,-2*pixel::footY);
    }
    cairo_restore(c);
}

namespace pixel {
// 对话、合照和过场共用小人。收起武器，避免挡住身边的人。
static void actor(cairo_t* c,int id,float x,float y,float size,int facing,float t,float alpha=1){
    if(id<0||id>=SP_COUNT||id==SP_NARR)return;
    cairo_save(c);cairo_translate(c,roundf(x),roundf(y));
    cairo_scale(c,size*facing,size);
    rect(c,-7,-1,14,2,0x080919,alpha*.54f);
    if(alpha<.999f){cairo_rectangle(c,-13,-22,23,25);cairo_clip(c);cairo_push_group(c);}
    sprite({c},id,int(t*1.9f+id)&1,false);
    if(alpha<.999f){cairo_pop_group_to_source(c);cairo_paint_with_alpha(c,alpha);}
    cairo_restore(c);
}
}
