// 像素画公共画布。以整数坐标作画，缩放只采样相邻像素。
namespace pixel {
static void blit(cairo_t* c,cairo_surface_t* surf,float x,float y,float w,float h,float a=1){
    if(!surf||w<=0||h<=0)return;
    cairo_save(c);
    cairo_translate(c,roundf(x),roundf(y));
    cairo_scale(c,w/cairo_image_surface_get_width(surf),h/cairo_image_surface_get_height(surf));
    cairo_set_source_surface(c,surf,0,0);
    cairo_pattern_set_filter(cairo_get_source(c),CAIRO_FILTER_NEAREST);
    cairo_paint_with_alpha(c,clampf(a,0,1));cairo_restore(c);
}
static void scene(cairo_t* c,int id,float x=0,float y=0,float w=1280,float h=720){
    if(id<0||id>=SC_COUNT||!g_bg[id])return;
    float f=std::max(w/BGW,h/BGH);
    cairo_save(c);cairo_rectangle(c,x,y,w,h);cairo_clip(c);
    blit(c,g_bg[id],x+(w-BGW*f)*.5f,y+(h-BGH*f)*.5f,BGW*f,BGH*f);
    cairo_restore(c);
}
constexpr uint32_t paper=0xffefcf, gold=0xf7ca80, black=0x080f1b, cyan=0x79e7df;
static void shade(cairo_t* c,float x,float y,float w,float h,float a,float b,bool horizontal=false,uint32_t color=black){
    cairo_pattern_t* p=cairo_pattern_create_linear(x,y,x+(horizontal?w:0),y+(horizontal?0:h));
    for(int i=0;i<2;++i)cairo_pattern_add_color_stop_rgba(p,i,cr8(color>>16),cr8((color>>8)&255),cr8(color&255),i?b:a);
    cairo_set_source(c,p);cairo_rectangle(c,x,y,w,h);cairo_fill(c);cairo_pattern_destroy(p);
}
static void slash(cairo_t* c,float x,float y,float w,float h,float s,uint32_t color,float a=1){
    if(w>=20&&h>=12&&s>=0){
        float q=h>42?5:3;
        rect(c,x+q,y,w+s-2*q,q,color,a);
        rect(c,x,y+q,w+s,h-2*q,color,a);
        rect(c,x+q,y+h-q,w+s-2*q,q,color,a);
    }else rect(c,x,y,w,h,color,a);
}
static void kite(cairo_t* c,float x,float y,float r,uint32_t co,float a=1){
    if(r<3){rect(c,x-r,y-r,2*r,2*r,co,a);return;}
    float q=2*r/5;
    for(int i=-2;i<=2;i++)rect(c,x-(2.5f-abs(i))*q,y+(i-.5f)*q,(5-2*abs(i))*q,q,co,a);
}

static void portrait(cairo_t* c,int sp,float x,float y,float size,uint32_t co,float a=1){
    auto f=sp>=0&&sp<HERO_COUNT?g_portrait[sp]:(sp>=9&&sp<SP_COUNT?g_spPortrait[sp-9]:nullptr);
    rect(c,x-5,y-5,size+10,size+10,black,a);
    rect(c,x-3,y-3,size+6,size+6,co,a);blit(c,f,x,y,size,size,a);
}
static void air(cairo_t* c,float t,bool rain,uint32_t color=gold){
    for(int i=0;i<78;i++){
        float x=fmodf(133.91f*i+4.3f*i*i+(rain?-74:26)*t,1340.f);
        float y=fmodf(i*39.1f+(rain?630:-35)*t*(1+i%4*.23f),800.f);
        if(x<0)x+=1340;
        if(y<0)y+=800;
        if(rain)line(c,x,y,x-4,y+20+i%15,0xd6edff,1,.12f+i%4*.04f);
        else kite(c,x,y,1+i%3,color,.46f+.36f*sinf(t*4+i));
    }
}
static void advance(cairo_t* c,float t,uint32_t co){
    float y=659+4*sinf(t*4);
    for(int i=0;i<2;++i) {
        line(c,1186,y-8*i,1198,y+7-8*i,co,2,.95f-.55f*i);
        line(c,1210,y-8*i,1198,y+7-8*i,co,2,.95f-.55f*i);
    }
}
}
namespace pixel {
static void edge(cairo_t* c,float x,float y,float dx,float dy,float width,uint32_t color,float a){
    float len=std::max(.1f,hypotf(dx,dy));
    float nx=-dy/len*width,ny=dx/len*width;
    float blade[]={x-nx,y-ny,x+dx*.82f-nx*.78f,y+dy*.82f-ny*.78f,x+dx,y+dy,x+nx,y+ny};
    poly(c,blade,4,color,a);
    line(c,x+.6f*nx,y+.6f*ny,x+dx,y+dy,0xffffff,.84f,a);
}
static void stroke(cairo_t* c,float r,float start,float span,float width,uint32_t co,float a){
    // 手绘刀芒，笔锋从粗到细
    for(int i=0;i<21;i++){
        float k=i/21.f,ang=start+k*span;
        line(c,r*cosf(ang),r*sinf(ang),r*cosf(ang+span/21),r*sinf(ang+span/21),
             co,width*sinf(.1f+k*3.04f)+.25f,a);
    }
}
}
