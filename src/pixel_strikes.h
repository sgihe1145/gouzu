// 斩击动画原画。每条刀带由外刃、内刃和缺口组成，轨迹先于碎屑收掉。
// 攻击方向与镜头无关。缓存的 12 帧在战场像素画布上就近采样。
namespace pixel {
enum Blade { Gale, Claw, Steel, Cinder, Tide, BladeCount };
struct Ramp { unsigned dark,mid,hot,core; };
constexpr Ramp ramps[]={
    {0x12216a,0x305cef,0x4dd9ff,0xedffff},
    {0x043842,0x00b376,0x5dff9d,0xedffdb},
    {0x67335a,0xd6854e,0xffce66,0xfffce1},
    {0x750f3b,0xeb321c,0xff9322,0xfff490},
    {0x263a78,0x238ddd,0x6effdf,0xf1fff3}
};
static cairo_surface_t* swingCels[BladeCount][12]={};
static void resetCels(){
    for(auto& row:swingCels)for(auto& s:row)if(s){cairo_surface_destroy(s);s=nullptr;}
}
static void shard(cairo_t* c,float x,float y,float dx,float dy,float width,unsigned color,float alpha=1){
    float scale=width/std::max(1.f,std::hypot(dx,dy)),nx=-dy*scale,ny=dx*scale;
    float pts[]={x,y,x+dx*.28f+nx,y+dy*.28f+ny,x+dx,y+dy,x+dx*.43f-nx*.65f,y+dy*.43f-ny*.65f};
    poly(c,pts,4,color,alpha);
}
static void slashCel(cairo_t* c,Blade type,int f){
    static const float head[]={.11,.27,.52,.82,.97,1,1,1,1,1,1,1};
    static const float tail[]={0,0,0,0,.04,.13,.28,.45,.61,.76,.88,.96};
    static const float thickness[]={4,9,15,17,14,12,9,7,5,4,3,1};
    const auto r=ramps[type];
    const float tip=head[f],base=tail[f],width=thickness[f];
    auto trace=[&](float t,float offset,float& x,float& y){
        float p=(t-.5f)*2;
        x=66-53*p*p+6*p+offset;y=61*p+6*p*p;
    };
    auto ribbon=[&](float a,float b,float offset,float w,unsigned color,float alpha){
        if(b<=a)return;
        float pts[4*33];
        for(int j=0;j<=32;j++){
            float k=j/32.f,t=a+(b-a)*k,v=sinf(3.141593f*k);
            float x,y;
            trace(t,offset,x,y);
            pts[j*2]=x;pts[j*2+1]=y;
            pts[130-2*j]=x-w*v*(.67f+.66f*k);
            pts[131-2*j]=y-3*v;
        }
        poly(c,pts,66,color,alpha);
    };
    if(type==Claw){
        for(int i=-1;i<=1;i++){
            float start=-55+108*base,span=(tip-base)*110;
            float x=30+i*12+start*.4f,y=start-i*6;
            shard(c,x,y,span*.42f,span,width*.34f,r.dark,.92f);
            shard(c,x+2,y,span*.42f,span,width*.22f,r.mid);
            shard(c,x+3,y,span*.42f,span,width*.10f,r.core);
        }
    }else{
        float w=width*(type==Cinder?1.34f:type==Steel?.68f:1);
        ribbon(base,tip,2,w+5,r.dark,.9f);
        ribbon(base,tip,0,w,r.mid,1);
        ribbon(base+.026f,tip,-1,w*.64f,r.hot,1);
        ribbon(base+.065f,tip,-1,w*.29f,r.core,1);
        ribbon(base+.18f,tip,4,2,r.core,.97f);
        ribbon(base+.05f,tip-.07f,-w-4,3,r.hot,.77f);
        if(type==Gale||type==Tide){
            ribbon(base,tip-.18f,-w-11,5,r.mid,.9f);
            ribbon(base,tip-.21f,-w-10,2,r.core,1);
        }
        for(int j=0;j<19;j++){
            float k=((j*13)%19)/19.f,t=base+(tip-base)*k,x,y;
            trace(t,-w*sinf(k*3.14f)*.78f,x,y);
            float len=(.3f+.12f*((j*17+f/2)%7))*w;
            if(type==Cinder){
                float v=y-len*.67f;
                float flame[]={x+4,y,x-len*.6f,v+4,x-len*.38f,v,x-len*1.65f,v-len*.58f,
                    x-len*.84f,v+5,x-len*1.2f,v+3,x-len*.52f,y+5};
                poly(c,flame,7,j%3?r.mid:r.hot,.96f);
            }else if(j%3==0)shard(c,x,y,-len,-len*.64f,1.5f,r.dark,.82f);
        }
    }
    // 斩首帧的白边只停留在刀尖。碎片沿切线抛出，避免一圈均匀放射线。
    for(int i=0;i<24;i++){
        float t=(i*17%24)/24.f;
        if(t>tip||t+.6f<base)continue;
        float life=(tip-t)*.53f+base*.8f;
        float x,y;trace(t,4+life*(9+i%5*4),x,y);
        y-=life*(10+i%9);x-=life*(7+i%7);
        shard(c,x,y,2+(t-.5f)*9,-4-life*7,i%3?.95f:2,i%3?r.hot:r.core,1-base*.87f);
    }
}
static void sweep(cairo_t* c,Blade blade,float x,float y,float radius,float ang,int dir,float t,float aspect=1,float alpha=1){
    if(t>=1||t<0)return;
    int frame=std::min(11,int(t*12));
    auto& s=swingCels[blade][frame];
    if(!s){
        s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,156,184);
        auto a=cairo_create(s);cairo_set_antialias(a,CAIRO_ANTIALIAS_NONE);
        cairo_translate(a,46,94);slashCel(a,blade,frame);cairo_destroy(a);
    }
    float scale=radius/68;
    cairo_save(c);cairo_translate(c,roundf(x),roundf(y));cairo_rotate(c,ang);
    cairo_scale(c,scale,scale*aspect*(dir<0?-1:1));
    blit(c,s,-46,-94,156,184,alpha);cairo_restore(c);
}
static void fracture(cairo_t* c,float x,float y,float t,float scale,float angle,unsigned tint){
    if(t>=1||scale<=0)return;
    cairo_save(c);cairo_translate(c,roundf(x),roundf(y));cairo_rotate(c,angle);
    float k=scale*(.65f+.35f*sinf(t*3.14f));
    cairo_scale(c,k,k);
    // 撞击三帧：黑色剪影、白热切口、碎片。
    if(t<.49f){
        Pen p{c};
        p.fill(t<.21f?0x13112c:tint,{-32,-10,-7,-6,-5,-19,3,-6,31,-21,8,1,19,7,5,6,1,24,-5,4,-25,9,-10,1});
        p.fill(t<.21f?tint:0xffffe6,{-20,-7,-4,-4,-3,-11,2,-3,23,-16,4,1,11,5,2,3,0,15,-2,2,-14,5,-5,0});
    }
    float u=1-(1-t)*(1-t);
    for(int i=0;i<17;i++){
        float a=i*2.4f+.4f,q=9+u*(19+(i*19)%32),dx=cosf(a),dy=sinf(a);
        shard(c,q*dx,q*dy*.75f+12*t*t,(1-t)*dx*18,(1-t)*dy*11,2.4f*(1-t)+.5f,i%3?tint:0xffffe4,1-t*t);
    }
    cairo_restore(c);
}
static void fork(cairo_t* c,float x,float y,float u,float v,float phase,float a){
    float px=x,py=y;
    for(int i=1;i<=12;i++){
        float k=i/12.f,off=(i==12?0:7*sinf(17*i+floorf(phase*20)*9));
        float nx=lerpf(x,u,k)+off*.38f,ny=lerpf(y,v,k)+off;
        line(c,px,py,nx,ny,0x3184f3,5,a*.58f);line(c,px,py,nx,ny,0xd2ffff,2,a);
        if(i%4==0)shard(c,px,py,-9,off*3,1,0x99eaff,a);
        px=nx;py=ny;
    }
}
// 战斗专用后处理。只在击中、时间零和施法时运行，UI 在滤镜结束后绘制。
static void grade(cairo_surface_t* surf){
    const auto& a=g.story;
    if(g.state!=GS_PLAY||!(a.impactT>0||g.castFxT>0||g.timeZeroT>0||g.comboHandoffT>0||a.counterT>0))return;
    constexpr int W=640,H=360;
    if(cairo_image_surface_get_width(surf)!=W||cairo_image_surface_get_height(surf)!=H)return;
    cairo_surface_flush(surf);
    int stride=cairo_image_surface_get_stride(surf)/4;
    unsigned* bits=(unsigned*)cairo_image_surface_get_data(surf);
    // 局部折射的位移沿冲击前沿递减。源图复制到小块缓冲，避免重复采样已位移的像素。
    if(a.impactT>0){
        constexpr int R=57,D=2*R;
        int ox=int(a.impactX-g.camX+80)-R,oy=int(a.impactY)-R-14;
        unsigned src[D*D];
        for(int y=0;y<D;y++)for(int x=0;x<D;x++)
            src[y*D+x]=bits[std::clamp(oy+y,0,H-1)*stride+std::clamp(ox+x,0,W-1)];
        float ring=7+43*(1-clampf(a.impactT/.16f,0,1));
        for(int y=4;y<D-4;y++)for(int x=4;x<D-4;x++){
            if(unsigned(x+ox)>=W||unsigned(y+oy)>=H)continue;
            int dx=x-R,dy=y-R;
            float r=sqrtf(float(dx*dx+dy*dy)),w=1-std::abs(r-ring)*.115f;
            if(w<=0)continue;
            int sx=x+int(roundf(dx*w*2/(r+1))),sy=y+int(roundf(dy*w*2/(r+1)));
            unsigned* q=src+sy*D+sx;
            bits[(y+oy)*stride+x+ox]=0xff000000|(q[-1]&0xff0000)|(q[0]&0xff00)|(q[1]&0xff);
        }
    }
    // 取 1/4 分辨率的彩色高光，横纵分离的帐篷滤波，保持角色轮廓的硬边。
    struct RGB{int r,g,b;};
    constexpr int U=W/4,V=H/4;
    static RGB light[V][U],tmp[V][U];
    for(int y=0;y<V;y++)for(int x=0;x<U;x++){
        RGB sum{};
        for(int dy=0;dy<4;dy++)for(int dx=0;dx<4;dx++){
            unsigned v=bits[(y*4+dy)*stride+x*4+dx];
            int r=(v>>16)&255,g=(v>>8)&255,b=v&255;
            if(r+g+b>465||((r>219||g>219||b>219)&&r+g+b>342)){
                sum.r+=r;sum.g+=g;sum.b+=b;
            }
        }
        light[y][x]=sum;
    }
    auto blur=[](RGB a,RGB b,RGB d,RGB e,RGB f){
        return RGB{a.r+2*b.r+3*d.r+2*e.r+f.r,a.g+2*b.g+3*d.g+2*e.g+f.g,a.b+2*b.b+3*d.b+2*e.b+f.b};
    };
    for(int y=0;y<V;y++)for(int x=2;x<U-2;x++){
        auto* q=light[y]+x;tmp[y][x]=blur(q[-2],q[-1],q[0],q[1],q[2]);
    }
    int cold=int(78*clampf(g.timeZeroT*3,0,1));
    for(int y=2;y<V-2;y++)for(int x=0;x<U;x++){
        RGB q=blur(tmp[y-2][x],tmp[y-1][x],tmp[y][x],tmp[y+1][x],tmp[y+2][x]);
        for(int dy=0;dy<4;dy++)for(int dx=0;dx<4;dx++){
            unsigned& v=bits[(y*4+dy)*stride+x*4+dx];
            int r=(v>>16)&255,g=(v>>8)&255,b=v&255;
            if(cold&&r<200){int grey=(r+g*2+b)/4;r+=(grey/2-r)*cold/128;g+=(grey-g)*cold/140;b+=(grey+34-b)*cold/145;}
            v=0xff000000u | unsigned(std::min(255,r+q.r/3050))<<16 | unsigned(std::min(255,g+q.g/3050))<<8 |
              unsigned(std::min(255,b+q.b/3050));
        }
    }
    cairo_surface_mark_dirty(surf);
}
}
