namespace pixel {
static int location(int scene){
    static constexpr int plate[]={0,1,2,3,4,5,5,6,7,8,8,12,13,14,15,16,16,16,17,17,17,18,22,23,24,24,25,26,9,10,10,11,9,19,20,21};
    static_assert(sizeof(plate)/sizeof(*plate)==SC_COUNT);
    return scene>=0&&scene<SC_COUNT?plate[scene]:0;
}

static void landscape(cairo_t* c){
    float t=g.time,left=g.arenaL-g.camX,right=g.arenaR-g.camX;
    float top=g.arenaT,bottom=g.arenaB;
    int loc=location(g.sceneId);
    bool foundry=(loc>=3&&loc<=7)||loc==17;
    bool embers=loc==0||loc==6||loc==7||loc==11||loc==21;
    bool snow=loc>=24;
    uint32_t light=embers?0xff953d:snow?0xafeaff:loc==10?0xd88fff:loc==17?0xbeec75:0x83d9ec;
    uint32_t warm=embers?0xffd278:snow?0xabdbff:0xffb05a;
    float reach=g.route.active?std::max(0.f,g.route.finish-788.f):0;
    float scroll=g.camX-360.f;
    float parallax=reach>0?clampf(scroll/reach,0,1):0;
    scene(c,g.sceneId,-85-115*parallax,-4,650+(reach?115:0),368);
    shade(c,-80,0,640,80,.52f,0);
    shade(c,-80,top-38,640,100,0,.65f);
    rect(c,-80,top+62,640,bottom-top-62,black,.65f);
    shade(c,-80,bottom,640,360-bottom,.65f,.98f);
    // 以世界坐标铺地，近景随人移动，厂房和天际线慢一层。
    const unsigned base=snow?0x45677e:loc==10?0x362d58:loc==17?0x1e3d43:
                        embers?0x453044:foundry?0x2b364c:loc==16?0x33465c:0x26364d;
    const unsigned seam=darker(base,.7f),rim=mixColor(base,light,.24f);
    cairo_save(c);cairo_rectangle(c,left,top,right-left,bottom-top);cairo_clip(c);
    rect(c,left,top,right-left,bottom-top,seam);
    for(int j=0;top+28*j<bottom;j++){
        int y=int(top)+28*j;
        int origin=int(roundf(left))-(foundry?0:j%2*24);
        int i=std::max(0,(-130-origin)/48);
        for(int x=origin+48*i;x<std::min(560.f,right);x+=48,i++){
            unsigned seed=(i*71+133*j+53*loc)%997;
            unsigned tile=(seed%5)?base:mixColor(base,rim,.27f);
            rect(c,x+1,y+1,47,27,tile);
            rect(c,x+1,y+1,47,1,rim,.69f);
            rect(c,x+1,y+2,1,26,rim,.5f);
            rect(c,x+2,y+26,45,2,seam,.61f);
            if(foundry){
                rect(c,x+4,y+4,2,2,seam);
                rect(c,x+43,y+22,2,2,seam);
                if(seed%7==2){
                    rect(c,x+7,y+5,33,17,seam);
                    for(int k=0;k<8;k++)rect(c,x+9+k*4,y+6,2,15,tile);
                    rect(c,x+7,y+22,33,1,rim);
                }else if(j==0||bottom-y<=28){
                    for(int z=0;z<4;z++)for(int k=0;k<4;k++)
                        rect(c,x+z*12+5-k,y+9+2*k,5,2,seed%3?0xd19957:0x847662,.53f);
                }
            }else if(snow){
                rect(c,x+4,y+1,10+seed%32,2,0x9fe4ff,.45f);
                rect(c,x+6,y+3,5+seed%9,1,0xc7eafa,.41f);
            }else if(seed%7==0){
                rect(c,x+3,y+3,6,2,rim);rect(c,x+3,y+3,2,6,rim);
                rect(c,x+39,y+23,6,2,rim);rect(c,x+43,y+19,2,6,rim);
            }
            rect(c,x+7+seed%24,y+6+seed%14,4+seed%11,1,rim,.6f);
        }
    }
    for(int i=0;i<15;i++){
        float x=i*95.f-120-fmodf(scroll*.47f,420);
        if(x<-140||x>600)continue;
        unsigned co=i%3?light:warm;
        tri(c,x,top,x-55,bottom,x+19,bottom,co,.07f);
        for(int j=0;j<12;++j){
            float k=fmodf(i*41+j*19,251)/251.f;
            int cx=int(x-12*k+14*sinf(i+j*4.f+t*.38f)),y=int(top+k*(bottom-top));
            rect(c,cx,y,3+j*3%22,1,co,.19f*(1-k));
        }
    }
    cairo_restore(c);
    shade(c,left,top,right-left,26,.62f,0);
    shade(c,left,bottom-33,right-left,33,0,.46f);
    // 远侧挡板，走道边缘嵌灯及地面反光。
    for(float x=left;x<right&&x<590;x+=64){
        if(x<-190||x>630)continue;
        float w=std::min(64.f,right-x);
        rect(c,x,top-5,w,6,black,.74f);
        line(c,x,top-5,x+w,top-5,light,.7f,.7f);
        line(c,x,top+4,x+w,top+4,light,.55f,.5f);
        line(c,x,bottom,x+w,bottom,warm,1,.73f);
        rect(c,x+2,bottom+2,w,3,black,.84f);
        if(w<40)continue;
        if(foundry){
            rect(c,x,top-19,4,15,black);
            rect(c,x,top-23,4,4,0xff643b);
            rect(c,x+1,top-23,2,2,0xffdd71);
            glow_radial(c,x+2,top-22,11,0xff5e2c,.44f);
            line(c,x,top-17,x+w,top-17,0x071320,2);
            line(c,x,top-18,x+w,top-18,light,.6f,.7f);
            for(int i=0;i<5;++i)slash(c,x+i*6,bottom+3,3,3,3,warm,.44f);
        }
        rect(c,x+16,top-4,15,1.4f,warm);
        glow_radial(c,x+22,top,16,warm,.33f);
    }
    for(float x:{left,right}){
        float dir=x==left?-1:1;
        shade(c,x+(dir<0?-100:0),top,100,bottom-top,dir<0?.68f:0,dir<0?0:.68f,true);
        line(c,x,top,x,bottom,light,.9f,.6f);
        for(int i=0;i<5;i++)kite(c,x,top+(bottom-top)*.25f*i,2.5f,light,.8f);
    }
    // 前景的栏杆、悬索和煤灰
    if(foundry){
        for(float x=-120-fmodf(scroll,156);x<580;x+=156){
            rect(c,x,bottom+11,156,4,0x040b14,.9f);
            rect(c,x,bottom+4,7,48,0x090e1a);
            line(c,x,bottom+11,x+156,bottom+11,warm,.8f,.7f);
            for(int j=0;j<2;j++){
                cairo_move_to(c,x,-1);cairo_curve_to(c,x+46,30+18*j,x+120,14+j*14,x+156,-4);
                col(c,black,.83f);cairo_set_line_width(c,j?1:2);cairo_stroke(c);
            }
        }
    }
    for(int i=0;i<64;i++){
        float k=i*23.4f,x=fmodf(5200+k*4.25f-scroll*.53f+t*(snow?-7:11),660)-90;
        float y=fmodf(k*2.75f+360+fmodf(t*(embers?-38:69),360),360);
        if(embers||snow)kite(c,x,y,.6f+(i%3)*.38f,warm,.71f);
        else line(c,x,y,x-1,y+5,light,.6f,.2f);
    }
}
static void waypoints(cairo_t* c,float t){
    if(!g.route.passage&&!g.exitGateActive)return;
    bool console=g.exitGateActive&&!g.exitGateOpen;
    float x=g.exitGateActive?g.exitGateX:g.route.next,y=g.exitGateActive?g.exitGateY:206;
    if(console)for(auto &p:g.props)if(p.kind==9){x=p.x+p.w*.5f;y=p.y+p.h*.5f;}
    x-=g.camX;
    if(g.route.walkIn&&g.sceneId!=SC_TUNNEL){
        float v=x+36;
        if(g.sceneId==SC_GATE || g.sceneId==SC_GLACIER_GATE){
            bool cold=g.sceneId==SC_GLACIER_GATE;
            for(int d:{-1,1}){
                float a=v+d*39;
                rect(c,a-38,57,74,136,black);
                rect(c,a-35,62,69,126,cold?0x2e5376:0x754539);
                rect_o(c,a-31,67,60,115,cold?cyan:gold,2);
                for(int j=0;j<6;j++){
                    float b=80+j*15;
                    line(c,a-21*d,b,a+16*d,b+12,cold?0x658bbb:0xb68042,5);
                    rect(c,a+18*d,b,5,5,cold?0xc2fcff:gold);
                }
            }
            circ_o(c,v,126,39,cold?cyan:gold,4);kite(c,v,126,13,paper);
            rect(c,v-2,60,4,132,cold?cyan:ink);
        }else if(g.sceneId==SC_INVERTED){
            for(int i=0;i<13;i++)rect(c,v-71+8*i,187,6,22,ink);
            actor(c,H_LHX,v-21,187,3,-1,t,.56f+.17f*sinf(t*7));
            line(c,v+94,115,v-5,159,0xf84756,3);
        }else if(g.sceneId==SC_TOWER_LIGHT_32){
            line(c,v-345,172,v,172,ink,6);rect(c,v-23,115,46,62,ink);
            rect_o(c,v-23,115,46,62,cyan,3);
            for(int j=0;j<4;j++)rect(c,v-15,124+11*j,30,6,j==int(t*4)%4?gold:cyan);
        }else{
            for(int j=0;j<5;j++)for(int i=0;i<3;i++){
                float a=v-80*j+i*7,b=162+(j%2)*39;
                line(c,a,b,a-12,b+26,ink,4);line(c,a+2,b,a-10,b+26,0x9b8471,1);
            }
        }
    }else if(g.route.walkIn){
        float k=clampf(1-(g.route.next-g.playerX)/160,0,1);
        for(int j=1;j<=3;++j){
            float v=x+7*j;
            glow_radial(c,v,g.arenaT,18,0xff3132,k);
            line(c,v,g.arenaT,x+30-7*j,g.arenaB,0xff3e42,1,k);
            line(c,v,g.arenaT,x+30-7*j,g.arenaB,0xffaaa8,.4f,k);
        }
    }
    uint32_t co=console?gold:cyan;
    if(x>510 || x<-28) return;
    glow_ell(c,x,y,40,16,co,.42f);
    ell_o(c,x,y,22,9,co,1,.85f);
    if(console){kite(c,x,y-41+sinf(t*4)*3,7,co);kite(c,x,y-41+sinf(t*4)*3,4,black);return;}
    for(int i=0;i<3;i++){
        float dx=x-13+9*i+sinf(t*5)*3;
        line(c,dx,y-6,dx+7,y,co,1.8f,.98f-.22f*i);
        line(c,dx,y+6,dx+7,y,co,1.8f,.98f-.22f*i);
    }
    if(g.exitGateActive){
        shade(c,x-14,y-64,28,58,0,.32f,false,co);
        for(int i:{-1,1})line(c,x+16*i,y,x+16*i,y-52,co,1,.87f);
    }
}
}
