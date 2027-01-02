// 首领机制共用同一份提示数据，给战斗图标、暂停页和自动测试使用。
BossCue boss_cue(const Enemy& e){
    const auto& d=e.duel;
    if(d.broken)return {-1,'-',u8"破招成功。趁防御瓦解时追击。"};
    switch(e.phaseId){
    case BOSS_WYVERN:return {H_LYZ,fmodf(d.age,4.f)<2.65f?'U':'-', u8"火种汇向亚龙时，李昀泽靠近施放元素汲取，阻止吐息。"};
    case BOSS_ZHANG_1:return {H_HZX,'U',u8"用风眼卷起钢桥上的重甲护卫。"};
    case BOSS_ZHANG_2:return {H_WMQ,'U',u8"以君焰点燃钢桥下的风眼。"};
    case BOSS_REN_1:return can_summon_liu()&&(g.liuSummonT>0||g.liuSummonCd<1)?
        BossCue{H_LHX,'L',u8"用青铜御座抵住王权，在铜圈里站稳。也可用才盛杰近身突袭。"}:
        BossCue{H_CSJ,'U',u8"才盛杰用刹那突袭穿过王权重压，或站稳在青铜守护内。"};
    case BOSS_REN_2:return {-1,'>',u8"白焰落下前，躲进左侧玄铁底座后的蓝色阴影。"};
    case BOSS_REN_3:return g.timeZeroT>0?BossCue{H_LJZ,'J',u8"时间恢复前近身连斩，留下至少两道刀痕。"}:
        BossCue{H_LJZ,'U',u8"用时间零避开审判，在时间恢复前用村正叠两道刀痕。"};
    case BOSS_REN_4:return d.step==0?BossCue{H_LJZ,'J',u8"以村正斩开两层逆鳞，等表盘亮起。"}:
        BossCue{H_LJZ,'O',u8"举起手腕，用 Something for Nothing 抹去王座。"};
    case BOSS_HUO:return {H_CSJ,'J',u8"银尺蓄力时，贴近挥刀打断鸣啸。才盛杰能提前切入。"};
    case BOSS_REMNANT:return d.step?BossCue{H_LPY,'J',u8"钟面停摆只有三秒。用篮球击中红线相连的残王。"}:
        BossCue{H_LJZ,'U',u8"等快切就绪，开时间零，再切李鹏宇击断红线。"};
    case BOSS_OPTIC_GUARD:return d.step?BossCue{H_CSJ,'J',u8"镜墙已碎。才盛杰靠近左侧电箱，普攻切断照明。"}:
        BossCue{H_LJZ,'U',u8"以村雨打碎镜墙。也可近身连斩三次，再由才盛杰断电。"};
    case BOSS_BLIND_BEAST:return d.step?BossCue{H_HZX,'U',u8"巨兽追逐球声时，风眼卷灰封住嗅觉和听觉。"}:
        BossCue{H_LPY,'J',u8"篮球的撞击声能引开盲兽。随后换黄梓轩卷起积灰。"};
    case BOSS_ZHANG_CAVE:return e.mirrorCount>=3?
        BossCue{e.mirrorHero==H_QYD?H_CSJ:H_QYD,'J',u8"镜瞳已看透出手节奏。立即换人从另一个角度夹击。"}:
        BossCue{e.mirrorHero>=0?e.mirrorHero:H_QYD,'J',u8"同一人连续命中三次引出镜瞳，金眼睁开时换人再击。"};
    case BOSS_ZHANG_GLACIER:
        if(d.step==0)return {H_QYD,'J',u8"曲以达用双刀牵制镜瞳，再由李佳铮压慢他的身体。"};
        if(d.step==1)return {H_LJZ,'U',u8"镜瞳能看穿轨迹。等快切就绪，开时间零，再切才盛杰近身。"};
        return {H_CSJ,'J',u8"他看得见却来不及防御。用才盛杰近身截击。"};
    case BOSS_LINLI_1:return d.step?BossCue{H_LPY,'U',u8"冰雾已打乱静电场。撑开净土，开辟绝缘气道。"}:
        BossCue{H_HZX,'U',u8"火焰会导电。黄梓轩卷起冰雾削弱雷云，李鹏宇再开净土。"};
    case BOSS_LINLI_2:return e.exposed?BossCue{H_CSJ,'J',u8"护槽破裂。才盛杰贴近连斩，切断外侧两根电缆。"}:
        BossCue{H_LPY,'J',u8"冰门给林力供电。先用篮球砸开绝缘护槽。"};
    default:return {-1,'-',""};
    }
}
float boss_floor(const Enemy& e){
    if(!e.boss||e.phaseId<0||e.phaseId>=BOSS_COUNT||e.duel.broken)return 0;
    if(e.phaseId==BOSS_LINLI_2)return e.maxHp*(.16f+.13f*e.feeders);
    if(e.phaseId==BOSS_REN_4)return e.maxHp*.34f;
    if(e.phaseId==BOSS_REMNANT)return e.maxHp*.48f;
    return 0;
}
static void break_guard(Enemy& e){
    auto& d=e.duel;
    if(d.broken)return;
    d.broken=true;d.pulse=.65f;d.window=0;
    e.openingT=std::max(e.openingT,2.3f);
    e.stunT=std::max(e.stunT,.78f);
    e.act=-1;e.actStep=0;e.actT=0;e.windupT=0;e.attackCd=.68f;
    g.story.impactT=.22f;g.story.impactX=e.x;g.story.impactY=e.y;g.story.striker=g.active;
    add_burst(e.x,e.y-12,16,0xffde8a,195,.35f,1,55);
    audio_sfx(SFX_BOOM);
}
static void advance_duel(Enemy& e,float duration=0){
    ++e.duel.step;e.duel.window=duration;e.duel.pulse=.36f;
    add_burst(e.x,e.y-20,9,0x85ebff,92,.29f,1,30);
    audio_sfx(SFX_SWITCH);
}
static bool in_furnace_shadow(){
    return g.playerX<=g.arenaL+84 && fabsf(g.playerY-206)<40;
}
static bool at_light_box(){
    return dist2(g.playerX,g.playerY,g.arenaL+42,206)<52;
}
bool interrupt_window(const Enemy& e){
    if(!e.duel.broken||e.duel.interruptCd>0||e.act<0||e.actStep!=0)return false;
    constexpr float timing[]={0,.55f,.72f,.95f,0,0,.9f,0,0,0,0,.85f,0,.56f,.72f,.48f,.85f,0,.65f,.88f,.65f,0,.72f};
    float t=e.phaseId==BOSS_HUO||e.phaseId==BOSS_REMNANT?e.windupT:
        e.act<int(sizeof(timing)/sizeof(float))?timing[e.act]:0;
    return t>.15f&&e.actT>t*.6f&&e.actT<t;
}
// 所有普通命中都走这里。灼烧和追击不能冒充切换角色或重复拆线。
static void duel_hit(Enemy& e,int id){
    auto& d=e.duel;
    if(!e.boss||id<0||id>=HERO_COUNT)return;
    float range=dist2(e.x,e.y,g.playerX,g.playerY);
    // 招式进入读条后段才能打断。打断不会销毁已经飞出的弹幕。
    if(interrupt_window(e)&&(id==H_WMQ||id==H_LPY)){
        e.act=-1;e.actStep=0;e.attackCd=.55f;e.stunT=.5f;d.interruptCd=5;
        d.pulse=.38f;e.openingT=1.1f;audio_sfx(SFX_BOOM);
    }
    if(d.broken)return;
    switch(e.phaseId){
    case BOSS_REN_4:
        if(id==H_LJZ&&d.step==0&&++d.charge>=2)advance_duel(e);
        break;
    case BOSS_HUO:
        if(e.act>=0 && e.actT<e.windupT && range<=e.radius+64 && (id==H_CSJ||e.actT>.36f))break_guard(e);
        break;
    case BOSS_REMNANT:
        if(id==H_LPY && d.step==1&&d.window>0)break_guard(e);
        break;
    case BOSS_OPTIC_GUARD:
        if(id==H_LJZ && !d.step && (++d.charge>=3||g.timeZeroT>0))advance_duel(e);
        break;
    case BOSS_BLIND_BEAST:
        if(id==H_LPY&&!d.step){advance_duel(e,1.5f);e.aimX=g.playerX;e.aimY=g.playerY;e.attackCd=.65f;}
        break;
    case BOSS_ZHANG_CAVE:if(e.openingT>0)break_guard(e);break;
    case BOSS_ZHANG_GLACIER:
        if(!d.step && id==H_QYD)advance_duel(e);
        else if(d.step==2 && id==H_CSJ && g.timeZeroT>0)break_guard(e);
        break;
    case BOSS_LINLI_2:if(!e.gridLive())break_guard(e);break;
    default:break;
    }
}
// 元素、地形和招式的持续状态。不依赖帧率，也不读取自动战斗标志。
static void update_duel(Enemy& e,float dt){
    if(!e.alive||!e.boss||e.spawnT>.35f||e.phaseId<0)return;
    auto& d=e.duel;
    d.pulse=std::max(0.f,d.pulse-dt);
    d.interruptCd=std::max(0.f,d.interruptCd-dt);
    if(d.broken)return;
    d.age+=dt;d.window=std::max(0.f,d.window-dt);
    bool wind=false,flame=false;
    for(const auto& z:g.zones)if(z.fromPlayer&&!z.dead&&dist2(z.x,z.y,e.x,e.y)<z.radius+e.radius){
        wind|=z.kind==ZK_WIND_EYE;flame|=z.kind==ZK_FIRESTORM;
    }
    switch(e.phaseId){
    case BOSS_WYVERN:
        // 火种聚满后向最后一次瞄准方向喷出扇形火流。
        if(fmodf(d.age,4.f)>=2.65f&&fmodf(d.age-dt,4.f)<2.65f){
            float a=atan2f(g.playerY-e.y,g.playerX-e.x);
            for(int i=-2;i<=2;i++)enemy_shot(e.x,e.y,a+i*.23f,162,5,8,0xff7941);
        }
        break;
    case BOSS_ZHANG_1:if(wind||flame)break_guard(e);break;
    case BOSS_ZHANG_2:if(flame||e.burnT>0)break_guard(e);break;
    case BOSS_REN_1:
        if(g.liuSummonT>0&&dist2(g.playerX,g.playerY,g.liuX,g.liuY)<=g.liuGuardR){
            d.charge+=dt;if(d.charge>=.65f)break_guard(e);
        }else d.charge=0;
        break;
    case BOSS_REN_2:
        if(d.age>=3.6f){
            d.age=0;
            bool sheltered=false;each_target([&]{sheltered|=in_furnace_shadow();});
            if(sheltered)break_guard(e);
            else{each_target([&]{take_damage(20,e.x);});d.pulse=.44f;audio_sfx(SFX_BOOM);}
        }
        break;
    case BOSS_REN_3:
        if(g.timeZeroT>0&&e.timeCuts>=2)break_guard(e);
        break;
    case BOSS_REMNANT:
        if(!d.step && g.timeZeroT>0)advance_duel(e,3);
        else if(d.step && d.window<=0){
            d.step=0;g.timeZeroT=0;
            g.heroes[H_LJZ].cd[0]=std::min(g.heroes[H_LJZ].cd[0],4.f);
            e.hp=std::min(e.maxHp,e.hp+e.maxHp*.08f);
        }
        break;
    case BOSS_OPTIC_GUARD:
        if(d.step && at_light_box() && g.active==H_CSJ && g.pressFx[0]>.7f)break_guard(e);
        break;
    case BOSS_BLIND_BEAST:
        if(d.step && wind)break_guard(e);
        else if(d.step && (d.charge+=dt)>=4.5f){
            d.step=0;d.charge=0;d.window=0;
            e.act=-1;e.attackCd=.48f;
        }
        break;
    case BOSS_ZHANG_GLACIER:
        if(d.step==1 && g.timeZeroT>0)advance_duel(e,3.6f);
        else if(d.step==2 && g.timeZeroT<=0)d.step=1;
        break;
    case BOSS_LINLI_1:
        if(!d.step&&wind){advance_duel(e);g.story.sweepT=0;}
        if(d.step&&g.story.pureT>0)break_guard(e);
        break;
    default:break;
    }
    // 避免上一场消耗的关键技能导致长时间空等。仅给当前解法中的角色缩短等待。
    BossCue cue=boss_cue(e);
    if(cue.hero>=0&&(cue.input=='U'||cue.input=='O')){
        float& cd=g.heroes[cue.hero].cd[cue.input=='U'?0:2];
        cd=std::min(cd,5.f);
    }
}
