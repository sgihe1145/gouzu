// 庄园雨夜，320 × 180。独立的远景、火线、湿地和人物剪影。
namespace pixel {
static void blaze(Pen p,int x,int y,int height,int width,int phase){
    unsigned fire[]={0xa32c38,0xe84924,0xff842c,0xffd052,0xfff3ae};
    for(int i=0;i<5;++i){
        int h=(height*(10-i*2)+6)/10;
        for(int j=0;j<h;j++){
            float k=(float)j/h;
            int r=std::max(1,int(width*(1-.18f*i)*(1-k)));
            int s=int(j*.32f+k*3*sinf(j*.47f+phase*.9f));
            p.box(x-r+s,y-j,r*2-1,1,fire[i]);
        }
    }
    p.dot(x+height/3,y-height-2,0xff9042);
}
// 分层绘制檐口、双扇窗与墙体砖缝
static void building(Pen p,int x,int y,int w,int h,int floors,int n,Rng& rng){
    unsigned wall=0x1e192e,shadow=0x100f22,lit=0x583040;
    p.box(x,y,w,h,wall);
    for(int i=0;i<w*h/26;i++)p.box(x+rng.i(0,w-4),y+rng.i(0,h-2),3,1,rng.i(0,1)?0x291f32:0x181528);
    int span=w/n,row=h/floors;
    for(int i=0;i<floors;i++){
        int v=y+row*i;
        p.box(x-2,v,w+4,2,shadow);p.box(x-1,v,w+2,1,lit);
        for(int j=0;j<n;j++){
            int u=x+j*span+2;
            bool on=rng.i(0,5)!=0;
            p.box(u-1,v+2,span-2,row-4,shadow);
            p.box(u,v+3,span-4,row-7,on?0xaf3733:0x382338);
            if(on){
                p.box(u,v+3,span-4,rng.i(2,row-8),0xff812c);
                p.box(u+1,v+4,1,3,0xffdf86);
            }
            p.box(u+span/2-2,v+3,1,row-6,wall);
            p.box(u,v+6,span-4,1,wall);p.box(u-1,v+row-3,span-2,1,lit);
            p.box(u-3,v+2,1,row-2,lit);
        }
    }
    p.fill(shadow,{x-4,y,x+3,y-10,x+w-3,y-10,x+w+4,y});
    p.path(0xb34a3d,{x-4,y,x+3,y-10,x+w-3,y-10,x+w+4,y});
    for(int j=0;j<n;j++){
        int u=x+j*span+4;
        p.fill(0x342137,{u-4,y-1,u,y-7,u+4,y-1});p.box(u-1,y-4,2,3,0xe65b27);
    }
}
static void manor(Pen p){
    Rng r(1847);
    unsigned sky[]={0x090e27,0x28345f,0x59527a,0xc55356,0xf67335,0xfe9f40};
    for(int y=0;y<115;++y){
        float k=y/24.f;int n=int(k);
        p.box(0,y,320,1,mixColor(sky[n],sky[n+1],roundf((k-n)*8)*.125f));
    }
    for(int j=0;j<2;j++)for(int i=0;i<48;i++){
        int x=r.i(-12,322),y=r.i(1,85);
        int w=r.i(8,48);
        unsigned col=mixColor(y<44?0x26315a:0x8d455c,0x10132d,j?.55f:.18f);
        for(int a=0;a<5;a++){
            int v=r.i(-5,4);
            p.box(x+v,y-2*a,w,2,col);
            if((a&1)==0)p.box(x+v-6,y-2*a,5,1,col);
            x+=4;w=std::max(3,w-6);
        }
    }
    // 月亮、薄云与龙影
    glow_radial(p.c,210,34,58,0xabcfff,.57f);
    for(int j=-25;j<=25;j++){
        int d=int(sqrtf(650-j*j));
        p.box(210-d,34+j,2*d,1,j>13?0xf1cdbe:0xffecd1);
    }
    for(int i=0;i<32;i++)p.box(187+r.i(0,38),r.i(18,52),r.i(1,4),1,0xf3d8c8);
    for(int i=0;i<14;i++)p.box(165+r.i(-14,18),47+r.i(0,8),r.i(23,43),1,0x78729a);
    unsigned d=0x111129;
    p.fill(d,{199,27,157,3,165,6,177,18,171,15,181,28,179,22,191,30,193,35,203,34,218,23,240,2,267,-6,239,11,253,9,234,17,224,28,223,19,205,33,234,32,257,23,243,31,215,36,202,38,196,44,187,42,194,39,187,37,182,31});
    p.path(0x444972,{166,9,193,27,198,29,217,24,240,3,265,-4});
    p.path(d,{209,33,238,37,250,39,261,38,268,35,271,31});
    p.box(192,35,2,1,0xff803a);
    for(int i=0;i<80;i++){
        int x=r.i(0,319),y=r.i(73,103);p.box(x,y,r.i(4,10),44,0x47243e);
        p.box(x+1,y-2,2,5,0x47243e);
        for(int j=0;j<6;j++)p.dot(x+r.i(0,5),y+r.i(1,16),0xdf6246);
    }
    // 石砌庄园，主楼、钟塔和飞檐
    for(int i=0;i<77;i++){
        int x=r.i(102,282),y=r.i(71,87);
        if(x>160&&x<199)y-=8;
        glow_radial(p.c,x,y-5,25,0xff4a1b,.24f);
        blaze(p,x,y,r.i(8,33),r.i(4,11),i);
    }
    building(p,105,88,161,32,2,16,r);
    building(p,135,79,30,42,3,3,r);
    building(p,201,79,30,42,3,3,r);
    building(p,161,72,42,48,3,4,r);
    building(p,171,61,22,59,3,2,r);
    p.fill(d,{168,62,175,51,181,39,188,52,196,62});
    p.path(0xf1753b,{168,61,174,52,181,40,189,53,194,61});
    p.box(181,38,1,9,0x20172c);
    circ(p.c,182,68,8,d);circ(p.c,182,68,6,0xe6a454);circ(p.c,182,68,5,0x4d2830);
    p.path(gold,{182,64,182,68,185,70});p.box(174,77,16,1,gold);
    p.fill(d,{166,101,182,90,198,101});p.path(0xb15347,{166,101,182,90,198,101});
    p.box(173,101,18,17,0x0d0e20);p.box(177,102,10,16,0xf47834);
    for(int i=0;i<3;i++)p.box(164-3*i,116+i*2,36+6*i,2,i==1?0x382137:0x171225);
    for(int i=0;i<32;i++){
        int x=r.i(102,263),y=r.i(82,116);
        if(abs(x-182)<14)continue;
        if(i%3==0)blaze(p,x,y,r.i(9,18),4,i);
        glow_radial(p.c,x,y,18,0xff6a1b,.29f);
    }
    // 生锈的路灯与雨后的石板路
    for(int y=122;y<180;y++){
        p.box(0,y,320,1,mixColor(0x46263f,0x080b20,(y-122)/58.f));
        for(int i=0;i<11;i++){
            int x=r.i(70,319);
            p.box(x,y,r.i(2,16),1,r.i(0,2)?0x17152d:0x242647);
        }
        int s=(y-122)/3;
        for(int cx:{141,182,208}){
            int x=cx+r.i(-5-s,4+s);
            unsigned a=cx==182?0xf89b4d:0xbc4735;
            p.box(x,y,r.i(1,7+s),1,mixColor(a,0x1c1534,r.f()*.85f));
        }
        if(y%4==0)p.box(183+r.i(-9,12),y,7,1,0xffdc8c);
    }
    for(int x:{112,242,304}){
        int y=x==112?83:72;
        p.box(x-1,y,3,130-y,d);p.box(x-3,120,7,12,d);p.box(x-5,130,11,4,d);
        p.box(x-4,y-8,9,12,d);p.box(x-3,y-7,7,8,0xec8d46);p.box(x-2,y-6,4,6,paper);
        p.fill(d,{x-7,y-8,x,y-15,x+7,y-8});p.box(x,y-19,1,20,d);
        glow_radial(p.c,x,y-4,20,0xff9539,.51f);
    }
    for(int i=0;i<51;i++){
        int x=r.i(0,318),y=r.i(160,182);p.box(x,y,r.i(2,10),22,0x090c20);
        p.box(x,y,r.i(2,6),1,0x313451);
    }
}
static void logotype(Pen p,int x,int y,unsigned color){
    cairo_save(p.c);cairo_translate(p.c,x,y);
    // 狗
    p.fill(color,{1,2,5,2,12,12,13,20,11,33,8,36,2,36,1,32,7,32,9,20,2,27,0,23,8,14});
    p.fill(color,{10,1,14,1,11,7,2,15,0,12,6,7});
    p.fill(color,{18,0,23,0,21,6,36,6,34,32,31,36,24,36,22,32,29,32,30,29,31,10,19,10,16,15,12,13});
    p.box(15,15,4,16,color);p.box(18,15,9,4,color);p.box(24,18,4,11,color);p.box(17,25,10,4,color);
    // 族
    cairo_translate(p.c,41,0);
    p.fill(color,{5,0,10,0,13,6,8,6});
    p.box(0,7,17,4,color);
    p.fill(color,{4,9,9,9,8,15,16,15,15,32,12,36,7,36,6,32,11,32,12,19,8,19,7,26,3,35,0,34,3,22});
    p.fill(color,{21,0,26,0,24,5,37,5,37,9,22,9,19,14,15,12});
    p.fill(color,{22,10,26,10,25,13,36,13,36,17,30,17,30,21,38,21,38,25,32,25,38,33,35,36,28,27,20,36,16,34,24,25,17,25,17,21,26,21,26,17,23,17,20,20,17,18});
    cairo_restore(p.c);
}
static void title(cairo_t* c,cairo_surface_t*& cache,float t){
    if(!cache){
        cache=cairo_image_surface_create(CAIRO_FORMAT_RGB24,320,180);
        auto a=cairo_create(cache);cairo_set_antialias(a,CAIRO_ANTIALIAS_NONE);
        manor({a});
        shade(a,0,0,162,180,1,0,true,0x080b21);
        shade(a,0,0,133,180,.97f,0,true,0x070b1b);
        shade(a,0,81,111,99,0,.8f);
        logotype({a},20,17,0x060618);logotype({a},19,15,0xb94538);
        logotype({a},18,13,0xffedbe);
        rect(a,19,53,76,1,0xe68545);rect(a,19,54,26,1,0xb23229);
        cairo_destroy(a);
    }
    cairo_save(c);cairo_scale(c,4,4);cairo_set_antialias(c,CAIRO_ANTIALIAS_NONE);
    blit(c,cache,0,0,320,180);
    // 庄园前集合。雨点落在角色前，灯光留在后面。
    auto guard=[&](int hero,int x,int y,int scale,int dir){
        rect(c,x-9*scale,y-1,18*scale,scale,0x0a091b,.85f);
        cairo_save(c);cairo_translate(c,x,y);cairo_scale(c,scale*dir,scale);
        blit(c,pose(hero,int(t*1.8f+hero*.6f)&1),-footX,-footY,spriteW,spriteH);
        cairo_restore(c);
    };
    guard(H_CSJ,143,147,2,1);
    guard(H_LJZ,281,145,2,-1);
    guard(H_QYD,214,164,3,-1);
    for(int i=0;i<105;i++){
        int x=100+(i*71+int(t*12))%214,y=120-(i*111+int(t*(13+i%7)))%119;
        if(i%3==0||y>=69)rect(c,x,y,1,1,i%3?0xffb54b:0xff733f,.76f);
        int q=(i*57+int(t*93))%180;
        int dx=107+(i*163-int(t*31)%227+227)%227;
        if(i%2)line(c,dx,q,dx-2,q+5,0xaacbff,1,.21f);
    }
    for(int i=0;i<13;i++){
        float u=fmodf(t*1.2f+i*.23f,1);
        int x=104+i*7,y=131+(i*31)%42;
        rect(c,x-int(u*6),y,int(12*u)+1,1,0xfacf91,.6f*(1-u));
    }
    cairo_restore(c);
}
}
