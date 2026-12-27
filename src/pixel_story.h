// Cutaways use the same 480 x 270 pixel layer as the cast. Derive every
// pose from the current line, so resuming a checkpoint needs no hidden state.
namespace pixel {
static void dial(cairo_t* c,float x,float y,int r,float angle,bool pressure) {
    auto rim=pressure?0x8ebfc5:0xd69b50;
    circ(c,x,y+4,r+7,black); circ(c,x,y,r+5,rim); circ(c,x,y,r+2,paper);
    circ(c,x,y,r,0x142037);
    for(int i=0;i<60;i++){
        float a=i*.10472f,dx=cosf(a),dy=sinf(a);
        if(pressure&&dy>.71f)continue;
        int len=i%5?3:10;
        line(c,x+dx*(r-2),y+dy*(r-2),x+dx*(r-len),y+dy*(r-len),pressure&&i>=20&&i<27?0xf24c41:paper,i%5?1:3);
    }
    line(c,x,y,x+cosf(angle)*(r-8),y+sinf(angle)*(r-8),0xff5839,3);
    if(!pressure)line(c,x,y,x-r*.4f,y-r*.4f,gold,4);
    circ(c,x,y,5,paper);
}
static bool cut(cairo_t* c,const DLine& l) {
    const Shot k=l.shot;
    if(k==Shot::Wide)return false;
    float t=g.beatT,u=clampf(t/1.15f,0,1);u=u*u*(3-2*u);
    cairo_save(c);
    cairo_rectangle(c,-80,0,640,266);cairo_clip(c);
    auto back=[&](int id,float dim){
        scene(c,id,-120+14*u,-46,710,360);
        rect(c,-80,0,640,266,0x071120,dim);
    };
    auto pair=[&](int a,int b,float scale){
        bool reply=l.speaker==b;
        actor(c,a,b<0?240:166+(reply?0:8*u),238,scale+(reply?0:1),1,t,reply?.75f:1);
        actor(c,b,315-(reply?8*u:0),238,scale+(reply?1:0),-1,t,reply?1:.8f);
    };
    switch(k){
    case Shot::Close:
        back(g.sceneId,.29f);
        pair(l.left,l.right,8);break;
    case Shot::Garden: case Shot::Bridge: case Shot::Snow:{
        bool snow=k==Shot::Snow, rose=k==Shot::Garden;
        back(rose?SC_PROLOGUE:snow?g.sceneId:SC_FURNACE,.3f);
        if(snow){
            actor(c,H_QYD,330,205,4,-1,t);
            pair(H_LJZ,H_CSJ,4);
        }else if(rose){
            actor(c,H_LYZ,279,218,7,-1,t);
            actor(c,H_QYD,145,231,6,1,t);
            line(c,15,191,208,243,0x55404a,43);
            line(c,15,175,208,227,0xbc9683,9);
        }else pair(H_QYD,SP_ZHANG,6);
        for(int i=0;i<96;i++){
            float x=570-fmodf(i*113+(snow?85:16)*t,660), y=fmodf(i*71+96*t,283);
            if(rose&&i%5==0){rect(c,x,y,6,3,paper);rect(c,x+2,y-2,2,3,gold);}
            else line(c,x,y,x-(snow?8:2),y+(snow?3:12),0xe4f6ff,1+i%2,.45f);
        }
        rect(c,-80,0,640,266,rose?0xffcc93:0xb7e6fb,.22f*(1-u)+.06f);
        break;}
    case Shot::Smoke:
        back(SC_SKYBRIDGE,.33f);
        pair(H_LPY,H_LJZ,5);
        for(int i=0;i<60;i++)circ(c,i*43%680-95,30+i*19%81+50*u,19+i%14,0x303345,.67f);
        for(int i=0;i<5;i++)line(c,65,162+i*3,420,145+i*3,cyan,1,.85f-i*.15f);
        break;
    case Shot::Radio: case Shot::Wanted:
        back(SC_GARAGE,.79f);
        for(int i=0;i<3;i++){
            int x=13+i*154;
            rect(c,x,62,146,111,0x36415c);rect(c,x+3,65,140,105,0x102137);
            for(int j=0;j<30;j++){
                float h=(j%5+2)*(2+2*sinf(t*9+j));
                rect(c,x+12+j*4,111-h,2,h*2,cyan,.85f);
                rect(c,x+6,66+j*3,133,1,black,.35f);
            }
        }
        if(k==Shot::Wanted){
            int ids[]={H_CSJ,H_LJZ,H_HZX,H_QYD,H_LPY,H_LHX,H_WMQ,SP_MIAO};
            for(int i=0;i<8;i++){
                rect(c,28+54*i,69,50,103,0x45202b);
                actor(c,ids[i],53+54*i,148,3,-1,0);
                rect(c,28+54*i,153,50,6,0xe94243);
            }
        }else{
            for(int j=0;j<4;j++)for(int i=0;i<16;i++)rect(c,179+i*11+j,192+7*j,9,5,0x657a99);
            actor(c,H_FZX,136,263,8,1,t);
        }
        break;
    case Shot::Watch: case Shot::EmptyWrist: case Shot::Broken:
        back(g.sceneId,.67f);
        if(k==Shot::Broken){
            for(int i=0;i<4;i++){
                int x=94+98*i,y=95+i%2*22;
                rect(c,x+10,y-30,38,145,black);
                rect(c,x-2,y,62,66,0x7a8390);rect(c,x,y+2,58,62,black);
                if(i<3){
                    circ(c,x+29,y+31,22,0x134579);
                    circ(c,x+29,y+31,19,0x07172f);
                    line(c,x+29,y+31,x+29+16*cosf(t*.11f),y+31+16*sinf(t*.11f),cyan,2);
                    line(c,x+29,y+31,x+23,y+18,paper,2);
                }else for(int j=0;j<6;j++)line(c,x+26,y+32,x+(j*23)%57,y+(j%2?2:64),0xbccada,1);
            }
        }else{
            rect(c,65,95,365,92,0xac6557);rect(c,65,95,365,66,0xde9c78);
            rect(c,36,71,145,131,0x1b2437);rect(c,158,71,24,131,paper);
            rect(c,210,95,61,88,0xffdb9b,.46f);
            if(k==Shot::Watch){
                for(int j=0;j<16;j++){rect(c,212,57+j*11,56,10,0xba6c33);rect(c,226,57+j*11,28,9,gold);}
                dial(c,240,144,52,t*.1f,false);
            }
        }
        break;
    case Shot::Tin: case Shot::Receipt: case Shot::Case:
        back(g.sceneId,.65f);
        cairo_translate(c,240,145);cairo_rotate(c,-.22);
        if(k==Shot::Tin){
            for(int i=0;i<45;i++){
                rect(c,i*47%440-222,19-i%12,19,2+i%7,0x782333);
                rect(c,i*67%370-185,i*37%121-64,6,2,cyan,.48f);
            }
            rect(c,-51,-24,98,61,0x676e80);rect(c,-49,-27,94,56,0xe0e5e2);
            rect(c,-46,-24,88,50,0x598b8d);circ(c,0,0,15,paper);
            line(c,-28,-32,23,35,0x324655,6);line(c,-24,-32,27,35,paper,2);
        }else if(k==Shot::Receipt){
            for(int i=0;i<2;i++){
                rect(c,-86+86*i,-60,79,120,paper);
                for(int j=0;j<10;j++)rect(c,-78+86*i,-48+9*j,j%3?60:33,2,0x705857);
                circ(c,-26+i*86,38,10,0xbc3931,.78f);
            }
        }else{
            rect(c,-119,-72,238,144,0x9aabba);rect(c,-114,-67,228,134,0x384657);
            rect(c,-73,-45,146,90,0x0e1622);rect(c,-66,-38,132,76,0x242d38);
            for(int j=0;j<160;j++)rect(c,j*73%215-109,j*19%125-60,2,1,paper,.4f);
        }
        break;
    case Shot::Bed:
        back(SC_ROOM207,.37f);
        rect(c,104,64,3,159,paper);rect(c,103,63,39,3,paper);
        rect(c,124,67,24,34,0xcedde4);rect(c,126,83,20,16,0x739eaf);
        line(c,136,101,136,170,cyan,1);rect(c,135,102+fmodf(40*t,59),3,4,paper);
        rect(c,135,159,218,49,0x515f74);rect(c,135,153,218,32,0xb0bcc1);
        rect(c,257,181,56,11,0xc18b63);
        for(int x:{260,302})rect(c,x,192,6,40,0x804b39);
        break;
    case Shot::Map:
        back(SC_ROOM207,.82f);
        for(int i=0;i<23;i++)for(int j=0;j<160;j++){
            float x=j*4-80,y=i*13+11*sinf(x*.057f+i*.37f)+8*sinf(x*.13f+i*.43f);
            rect(c,x,y,4,1,cyan,.3f);
        }
        for(int i=0;i<7;i++){
            float x=147+i*31,y=99+i*47%93;
            circ(c,x,y,6,black);circ(c,x,y,4,i%2?gold:cyan);
            if(i)line(c,x-31,99+(i-1)*47%93,x,y,gold,1);
        }
        break;
    case Shot::Water:
        back(SC_SPILLWAY,.48f);
        actor(c,H_LPY,138,231,6,1,t);
        for(int i=0;i<9;i++)line(c,219+i*2,56,203+i*2,229,cyan,1,.8f-i*.08f);
        if(l.speaker==SP_NARR)dial(c,332,130,52,-.55f-3.38f*u,true);
        break;
    case Shot::Hatch:
        back(SC_MANOR_CELLAR,.52f);
        actor(c,H_HZX,302,213,5,-1,t);
        actor(c,H_LPY,232,223,5,-1,t);
        actor(c,H_LJZ,151-11*u,229,6,-1,t);
        rect(c,38,214,406,36,black,.91f);
        break;
    case Shot::Shoulder:
        back(SC_H145_CABIN,.45f);
        pair(H_QYD,H_CSJ,6);
        line(c,181,181,95,127,0x131623,6);
        line(c,183,182,95,127,0xc7dcdf,2);
        line(c,182,183,258,118+18*u,0xb5cbdd,3);
        break;
    case Shot::Ricochet:{
        back(SC_RESONANCE,.52f);
        actor(c,SP_HUO,281,235,6,-1,t);
        line(c,132,60,375,215,0x101324,9);
        line(c,132,58,375,213,0x8793a3,2);
        float bx=94+154*u,by=99+fabsf(u-.5f)*134;
        line(c,94,166,171,99,0xe1be69,2,.55f);
        if(u>.5f)line(c,171,99,bx,by,gold,2,.77f);
        circ(c,bx,by,13,black);circ_o(c,bx,by,12,gold,1,1);
        line(c,bx-11,by,bx+11,by,0x827556,2);
        break;}
    case Shot::Pine: case Shot::Flare: case Shot::Cellar:{
        bool east=k!=Shot::Cellar;
        back(east?SC_EAST_PINE:SC_MANOR_CELLAR,.53f);
        if(east&&(k==Shot::Flare||g.sceneId==SC_MANOR_CELLAR))glow_radial(c,351,161,161,0xff7127,.9f);
        actor(c,east?H_WMQ:H_QYD,180+28*u,213,5,1,t);
        actor(c,east?int(H_CSJ):int(SP_MIAO),117+28*u,218,5,1,t);
        shade(c,-80,32,215,226,.91f,0,true);
        break;}
    case Shot::Lock:
        back(SC_MANOR_CELLAR,.56f);
        for(int i=0;i<3;i++){
            int x=156+i*84;
            circ(c,x,141,42,0x87989f);circ(c,x,141,35,0x232d3b);
            for(int j=0;j<12;j++){
                float a=j*.5236f+(i%2?-u:u);
                rect(c,x+cosf(a)*30-3,138+sinf(a)*30,6,6,paper);
            }
        }
        line(c,0,91,236,141,0xff3f51,2);line(c,236,141,478,195-128*u,0xff3f51,2);
        break;
    case Shot::Dark:case Shot::Light:
        back(k==Shot::Dark?SC_TOWER_DARK_11:SC_TOWER_LIGHT_25,.35f);
        pair(l.left,l.right,6);
        for(int i=0;i<4;i++)line(c,-70,101+33*i,550,37+33*i,k==Shot::Dark?0xf04f53:cyan,2,.66f);
        break;
    case Shot::Drop:case Shot::Blade:case Shot::Lance:{
        bool lance=k==Shot::Lance;
        back(lance?SC_ABYSS:g.sceneId,.74f);
        if(lance)actor(c,H_LHX,119,241,8,1,t);
        cairo_translate(c,lance?504-230*u:240,123);cairo_rotate(c,lance?-.17:.24);
        line(c,-165,0,255,0,lance?0xff3824:0x121522,16);
        line(c,-165,8,255,8,lance?gold:0xc2e0ef,3);
        if(lance)tri(c,-201,0,-132,-15,-132,15,gold);
        if(k==Shot::Blade)for(int i=0;i<3;i++)rect(c,-78+i*57,4,5,7,black);
        if(k==Shot::Drop){
            // A single falling drop bridges the two books. Hold on the last
            // frame through the time stop instead of dropping it on every line.
            float f=g.stageIdx<PART_THREE?(g.dlgLine+3==int(DIALOGUES[g.dlgId].lines.size())?u:1.f)
                                            :(g.dlgLine==0?1.f:1.f+.55f*u);
            float y=16+57*f;
            line(c,0,8,1,y,0x97243a,3,clampf(1-f,0,1));
            circ(c,1,y,8,0xab1c31);rect(c,-2,y-4,3,4,0xff9781);
        }
        break;}
    case Shot::White:{
        back(SC_GLACIER_ICE,.1f);
        int ids[]={H_LJZ,H_LPY,H_CSJ,H_WMQ,H_LHX,H_HZX,H_FZX,H_QYD,SP_MIAO,SP_LIN};
        for(int i=0;i<10;i++)actor(c,ids[i],38+i*45,214-(i%3)*9,3,i==9?-1:1,0);
        int remaining=int(DIALOGUES[g.dlgId].lines.size())-g.dlgLine-1;
        rect(c,-80,0,640,266,0xfffdf2,clampf(1-(remaining+1-u)*.2f,0,1));break;}
    case Shot::Wide:break;
    }
    cairo_restore(c);
    rect(c,-80,0,640,11,black);shade(c,-80,216,640,46,0,.8f);
    return true;
}
}
