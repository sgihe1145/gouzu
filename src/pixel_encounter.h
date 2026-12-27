// 预警贴地，机关和怪物处在同一层，交互的反馈在刀光之后画。
namespace pixel {
static void arenaCue(cairo_t* c){
    if(g.state!=GS_PLAY)return;
    float t=g.sceneT,left=g.arenaL-g.camX;
    for(const auto& e:g.enemies)if(e.alive&&e.boss&&!e.duel.broken){
        float x=e.x-g.camX,y=e.y;
        auto& d=e.duel;
        if(e.phaseId==BOSS_REN_2){
            float front=lerpf(g.arenaR-g.camX,left+84,clampf(d.age/3.6f,0,1));
            rect(c,front,62,g.arenaR-g.camX-front,288,0xff522a,.19f);
            for(int j=0;j<32;j++){
                float k=sinf(t*14+j*7);
                shard(c,front-4*k,67+9*j,19+8*k,-4,6,0xed4c1b,.9f);
                shard(c,front-4*k,67+9*j,13+6*k,-3,3,0xfff1a3);
            }
            rect(c,left,166,84,80,0x051636,.84f);
            for(int j=0;j<6;j++)rect(c,left+4,172+j*13,76,3,0x318ddd,.48f);
            rect_o(c,left+1,167,82,78,cyan,2);
            rect(c,left+80,156,14,94,0x101625);
            for(int j=0;j<7;j++){
                rect(c,left+81,158+13*j,11,11,0x5c5560);
                rect(c,left+82,158+13*j,3,11,0x92e6ff);
                rect(c,left+91,158+13*j,1,11,0xffaf54);
            }
            for(int j=0;j<3;j++)shard(c,left+69-j*19+4*cosf(t*7),204,-15,0,6,cyan);
        }else if(e.phaseId==BOSS_OPTIC_GUARD){
            float u=left+42;
            if(d.step)ell_arc(c,u,206,52,48,t,t+5.94f,cyan,2,.85f);
            rect(c,u-12,179,25,29,0x11132c);
            rect(c,u-10,181,21,22,0x536280);
            rect(c,u-7,184,15,6,d.step?cyan:0xff6745);
            for(int j=0;j<3;j++)rect(c,u-7+j*6,193,3,8,0x1d283a);
            if(d.step)fork(c,u,185,u+13,165,t,.9f);
            else for(int j=-1;j<=1;j++){
                float u=x+41*j,v=y-12-18*std::abs(j);
                float pane[]={u-13,v-38,u+12,v-45,u+9,v,u-15,v+5};
                poly(c,pane,4,0x44ccff,.38f);
                line(c,u-13,v-38,u+12,v-45,0xd7feff,2);
                shard(c,u-13,v-7,23,-31,3,0xb2edff,.9f);
                if(j+1<d.charge)fork(c,u+2,v-39,u-4,v+1,0,1);
            }
        }else if(e.phaseId==BOSS_BLIND_BEAST&&d.step){
            float u=e.aimX-g.camX,v=e.aimY;
            for(int j=0;j<3;j++){
                float f=fmodf(t*1.6f+j/3.f,1.f);
                ell_arc(c,u,v,5+f*53,3+f*22,0,6.28f,0xffe59c,2,1-f);
            }
            for(int j=0;j<18;j++){
                float a=j*2.4f+t,r=16+3*(j%10);
                rect(c,x+r*cosf(a),y+r*.51f*sinf(a)-4,3+j%5,3,0xe2bc89,.75f);
            }
            ell_arc(c,x,y,56,56,-1.57f,-1.57f+6.28f*(1-d.window/1.5f),0xff553e,3,.94f);
        }else if(e.phaseId==BOSS_REN_1){
            for(int i=0;i<7;i++){
                float u=x-81+27*i,v=y-84+fmodf(t*55+13*i,29);
                shard(c,u,v,0,21,5,0xe64b54,.84f);
                shard(c,u,v,0,12,2,0xffda76);
            }
            if(d.charge>0)ell_arc(c,g.liuX-g.camX,g.liuY,29,12,0,6.28f*d.charge/.65f,gold,3,1);
        }
    }
}
static void hitCue(cairo_t* c){
    if(g.state!=GS_PLAY)return;
    float t=g.sceneT,px=g.playerX-g.camX,py=g.playerY,dir=g.playerFacing;
    const auto& a=g.story;
    if(a.arcCd>1.55f)fork(c,a.arcX-g.camX,a.arcY-10,a.arcEndX-g.camX,a.arcEndY-10,t,4*(a.arcCd-1.55f));
    if(a.counterT>0){
        float k=a.counterT/.37f;
        drawHeroSprite(c,g.active,px-41*dir*k,py,dir,t,true,1.38f,k*.68f,true,0x66fdda,0);
        sweep(c,Tide,px,py-13,72,dir<0?3.14f:0,-1,1-k,.82f,k);
    }
    if(a.guardT>0){
        float k=std::min(1.f,a.guardT*3);
        drawHeroSprite(c,H_LHX,px+dir*23,py-3,dir,t,false,1.38f,k,false,0,0);
        for(int i=-2;i<=2;i++){
            float u=px+dir*(44-2*i*i);
            shard(c,u,py-13+i*11,10*dir,-8,6,0xfec063,k);
        }
    }
    if(a.echoT>0)drawHeroSprite(c,g.active,px-dir*17,py-6,dir,t,true,1.38f,.51f,true,0xffdd7b,0);
    for(int i=0;i<a.caught;i++){
        float b=i*1.2566f+t*4;
        kite(c,px+44*cosf(b),py-17+23*sinf(b),5,gold);
    }
    if(a.bladeHold>0&&a.bladeT<=.32f){
        float u=a.bladeX-g.camX,v=a.bladeY-18;
        ell_arc(c,u,v,24,24,-1.57f,-1.57f+a.bladeHold*5.98f,gold,2,.88f);
        shard(c,u,v,0,-17,3,cyan);
    }
    for(const auto& e:g.enemies)if(e.alive&&e.boss&&e.spawnT<.35f){
        auto& d=e.duel;
        float x=e.x-g.camX,y=e.y-24;
        if(d.pulse>0&&d.broken)fracture(c,x,y,clampf(1-d.pulse/.65f,0,1),1.53f,.23f,gold);
        if(interrupt_window(e)||(!d.broken&&e.phaseId==BOSS_HUO&&e.act>=0&&e.actT<e.windupT)){
            for(int j:{-1,1}){
                float u=x+j*(33+3*sinf(31*t));
                line(c,u,y-14,u,y+14,cyan,3);
                for(int k:{-1,1})line(c,u,y+14*k,u-7*j,y+14*k,paper,2);
            }
        }
        if(d.broken)continue;
        if(e.phaseId==BOSS_WYVERN){
            if(boss_cue(e).input=='U'){
                for(int j=0;j<20;j++){
                    float b=j*2.39f,q=fmodf(d.age*1.3f+j*.17f,1.f),r=16+95*(1-q);
                    shard(c,x+r*cosf(b),y+r*.7f*sinf(b),13*cosf(b),8*sinf(b),3,j%2?0xff8f32:gold,.83f);
                }
            }else sweep(c,Cinder,x,y,70,3.14159f,1,fmodf(d.age*2,1.f),.6f);
        }
        if(e.phaseId==BOSS_REN_3||e.phaseId==BOSS_REN_4||e.phaseId==BOSS_REMNANT){
            float v=std::max(65.f,y-(e.phaseId==BOSS_REMNANT?73.f:110.f));
            circ(c,x,v,14,0x0b142a,.88f);
            circ_o(c,x,v,14,gold,1,.98f);
            float z=e.phaseId==BOSS_REMNANT&&d.step?6.28f*d.window/3-1.57f:t*2;
            for(int j=0;j<12;j++)rect(c,x+11*cosf(j*.5236f)-1,v+11*sinf(j*.5236f)-1,2,2,gold);
            line(c,x,v,x+10*cosf(z),v+10*sinf(z),cyan,2);
            if(e.phaseId==BOSS_REMNANT){
                float u=x-e.facing*47,h=y+12;
                line(c,x,y,u,h,0x510e25,5);line(c,x,y,u,h,0xff4357,2);
                shard(c,u-3,h+10,10,-48,5,0xff3857);
                shard(c,u-2,h+7,9,-43,2,0xffebc1);
                kite(c,x,y,5,d.step?paper:0xff3446);
                if(d.step)ell_arc(c,x,v,18,18,-1.57f,z,cyan,3,1);
            }else for(int j=0;j<2;j++){
                bool on=(e.phaseId==BOSS_REN_3?e.timeCuts:d.charge)>j;
                shard(c,x+20+j*7,v+6,5,-15,3,on?gold:0x4a5b73);
            }
        }
        if(e.phaseId==BOSS_ZHANG_GLACIER||e.phaseId==BOSS_ZHANG_CAVE){
            float k=e.phaseId==BOSS_ZHANG_GLACIER?d.step/2.f:e.mirrorCount/3.f;
            shard(c,x-15,y-35,38,0,4+k*6,0x191329);
            kite(c,x-2,y-35,3+k*5,k>=1?cyan:gold);
            rect(c,x-3,y-37,2,5,black);
        }
        if(e.phaseId==BOSS_LINLI_1){
            for(int i=0;i<8;i++){
                float u=x+50*cosf(i*2.4f+t),v=y-40+10*sinf(i+t*2);
                if(!d.step&&i%4==0)fork(c,u,v,x,y,t,.67f);
                else shard(c,u,v,16,-4,3,d.step?0xb8eeff:0x7ba1ef,.8f);
            }
        }
    }
}
}
