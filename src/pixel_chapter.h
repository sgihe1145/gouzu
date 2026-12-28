// Framed in the visible part of the dialogue plane (y=48..242).
// All choreography is a pure function of line time. No input locks or extra timers.
namespace pixel {
static void chapter(cairo_t* c,Shot k,float t,float u) {
    const unsigned ice=0x82ecff,hot=0xff7554,jade=0x56ffc0;
    auto back=[&](int bg,float d){
        scene(c,bg,-105-17*u,-38,710,348);
        rect(c,0,48,480,200,0x040c20,d);
    };
    auto poseAt=[&](int id,float x,float y,float size,int dir,int frame,float angle=0.f){
        cairo_save(c);cairo_translate(c,roundf(x),roundf(y));
        cairo_rotate(c,angle);cairo_scale(c,dir*size,size);
        if(k==Shot::Relay||k==Shot::Lift||k==Shot::Carry||k==Shot::Support||
           k==Shot::White||k==Shot::Retreat||k==Shot::Buried||k==Shot::Rescue)
            sprite({c},id,frame,false);
        else blit(c,pose(id,frame),-24,-29,48,32);cairo_restore(c);
    };
    auto sparks=[&](float x,float y,float f,unsigned color){
        for(int i=0;i<29;i++){
            float a=i*2.4f,v=(22+i*5%53)*f;
            line(c,x+cosf(a)*v,y+sinf(a)*v+28*f*f,x+cosf(a)*(v+9),y+sinf(a)*(v+9)+28*f*f,i%3?color:paper,1+i%2,1-.78f*f);
        }
    };
    auto ball=[&](float x,float y,int r){
        circ(c,x,y,r+2,black);circ(c,x,y,r,0x35445c);circ(c,x,y+2,r-2,0x101527);
        line(c,x-r,y,x+r,y,0x627594,2);line(c,x-3,y-r,x+3,y+r,0x627594,2);
        rect(c,x-r/2,y-r/2,4,2,ice);
    };
    auto snow=[&](){
        for(int i=0;i<85;i++){
            float x=510-fmodf(117*i+98*t,540),y=47+fmodf(i*37+32*t,207);
            line(c,x,y,x-3-i%6,y+2,paper,1+i%2,.52f);
        }
    };
    auto flash=[&](float x,float y,float x1,float y1){
        for(int j=0;j<2;j++){
            float a=x,b=y;
            for(int i=1;i<=12;i++){
                float dx=x+(x1-x)*i/12+(i<12?8*sinf(int(t*12)+i*13.6f):0);
                float dy=y+(y1-y)*i/12;
                line(c,a,b,dx,dy,j?paper:0x4283ff,j?2:7,j?1:.55f);a=dx;b=dy;
            }
        }
    };
    int run=2+int(t*12)%6;
    switch(k){
    case Shot::Market:case Shot::Bid:case Shot::Raise:case Shot::Vacant:{
        back(SC_KARST_MARKET,.38f);
        for(int i=0;i<29;i++){
            int x=i*19-14,y=52+(i*73%50);
            line(c,x,44,x,y,black,2);
            circ(c,x,y,12,0xffc057,.11f);rect(c,x-2,y-4,5,8,0xffdc82);
        }
        if(k==Shot::Market){
            for(int i=0;i<6;i++)rect(c,0,174+i*12,480,12,0x113146,.5f+i*.08f);
            int ids[]={H_QYD,H_LJZ,H_HZX,H_WMQ,H_LHX,H_LPY,H_CSJ,H_FZX};
            int x=41+57*u;
            for(int i=0;i<8;i++)actor(c,ids[i],x+41*i,189+2*sinf(t*3),3,1,t);
            tri(c,x-58,169,x+359,169,x+157,239,black);
            rect(c,x-24,174,345,21,0x252c36);rect(c,x-42,171,382,3,0x806655);
            for(int i=0;i<39;i++)rect(c,(i*97+int(t*34))%480,197+i*11%37,4+i%12,2,i%4?0x5ea8bc:gold,.56f);
        }else{
            bool empty=k==Shot::Vacant;
            for(int i=0;i<3;i++){
                int x=i*169-8;
                rect(c,x,98,157,97,black);rect_o(c,x,98,157,97,0xbc9057,3);
                if(i!=1||!empty)for(int j=0;j<4;j++){
                    circ(c,x+24+j*36,132+j%2*6,12,0x292335);
                    rect(c,x+10+j*36,146,29,35,0x292335);
                }
                for(int j=0;j<3;j++)line(c,x+12+22*j,174,x+56+22*j,105,0x957b78,11,.14f);
                rect(c,x+3,170,151,21,0x483032);
                rect(c,x+49,175,59,7,i==1&&!empty?hot:0x1b1324);
            }
            if(k==Shot::Raise)actor(c,H_CSJ,132+11*u,251,9,1,t);
            else actor(c,H_QYD,393,245,6,-1,t);
        }
        break;}
    case Shot::Serum:case Shot::Vial:case Shot::Needle:case Shot::Inject:case Shot::Shatter:{
        bool lin=k>=Shot::Needle, broken=k==Shot::Shatter;
        back(g.sceneId,.68f);
        if(k==Shot::Vial){
            rect(c,73,74,334,143,black);rect_o(c,73,74,334,143,0x758196,6);
            for(int i=0;i<29;i++)rect(c,90+i*11,90,7,113,0x192438);
            for(int x:{103,329})rect(c,x,207,42,13,0xd9a758);
        }
        if(k==Shot::Inject)actor(c,SP_LIN,338,269,12,-1,t);
        cairo_save(c);cairo_translate(c,k==Shot::Inject?165+22*u:235,144);cairo_rotate(c,lin?-.28:.18);
        unsigned liquid=lin?0xff9a40:ice;
        float f=k==Shot::Inject||k==Shot::Serum?u:broken?1:0;
        int x=-125+131*f;
        rect(c,-90,-22,187,44,black);rect(c,-90,-19,183,38,0x57708f);
        rect(c,-84,-15,172,30,0x172840);rect(c,x+43,-13,170*(1-f),26,liquid);
        for(int i=0;i<15;i++)rect(c,-73+i*11,-18,2,i%5?6:12,paper);
        rect(c,-82,8,168,3,paper,.8f);
        if(k!=Shot::Vial){
            rect(c,x-23,-5,62,10,0x778596);rect(c,x-27,-23,8,46,paper);
            rect(c,x+35,-15,9,30,black);rect(c,98,-2,81,4,paper);
        }
        for(int a:{-108,88}){rect(c,a,-23,20,46,0x997344);rect(c,a,-15,20,7,0xffeba8);}
        if(broken){
            tri(c,-33,-31,44,-34,13,42,black);line(c,-89,84,93,-81,jade,5);
            sparks(0,0,u,ice);
        }
        cairo_restore(c);break;}
    case Shot::Road:case Shot::Pass:{
        bool pass=k==Shot::Pass;
        back(SC_HIGHWAY,.78f);
        for(int d:{-1,1}){
            line(c,240+d*28,89,240+d*254,243,0x456079,3);
            for(int i=0;i<8;i++){
                float v=fmodf(i*.125f+t*.63f,1);
                rect(c,240+d*(27+v*74),96+137*v,3,3+v*12,paper,.7f);
            }
        }
        if(pass){rect(c,0,48,480,56,black);for(int i=0;i<22;i++)line(c,i*24,103,i*24+12,85,gold,8);}
        for(int i:{-1,1}){
            int x=240+i*(75+18*u)+(pass?55*u:0),y=121+27*u;
            rect(c,x-52,y-21,104,68,black);rect(c,x-47,y-17,94,28,0x23405b);
            for(int a:{-1,1}){
                circ(c,x+a*36,y+24,24,ice,.18f);rect(c,x+a*36-9,y+20,18,8,paper);
                tri(c,x+a*36,y+24,x+a*36-55,252,x+a*36+55,252,ice,.17f);
            }
        }
        for(int i=0;i<81;i++){
            float x=i*107%495,y=40+fmodf(i*67+t*201,210);
            line(c,x,y,x-9,y+21,ice,1,.45f);
        }
        break;}
    case Shot::Door:case Shot::Pulse:case Shot::Calm:{
        back(SC_CLUB,.57f);
        if(k==Shot::Door){
            actor(c,H_LJZ,148,237,7,1,t);
            rect(c,230,38,246,215,0x291f2a);rect(c,230,48,12,208,0xffd091);
            rect_o(c,269,66,185,166,0x583337,6);rect(c,254,139,51,9,gold);
        }else{
            rect(c,44,81,392,133,ink);rect_o(c,44,81,392,133,0x567686,4);
            for(int i=0;i<21;i++)rect(c,59+18*i,90,1,110,0x174351);
            float y=157;
            for(int i=0;i<355;i++){
                float a=fmodf(t*90+i,k==Shot::Calm?106:51);
                float b=157-(a<8?a*6:a<14?48-(a-8)*12:a<22?-24+(a-14)*3:0);
                line(c,62+i,y,63+i,b,k==Shot::Calm?jade:hot,2);y=b;
            }
        }break;}
    case Shot::Court:case Shot::Drill:case Shot::Tap:case Shot::Bread:{
        bool court=k==Shot::Court;
        back(court?SC_PROLOGUE:k==Shot::Bread?SC_CLUB:SC_GARAGE,.45f);
        if(court){
            rect(c,342,73,121,64,0xffe9ce);rect_o(c,374,91,64,39,0xb55b40,5);
            for(int i=0;i<7;i++)line(c,327+i*11,132,338+i*7,162,paper,2);
            rect(c,321,128,84,5,hot);actor(c,H_LPY,114,227,5,1,t);
            ball(150+210*u,156-32*u-57*sinf(u*3.14f),14);
            rect(c,0,48,480,202,0xffac57,.17f);
        }else if(k==Shot::Tap){
            rect(c,43,123,352,58,0xb47455);rect(c,43,124,352,31,0xf2bb8c);
            rect(c,0,106,124,93,ink);rect(c,111,108,12,87,0x536579);
            int y=63+19*fabsf(sinf(u*8));
            rect(c,255,y-48,81,60,0xd5926b);
            for(int j=0;j<4;j++)rect(c,255+j*21,y,18,44-j*5,0xffdfb0);
            for(int i=0;i<3;i++)line(c,247-i*8,132+i*6,232-i*9,134+i*8,hot,3);
        }else{
            actor(c,H_LPY,145,224,6,1,t);actor(c,k==Shot::Bread?H_LHX:H_HZX,333,224,6,-1,t);
            if(k==Shot::Bread){
                rect(c,197,151,95,76,0xae6634);
                for(int i=0;i<5;i++)circ(c,212+i*17,153-13*sinf(i*.8f),14,0xffb558);
                rect(c,189,158,111,12,0xffd186);
            }else ball(219+48*u,210-77*sinf(3.14f*u),16);
        }break;}
    case Shot::Seal:case Shot::Listen:case Shot::Sight:case Shot::BankA:case Shot::BankB:
    case Shot::BankC:case Shot::Valve:case Shot::Breath:{
        back(SC_TOWER_DARK_22,.75f);
        bool open=k==Shot::Valve||k==Shot::Breath;
        int gap=open?(k==Shot::Valve?int(110*u):110):0;
        rect(c,405,75,90,143,0xeffbce);rect(c,405,73,90,145-gap,0x253d49);
        for(int i=0;i<7;i++)if(94+i*20<212-gap)rect(c,405,94+i*20,80,3,ink);
        for(int i=0;i<12;i++){
            int x=i*34;
            rect(c,x,52,30,15,ink);rect(c,x+2,56,26,4,open?0x4e575e:0xadffb7);
            if(!open)tri(c,x,64,x+57,231,x-14,231,0x95da71,.14f);
        }
        for(int x:{14,227,379}){
            rect(c,x,68,23,151,0x1b303d);rect(c,x+3,68,4,151,0x51707a);
            for(int y=74;y<201;y+=22)rect(c,x+12,y,4,4,0x627c87);
        }
        rect(c,76,74,117,10,0x596772);
        int px[]={48,148,248,356,392},py[]={152,94,151,194,192};
        rect(c,377,175,29,35,ink);rect(c,382,180,19,25,open?ice:hot);
        int step=k==Shot::BankA?1:k==Shot::BankB?2:k==Shot::BankC?3:0;
        for(int i=1;i<=3&&!open;i++){
            int x=px[i],y=py[i];
            if(i<step||(i==step&&u>.94f))continue;
            for(int d:{-1,1}){
                line(c,x+d*7,y,x+d*18,y+11,black,5);
                line(c,x+d*18,y+11,x+d*21,y-2,black,4);
            }
            circ(c,x,y,11,black);rect(c,x-6,y-2,11,3,hot);
            if(k==Shot::Sight||k==Shot::Listen) circ_o(c,x,y,15+9*fmodf(t+i*.3f,1),ice,1,.7f);
        }
        for(int i=0;i<65;i++)circ(c,fmodf(i*109+t*22,480),211+i*77%31,17+i%12,0x8bb37a,open?.035f:.17f);
        if(step){
            for(int i=1;i<step;i++)line(c,px[i-1],py[i-1],px[i],py[i],ice,2,.45f);
            int j=step==3?4:step;
            float f=clampf(u*1.32f,0,1),x=px[step-1]+(px[j]-px[step-1])*f,y=py[step-1]+(py[j]-py[step-1])*f;
            line(c,px[step-1],py[step-1],x,y,ice,7,.3f);line(c,px[step-1],py[step-1],x,y,paper,2);
            ball(x,y,8);
            if(f>=1)sparks(x,y,(u-.75f)*4,step==3?ice:gold);
        }else if(k==Shot::Listen){
            poseAt(H_HZX,72,233,6,1,0,.25f);
        }else if(k==Shot::Breath){
            actor(c,H_LHX,167,225,6,1,0);actor(c,H_WMQ,294,218,5,-1,0);
            poseAt(H_LPY,231,224,6,1,run);
        }else if(open)tri(c,405,218-gap,405,218,39,235,0xfaef9e,.43f);
        break;}
    case Shot::Ambush:case Shot::BlackBlade:case Shot::Save:case Shot::Bandage:{
        back(g.sceneId,.41f);
        bool rescue=k==Shot::Save,band=k==Shot::Bandage;
        int ally=g.stageIdx>=MANOR?H_QYD:H_CSJ;
        poseAt(ally,123,222,6,1,rescue?1:10);
        if(!band&&g.stageIdx<MANOR){
            Enemy e;e.facing=-1;e.animT=t;
            cairo_save(c);cairo_translate(c,392-(rescue?41*u:12*u),214);cairo_scale(c,1.8,1.8);
            drawOpticGuardSprite(c,e,0,0,1,0);cairo_restore(c);
            line(c,339,143,rescue?243:185,139,black,6);
        }
        if(band){
            actor(c,SP_MIAO,361,222,7,-1,t);
            rect(c,175+48*u,148,44,30,paper);rect(c,193+48*u,151,8,23,hot);rect(c,185+48*u,159,24,7,hot);
        }else if(k!=Shot::Ambush){
            float x=204-(rescue?96*(1-u):0);
            poseAt(SP_MIAO,x,229,6,1,10);
            tri(c,x+26,180,x+109,74,x+82,143,ink);
            line(c,x+26,180,x+108,76,gold,3);
            if(rescue)sparks(x+54,142,u,gold);
        }break;}
    case Shot::Glass:case Shot::Short:{
        bool live=k==Shot::Glass;
        back(SC_TOWER_LIGHT_32,live?.35f:.74f);
        for(int i=0;i<8;i++){
            int x=i*73-int(65*u);
            rect(c,x,65,63,143,live?0x6999b0:0x71222e);
            actor(c,SP_MIAO,x+30,193,4,i%2?-1:1,0,.59f);
            line(c,x,180,x+61,84,paper,14,.19f);line(c,x,199,x+61,103,paper,3,.42f);
        }
        rect(c,22,123,60,79,black);rect(c,27,128,50,64,0x456070);
        for(int i=0;i<4;i++)rect(c,31,136+12*i,42,6,live?ice:hot);
        if(!live)sparks(54,155,u,ice);
        poseAt(H_CSJ,live?367:165,226,6,-1,live?1:11);
        break;}
    case Shot::Ash:case Shot::Grip:case Shot::Recoil:{
        back(SC_TOWER_DARK_34,.6f);
        bool hit=k==Shot::Recoil;
        Enemy e;e.animT=t;e.facing=-1;
        cairo_save(c);cairo_translate(c,336+(hit?63*u:0),201);cairo_scale(c,2,2);
        drawBlindBeastSprite(c,e,0,0,1,hit?.4f*(1-u):0);cairo_restore(c);
        if(k==Shot::Grip)poseAt(H_LHX,243,225,6,1,9);
        poseAt(H_LPY,94,228,6,1,10);
        if(hit){tri(c,127,165,457,84,457,188,ice,.6f);line(c,119,161,389,130,paper,14);}
        ball(148+(hit?220*u:0),159-(hit?30*u:0),13);
        for(int i=0;i<70;i++)rect(c,fmodf(i*51+91*t,480),60+(i*29)%178,4,2,0xaf9a89,.43f);
        break;}
    case Shot::Ridge:case Shot::Static:case Shot::Ledge:case Shot::Step:case Shot::IceFog:{
        back(SC_GLACIER_GATE,.39f);
        if(k==Shot::Ridge){
            int ids[]={H_QYD,H_LJZ,H_HZX,H_CSJ,H_LPY,H_LHX,H_WMQ,H_FZX,SP_MIAO};
            for(int i=0;i<9;i++)actor(c,ids[i],45+32*i+12*u,194+i%3*8,3,1,t);
        }else if(k==Shot::Ledge){
            poseAt(H_LHX,202,221,6,1,9);
            poseAt(H_LPY,93+59*u,234,5,1,12);
            flash(200,47,221,110);circ_o(c,205,196,103,ice,6,.67f);
            circ(c,205,196,100,ice,.2f);
        }else{
            poseAt(SP_LIN,335,225,8,-1,9);
            for(int i=0;i<3;i++)flash(327,122,182+134*i,222);
            if(k==Shot::IceFog)for(int i=0;i<68;i++)circ(c,55+((i*53+int(t*100))%368),166+i*31%58,16+i%15,ice,.16f);
            if(k==Shot::Step)poseAt(H_LJZ,138,210,6,1,12,-.53f*u);
        }snow();break;}
    case Shot::Conduit:case Shot::Severed:case Shot::Edge:{
        back(SC_GLACIER_GATE,.72f);
        if(k==Shot::Edge){
            poseAt(H_CSJ,123+66*u,226,8,1,10);
            float x=207+66*u;
            tri(c,x,177,x+141,96,x+54,171,0x198365);tri(c,x+7,182,x+142,96,x+44,175,jade);
            line(c,x+45,174,x+142,96,paper,3);
            for(int j=0;j<10;j++)line(c,x+12*j,128-j*3,x+12*j-58,128-j*3,jade,2,.4f);
        }else{
            for(int i=0;i<3;i++){
                int y=107+38*i;
                bool broken=k==Shot::Severed&&i<2;
                for(int d:{-1,1}){
                    int x=255+d*(broken?49:0),x0=255+d*256;
                    line(c,x0,y,x,y,black,33);line(c,x0,y-4,x,y-4,0x454e66,14);
                    line(c,x0,y-7,x,y-7,broken?hot:ice,3);
                    if(broken){
                        for(int j=0;j<9;j++)line(c,x,y-10+j*2,x-d*(6+j%3*6),y-20+j*5,j%2?hot:gold,2);
                        sparks(x,y,fmodf(t*.8f+i*.21f,1),hot);
                    }
                }
            }
            if(k==Shot::Conduit){
                rect(c,94,70,221,157,0x41506a);rect_o(c,94,70,221,157,0x8a9aa3,6);
                for(int i=0;i<6;i++)rect(c,122,91+18*i,163,8,ink);
                flash(336,97,411,186);
            }else flash(269,179,329,200);
        }break;}
    case Shot::Relay:case Shot::Support:case Shot::Buried:case Shot::Lift:
    case Shot::Carry:case Shot::Retreat:case Shot::White:{
        back(g.sceneId,.32f);
        auto carry=[&](float x,float y,float s){
            poseAt(SP_ZHANG,x-s*8,y-s*13,s,-1,0,1.14f);
            poseAt(H_LPY,x,y,s,1,run,.18f);
        };
        auto relay=[&](float x,float y,float s){
            poseAt(H_CSJ,x,y,s,1,run);
            poseAt(SP_MIAO,x-s*6,y-s*4,s,-1,0,1.14f);
        };
        auto brace=[&](float x,float y,float s){
            if(g.sceneId==SC_ABYSS)poseAt(H_LHX,x-12*s,y-7*s,s,1,0,1.5f);
            else poseAt(H_LHX,x,y+5,s,1,1,-.12f);
            poseAt(H_HZX,x-s*10,y,s,1,run);poseAt(H_WMQ,x+s*10,y,s,1,run);
        };
        if(k==Shot::Buried||k==Shot::Lift){
            float f=k==Shot::Lift?u:0;
            poseAt(SP_ZHANG,181,198,6,1,0,1.55f-f*.98f);
            poseAt(H_QYD,342-66*f,221,7,-1,1,-.45f*f);
            if(f>0)poseAt(H_LPY,91,256,6,1,12,.45f);
            for(int i=0;i<31;i++)circ(c,i*17,237-i%5*3,18,0xa2c5db);
        }else if(k==Shot::Carry)carry(204+43*u,227,6);
        else if(k==Shot::Relay)relay(197+47*u,226,6);
        else if(k==Shot::Support)brace(208+32*u,223,6);
        else{
            int dx=23*u;
            poseAt(H_QYD,389+dx,212,3,1,run);poseAt(H_LJZ,415+dx,176,3,1,run);
            poseAt(H_FZX,36+dx,170,3,1,run);
            brace(116+dx,211,3);relay(202+dx,179,3);carry(287+dx,218,4);
            int n=int(DIALOGUES[g.dlgId].lines.size())-g.dlgLine-1;
            float light=k==Shot::White?clampf(1-(n+1-u)*.22f,0,1):.16f*u;
            rect(c,0,40,480,220,0xfffdf5,light);
        }
        if(g.sceneId==SC_GLACIER_GATE||g.sceneId==SC_GLACIER_ICE)snow();break;}
    case Shot::AlarmOff:{
        back(SC_PROLOGUE,.53f);
        actor(c,SP_ZHANG,122,217,7,1,t);
        rect(c,215,84,207,128,ink);rect_o(c,215,84,207,128,0x716075,5);
        for(int i=0;i<8;i++){
            int x=231+i*23;bool on=u*9<i+1;
            rect(c,x,104,15,91,0x313543);rect(c,x+2,109,11,7,on?hot:black);
            rect(c,x+6,131,3,47,ink);rect(c,x+1,on?131:173,13,8,on?gold:0x8c8690);
            if(on)circ(c,x+7,113,16,hot,.17f);
        }
        break;}
    case Shot::Flight:case Shot::Eyes:{
        back(g.sceneId,.83f);
        for(int i=0;i<21;i++){
            int x=18+59*i%446,y=76+63*i%88;
            for(int d:{1,-1})line(c,x+4*d,y+3,x+9*d,y,gold,2,.76f);
        }
        Enemy e;e.animT=t;e.facing=-1;
        if(k==Shot::Flight){
            cairo_save(c);cairo_translate(c,306-24*u,210);cairo_scale(c,2.25,2.25);
            drawWyvernSprite(c,e,0,0,1,0);cairo_restore(c);actor(c,H_LYZ,96,226,5,1,t);
        }else{
            e.phaseId=BOSS_REN_1;drawRenSprite(c,e,312,214,1,0);
            actor(c,H_QYD,87,222,4,1,t);actor(c,H_LJZ,151,226,5,1,t);
        }break;}
    case Shot::Rhine:case Shot::RhineEnd:case Shot::After:{
        bool dark=k==Shot::After,end=k==Shot::RhineEnd;
        back(dark?SC_ABYSS:SC_PROLOGUE,.66f);
        if(!dark){
            float f=end?(g.dlgLine+1==int(DIALOGUES[g.dlgId].lines.size())?1:u):0;
            rect(c,181,41,146,197,0xffdb93,.28f+.38f*f);
            actor(c,H_LYZ,248,221,8,1,0,1-f);
            for(int i=0;i<90;i++){
                float r=end?fmodf(i*.716f+t*.4f,1):1-fmodf(i*.16f+t*.77f,1);
                float x=245+(end?r*128-51:(24+r*209)*sinf(i*2.39f));
                float y=end?230-r*184:157+(18+r*92)*cosf(i*2.39f);
                rect(c,x,y,2+i%3,1+i%5,i%3?gold:paper,1-.65f*f);
            }
        }else{
            rect(c,0,42,480,203,paper,.64f*(1-u));
            for(int i=0;i<70;i++)rect(c,fmodf(53*i+37*t,480),61+i*43%160,4,1,paper,.63f);
        }
        actor(c,H_QYD,92,244,6,1,0);break;}
    case Shot::Radar:case Shot::Rush:{
        back(SC_FACTORY,.43f);actor(c,H_QYD,94,218,5,1,t);
        for(int i=0;i<3;i++){
            float r=318*fmodf(t*.52f+i*.33f,1);
            circ_o(c,94,151,r,ice,1,.7f-r/500);
            int x=231+i*79,y=105+i%2*59;
            rect(c,x-4,y-12,9,22,black);circ(c,x,y-15,5,ink);rect(c,x-23,y-7,22,3,ink);
            circ_o(c,x,y-6,19,hot,2,u);
        }
        if(k==Shot::Rush){
            float x=129+256*u;
            line(c,127,169,x,132,jade,4);poseAt(H_CSJ,x,166,4,1,12);
        }break;}
    case Shot::DoorLift:{
        back(SC_GATE,.6f);float h=g.dlgLine==1?0:clampf((g.dlgLine-3)+u,0,1);
        for(int d:{1,-1}){
            int x=240+d*(123+43*h);
            rect(c,x-120,44,240,194,0x442623);rect_o(c,x-103,46,206,181,0xad692e,7);
            for(int i=0;i<6;i++)for(int j=0;j<4;j++)circ(c,x-79+i*32,73+41*j,4,0xb07639);
            circ_o(c,x,133,59,gold,6);kite(c,x,133,42,0x934622);kite(c,x,133,26,gold);
        }
        actor(c,H_LHX,240,238,6,1,t);
        for(int d:{1,-1}){
            line(c,240+d*24,192,240+d*(28+31*h),165,ink,22);
            line(c,240+d*24,192,240+d*(28+31*h),165,0xd99442,15);
        }break;}
    case Shot::Shards:{
        back(SC_ABYSS,.48f);actor(c,H_LJZ,124,222,6,1,t);
        for(int i=0;i<44;i++){
            float a=i*2.4f,v=fmodf(i*.63f+t*.88f,1.f);
            float x=407-263*v,y=139+sinf(a)*(38+48*(1-v));
            tri(c,x,y,x+23,y-2,x+17,y+3,i%2?paper:ice);
        }break;}
    case Shot::Loop:case Shot::Rescue:{
        back(SC_INVERTED,.52f);
        int x=222-(k==Shot::Rescue?57*u:0);
        for(int i=0;i<18;i++)rect(c,97+i*17,192,12,35,black);
        actor(c,H_LHX,x,208,6,1,0);
        float p=k==Shot::Loop?fmodf(t*.85f,1):.8f;
        int tip=410-168*p;
        line(c,503,85,tip,150,hot,9);line(c,503,84,tip,149,paper,2);
        tri(c,tip-14,157,tip+26,133,tip+33,150,gold);
        if(k==Shot::Rescue){
            poseAt(H_WMQ,94+40*u,228,5,1,run);
            poseAt(H_HZX,273-48*u,222,5,-1,run);
            circ_o(c,267,140,45,ice,3);
        }break;}
    case Shot::Parcel:{
        back(g.sceneId,.5f);
        if(g.sceneId==SC_INVERTED)actor(c,H_LHX,324,203,7,-1,t);
        rect(c,0,187,510,60,0x3e2f3d);
        int x=156+(g.sceneId==SC_INVERTED?49*u:0);
        rect(c,x,136,146,74,0xa7592d);rect(c,x+7,143,129,59,0xe59549);
        rect(c,x-6,134,153,18,0xffc476);
        for(int i=0;i<3;i++)circ(c,x+32+i*20,183,14-i*3,0x824322,.58f);
        for(int i=0;i<2;i++){
            int a=65+i*39;rect(c,a,119,31,78,0x96262c);rect(c,a,117,31,6,paper);
            rect(c,a+4,126,6,68,0xff7c3a);line(c,a,177,a+30,141,gold,7);
        }break;}
    case Shot::Ruler:{
        back(SC_RESONANCE,.61f);
        for(int d:{-1,1}){
            cairo_save(c);cairo_translate(c,243+d*21*u,133+55*u*u);
            cairo_rotate(c,.25f*d*u);
            rect(c,d*92-92,-17,184,34,0x7695ad);rect(c,d*92-92,-17,184,5,paper);
            for(int i=1;i<14;i++)rect(c,d*i*13,-12,2,i%4?9:17,ink);
            cairo_restore(c);
        }
        line(c,119,253,353,47,ice,3);sparks(239,130,u,gold);break;}
    default:break;
    }
}
}
