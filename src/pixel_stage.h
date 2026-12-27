// 对话演出使用 480 格宽的舞台。动作只读当前台词和行内时钟，快进和读档都不需要重播前一行。
static void drawDialogueCast(cairo_t* c,const std::vector<int>& cast,const std::vector<DLine>& lines,int speaker){
    using G=Gesture;
    G cue=lines[g.dlgLine].gesture;
    std::vector<CastPos> team;
    compute_cast_layout(cast,team);
    if(cue==G::Carry&&!cast_has(cast,SP_MIAO))team.push_back({SP_MIAO,322,218,3,false});
    auto find=[&](int id)->CastPos*{
        for(auto& a:team)if(a.hero==id)return &a;
        return nullptr;
    };
    auto ramp=[](float t){t=clampf(t,0,1);return t*t*(3-2*t);};
    auto progress=[&](float start,float duration){return ramp((g.beatT-start)/duration);};
    auto wave=[&](float start,float duration){return sinf(progress(start,duration)*3.14159f);};
    float enter=progress(0,.38f),step=wave(0,.5f),reply=wave(.18f,.42f);
    auto* lead=find(speaker);
    CastPos* partner=nullptr;
    for(int n=g.dlgLine-1;n>=0&&!partner;--n)
        if(lines[n].speaker!=speaker)partner=find(lines[n].speaker);
    if(!partner&&lead)for(auto& a:team)if(&a!=lead&&!a.lying &&
        (!partner||fabsf(a.x-lead->x)<fabsf(partner->x-lead->x)))partner=&a;
    int facing[SP_COUNT]={};
    float reach[SP_COUNT]={},lean[SP_COUNT]={},alpha[SP_COUNT]={};
    for(auto& a:team){
        auto* target=(&a==lead)?partner:lead;
        facing[a.hero]=(target?target->x<a.x:a.x>240)?-1:1;
        alpha[a.hero]=(&a==lead||!lead)?1:.87f;
        if(cue!=G::Talk||a.lying)continue;
        if(&a==lead){
            a.x+=facing[a.hero]*step*5;
            reach[a.hero]=step*.55f;
        }else if(&a==partner){
            lean[a.hero]=-.064f*facing[a.hero]*reply;
            a.y+=reply*3;
        }
    }
    auto place=[&](int id,float x,float y,int dir,float hand=0,float tilt=0){
        auto* p=find(id);if(!p)return;
        p->x=x;p->y=y;facing[id]=dir;reach[id]=hand;lean[id]=tilt;alpha[id]=1;
    };
    pixel::Pen pen{c};
    bool rain=cue==G::Pinned||cue==G::Cover||cue==G::Reach||cue==G::Farewell||cue==G::Arms;
    if(rain){
        float k=cue==G::Pinned?0:cue==G::Cover?enter:1;
        float back=cue==G::Arms?enter:0;
        float hand=cue==G::Reach?step:cue==G::Farewell?1:0;
        place(H_QYD,176+hand*6,230-hand*5,1,hand,-.12f+hand*.23f);
        place(H_LYZ,304-45*k+back*50,220-step*3,back>.5f?1:-1,k, -.11f*k*(1-back));
        glow_radial(c,267+back*50,181,72,0xff6d2a,.18f+.3f*k);
    }else if(cue==G::Shoulder||cue==G::Banter){
        float k=cue==G::Shoulder?enter:1;
        place(H_LHX,262+13*k,222-4*step,1,k,.09f*k);
        place(H_WMQ,326-10*k,221+4*reply,-1,.4f*step,.07f*reply);
    }else if(cue==G::Halt||cue==G::Alarm){
        for(auto& a:team){
            facing[a.hero]=1;
            float k=wave((a.x-40)/1250,.33f);
            a.x-=7*k;a.y+=3*k;
        }
        place(H_QYD,43,220,1,1);
        if(cue==G::Alarm){
            rect(c,0,48,480,196,0xff1321,.12f+.06f*sinf(g.sceneT*12));
            for(int i=0;i<6;i++){
                int x=20+78*i;
                pen.box(x,78,33,6,0xff3a33);
                pen.box(x+5,79,23,2,0xffd6ac);
                rect(c,x+16,84,2,120*enter,0xff655c,.7f);
            }
        }
    }else if(cue==G::Duck){
        float k=progress(.08f,.55f);
        place(H_QYD,140,218+13*step,1,0,.48f*step);
        place(H_CSJ,240-65*k,219-56*wave(.05f,.67f),-1,1,-.23f*step);
        for(int i=0;i<3;i++)pen.path(0x7cffc0,{int(230-65*k),159+5*i,int(220-112*k),145+6*i});
    }else if(cue==G::Photo){
        place(H_LHX,176+26*enter,222,1,enter,.12f*enter);
        place(H_WMQ,304-28*enter,222,-1,enter,-.10f*enter);
    }else if(cue==G::Glasses||cue==G::Refract){
        float k=cue==G::Glasses?enter:1,depart=cue==G::Glasses?progress(.59f,.34f):1;
        place(H_CSJ,302+24*k,221,1,k);
        place(SP_MIAO,432-29*k+40*depart,220-4*step,depart>.4f?1:-1,k*(1-depart));
        alpha[SP_MIAO]=1-depart*.62f;
        if(depart>0)for(int i=0;i<4;i++){
            float y=135+i*16;
            line(c,375,y,423,y-9*depart,0xe09bff,1,.86f);
            line(c,423,y-9*depart,479,y+2,0xe09bff,1,.86f);
        }
    }else if(cue==G::Catch||cue==G::Support){
        float k=cue==G::Catch?enter:1;
        place(H_CSJ,176+29*k,221,1,k,.06f*k);
        place(SP_MIAO,304-42*k,221+7*k,-1,k,-.18f*k);
        place(SP_LIN,425+60*k,219,1);alpha[SP_LIN]=1-k;
    }else if(cue==G::Carry){
        float k=progress(0,.32f),run=progress(.36f,.56f);
        place(H_CSJ,275-80*run,221-3*step,-1,.6f,-.12f);
        place(SP_MIAO,339-27*k-80*run,218-12*k,-1,k,-.25f*k);
    }else if(cue==G::Hide||cue==G::Recall){
        float k=cue==G::Hide?enter:1;
        place(SP_MIAO,112+60*k,220,-1,k);
        place(H_QYD,368-62*k,220,-1);
        place(H_LJZ,240+14*step,223,-1,1);
        ell(c,240,185,125,61,0x080d2d,.4f*k);
        ell_arc(c,240,185,125,61,3.25,6.1,0x8eecff,2,.65f*k);
        if(cue==G::Recall){
            int q=int(26+178*progress(.03f,.52f));
            pen.box(q-46,138,53,3,0x82dcff);pen.box(q-20,139,32,2,0xffffff);
            pen.box(q+8,134,4,11,0xffc372);
        }
    }
    // 先画人物再画递出的道具。手臂以肩膀为起点，方向与脸一致。
    for(auto& a:team){
        int id=a.hero,d=facing[id];
        if(a.lying){drawLyingLiu(c,a.x,a.y,a.scale,1);continue;}
        if(&a==lead){
            int y=int(a.y-22*a.scale)-int(g.time*3)%2*2;
            for(int i=0;i<3;i++)pen.box(int(a.x)-5+2*i,y+2*i,10-4*i,2,pixel::dye[id].scarf);
            glow_ell(c,a.x,a.y-1,10*a.scale,7,pixel::dye[id].scarf,.54f);
        }
        cairo_save(c);cairo_translate(c,roundf(a.x),roundf(a.y));cairo_rotate(c,lean[id]);
        pixel::actor(c,id,0,0,a.scale,d,g.time,alpha[id]);
        cairo_restore(c);
    }
    auto hand=[&](int id,int d,float length,int height){
        auto* a=find(id);if(!a||a->lying||length<.08f)return;
        int s=int(a->scale),x=int(a->x)+d*4*s,y=int(a->y)-5*s;
        int dx=int(6*length),dy=int(height*length);
        for(int pass=0;pass<=1;pass++)for(int n=0;n<=dx;n++){
            int xx=x+d*s*n,yy=y-s*int(roundf(dy*n/float(std::max(dx,1))));
            pen.box(xx-s+pass,yy-s+pass,3*s-2*pass,3*s-2*pass,
                    !pass?pixel::ink:n+1>=dx?0xffc588:pixel::dye[id].coat);
        }
    };
    for(auto& a:team)hand(a.hero,facing[a.hero],reach[a.hero],cue==G::Halt?5:2);
    if(cue==G::Arms)hand(H_LYZ,-facing[H_LYZ],enter,2);
    if(rain){
        pen.box(122,213,65,16,0x14172e);pen.box(125,213,59,6,0x777790);
        pen.box(119,219,57,6,0x434059);pen.box(142,213,4,9,0x22253c);pen.box(185,224,8,5,0x464761);
    }
    if(cue==G::Shoulder||cue==G::Banter){
        auto* a=find(H_LHX);
        if(a){int x=int(a->x)-20,y=211-int(5*step);
            pen.box(x,y,11,5,pixel::cream);pen.box(x-3,y+4,16,12,0x57a6b6);
            pen.box(x-1,y+4,5,9,0xacecf1);}
    }
    if(cue==G::Photo||cue==G::Glasses||cue==G::Refract){
        bool photo=cue==G::Photo;
        float k=cue==G::Refract?1:progress(.12f,.48f);
        int x=photo?279-int(53*k):422-int(79*k),y=photo?194-int(15*step):179+int(14*k);
        if(photo){
            pen.box(x,y,23,16,pixel::cream);pen.box(x+2,y+2,19,10,0x232e50);
            for(int i=0;i<4;i++)pen.box(x+4+4*i,y+4,3,6,pixel::dye[i].scarf);
        }else{
            pen.box(x,y,24,9,pixel::ink);
            for(int i:{2,14})pen.box(x+i,y+2,8,5,0x83e4fb);
        }
    }
}
