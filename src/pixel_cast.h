namespace pixel {
// 双股螺旋从地面收束到风眼，再向高处张开。与场地半径、寿命共用参数。
static void vortex(cairo_t* c,float x,float y,float radius,float time,float alpha,bool fire){
    auto ramp=ramps[fire?Cinder:Tide];
    float h=std::min(105.f,radius*.92f),spin=floorf(time*24)*.34f;
    for(int s=0;s<2;s++){
        float px=0,py=0;
        for(int j=0;j<=54;j++){
            float p=j/54.f,v=spin+3.14159f*s-p*9.f;
            float r=radius*(.16f+.69f*p*p);
            float u=x+r*cosf(v)+10*sinf(spin*.3f+p*4),w=y-p*h+r*sinf(v)*.21f;
            if(j>0){
                float fade=alpha*std::min(1.f,(1-p)*8)*(sinf(v)>0?.93f:.38f);
                float width=(fire?8:4)*(p+.55f);
                line(c,px,py,u,w,ramp.mid,width+3,fade);
                line(c,px,py-2,u,w-2,ramp.hot,width*.6f,fade);
                if(sinf(v)>0)line(c,px,py-2,u,w-2,ramp.core,1.6f,fade);
                if(fire&&j%2==1)shard(c,u,w,5*cosf(v),-12-7*sinf(v*7),4,j%3?ramp.mid:ramp.hot,fade);
            }
            px=u;py=w;
        }
    }
    for(int i=0;i<35;i++){
        float k=fmodf(i*.618f+time*.84f,1.f),v=spin+i*2.4f-7*k;
        float u=x+radius*(.5f+k*.44f)*cosf(v),w=y+radius*.28f*sinf(v)-h*k;
        shard(c,u,w,-6*sinf(v),-7+3*cosf(v),1.6f,i%3?ramp.hot:ramp.core,alpha*(1-k*k));
    }
}
// Each finisher has a distinct silhouette. Draw in the existing half-second
// action window, behind the hit sparks and hostile projectiles.
static void signature(cairo_t* c,int id,float k,float a){
    const float r=27+65*(1-(1-k)*(1-k));
    if(id==H_LJZ){
        // Four watch faces, the last dial fractures first.
        for(int i=0;i<4;i++){
            float x=(i-1.5f)*39,y=-38-13*sinf(i*1.05f)-k*9;
            if(i==3&&k>.45f){
                float d=44*(k-.45f);
                for(int j=0;j<6;j++)shard(c,x+d*cosf(j),y+d*sinf(j),6*cosf(j),9*sinf(j),3,0x9adfff,a);
                continue;
            }
            circ(c,x,y,15,black,a*.82f);circ_o(c,x,y,14,i==3?0xff6e44:gold,1.7f,a);
            line(c,x,y,x+11*cosf(k*12),y-11*sinf(k*12),paper,1.5f,a);
            line(c,x,y,x-5,y-4,gold,2,a);
        }
    }else if(id==H_LHX){
        for(int j=0;j<14;j++){
            float v=j*.4488f,x=r*cosf(v),y=17+r*.35f*sinf(v);
            shard(c,x,y,4*cosf(v),-31*a,7,j%3?0xf39a44:paper,a);
        }
        ell_o(c,0,16,r,r*.36f,0xffbf54,4,a);
    }else if(id==H_LPY){
        if(g.stageIdx>=ALLEY){
            for(int j=0;j<5;j++){
                float x=(k*142-j*22);
                if(x<0)continue;
                ell_o(c,x,0,6,24-3*j,0x8ffde7,2,a*(1-j*.15f));
            }
            shard(c,12,0,156*k,0,8,0xccfff7,a);
        }else for(int j=0;j<5;j++){
            float v=k*2+j*1.2566f;
            line(c,r*cosf(v),r*sinf(v)*.68f,r*cosf(v+2.513f),r*sinf(v+2.513f)*.68f,0xc9acff,1.5f,a);
            kite(c,r*cosf(v),r*sinf(v)*.68f,7,paper,a);
        }
    }else if(id==H_FZX){
        for(int i=0;i<4;i++){
            float x=(i-1.5f)*47;
            rect(c,x-9,11,18,3,0x63fdff,a);
            shard(c,x,10,0,-111*a,6,0x2295fb,a);shard(c,x,10,0,-95*a,2,paper,a);
        }
    }else if(id==H_HZX){
        for(int j=0;j<3;j++){
            float v=k*8+j*2.0944f;
            for(int i=0;i<19;i++){
                float h=r*(.26f+.045f*i),x=h*cosf(v+i*.18f),y=h*sinf(v+i*.18f)*.65f;
                shard(c,x,y,-8*sinf(v+i*.18f),6*cosf(v+i*.18f),i%4?2:4,i%4?0x61ffd7:paper,a);
            }
        }
    }else if(id==H_QYD||id==H_CSJ){
        int blades=id==H_QYD?2:3;
        for(int j=0;j<blades;j++){
            float p=clampf(2.1f*k-j*.29f,0,1);
            if(p==0||p==1)continue;
            float x=-57+34*p,y=-52+j*16;
            float vy=blades==2?(j?-95:95):54;
            if(blades==2&&j)y=46;
            float z=sinf(p*3.14159f);
            shard(c,x,y,171,vy,9*z,blades==2?0x167aff:0x1ad780,.78f*z);
            shard(c,x,y,171,vy,3*z,paper,z);
        }
    }else{
        bool sun=id==H_LYZ;
        for(int j=0;j<19;j++){
            float x=(j-9)*10,y=12+7*sinf(j*1.67f),h=(15+j*7%43)*a;
            if(sun){float z=j*2.4f;x=cosf(z)*r;y=sinf(z)*r;}
            shard(c,x,y,sun?-x*.27f:15*k,sun?-y*.27f:-h,5,0xff692d,a);
            shard(c,x,y,sun?-x*.19f:12*k,sun?-y*.19f:-h*.76f,2,0xffef94,a);
        }
    }
}
static void cast(cairo_t* c){
    int id=g.castFxHero;
    if(id<0||id>=HERO_COUNT||g.castFxT<=0)return;
    float k=clampf(1-g.castFxT/(.42f+g.castFxSlot*.05f),0,1),a=sinf(3.14159f*k);
    float r=(34+g.castFxSlot*7)*(1+1.33f*k);
    uint32_t co=HEROES[id].color;
    if((id==H_CSJ||id==H_QYD)&&g.story.counterT<=0){
        float x=g.story.dashX,y=g.story.dashY;
        if(dist2(x,y,g.playerX,g.playerY)>32)for(int i=0;i<4;i++){
            float p=(i+1)/5.f;
            drawHeroSprite(c,id,lerpf(x,g.playerX,p)-g.camX,lerpf(y,g.playerY,p),g.playerFacing,
                k,true,1.38f,(1-k)*(.22f+p*.58f),true,i%2?co:paper,0);
        }
    }
    cairo_save(c);cairo_translate(c,g.playerX-g.camX,g.playerY-18);
    cairo_scale(c,g.playerFacing<0?-1:1,1);
    if(g.castFxSlot==2)signature(c,id,k,a);
    if(id==H_QYD){
        sweep(c,Gale,0,3,r+10,-.2f,1,k,.77f);
        sweep(c,Gale,-5,7,r+3,.35f,-1,(k-.21f)*1.27f,.69f);
    }else if(id==H_WMQ){
        sweep(c,Cinder,2,8,r+24,.35f-k,-1,k,1.1f);
        for(int i=0;i<12;i++){
            float x=r*(.55f+i*.04f),y=18-k*(i*13%60);
            shard(c,x,y,15*k,-24*a,3,0xff8222,a);
        }
    }else if(id==H_HZX){
        sweep(c,Tide,0,9,r,-k,1,k,.7f);
        sweep(c,Tide,0,9,r,3.14f-k,1,k,.7f);
    }else if(id==H_CSJ){
        sweep(c,Claw,-8,0,r*1.35f,-.93f,1,k,1);
        sweep(c,Claw,-12,0,r,.65f,-1,(k-.26f)*1.35f,1);
    }else if(id==H_LJZ){
        stroke(c,r*.84f,-1.57f,6.28f,1.8f,0xacefff,a);
        for(int i=0;i<12;i++){
            float z=.5236f*i;
            shard(c,r*cosf(z),r*sinf(z),-.25f*r*cosf(z),-.25f*r*sinf(z),i%3?2:4,gold,a);
        }
        float z=8*(1-k)*(1-k)-1.57f;
        shard(c,0,0,r*cosf(z),r*sinf(z),3,0xcefcff,a);
        shard(c,0,0,-r*.59f,-r*.24f,2,gold,a);
        sweep(c,Steel,-12,2,r,.21f,-1,k,.42f);
    }else if(id==H_LYZ){
        for(int i=0;i<26;i++){
            float z=i*2.4f+k*2.1f,h=(1-k)*(62+(i%5)*11)+13;
            if(g.castFxSlot>0)h=r*(.64f+(i%6)*.165f);
            shard(c,h*cosf(z),h*sinf(z)*.74f,17*cosf(z-.74f),12*sinf(z-.74f),i%2?2:4,i%4?gold:0xff632b,a);
        }
    }else if(id==H_LPY){
        for(int i=0;i<3;i++){
            float z=i*2.0944f+k*3;
            sweep(c,Tide,0,0,r,z,1,k,.77f,.88f);
            kite(c,r*cosf(z),r*sinf(z),6,gold,a);
        }
    }else if(id==H_FZX){
        for(int i=-1;i<=1;i+=2){
            for(int j=0;j<9;j++){
                float y=36-(j*9),x=i*(r*.52f+5*sinf(4*j+k*5));
                rect(c,x,y,3+2*(j%5),4,j%2?cyan:co,a);
            }
            fork(c,0,12,i*r,-r*.75f,k,a);
        }
    }
    cairo_restore(c);
}
}
