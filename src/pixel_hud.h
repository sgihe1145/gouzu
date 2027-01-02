namespace pixel {
static void sigil(cairo_t* c,int glyph,uint32_t co){
    cairo_save(c);
    cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
    if(glyph==0||glyph==3){
        for(int i:{-1,1}){
            if(glyph==3&&i<0)continue;
            float dx=i*.707f;
            line(c,-dx*22,16,dx*20,-14,black,6);
            edge(c,-dx*5,4,dx*29,-22,3.2f,co,1);
            line(c,-dx*13,0,-dx,9,gold,2);
            line(c,-dx*21,15,-dx*10,7,co,2);
        }
        if(glyph==3)stroke(c,17,.2f,2.25f,2.8f,co,1);
    }else if(glyph==4){
        for(int i:{-1,1})stroke(c,12,i*3.14f-.65f,4.5f,3,co,1);
        kite(c,0,0,4,gold);
    }else if(glyph==6){
        float p[]={-14,-9,0,-16,14,-9,12,6,0,17,-12,6};
        poly(c,p,6,co);kite(c,0,-1,8,black);
    }else if(glyph==5){
        for(int i=0;i<4;i++){cairo_rotate(c,1.57f);edge(c,0,-3,0,-16,5,co,1);}
        kite(c,0,0,3,gold);
    }else{
        for(int i=-1;i<=1;i++){
            line(c,-13+10*i,9,-3+10*i,0,co,3,1-.23f*(1-i));
            line(c,-3+10*i,0,-7+10*i,-10,co,3,1-.23f*(1-i));
        }
    }
    cairo_restore(c);
}
static void button(cairo_t* c,int glyph,float x,float y,float r,float cd,float maxCd,
                   uint32_t co,const char* key,HitAction action,int slot,int press){
    bool ready=cd<=.001f;
    float b=clampf(g.pressFx[press],0,1);
    cairo_save(c);cairo_translate(c,x,y);
    if(b>0)glow_radial(c,0,0,r*1.8f,co,b*.67f);
    if(glyph==0&&g.redQteActive)co=0xff7850;
    float w=r*(1-.07f*b);
    uint32_t ring=ready?co:0x94a5bb;
    circ(c,0,0,w,black,.82f);
    circ(c,0,0,w-3,ring,ready?.14f:.04f);
    circ_o(c,0,0,w,ring,1.5f,ready?.81f:.46f);
    cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
    float portion=ready?1:1-clampf(cd/std::max(.01f,maxCd),0,1);
    col(c,co,.97f);cairo_set_line_width(c,2.8f);cairo_arc(c,0,0,w-4,-1.57f,-1.57f+6.283f*portion);cairo_stroke(c);
    for(int i:{-1,1})kite(c,i*w,0,3.8f,ring);
    if(ready){
        cairo_save(c);float sc=r/34;
        cairo_translate(c,0,-4);cairo_scale(c,sc,sc);
        sigil(c,glyph,co);cairo_restore(c);
        draw_text(c,key,0,w*.43f,12,pixel::paper,1,700,1);
    }else{
        char buf[20];snprintf(buf,sizeof buf,cd<10?"%.1f":"%.0f",cd);
        draw_text(c,buf,0,-16,21,0xf5f3eb,1,600,1);
    }
    cairo_restore(c);
    draw_ui_hit_circle(x,y,r+6,action,slot);
}
}
static void draw_controls(cairo_t* c,double time,bool party=false,bool linkReady=false){
    if(!g.save.screenButtons||g.rosterOpen||g.comboSelecting||g.comboAnimating)return;
    float x=g.joyHeld?g.joyOriginX:137,y=g.joyHeld?g.joyOriginY:589;
    float a=g.joyHeld?.9f:.51f;
    circ(c,x,y,72,pixel::black,a*.65f);
    circ_o(c,x,y,71,pixel::paper,1,a*.8f);
    for(int j=0;j<4;j++){
        float z=j*1.5708f;
        ell_arc(c,x,y,63,63,z-.44f,z+.44f,pixel::paper,1.8f,a);
        pixel::kite(c,x+71*cosf(z),y+71*sinf(z),5,pixel::gold,a);
    }
    float px=x+g.joyX*51,py=y+g.joyY*51;
    circ(c,px,py,29,0x263949,.92f);circ_o(c,px,py,29,pixel::cyan,2,a);
    pixel::kite(c,px,py,10,pixel::paper,a);
    if(g.route.walkIn)return;
    auto& h=g.heroes[g.active];
    uint32_t co=lighter(HEROES[g.active].color,.34f);
    auto* pad=g.save.controls.pad;
    pixel::button(c,0,pad[0].x,pad[0].y,57,0,1,pixel::gold,action_prompt(K_ATTACK).c_str(),HA_BASIC,0,0);

    for(int j=0;j<3;++j){
        bool recast=(j==1&&linkReady)||j==0&&((g.active==H_CSJ&&g.story.recastT>0)||
            (g.active==H_LJZ&&g.story.bladeT>0&&!g.story.bladeReturning));
        if(recast)glow_radial(c,pad[j+1].x,pad[j+1].y,62,0x1affac,.72f+.18f*sinf(time*25));
        pixel::button(c,j+3,pad[j+1].x,pad[j+1].y,39,recast?0:h.cd[j],h.cdMax[j],recast?pixel::gold:co,action_prompt(K_S1+j).c_str(),HA_SKILL,j,j+1);
    }
    pixel::button(c,1,pad[4].x,pad[4].y,41,0,1,g.redQteActive?0xff8861:g.stamina>=DODGE_COST?pixel::cyan:0x677589,g.stamina>=DODGE_COST?(g.input.last==Device::Pad||g.input.last==Device::Mouse?action_prompt(K_DODGE).c_str():u8"闪避"):u8"力竭",HA_DODGE,0,4);
    if(!party&&can_summon_liu())pixel::button(c,6,pad[5].x,pad[5].y,35,g.liuSummonCd,24,pixel::gold,action_prompt(K_SUMMON).c_str(),HA_SUMMON_LIU,0,6);
}
static void draw_roster_popup(cairo_t* c,double time){
    if(!g.rosterOpen)return;
    rect(c,0,0,1280,720,pixel::black,.84f);
    push_hit(0,0,1280,720,HA_ROSTER_CLOSE);
    int n=g.rosterCount;if(n<=0)return;
    int cols=std::min(3,n),rows=(n+cols-1)/cols;
    float left=640-182*cols,top=382-84*rows;
    draw_text(c,u8"切换出战",left,top-73,31,pixel::paper,1,800);
    draw_text(c,g.input.last==Device::Pad?u8"A 确认    B 返回":u8"全队共享生命     /     Esc 返回",1280-left-14,top-53,16,pixel::gold,1,500,2);
    for(int i=0;i<n;i++){
        int id=g.roster[i];
        const HeroDef& h=HEROES[id];
        float x=left+i%cols*364,y=top+i/cols*168;
        bool active=id==g.active,usable=hero_usable(id);
        uint32_t co=active?pixel::gold:h.color;
        ui_panel(c,x,y,344,145,.97f,co,16);
        if(g.input.last==Device::Pad&&i==g.input.roster)rect_o(c,x-3,y-3,350,151,pixel::cyan,4);
        pixel::portrait(c,id,x+6,y+5,134,co,usable?1:.5f);
        draw_text(c,h.name,x+152,y+24,24,pixel::paper,1,700);
        draw_text(c,h.role,x+152,y+62,14,h.color2,.9f,500);
        draw_text(c,key_name(K_SLOT1+i),x+321,y+12,18,co,1,600,2);
        for(int j=0;j<3;j++){
            auto &hs=g.heroes[id];
            float k=1-hs.cd[j]/std::max(.01f,hs.cdMax[j]);
            ui_bar(c,x+150+52*j,y+100,49,5,k,co,h.color2,0x293748);
        }
        if(active)draw_text(c,u8"出战中",x+151,y+113,13,pixel::gold,1,600);
        push_hit(x,y,344,145,HA_ROSTER_PICK,i);
    }
}
static void pixelStatus(cairo_t* c,float t,bool party=false){
    using namespace pixel;
    int shown=(g.comboHandoffT>g.comboHandoffDur*.55f&&g.comboHandoffFrom>=0)?g.comboHandoffFrom:g.active;
    const auto& hero=HEROES[shown];
    float hp=clampf(g.sharedHp/std::max(1.f,g.sharedMaxHp),0,1);
    uint32_t life=hp<.26f?0xff6849:hp<.5f?0xffbc54:0x56dfbe;
    shade(c,0,0,1280,123,.76f,0);
    slash(c,28,19,324,68,16,black,.84f);
    portrait(c,shown,23,15,81,hero.color);
    draw_text(c,hero.name,117,22,22,paper,1,800);
    char nums[64];snprintf(nums,64,"%d  /  %d",int(ceilf(g.sharedHp)),int(g.sharedMaxHp));
    draw_text(c,nums,337,28,16,0xf1f4ea,1,600,2);
    ui_bar(c,111,56,230,15,hp,life,darker(life,.4f));
    for(int i=1;i<10;i++)rect(c,111+23*i,56,2,15,black,.68f);
    line(c,110,75,333,75,gold,.8f,.7f);
    float shield=g.heroes[g.active].shield;
    if(shield>0)ui_bar(c,111,76,223,5,shield/g.sharedMaxHp,gold,paper);
    for(int i=0;i<3;i++){
        float fill=clampf(g.stamina/DODGE_COST-i,0,1);
        rect(c,110+i*77,85,75,10,black,.9f);
        rect(c,112+i*77,87,71*fill,6,fill>=1?cyan:0x6093ad);
    }
    int slots=g.active==H_QYD?2:g.active==H_LPY&&g.stageIdx>=ALLEY?5:0;
    for(int i=0;i<slots;i++)kite(c,116+i*16,106,5,
        i<(g.active==H_QYD?g.story.wind:g.story.pressure)?gold:0x355477);
    if(g.active==H_LJZ && g.story.catchT>0){
        ui_bar(c,111,102,141,4,g.story.catchT/1.75f,cyan,gold);
        draw_text(c,u8"接刀追斩",260,94,14,cyan,1,700);
    }
    if(!party){
    push_hit(16,10,346,88,HA_ROSTER_OPEN);
    for(int j=0;j<2;j++){
        float x=j==0?1107:1190;
        slash(c,x,21,56,53,11,black,.89f);
        line(c,x,74,x+56,74,gold,1.6f);
        if(j==0)draw_text(c,u8"换人",x+33,33,18,paper,1,700,1);
        else for(int k:{-1,1})slash(c,x+29+k*6,36,6,21,3,paper);
        push_hit(x-3,12,73,70,j==0?HA_ROSTER_OPEN:HA_PAUSE);
    }
    int next=next_hero_slot();
    if(next>=0&&g.comboHandoffT<=0){
        int id=g.roster[next];
        // 与 O 技能按钮对齐，保留间隙和原有头像、反击冷却提示。
        float nx=g.save.controls.pad[6].x-77.5f,ny=g.save.controls.pad[6].y-28.f;
        slash(c,nx,ny,155,56,0,black,.95f);
        portrait(c,id,nx+8,ny+6,44,HEROES[id].color);
        if(g.quickCd>0){
            char wait[16];
            snprintf(wait,sizeof(wait),"%.1fs",ceilf(g.quickCd*10)*.1);
            draw_text(c,wait,nx+70,ny+10,23,paper,1,700);
            rect(c,nx+60,ny+44,87,3,0x3e4856);
            rect(c,nx+60,ny+44,87*(1-g.quickCd/4),3,gold);
        }else{
            draw_text(c,u8"下一位",nx+68,ny+14,17,paper,1,700);
            for(int i=0;i<3;i++)rect(c,nx+132+i*4,ny+19+i*3,4,17-i*6,gold);
        }
        if(g.story.counterCd>0){
            rect(c,nx+1,ny+55,153,3,pixel::black);
            rect(c,nx+1,ny+55,153*(1-g.story.counterCd/4),3,pixel::cyan);
        }
        push_hit(nx-6,ny-8,167,72,HA_NEXT_HERO);
    }
    }
    const Enemy* boss=nullptr;
    for(const auto& e:g.enemies)if(e.boss&&e.alive){boss=&e;break;}
    if(!boss)for(const auto& e:g.enemies)if(e.boss&&e.lossHp>0){boss=&e;break;}
    if(boss){
        auto& e=*boss;
        bool open=e.openingT>0||e.stunT>0||e.exposed;
        uint32_t co=open?gold:0xff5951;
        slash(c,405,18,486,62,16,black,.79f);
        draw_text(c,e.name,655,18,21,paper,1,700,1);
        ui_bar(c,430,54,446,12,e.hp/std::max(1.f,e.maxHp),co,0x95283b);
        if(e.lossHp>e.hp){
            float unit=444/std::max(1.f,e.maxHp);
            float start=roundf(std::max(0.f,e.hp)*unit);
            float end=roundf(std::min(e.lossHp,e.maxHp)*unit);
            if(end>start)rect(c,431+start,54,end-start,12,0xfffefa);
        }
        for(int i=1;i<8;i++)rect(c,430+56*i,54,2,12,black,.8f);
        for(int j:{-1,1})kite(c,653+j*233,60,open?8+2*sinf(t*20):6,co);
        if(e.alive&&!e.duel.broken&&e.phaseId>=0){
            bool mandatory=boss_floor(e)>0;
            if(mandatory){
            float lock=431+444*boss_floor(e)/e.maxHp;
            rect(c,lock-2,50,4,20,black);rect(c,lock-1,51,2,18,gold);
            kite(c,lock,52,5,gold);
            }
            if(!party){
            auto cue=boss_cue(e);
            int key=cue.input=='J'?K_ATTACK:cue.input=='U'?K_S1:cue.input=='O'?K_S3:K_SUMMON;
            bool stuck=mandatory&&e.hp<=boss_floor(e)+.1f;
            ui_panel(c,548,90,372,54,.9f,stuck?0xff8055:0x566681,5);
            draw_text(c,std::string(stuck?u8"需破招 · ":mandatory?u8"破招 · ":u8"破防 · ")+cue.tip,
                      560,96,14.5f,stuck?0xffb283:paper,1,600,0,350,20);

            uint32_t color=(cue.input=='-'?0x9a9eae:cyan);
            slash(c,457,77,87,42,9,black,.91f);
            if(cue.hero>=0)portrait(c,cue.hero,462,79,36,color);
            if(cue.input=='>'){
                for(int i=0;i<3;i++){
                    float x=485+15*i+3*sinf(t*8);
                    line(c,x,88,x-10,98,color,4);line(c,x-10,98,x,108,color,4);
                }
            }else if(cue.input!='-'){
                rect_o(c,504,84,28,28,color,2);
                draw_text(c,action_prompt(key),518,88,12,paper,1,700,1);
            }else{
                for(int j=0;j<3;j++)kite(c,510+j*9,98,2,sinf(t*10-j)>0?gold:color);
            }
        }
        }
        int phase=e.phaseId;
        int count=phase>=BOSS_REN_1&&phase<=BOSS_REN_4?4:phase==BOSS_ZHANG_CAVE||phase==BOSS_ZHANG_GLACIER||phase==BOSS_ZHANG_1||phase==BOSS_ZHANG_2||phase==BOSS_LINLI_1||phase==BOSS_LINLI_2?2:1;
        int cur=count==4?phase-BOSS_REN_1:(phase==BOSS_ZHANG_GLACIER||phase==BOSS_ZHANG_2||phase==BOSS_LINLI_2?1:0);
        if(count>1)for(int i=0;i<count;i++)kite(c,650+(i-(count-1)*.5f)*18,79,i==cur?6:4,i==cur?gold:i<cur?0x443640:0xe7e1d4);
    }else{
        std::string obj=g.curBeat?g.curBeat->objective:"";
        if(g.interactPromptKind==0&&g.exitGateActive&&!g.exitGateOpen)obj=u8"启动控制台";
        if(g.exitGateOpen||g.route.passage)obj=g.route.walkIn&&g.route.goal?g.route.goal:u8"向前推进";
        draw_text(c,obj,443,23,18,paper,1,600,1,430,23,true);
        if(g.route.active){
            float k=clampf((g.playerX-g.route.start)/(g.route.finish-g.route.start),0,1);
            line(c,538,77,778,77,0x081221,5);
            line(c,538,77,778,77,0xa4b8bd,1.7f);
            line(c,538,77,538+240*k,77,cyan,3);
            for(int j=0;j<g.route.stretches;j++){
                float p=g.route.finish-64-(g.route.stretches-1-j)*Game::Route::leg;
                float x=538+240*(p-g.route.start)/(g.route.finish-g.route.start);
                kite(c,x,77,5,j<g.waveStep?cyan:gold);
            }
            kite(c,538+240*k,77,7,paper);
        }
    }
    if(g.comboCount>=2)draw_text_stroked(c,"× "+std::to_string(g.comboCount),1242,93,32,gold,black,3,clampf(g.comboT*2,0,1),800,2);
    int id=g.story.ultimateHero;
    if(g.story.ultimateT>0 && id>=0 && id<HERO_COUNT && !g.comboHandoffT && !g.interactPrompt){
        static const char* const cues[]={
            u8"镰鼬听风辨位，蜘蛛切与童子切交错斩落。",
            u8"刹那层层叠加，爪刀在残影散尽前归鞘。",
            u8"一块表熄灭。以四分之一的生命换一次改写。",
            u8"审判沿球路展开，薄刃穿过折射的棱镜。",
            u8"青铜御座覆上双臂，重拳震裂脚下的地面。",
            u8"狄克推多劈开热浪，君焰在风眼中升腾。",
            u8"风王之瞳收紧，乱流将敌群卷进风眼。",
            u8"天演推算出每条退路，四束光同时封锁。",
            u8"雨滴在半空蒸尽。莱茵将聚拢的元素引爆。"
        };
        float a=clampf(g.story.ultimateT*4,0,1);
        float x=640-30*clampf((g.story.ultimateT-1.45f)*5,0,1);
        float y=party?(g.playerY>248?153:553):(g.playerY>248?119:582);
        slash(c,x-228,y,456,80,14,black,.91f*a);
        uint32_t tint=lighter(HEROES[id].color,.37f);
        line(c,x-207,y,x+221,y,tint,2,a);
        draw_text(c,HEROES[id].skills[2].name,x,y+5,26,tint,a,800,1);
        draw_text(c,id==H_LPY && g.stageIdx>=ALLEY?u8"离垢净土只留一道缺口，黑球沿气轨贯穿。":cues[id],x,y+45,17,paper,a,500,1);
    }else if(g.route.voiceT>0 && g.route.speaker>=0 && !g.comboHandoffT && !g.interactPrompt){
        float k=clampf(g.route.voiceT*4,0,1);
        float px=g.playerY>268?114:617;
        slash(c,427,px,432,53,10,black,.9f*k);
        portrait(c,g.route.speaker,400,px-4,60,gold,k);
        draw_text(c,g.route.line,474,px+12,18,paper,k,600);
    }
}
