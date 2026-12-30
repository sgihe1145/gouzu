// Included in render.cpp only by the optional lab target.
static void draw_pair_hud(cairo_t* c){
    using namespace pixel;
    shade(c,0,0,1280,112,.75f,0);
    for(int i=0;i<2;i++){
        int id=i?H_LPY:H_QYD;
        bool local=coop::localHost==(i==0);
        int x=i?925:26;
        uint32_t tint=i?0xd8abff:cyan;
        float energy=i?coop::ally.stamina:g.stamina;
        slash(c,x,20,324,76,12,black,.92f);
        portrait(c,id,x+4,20,74,tint);
        draw_text(c,i?u8"2P   李鹏宇":u8"1P   曲以达",x+91,30,20,tint,1,700);
        if(local)draw_text(c,u8"你",x+229,33,15,gold,1,700,1);
        for(int j=0;j<3;j++){
            rect(c,x+91+j*68,69,65,9,0x344556);
            rect(c,x+91+j*68,69,65*clampf(energy/DODGE_COST-j,0,1),9,tint);
        }
        char cd[24];
        float t=g.heroes[id].cd[0];
        if(t>0)snprintf(cd,sizeof cd,"%.1f",t);
        else snprintf(cd,sizeof cd,"U");
        draw_text(c,cd,x+282,31,18,t>0?paper:gold,1,700,1);
        float px=160+2*((i?coop::ally.x:g.playerX)-g.camX);
        float py=2*(i?coop::ally.y:g.playerY)-117;
        slash(c,px-22,py,42,23,5,black,.87f);
        draw_text(c,i?"2P":"1P",px,py+1,14,tint,1,800,1);
        if(local)kite(c,px,py+28,5,gold);
    }
    slash(c,387,20,506,76,12,black,.91f);
    char title[128];
    snprintf(title,sizeof title,u8"炼钢厂  /  %d · 2      共享生命   %d / %d",g.waveStep+1,
             int(ceilf(g.sharedHp)),int(g.sharedMaxHp));
    draw_text(c,title,640,28,19,paper,1,700,1);
    ui_bar(c,420,63,440,14,g.sharedHp/std::max(1.f,g.sharedMaxHp),0x69e0ae,cyan);
    slash(c,272,657,736,42,8,black,.82f);
    draw_text(c,u8"WASD  移动      J / 左键  普攻      U / 中键  技能      空格 / 右键  闪避",640,665,17,paper,1,600,1);
    if(coop::waiting||coop::finished){
        rect(c,0,0,1280,720,black,.55f);
        ui_panel(c,390,290,500,132,.98f,gold,10);
        draw_text(c,coop::finished?(coop::finished==1?u8"厂区已清空":u8"队伍倒下了"):u8"等待队友恢复连接",640,310,29,gold,1,700,1);
        draw_text(c,coop::finished?u8"试战结束，按 Esc 退出":u8"战斗已暂停，网络恢复后继续",640,367,17,paper,1,500,1);
    }
}
