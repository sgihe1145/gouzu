// 狗族：工附晨曦 — 原著人物、台词与章节脚本（依据小说 PDF 提取文本改编）
#include "core.h"

HeroDef HEROES[HERO_COUNT] = {
    { H_QYD, u8"曲以达", u8"双刀 · 镰鼬", u8"张子牧的命，归我。", 0x5b9dff, 0xbfe4ff, 112, 0.06f, 132, 9.2f, 0.34f, 66,
      { {u8"镰鼬·风刃", u8"双刀命中两次或风刃截弹后，下次普攻变为交叉斩。", 10.0f},
        {u8"连携·双刃疾影", u8"专属连携：曲以达→才盛杰/李昀泽。立刻换人衔接专属连携技，双方冷却 15 秒，不能套娃连携。", 15.0f},
        {u8"双刀·疾风斩", u8"化作疾风突进，连续斩击路径上的所有敌人。", 34.0f} } },
    { H_CSJ, u8"才盛杰", u8"爪刀 · 刹那", u8"三十多个雇佣兵？不够我开一轮刹那热身的。", 0x57e39a, 0xffe28a, 96, 0.04f, 150, 5.5f, 0.22f, 56,
      { {u8"刹那·残影突袭", u8"突进切割，追斩被标记的敌人。普攻连击可叠加三层移速。", 10.0f},
        {u8"连携·刹那时停", u8"专属连携：才盛杰→李佳铮。立刻换人衔接时停斩击，双方冷却 15 秒，不能套娃连携。", 15.0f},
        {u8"三十二倍音速", u8"连续瞬移斩击全场敌人，最后以音爆终结。", 36.0f} } },
    { H_LJZ, u8"李佳铮", u8"村正 · 时间零", u8"接下来的事，交给我。", 0xe8c37b, 0xff6a5a, 118, 0.08f, 122, 12.0f, 0.50f, 82,
      { {u8"时间零", u8"减缓敌人与弹幕 3.6 秒。普攻留下至多三道刀痕，时间恢复时一并斩开。", 30.0f},
        {u8"连携·时停审判", u8"专属连携：李佳铮→李鹏宇。时停中篮球折射审判，双方冷却 15 秒，不能套娃连携。", 15.0f},
        {u8"Something for Nothing", u8"消耗一次表盘刻度，将范围内一切「抹除」并清空敌方弹幕。", 52.0f} } },
    { H_LPY, u8"李鹏宇", u8"炼金篮球 · 审判", u8"后路和侧翼交给我。", 0x9a8cff, 0xffd36b, 126, 0.10f, 118, 10.7f, 0.44f, 300,
      { {u8"审判·折射", u8"每第三次普攻强化。篮球折射每次增伤一成。", 13.0f},
        {u8"连携·风暴审判", u8"专属连携：李鹏宇→黄梓轩。篮球轨迹化作风暴风眼，双方冷却 15 秒，不能套娃连携。", 15.0f},
        {u8"审判·全场棱镜", u8"召唤五颗折射棱晶，在全场编织审判之网。", 40.0f} } },
    { H_LHX, u8"刘浩翔", u8"青铜御座 · 守护", u8"想动我兄弟……先问问胖爷这身肉答不答应！", 0xd99755, 0xffe3a6, 158, 0.14f, 102, 15, 0.45f, 56,
      { {u8"青铜御座·冲撞", u8"身化青铜冲撞前方，无敌并撞飞沿途敌人。", 6.0f},
        {u8"青铜壁垒", u8"张开青铜护盾，替兄弟挡下伤害并震慑周围敌人。", 12.0f},
        {u8"四百斤·对撞", u8"双拳重砸地面，震裂大地并眩晕范围内敌人。", 18.0f} } },
    { H_WMQ, u8"王鸣谦", u8"狄克推多 · 君焰", u8"风眼锁死了，点燃它！", 0xff7d4d, 0xffd36b, 132, 0.09f, 124, 13.5f, 0.56f, 82,
      { {u8"君焰·烈焰斩", u8"劈出烈焰剑气；若场上有风眼，将引爆火龙卷。", 11.0f},
        {u8"连携·君焰协议", u8"专属连携：王鸣谦→樊宗希。火柱铺开全息矩阵与数据光束，双方冷却 15 秒，不能套娃连携。", 15.0f},
        {u8"君焰·爆燃", u8"引爆大范围君焰；与风眼联动可化作毁灭火龙卷。", 42.0f} } },
    { H_HZX, u8"黄梓轩", u8"风王之瞳 · 控场", u8"明谦，风眼锁死了！点燃它！", 0x7de3d8, 0xffe494, 104, 0.05f, 120, 6.5f, 0.32f, 280,
      { {u8"风王之瞳·风眼", u8"在敌群中升起风眼，牵引并持续切割敌人；可被君焰点燃。", 18.0f},
        {u8"连携·风火轮转", u8"专属连携：黄梓轩→王鸣谦。锁死风眼后立刻换人引爆火龙卷，双方冷却 15 秒，不能套娃连携。", 15.0f},
        {u8"风王之瞳·风暴", u8"召唤巨型龙卷，将全场敌人拖入风暴中心。", 42.0f} } },
    { H_FZX, u8"樊宗希", u8"天演 · 全息接入", u8"我找到他了。", 0x5ad8ff, 0xe9fbff, 98, 0.05f, 126, 4.2f, 0.25f, 340,
      { {u8"天演·超频", u8"超频预判弹道。数据命中三次干扰杂兵，队友对锁定目标增伤 18%。", 24.0f},
        {u8"连携·疾风协议", u8"专属连携：樊宗希→曲以达。数据风轨供双刀连续瞬闪收割，双方冷却 15 秒，不能套娃连携。", 15.0f},
        {u8"天演·全息矩阵", u8"部署四台全息无人机，持续发射数据光束。", 42.0f} } },
    { H_LYZ, u8"李昀泽", u8"余烬 · 莱茵", u8"帮我活下去啊，以达。", 0xffa163, 0xffeab8, 92, 0.03f, 122, 9.0f, 0.42f, 300,
      { {u8"元素汲取", u8"抽取周围的元素，造成伤害并回复共享生命。", 15.0f},
        {u8"连携·余烬接力", u8"专属连携：李昀泽→曲以达/才盛杰。余烬回响或余烬刹那，双方冷却 15 秒，不能套娃连携。", 15.0f},
        {u8"言灵·莱茵", u8"消耗共享生命上限的 16%，半血以下威力增强。生命不高于 25% 时无法主动释放。", 58.0f} } }
};

std::vector<DialogueDef> DIALOGUES;
std::vector<StageDef> STAGES;

static void D(int id, std::initializer_list<int> cast, std::initializer_list<DLine> lines) {
    if ((int)DIALOGUES.size() <= id) DIALOGUES.resize(id + 1);
    DIALOGUES[id].cast = cast;
    DIALOGUES[id].lines = lines;
}

void init_data() {
    DIALOGUES.clear(); STAGES.clear();

    // ================= 序章 =================
    D(DLG_PROLOGUE_OPEN, {H_QYD, H_LYZ}, {
        {SP_NARR, u8"这世上总有一场雨，需要有人用余生去等它停下来。"},
        {SP_NARR, u8"很多年后，曲以达依然记得那个夏夜里，工附庄园的栀子花被高温烤焦的味道。", Gesture::Talk, Shot::Garden},
        {SP_NARR, u8"暴雨落下来以前，张子牧亲手关掉了工附庄园的炼金警报。死侍跨进大门，屋里的人没听到一声警铃。", Gesture::Talk, Shot::AlarmOff},
        {H_QYD, u8"昀泽——！", Gesture::Pinned},
        {SP_NARR, u8"左腿被断裂的石柱死死压住。前方，是数十头嘶吼着扑来的死侍，以及雨幕深处缓缓张开双翼的纯血亚龙。", Gesture::Pinned},
        {H_LYZ, u8"走！别回头！", Gesture::Cover},
        {SP_NARR, u8"火光映亮他苍白的侧脸。衬衫早被龙血与雨水浸透，可那双眼睛却亮得吓人。", Gesture::Reach},
        {H_QYD, u8"一起走！我还能站起来——", Gesture::Reach},
        {H_LYZ, u8"以达。帮我——活下去。", Gesture::Farewell},
        {SP_NARR, u8"他缓缓张开双臂，像是在拥抱一场注定毁灭的盛大烟火。", Gesture::Arms}
    });

    D(DLG_PROLOGUE_WAVE, {H_QYD, H_LYZ}, {
        {H_QYD, u8"这些怪物……没完没了！"},
        {H_LYZ, u8"别恋战！再撑一会儿，以达。"},
        {SP_NARR, u8"李昀泽轻轻吐出一口气，那口白气在雨夜里燃起了细碎的火星。空气，忽然安静了下来。"}
    });

    D(DLG_PROLOGUE_LAST, {H_QYD, H_LYZ}, {
        {SP_NARR, u8"雨幕里的翅膀终于展开了。那双黄金瞳后面，还有一双。又一双。", Gesture::Talk, Shot::Flight},
        {H_LYZ, u8"够了。到这里就够了。"},
        {H_QYD, u8"昀泽！别做傻事——！"},
        {H_LYZ, u8"走！别回头！"},
        {SP_NARR, u8"雨水忽然倒着飞向李昀泽。曲以达认得这个起手。言灵·莱茵，拿自己的身体做容器，一旦引爆，施术者也活不了。", Gesture::Talk, Shot::Rhine},
    });

    D(DLG_PROLOGUE_END, {H_QYD}, {
        {SP_NARR, u8"刺目到令天地失色的纯白强光吞没了整个工附庄园。"},
        {SP_NARR, u8"冲击波如海啸般席卷，将扑面而来的龙类与死侍连同半座庄园一起化为齑粉。"},
        {SP_NARR, u8"在彻底失去意识的前一秒，曲以达只看到那道冲天而起的光柱里，少年单薄的身影如灰烬般散开，再也没有落下。"},
        {SP_NARR, u8"光柱里那个人散成了灰。曲以达等着灰烬落下来。", Gesture::Talk, Shot::RhineEnd},
        {SP_NARR, u8"一片也没有落下。", Gesture::Talk, Shot::RhineEnd},
    });

    // ================= 俱乐部 / 车库 =================
    D(DLG_CLUB_1, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX, H_FZX}, {
        {SP_NARR, u8"“咔哒。”蜘蛛切磕在刀鞘上。多年后，私人俱乐部，下午三点。曲以达手里还攥着擦刀的布。", Gesture::Talk, Shot::Blade},
        {H_CSJ, u8"喂，我说达哥，你这擦刀的频率比我换女伴还勤，蜘蛛切都要被你盘出包浆了。"},
        {SP_NARR, u8"才盛杰陷在真皮沙发里，银丝边眼镜，满身 Chrome Hearts 的银饰，全金 Rolex Daytona 在阳光里晃得人眼疼。", Gesture::Talk, Shot::Watch},
        {H_QYD, u8"……"},
        {H_CSJ, u8"你要是实在手痒，今晚我包下城东地下靶场，给你找五十个移动标靶砍个够。对了李佳铮，你能不能别每次出门都搞得像华强北搞批发的？"},
        {H_LJZ, u8"不懂别乱说。你那块全金 Rolex 只能看时间；我这四块表，能测心率、看气压、同步定位，关键时候还能救命。", Gesture::Talk, Shot::Four},
        {H_LHX, u8"哈哈哈哈！佳铮这叫时间管理大师！"},
        {SP_NARR, u8"刘浩翔提着两大袋冰镇饮料晃进来，少白头，黑框眼镜，笑起来眼睛眯成两条缝。他一把勾住王鸣谦的肩膀。", Gesture::Shoulder},
        {H_LHX, u8"明谦你看杰哥今天这身行头，闪得我眼睛疼，晚上去夜店都不用开射灯！", Gesture::Banter},
        {H_WMQ, u8"翔哥你嘴上积点德吧。倒是你，昨晚是不是又偷吃宵夜了？肚子又大了一圈。", Gesture::Banter},
        {H_LHX, u8"放屁！这叫战略储备！男人嘛，腰围决定气场——"},
        {H_HZX, u8"咳。"},
        {SP_NARR, u8"黄梓轩慢悠悠走进来，圆脸，笑眯眯的像弥勒佛，镜片后的眼睛却沉稳而笃定。他看了一眼墙角。"},
        {H_LHX, u8"行行行，鹏宇哥发话了，我闭嘴。说正事吧，宗希大清早把咱们八个全摇过来，是不是有大活儿？"},
        {SP_NARR, u8"房间最里侧，三块弧形曲面屏上代码与卫星地图疯狂刷屏。樊宗希摘下降噪耳机，眼底布满血丝。"},
        {H_FZX, u8"各位。我找到他了。"},
        {SP_NARR, u8"幕布降下来。画面逐格补全，最后填上的是灰风衣男人左颊的灼伤。擦刀的布在曲以达指间绷紧了。"},
        {H_QYD, u8"张子牧。", Gesture::Talk, Shot::Close, H_QYD},
        {SP_NARR, u8"“以达。帮我——” 雨里，李昀泽的嘴唇动了动。投影仪的风扇还在响。", Gesture::Talk, Shot::Garden},
        {H_FZX, u8"半小时前，暗网几个炼金材料交易节点之间过了一笔钱。顺着这笔钱往回查，收货地在城北。", Gesture::Talk, Shot::Radio},
        {H_FZX, u8"红星第七炼钢厂，地下三层。外围至少三十名武装雇佣兵。下面还有死侍。"},

        {H_WMQ, u8"藏了这么多年，总算把脑袋从龟壳里伸出来了。怎么说？直接平推过去？"}
    });

    D(DLG_CLUB_2, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX, H_FZX}, {
        {H_HZX, u8"平推是肯定的，但别冲动。地下空间狭窄，易守难攻。宗希，把建筑结构图和通风管道调出来，我们需要一个万无一失的切入方案。"},
        {SP_NARR, u8"曲以达没有去看屏幕。他缓缓将蜘蛛切归鞘，提起了另一把更显厚重威严的太刀——童子切。"},
        {H_QYD, u8"不用那么麻烦。外围交给你们，张子牧的命，归我。"},
        {H_CSJ, u8"当然归你，达哥。"},
        {SP_NARR, u8"才盛杰反手从皮衣内袋摸出一把幽绿如翡翠的弧形爪子刀，在指尖挽了个漂亮的刀花。"},
        {H_CSJ, u8"当年昀泽哥替咱们挡下的那笔债，今天连本带利，一起收回来。"},
        {H_LPY, u8"后路和侧翼交给我。"},
        {SP_NARR, u8"李鹏宇坐在单人沙发上，双手稳稳转着一颗刻有炼金暗纹的黑色篮球。他连眼皮都没抬。"},
        {H_LJZ, u8"天黑之前出发。宗希，把加密频道切到最高级别。大家检查装备——这一次，一个都别掉队。"},
        {SP_NARR, u8"风衣袖口下，四块 Apple Watch 的蓝宝石屏幕同时亮了一下，幽蓝冷光一闪而逝，宛如某种沉睡的倒计时，悄然拨动了第一格齿轮。"}
    });

    D(DLG_GARAGE, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX, H_FZX}, {
        {SP_NARR, u8"俱乐部地下二层车库。两辆哑光黑的奔驰 G 63 像蛰伏的巨兽，旁边停着樊宗希的移动数据中心——改装黑色全顺货车。"},
        {H_FZX, u8"地下三层墙体是两米厚钢筋混凝土，常规热成像穿不透。但我黑进了城北电网，结合通风井数据，把内部结构重构了百分之八十五。言灵·天演，就是我的超频大脑。"},
        {H_WMQ, u8"有我在正面开路，谁敢近你的身，我直接拿君焰把他烤成碳烤全羊。"},
        {SP_NARR, u8"王鸣谦换上了炭灰色紧身训练服，单手从硬壳琴盒里提起了那把漆黑宽厚的重型猎刀——狄克推多。"},
        {H_HZX, u8"地下防空洞氧气稀薄。明谦，没我的口令不许私自点火——等我用风王之瞳把通风井的气流抽下来、锁死风眼之后，你再炸。"},
        {H_CSJ, u8"三十多个拿枪的杂鱼全归我，不够我开一轮刹那热身的。"},
        {H_QYD, u8"别太浪。我的镰鼬会提前把拐角后的死角报给你。"},
        {SP_NARR, u8"最后走来的是李佳铮，手里提着一个朴素的深灰色长条帆布包，看起来像只装了一根钓鱼竿。只有他知道，里面沉睡着妖刀村正。"},
        {H_LJZ, u8"出发。"},
        {SP_NARR, u8"三辆黑色战车依次冲出斜坡，扎进城市渐浓的夜色与细密的初雨之中。今晚的雨，下得和当年工附庄园那个夏夜，实在太像了。"}
    });

    D(DLG_FACTORY_ARRIVE, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX}, {
        {SP_NARR, u8"暴雨砸在红星第七炼钢厂锈迹斑斑的彩钢瓦顶上，发出万马奔腾般的轰鸣。铁锈、腐草，还有一丝硫磺与福尔马林的气味。"},
        {H_FZX, u8"我在三百米外的车里。外围监控我接到了，三号高炉和西侧配电房那边，热成像看不见。", Gesture::Talk, Shot::Radio},
        {SP_NARR, u8"曲以达单膝点地，闭眼两秒后猛然睁开，狭长冷冽的黄金瞳在雨夜中点亮。", Gesture::Talk, Shot::Radar},
        {H_QYD, u8"言灵·镰鼬。三号高炉二层平台，两点钟方向，三个狙击手。西侧配电房后藏着十二个人，拿冲锋枪和炼金震爆弹。大门正后方埋了六颗定向地雷。", Gesture::Talk, Shot::Radar},
        {H_CSJ, u8"狙击手和配电房那帮杂鱼全归我。达哥，报点。", Gesture::Talk, Shot::Close, H_QYD, H_CSJ},
        {H_QYD, u8"三、二、一——三号高炉右侧钢架，顺风无遮挡。", Gesture::Talk, Shot::Radar},
        {SP_NARR, u8"才盛杰双瞳金光轰然炽烈。言灵·刹那——最纯粹、最暴烈的加速言灵。空气爆鸣，他的身影从原地抹去，只留下一道拖曳着雨雾与幽绿刀光的残影。", Gesture::Talk, Shot::Rush},
        {H_WMQ, u8"喂！给我们留几个啊！", Gesture::Talk, Shot::Close, H_WMQ},
        {H_LJZ, u8"先清掉外围。西侧有条排风竖井，我们从那里下去。", Gesture::Talk, Shot::Radar},
    });

    // ================= 地下二层 =================
    D(DLG_TUNNEL_DESCEND, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX}, {
        {SP_NARR, u8"地下二层的混凝土通道阴冷潮湿。刚走出几十米，曲以达猛地抬手示意全员停步。", Gesture::Halt},
        {H_QYD, u8"前面五十米拐角，有微弱的电流声，还有金属齿轮咬合的声音。", Gesture::Halt},
        {H_FZX, u8"所有人别动！你们踏进了独立供电的炼金自毁机关区！防爆闸门马上落下，里面会灌注高压水银蒸汽！", Gesture::Halt},
        {SP_NARR, u8"刺耳的警报红灯瞬间将通道染成血色。两扇厚达半米的精钢闸门轰然砸落，天花板上弹出密密麻麻的暗红色激光网格。", Gesture::Alarm},
        {H_LHX, u8"操！阴沟里翻船了！", Gesture::Alarm},
        {H_HZX, u8"别慌。宗希，斜上方三十米，激光网死角里的红色液压阀——那是总控开关？", Gesture::Talk, Shot::Close, H_FZX, H_LPY},
        {H_FZX, u8"是！纯机械死人开关，我黑不进去！必须在三秒内切断连杆，激光网太密，盛杰冲不过去！"},
        {H_LPY, u8"……交给我。", Gesture::Talk, Shot::Close, H_LPY},
        {H_CSJ, u8"鹏宇哥？篮球还能比我的刹那快？"},
        {H_LJZ, u8"看他的。"}
    });

    D(DLG_AFTER_TRAP, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX}, {
        {H_LHX, u8"断了！特种精钢连杆像豆腐一样！鹏宇，你那球上到底附了什么东西？"},
        {H_LPY, u8"言灵·审判，低阶。无视常规防御的切割法则，我只是把它压缩在篮球表面。"},
        {H_HZX, u8"警报停下了，水银蒸汽切断，闸门正在升起。别放松，后面才是真正的巢穴。"},
        {H_CSJ, u8"走吧，胖爷的烤腰子还等着我们回去吃呢。"},
        {SP_NARR, u8"闸门之后，一座辽阔的地下中转大厅缓缓展开。阴影里，超过四十头低阶死侍如潮水般疯狂涌来。"}
    });

    D(DLG_HALL_HORDE, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX}, {
        {SP_NARR, u8"大厅尽头的高台上，两挺自动索敌的重型炼金机枪正缓缓调转枪口。"},
        {H_CSJ, u8"两挺机枪归我拆了！", Gesture::Talk, Shot::Close, H_CSJ},
        {H_QYD, u8"死侍群交给我们。镰鼬的领域让我看得清每一头死侍的扑击轨迹。"},
        {H_LHX, u8"喂喂喂，给胖爷留口汤啊！"},
        {H_LJZ, u8"保持阵型。一个都别掉队。"}
    });

    D(DLG_BRONZE_DOOR, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX}, {
        {SP_NARR, u8"烟尘散去，大厅深处，一扇刻满繁复龙文浮雕的暗红色青铜大门静静矗立。"},
        {H_HZX, u8"高约六米，内部纯炼金机械配重锁死。常规办法打不开。", Gesture::Talk, Shot::DoorLift},
        {H_LHX, u8"常规办法？那就不用常规办法。让让，看胖爷的。"},
        {SP_NARR, u8"刘浩翔催动青铜御座，双臂覆上一层冷硬的青铜光泽，双脚在水泥地上犁出裂纹。", Gesture::Talk, Shot::DoorLift},
        {H_WMQ, u8"翔哥，悠着点！别把腰闪了！"},
        {H_LHX, u8"放屁！你胖爷的腰，比这破门结实多了！", Gesture::Talk, Shot::DoorLift}
    });

    // ================= 高炉车间 =================
    D(DLG_GATE_OPEN, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX}, {
        {H_LHX, u8"呼……开了。这破门，比胖爷的年夜饭还沉。"},
        {SP_NARR, u8"门后是一座高达三十米的地下废弃高炉车间。熔炉平台前，近二十头披着黑曜石鳞片、手持炼金战斧与骨矛的重装死侍排成密不透风的阵线。"},
        {H_HZX, u8"重装死侍。鳞片能挡普通斩击，别和它们拼消耗。"},
        {H_LHX, u8"那就让胖爷来扛！你们找机会——"}
    });

    D(DLG_ZHANG_TAUNT, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX, SP_ZHANG}, {
        {SP_NARR, u8"最高处的铁桥上，左颊带着灼伤疤痕的张子牧扶着栏杆，居高临下地俯视着他们。", Gesture::Talk, Shot::Bridge},
        {SP_ZHANG, u8"哟，真是好久不见啊，工附庄园的漏网之鱼们。当年李昀泽拼着命发动「莱茵」把你们捞出来，今天又急着来送死？"},
        {SP_NARR, u8"曲以达没有看那些死侍，视线死死钉在张子牧身上。"},
        {H_QYD, u8"明谦，梓轩。清场。"},
        {H_WMQ, u8"交给我们。翔哥，顶住正面！"},
        {H_LHX, u8"来啊！让胖爷看看你们这些黑疙瘩有多硬！"}
    });

    D(DLG_WIND_PLAN, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX}, {
        {SP_NARR, u8"刘浩翔大笑一声迎面冲出，青铜御座开到极致，双臂交叉硬生生扛住三把重斧的劈砍，震得地面龟裂。"},
        {H_CSJ, u8"胖爷！撤！"},
        {SP_NARR, u8"才盛杰借着刹那瞬间将硬扛完伤害的刘浩翔拽回安全区。"},
        {H_HZX, u8"全员后撤，封住耳朵！"},
        {SP_NARR, u8"黄梓轩眼底黄金瞳亮如青金色风暴。一道直径超过十米的灰白色狂风巨柱平地而起，将重装死侍死死裹进风眼，同时把海量高压富氧空气抽入中心。"},
        {H_HZX, u8"明谦，风眼锁死了！点燃它！"},
        {H_WMQ, u8"等的就是这句话——！"},
        {SP_NARR, u8"王鸣谦脚下猛然蹬地，借着碳板跑鞋的恐怖回弹腾空跃起，双手紧握狄克推多，朝着风柱正中心悍然劈落。"}
    });

    D(DLG_ZHANG_COWARD, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX, SP_ZHANG}, {
        {SP_NARR, u8"数千度的高温与狂暴风刃交织成炼狱，二十头重装死侍连惨叫都没持续两秒，便彻底碳化撕碎，化作漫天焦黑灰烬。"},
        {SP_ZHANG, u8"别过来！工附庄园的事不是我一个人决定的！我只是替那位大人办事！只要你放过我，我把秘密全都告诉你……"},
        {SP_NARR, u8"一道修长冷冽的身影已悄无声息地掠过二十米钢铁阶梯，轻盈地落在他面前三步之外。"},
        {H_QYD, u8"李昀泽死的时候，连一句遗言都没来得及说完。", Gesture::Talk, Shot::Close, H_QYD, SP_ZHANG},
        {SP_NARR, u8"蜘蛛切出鞘，又在百分之一秒内顺畅归鞘。空气里只闪过一道细如发丝的雪亮寒芒。"},
        {H_CSJ, u8"干得漂亮，达哥！！今晚包场日料店，不醉不归！"},
        {H_LJZ, u8"……结束了。"}
    });

    D(DLG_BLACKOUT, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX}, {
        {SP_NARR, u8"就在众人彻底松弛下来、准备迎接久违胜利的这一秒——头顶所有的防爆应急灯毫无征兆地闪烁两下，彻底熄灭。"},
        {H_FZX, u8"快跑！！我的天演……把地下三层的能量背景当成了死物……因为它太大了！！张子牧根本不是目标……你们踩进了一头纯血龙王的巢穴里了！！", Gesture::Talk, Shot::Radio},
        {SP_NARR, u8"通讯彻底中断。一股沉重到仿佛整片天穹都在向下坍塌的恐怖威压，从黑暗深处苏醒。"},
        {SP_NARR, u8"一声带着太古洪荒戾气、宛如炼狱巨犬苏醒般的低哮缓缓响起。绝对的黑暗中，两轮足有卡车车灯大小、炽烈得令人无法直视的暗金色瞳孔，缓缓睁开了。", Gesture::Talk, Shot::Eyes}
    });

    // ================= 大狗与哮之王 =================
    D(DLG_REN_INTRO, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX, SP_REN}, {
        {SP_NARR, u8"沉重的金属锁链拖曳着地面，一尊庞大到几乎顶破三十米高穹顶的轮廓缓缓站起。巨犬形的龙兽，玄铁般的龙鳞，脊背上一排锯齿战戟般的骨刺。", Gesture::Talk, Shot::Eyes},
        {SP_REN, u8"一群连龙血都稀薄得像掺了水的杂种，也敢踩进我的王座之下，杀我的狗？"},
        {SP_NARR, u8"狂风灌进衣领，吹得李佳铮的风衣下摆疯狂翻卷。他沉默了两秒，转过头，看向身旁握紧双刀的修长身影。"},
        {H_LJZ, u8"以达，你说，人到底能为正义付出多少代价？", Gesture::Talk, Shot::Close, H_LJZ, H_QYD},
        {H_QYD, u8"全部。", Gesture::Talk, Shot::Close, H_LJZ, H_QYD},
        {H_CSJ, u8"疯子！等等我——刹那全开！！"},
        {H_LHX, u8"想让我们跪下？它配吗！"}
    });

    D(DLG_REN_P1_END, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_LHX, H_WMQ, H_HZX, SP_REN}, {
        {SP_REN, u8"王权之下，皆为蝼蚁。你们连站直都做不到，拿什么与我为敌？"},
        {H_HZX, u8"它的重力场……在压缩空气！明谦，还能点火吗？", Gesture::Talk, Shot::Close, H_HZX, H_WMQ},
        {H_WMQ, u8"能！只要风眼还在——", Gesture::Talk, Shot::Close, H_HZX, H_WMQ},
        {SP_NARR, u8"任禹翰微微张开巨口，一团仿佛能将世界焚烧殆尽的炽白光球骤然亮起。"},
        {SP_REN, u8"言灵·烛龙。"},
        {H_LJZ, u8"退到熔炉底座后面！"}
    });

    D(DLG_LIU_LAST, {H_WMQ, H_QYD, H_CSJ, H_LJZ, H_LPY, H_HZX, SP_REN, H_LHX}, {
        {SP_NARR, u8"声音这才追上那道红光。王鸣谦趴在碎石上，手往后颈一摸。领子被扯破了。"},
        {SP_NARR, u8"刚才，枪尖越过熔炉，指向排水沟里的他和黄梓轩。李佳铮才迈出一步，枪已经到了。", Gesture::Talk, Shot::Lance},
        {SP_NARR, u8"一左一右，两只手揪住他们的后领，猛地往外一掼。", Gesture::Talk, Shot::Close, H_WMQ, H_HZX},
        {H_LHX, u8"来啊，大狗东西！", Gesture::Talk, Shot::Lance},
        {SP_NARR, u8"那双脚钉在土里，没挪过一寸。现在，只剩两道深坑。再往后，刘浩翔被钉在混凝土墙上，青铜色正从指尖褪去。"},
        {H_WMQ, u8"翔哥！！不要——！！"},
        {H_LHX, u8"哭……哭个屁啊……明谦……你小子长得那么帅……哭起来真他妈丑……"},
        {H_LHX, u8"别费劲了……老子这辈子没白活……就是有点可惜……今晚那顿日料吃不上了……帮我……多吃两串烤腰子……"},
        {SP_NARR, u8"那只曾经替兄弟们扛下无数重击的大手，彻底无力地垂落下来。青铜已碎。"},
        {SP_REN, u8"多么感人的戏码啊。很快，你们所有人都会下去陪他。"},
        {SP_NARR, u8"绝望淹没了整个地下三层。就在这死寂之中，一直站在废墟后方的李佳铮，缓缓往前迈出了一步。他看着墙下的刘浩翔，沉默两秒，动作平稳地摘下了黑框眼镜。"},
        {H_LJZ, u8"以达，明谦，带大家退后。接下来的事，交给我。"}
    });

    D(DLG_TIME_INTRO, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_WMQ, H_HZX, SP_REN}, {
        {SP_NARR, u8"灰色的帆布包被拉开。御神刀·村正悍然出鞘，刀身布满密密麻麻、宛如蛛网般的细微裂纹。", Gesture::Talk, Shot::Blade},
        {SP_REN, u8"一把碎刀？你以为凭这种破烂，就能伤到我？"},
        {H_LJZ, u8"试试看。"},
        {SP_NARR, u8"滚烫的龙血轰然沸腾。坠落的碎石停在半空，王鸣谦眼角的泪水凝固如水晶，连任禹翰鼻腔里喷出的白气也僵硬地悬停在虚空里。"},
        {H_QYD, u8"这是……时间零？！"}
    });

    D(DLG_LJZ_RISES, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_WMQ, H_HZX, SP_REN}, {
        {SP_NARR, u8"碎片在离龙鳞不到一寸的地方停住了。一片，两片。刃口转向了排水沟。", Gesture::Talk, Shot::Shards},
        {H_LJZ, u8"我改过村正。矩阵只认龙血……", Gesture::Talk, Shot::Close, H_LJZ},
        {SP_REN, u8"那它的主人，当然应该是我！"},
        {H_QYD, u8"佳铮，快退！"},
        {SP_NARR, u8"数万片寒刃齐齐倒卷。李佳铮的风衣被绞成碎布，整个人砸进钢铁废墟。", Gesture::Talk, Shot::Shards},
        {H_QYD, u8"佳铮！！"},
        {SP_REN, u8"闹剧到此为止了。没有人会记得你们来过。"},
        {SP_NARR, u8"就在这彻底封死生路的绝境里，一只沾满鲜血却异常沉稳的手，轻轻按在了曲以达肩上。李佳铮推开兄弟，一步步从血泊中站了起来。", Gesture::Talk, Shot::Close, H_QYD, H_LJZ},
        {SP_NARR, u8"李佳铮抬起左手。俱乐部里拿来开玩笑的四块表，这会儿全都亮着。每一块，是他四分之一的命。", Gesture::Talk, Shot::Four},
        {SP_NARR, u8"他再抬眼时，瞳孔里的金色已经褪尽。任禹翰的前爪停了一瞬。", Gesture::Talk, Shot::Close, H_LJZ},
        {SP_REN, u8"你到底是什么东西？！", Gesture::Talk, Shot::Close, SP_REN},
        {H_LJZ, u8"以达，退后。", Gesture::Talk, Shot::Close, H_QYD, H_LJZ},
    });

    D(DLG_AFTER_ERASE, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_WMQ, H_HZX}, {
        {SP_NARR, u8"风从空荡荡的废墟里穿过去。曲以达拼命回想刚才那一刻。想不起来。眼前连一根龙骨都没有。", Gesture::Talk, Shot::After},
        {H_QYD, u8"佳铮！你怎么样——"},
        {H_LJZ, u8"没事……我还没打算去陪翔哥吃烤腰子呢。", Gesture::Talk, Shot::Close, H_QYD, H_LJZ},
        {SP_NARR, u8"王鸣谦和黄梓轩低头去背刘浩翔。就在这时，传来很轻的一声“咔嚓”。", Gesture::Talk, Shot::Support},
        {SP_NARR, u8"最外侧的表盘碎了。四分之一。李佳铮拉下袖口，没让他们看见。", Gesture::Talk, Shot::Broken},
        {H_WMQ, u8"翔哥，咱们回家。", Gesture::Talk, Shot::Support},
        {H_HZX, u8"天快亮了。"}
    });

    D(DLG_DAWN, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_WMQ, H_HZX}, {
        {SP_NARR, u8"门外，下了一整夜的暴雨已经彻底停了。第一缕柔和而坚定的淡金色晨曦穿透雨雾，洒在他们身上。"},
        {SP_NARR, u8"李佳铮从内袋里摸出黑框眼镜重新戴回鼻梁上，又变回了那个沉稳大气又不失开朗的阳光少年。"},
        {H_LJZ, u8"走吧。天亮了。"}
    });

    // ================= 终章 · 墓园 =================
    D(DLG_CEMETERY_1, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_WMQ, H_HZX, H_FZX}, {
        {SP_NARR, u8"红星炼钢厂那一夜过去半个月后，城市迎来了入秋以来最晴朗的一个周末。西山半山腰的墓园，松林间吹来干燥的清香。"},
        {SP_NARR, u8"黑曜石墓碑擦得一尘不染。碑前没有白菊，只有两罐冰红茶、一盒刚出炉还冒着热气的烤腰子，以及一瓶被才盛杰硬塞在旁边的年份清酒。", Gesture::Talk, Shot::Parcel},
        {H_WMQ, u8"翔哥，还是老城西那家大排档的，老板手艺没退步，给你多放了双倍孜然。就是没你在旁边吹牛逼，我跟梓轩昨晚去吃的时候，总觉得少点味儿。"},
        {H_HZX, u8"以后每年今天，我们都给你带过来。"},
        {H_FZX, u8"张子牧名下所有的暗网账户和残余势力，我已经全部抹干净了。工附庄园的账，彻底平了。"},
        {SP_NARR, u8"李鹏宇没有带那颗裂开的炼金篮球。他站得笔直，像一棵青松，极其庄重地朝着墓碑鞠了一躬。"},
        {SP_NARR, u8"曲以达从怀里摸出一枚用红绳系着的古老铜铃，轻轻挂在了墓碑旁的小松树枝桠上。"},
        {H_QYD, u8"昀泽，浩翔。好好睡吧。剩下的路，我们替你们走。"},
        {H_CSJ, u8"胖子，你欠我一顿日料，这辈子算你逃单了，下辈子记得双倍还我。"}
    });

    D(DLG_CEMETERY_2, {H_QYD, H_CSJ, H_LJZ, H_LPY, H_WMQ, H_HZX, H_FZX}, {
        {H_CSJ, u8"喂，佳铮。你那把破刀都碎成渣了，什么时候让宗希给你找个靠谱的炼金工坊，重新打一把？钱算本少爷的。"},
        {H_LJZ, u8"不用那么急。最近天下太平，暂时也用不着拔刀了。"},
        {H_CSJ, u8"也是……咦？你左手最外面那块 Apple Watch 怎么黑屏了，表盘还裂成那样？你不是平时宝贝得跟命一样吗？"},
        {SP_NARR, u8"李佳铮低头看了一眼腕间那块彻底碎裂、永远停在黎明前那一秒的蓝宝石表盘。另外三块表依然在安静地走着字。", Gesture::Talk, Shot::Broken},
        {H_LJZ, u8"留着做个纪念吧。提醒自己，有些东西，比时间贵重得多。"},
        {H_WMQ, u8"走吧各位！宗希说城里新开了家挺不错的烤肉店，咱们去替翔哥把那份也吃回来！"},
        {H_CSJ, u8"走着！"},
        {SP_NARR, u8"七个年轻人沿着洒满阳光的石阶缓缓走下山坡，影子被秋日的暖阳拉得很长，交错在一起，再也没有分开。"},
        {SP_NARR, u8"身后，西山的松林在微风中轻轻摇曳，那枚系在枝头的铜铃发出一声清脆的轻响。"},
        {SP_NARR, u8"工附庄园的晨曦，终于彻底照亮了漫长的余生。"}
    });

    auto DB = [](int scene, int dlg, const char* obj) { Beat b{}; b.kind = BEAT_DIALOGUE; b.scene = scene; b.dialogueId = dlg; b.fxId = -1; b.waveId = -1; b.bossId = -1; b.objective = obj; return b; };
    auto WB = [](int scene, int wave, const char* obj) { Beat b{}; b.kind = BEAT_WAVE; b.scene = scene; b.dialogueId = -1; b.fxId = -1; b.waveId = wave; b.bossId = -1; b.objective = obj; return b; };
    auto BB = [](int scene, int boss, const char* obj) { Beat b{}; b.kind = BEAT_BOSS; b.scene = scene; b.dialogueId = -1; b.fxId = -1; b.waveId = -1; b.bossId = boss; b.objective = obj; return b; };
    auto FB = [](int scene, int fx, const char* obj) { Beat b{}; b.kind = BEAT_FX; b.scene = scene; b.dialogueId = -1; b.fxId = fx; b.waveId = -1; b.bossId = -1; b.objective = obj; return b; };
    auto EB = [](int scene, const char* obj) { Beat b{}; b.kind = BEAT_END; b.scene = scene; b.dialogueId = -1; b.fxId = -1; b.waveId = -1; b.bossId = -1; b.objective = obj; return b; };

    STAGES.push_back({ 0, u8"PROLOGUE · 序章", u8"工附旧梦", u8"这世上总有一场雨，需要有人用余生去等它停下来。", true, {
        DB(SC_PROLOGUE, DLG_PROLOGUE_OPEN, u8"雨夜 · 工附庄园"),
        WB(SC_PROLOGUE, W_TUTORIAL, u8"击退涌来的死侍"),
        DB(SC_PROLOGUE, DLG_PROLOGUE_WAVE, u8"死侍潮"),
        WB(SC_PROLOGUE, W_PROLOGUE_2, u8"撑到言灵发动"),
        DB(SC_PROLOGUE, DLG_PROLOGUE_LAST, u8"最后的嘱托"),
        BB(SC_PROLOGUE, BOSS_WYVERN, u8"纯血亚龙"),
        FB(SC_PROLOGUE, FX_LEIYIN, u8"言灵 · 莱茵"),
        DB(SC_PROLOGUE, DLG_PROLOGUE_END, u8"余烬"),
        EB(SC_PROLOGUE, u8"序章 · 终")
    }});

    STAGES.push_back({ 1, u8"CHAPTER I · 第一章", u8"旧梦与来客", u8"那笔债，今天连本带利，一起收回来。", false, {
        DB(SC_CLUB, DLG_CLUB_1, u8"私人俱乐部 · 午后"),
        DB(SC_CLUB, DLG_CLUB_2, u8"出发之前"),
        DB(SC_GARAGE, DLG_GARAGE, u8"地下车库 · 战前动员"),
        DB(SC_FACTORY, DLG_FACTORY_ARRIVE, u8"暴雨 · 红星第七炼钢厂"),
        EB(SC_FACTORY, u8"第一章 · 终")
    }});

    STAGES.push_back({ 2, u8"CHAPTER II–III · 第二至三章", u8"迷雾重关", u8"真正的硬仗，在地下。", true, {
        WB(SC_FACTORY, W_MERC_OUTER, u8"厂区外围 · 雇佣兵与狙击手"),
        DB(SC_TUNNEL, DLG_TUNNEL_DESCEND, u8"地下二层 · 排风竖井"),
        FB(SC_TUNNEL, FX_LASER_TRAP, u8"炼金自毁机关"),
        DB(SC_TUNNEL, DLG_AFTER_TRAP, u8"审判 · 篮球"),
        DB(SC_HALL, DLG_HALL_HORDE, u8"地下中转大厅"),
        WB(SC_HALL, W_HALL_HORDE, u8"四十头死侍 · 潮水"),
        WB(SC_HALL, W_HALL_TURRETS, u8"重型炼金机枪"),
        DB(SC_GATE, DLG_BRONZE_DOOR, u8"四千斤的青铜门"),
        EB(SC_GATE, u8"第二至三章 · 终")
    }});

    STAGES.push_back({ 3, u8"CHAPTER IV · 第四章", u8"风火炼狱与孤刀断怨", u8"明谦，风眼锁死了！点燃它！", true, {
        FB(SC_GATE, FX_BRONZE_GATE, u8"青铜御座 · 四千斤"),
        DB(SC_FURNACE, DLG_GATE_OPEN, u8"门后的高炉车间"),
        DB(SC_FURNACE, DLG_ZHANG_TAUNT, u8"铁桥上的故人"),
        WB(SC_FURNACE, W_HEAVY_1, u8"重装死侍 · 第一阵"),
        WB(SC_FURNACE, W_HEAVY_2, u8"重装死侍 · 第二阵"),
        DB(SC_FURNACE, DLG_WIND_PLAN, u8"风眼与君焰"),
        FB(SC_FURNACE, FX_WIND_FIRE, u8"风王之瞳 × 君焰"),
        DB(SC_FURNACE, DLG_ZHANG_COWARD, u8"求生"),
        FB(SC_FURNACE, FX_ZHANG_SLASH, u8"蜘蛛切 · 归鞘"),
        EB(SC_FURNACE, u8"第四章 · 终")
    }});

    STAGES.push_back({ 4, u8"CHAPTER V–VI · 第五至六章", u8"大狗与哮之王", u8"人到底能为正义付出多少代价？——全部。", true, {
        DB(SC_ABYSS, DLG_BLACKOUT, u8"熄灭的灯"),
        DB(SC_ABYSS, DLG_REN_INTRO, u8"太古洪荒的威压"),
        BB(SC_ABYSS, BOSS_REN_1, u8"任禹翰 · 王权"),
        DB(SC_ABYSS, DLG_REN_P1_END, u8"蝼蚁"),
        BB(SC_ABYSS, BOSS_REN_2, u8"任禹翰 · 烛龙"),
        FB(SC_ABYSS, FX_GUNGNIR, u8"昆古尼尔"),
        DB(SC_ABYSS, DLG_LIU_LAST, u8"青铜已碎 · 烤腰子"),
        EB(SC_ABYSS, u8"第五至六章 · 终")
    }});

    STAGES.push_back({ 5, u8"CHAPTER VII–VIII · 第七至八章", u8"千刃反噬与空白", u8"Something for nothing.", true, {
        BB(SC_ABYSS, BOSS_REN_3, u8"任禹翰 · 完全版审判"),
        DB(SC_ABYSS, DLG_TIME_INTRO, u8"碎裂的村正"),
        FB(SC_ABYSS, FX_TIME_ZERO, u8"时间零 · 千刃反噬"),
        DB(SC_ABYSS, DLG_LJZ_RISES, u8"从血泊中站起"),
        BB(SC_ABYSS, BOSS_REN_4, u8"任禹翰 · 王座崩塌"),
        FB(SC_ABYSS, FX_ERASE, u8"Something for Nothing"),
        DB(SC_ABYSS, DLG_AFTER_ERASE, u8"四分之一"),
        FB(SC_DAWN, FX_DAWN, u8"天亮了"),
        DB(SC_DAWN, DLG_DAWN, u8"晨曦"),
        EB(SC_DAWN, u8"第七至八章 · 终")
    }});

    STAGES.push_back({ 6, u8"EPILOGUE · 终章", u8"晨曦与烤腰子", u8"工附庄园的晨曦，终于彻底照亮了漫长的余生。", false, {
        DB(SC_CEMETERY, DLG_CEMETERY_1, u8"西山墓园 · 秋日"),
        DB(SC_CEMETERY, DLG_CEMETERY_2, u8"铜铃轻响"),
        EB(SC_CEMETERY, u8"终章 · 终")
    }});

    // 第二部《光与尘之歌》与第三部《悼亡的野心家》
    // 《神犬之渊》发生在西山墓园之后。对白沿用人物窗口，战斗内的情节交给动作表现。
    auto talk = [&](int scene, const char* place, std::initializer_list<int> cast, std::initializer_list<DLine> lines) {
        int id = (int)DIALOGUES.size();
        D(id, cast, lines);
        return DB(scene, id, place);
    };
    STAGES.push_back({ INTERLUDE, u8"神犬之渊 · 第一章", u8"褪色的合照与雨夜高架", u8"那块写着红星路三公里的牌子，我们已经过了三次。", false, {
        talk(SC_CLUB, u8"半年后 · 俱乐部", {H_HZX,H_WMQ,H_QYD,H_CSJ,H_LJZ,H_FZX}, {
        {SP_NARR, u8"油又洇透了一层牛皮纸。两瓶冰红茶，一包没拆封的烟。每个月去西山，桌上都得凑齐这几样。", Gesture::Talk, Shot::Parcel},
        {H_HZX, u8"明谦，再晚墓园该关门了。"},
        {H_WMQ, u8"等一下。你看，去年咱们在教学楼底下拍的。翔哥一手搂我，一手搂你。梓轩，你放大点。"},
        {SP_NARR, u8"梧桐叶金灿灿的。两只胳膊还搭在他们肩上。中间那张脸，却和灰白的教学楼融在了一起。"},
        {H_CSJ, u8"手机给我。……宗希，有人动过文件？"},
        {SP_NARR, u8"一张拍立得从车票和便签里摘下来。七个人围着看。相纸上，那头扎眼的少白头也一点点褪净了。"},
        {H_FZX, u8"纸上的东西谁能改？……等一下。群里，往上翻！"},
        {SP_NARR, u8"王鸣谦一连按了几次上翻。他发出去的每句话都还在。跟他抬杠的那个人，一句都没剩下。", Gesture::Talk, Shot::Close, H_WMQ, H_HZX},
        {H_LJZ, u8"他还活着。或者说，他的死亡没有结算完成。", Gesture::Talk, Shot::Broken},
        {H_FZX, u8"昨天凌晨两点。北环老高架上多了个坍缩点。在被它吞掉的东西里，我只找到一个共同的名字。", Gesture::Talk, Shot::Radio},
        {H_QYD, u8"北环……去红星的必经之路。"},
        {H_FZX, u8"还有一道龙血波动。很弱。可我绝不会认错。"},
        {H_LJZ, u8"任禹翰。那一夜我抹掉了他的躯壳。他的残魂抓住浩翔的死，撕开了一座尼伯龙根。"},
        {SP_NARR, u8"李佳铮把那只油纸袋收进了风衣。王鸣谦伸手去接，他已经走到了门口。", Gesture::Talk, Shot::Close, H_LJZ, H_WMQ},
        {H_LJZ, u8"走。趁我们还记得，去接他。"}

        }),
        talk(SC_HIGHWAY, u8"北环老高架 · 红星路", {H_QYD,H_FZX,H_CSJ,SP_HUO}, {
            {H_FZX, u8"导航上两辆车都没动。达哥，红星路三公里……又是这块牌子。"},
            {H_CSJ, u8"雨怎么往天上飘？前面有人！"},
            {SP_HUO, u8"我是霍燃，这座深渊的守门人。死掉的人就该安安静静地被世界忘掉。"},
            {H_CSJ, u8"少废话，把刘浩翔交出来！"},
            {H_QYD, u8"他的呼吸……等等，那把尺子在响！"},
            {SP_HUO, u8"镰鼬？听得越清楚，越疼。"},
            {H_FZX, u8"桥断了！梓轩，接人！"}
        }), EB(SC_HIGHWAY, u8"坠落")
    }});
    STAGES.push_back({ INTERLUDE + 1, u8"神犬之渊 · 第二章", u8"倒悬废墟与鸣啸猎场", u8"风托住了七个人，脚下却是工附庄园的屋顶。", true, {
        talk(SC_INVERTED, u8"倒悬古城", {H_HZX,H_QYD,H_CSJ,H_LPY,SP_HUO}, {
            {H_HZX, u8"都落地了？……那是庄园的罗马柱。高炉怎么倒挂在天上？"},
            {H_QYD, u8"霍燃的鸣啸顺着我的声呐灌进来，我听不见了。", Gesture::Talk, Shot::Close, H_QYD},
            {SP_HUO, u8"那就听听猎犬的脚步吧。", Gesture::Talk, Shot::Close, SP_HUO},
            {H_CSJ, u8"达哥低头！柱子上那个交给我！", Gesture::Duck},
            {H_LPY, u8"宗希，专心找路。你背后有我。"}
        }),
        WB(SC_INVERTED, W_HOUNDS, u8"倒悬猎场"),
        talk(SC_INVERTED, u8"排水沟", {H_FZX,H_CSJ,H_WMQ,H_LJZ}, {
            {H_CSJ, u8"那小子借着雨雾溜了。手都给我震麻了。"},
        {H_FZX, u8"别追。排水沟旁边那个人，十分钟里做了两遍一模一样的动作。", Gesture::Talk, Shot::Loop},
            {H_WMQ, u8"少白头，黑框眼镜……翔哥？", Gesture::Talk, Shot::Close, H_WMQ},
        {H_LJZ, u8"他还在替你们挡那一枪。每十分钟，重新死一次。", Gesture::Talk, Shot::Loop},
        }), EB(SC_INVERTED, u8"十分钟")
    }});
    STAGES.push_back({ INTERLUDE + 2, u8"神犬之渊 · 第三章", u8"因果的囚徒", u8"这次，换我们挡在你前面。", false, {
        talk(SC_INVERTED, u8"循环尽头", {H_HZX,H_WMQ,H_LJZ,H_LHX}, {
        {H_HZX, u8"佳铮，截住枪影！明谦，跟我把他扑倒！", Gesture::Talk, Shot::Loop},
        {H_LHX, u8"咳……轻点儿！你俩怎么也下来了？下来陪胖爷啊？", Gesture::Talk, Shot::Rescue},
        {H_WMQ, u8"陪你个头！赢了，傻子。咱们半年前就赢了。", Gesture::Talk, Shot::Close, H_WMQ, H_LHX},
            {H_LHX, u8"啊？赢了？那这儿是哪儿？"}
        }),
        talk(SC_INVERTED, u8"最后的锚", {H_FZX,H_LHX,H_LJZ,H_QYD}, {
        {H_LJZ, u8"你每往外走一步，那柄枪就跟着动一下。门那头还是半年前的排水沟。枪尾连着你，跨过去，它就会再穿过你的心脏。", Gesture::Talk, Shot::Loop},
        {H_LHX, u8"那我就不出去了呗。你们走。", Gesture::Talk, Shot::Close, H_LHX},
        {H_WMQ, u8"你知不知道，咱们刚说过的这些话，过十分钟你就全忘了？再过十分钟呢？", Gesture::Talk, Shot::Close, H_WMQ, H_LHX},
        {H_LHX, u8"我本来就该死那天。白捡了半年，还能见你们一回。够本了。", Gesture::Talk, Shot::Close, H_WMQ, H_LHX},
        {SP_NARR, u8"李佳铮往他怀里塞了样东西。刘浩翔隔着纸袋嗅了一下。腰子早凉透了。他没再催他们走。", Gesture::Talk, Shot::Parcel},
        {H_LJZ, u8"你看这块表。你都肯替他俩挨一枪了，我们七个就只能在外面给你上坟？", Gesture::Talk, Shot::Broken},
        {H_LJZ, u8"残王在另一头攥着那柄枪。我们进去，先把那条线斩断，叫那一枪从来没打中过你。", Gesture::Talk, Shot::Close, H_LJZ, H_LHX},

            {H_QYD, u8"胖子，能站起来吗？"},
            {H_LHX, u8"……好嘞！胖爷这条命今天就交给各位哥哥了！"}
        }), EB(SC_INVERTED, u8"八个人")
    }});
    STAGES.push_back({ INTERLUDE + 3, u8"神犬之渊 · 第四章", u8"铁尺断音", u8"既然声音只有一倍音速，那就跑在声音前面。", true, {
        talk(SC_RESONANCE, u8"玄铁断桥", {H_QYD,H_LJZ,H_LHX,H_CSJ,SP_HUO}, {
            {SP_HUO, u8"你们还真把他带来了。听见了吗？整座桥都是我的共鸣腔。"},
            {H_LHX, u8"钢板在抖！宗希，鹏宇，站我身后！"},
            {H_LJZ, u8"以达，别开镰鼬。"},
            {H_QYD, u8"正合我意。闭上耳朵，我还有两把刀。"},
            {H_CSJ, u8"一倍音速而已。鹏宇，等我逼他拔尺！"}
        }),
        BB(SC_RESONANCE, BOSS_HUO, u8"霍燃 · 鸣啸"),
        talk(SC_RESONANCE, u8"断音", {SP_HUO,H_LPY,H_LJZ,H_QYD,H_CSJ,H_HZX}, {
            {SP_NARR, u8"才盛杰的爪刀已经贴到咽喉，音爆才追上来。霍燃右手离开桥面，抽尺封住刀尖。脚下，整座桥忽然哑了。", Gesture::Talk, Shot::Close, H_CSJ, SP_HUO},
            {H_HZX, u8"就是现在！鹏宇！"},
            {SP_NARR, u8"球撞上斜拉钢索，折回来的时候，正落在霍燃视线的死角。铁格尺上最深的那道凹槽，歪了半分。", Gesture::Talk, Shot::Ricochet},
            {SP_HUO, u8"那颗球……怎么会从钢索后面……"},
        {H_LJZ, u8"一道裂口就够了。", Gesture::Talk, Shot::Close, H_LJZ},
            {SP_NARR, u8"雨停在半空。李佳铮摘下眼镜，高碳合金刀顺着裂纹切了进去。", Gesture::Talk, Shot::Ruler},
            {SP_NARR, u8"咔嚓。两截铁尺还没落地，曲以达已经从他身后穿了过去。", Gesture::Talk, Shot::Close, H_QYD, SP_HUO},
            {SP_HUO, u8"你们以为……杀了我就能救回那个胖子吗？听啊……吾主，已经醒了……"}
        }), EB(SC_RESONANCE, u8"寂静")
    }});
    STAGES.push_back({ INTERLUDE + 4, u8"神犬之渊 · 第五章", u8"残王之哮与逆转的指针", u8"枪尾三寸，那里有一颗不会倒转的红点。", true, {
        talk(SC_THRONE, u8"碎钟王座", {H_LHX,H_LJZ,H_FZX,H_LPY,SP_REN}, {
            {SP_REN, u8"只要昆古尼尔再一次钉穿你的心脏，你们八个，都会成为我重塑王躯的血肉！"},
            {H_LHX, u8"大狗东西，你再扔一次试试？这回胖爷身后有人。"},
        {H_LJZ, u8"他要倒着走，就让他倒着走。时间零，这一次往外推。"},
        {SP_NARR, u8"两股相反的时间在枪尖咬死。刘浩翔眼前，那一点暗红还在打转，却再也近不了半寸。", Gesture::Talk, Shot::Lance},
        {H_LJZ, u8"三秒！宗希！", Gesture::Talk, Shot::Close, H_LJZ},
        {H_FZX, u8"枪尾往里三寸！看到那个红点没有？另一头连着它的心脏！", Gesture::Talk, Shot::Radio},
        {H_LPY, u8"给我留一条传球的路。", Gesture::Talk, Shot::Close, H_LPY}

        }),
        BB(SC_THRONE, BOSS_REMNANT, u8"任禹翰 · 残魂"),
        talk(SC_THRONE, u8"琉璃碎响", {H_LPY,H_QYD,H_LHX}, {
        {SP_NARR, u8"风眼里炸开君焰。任禹翰伸爪去够那柄枪，才盛杰从左侧割开鳞片。右侧，双刀交叉，斩落巨爪。"},
        {H_LJZ, u8"半秒！"},
        {SP_NARR, u8"李鹏宇左脚往前踏了一小步。和放学后，站在三分线外一模一样。", Gesture::Talk, Shot::Close, H_LPY, H_LHX},
        {H_LPY, u8"审判。"},
        {SP_NARR, u8"球擦过刘浩翔青铜色的肩。薄得透光的刃切进那一点暗红。没有爆炸，只有一声很轻的、琉璃碎掉的声音。"},
            {H_QYD, u8"浩翔，抓紧我的手！"},
            {H_LHX, u8"抓着呢！谁也别松！"}
        }), EB(SC_THRONE, u8"天光")
    }});
    STAGES.push_back({ INTERLUDE + 5, u8"神犬之渊 · 第六章", u8"归来的少白头", u8"车里坐着整整八个人，一个都没少。", false, {
        talk(SC_MORNING, u8"北环高架 · 应急车道", {H_CSJ,H_LHX,H_WMQ,H_FZX}, {
            {H_CSJ, u8"刘浩翔！你丫把屁股往旁边挪挪，坐到我腿上了！"},
            {H_LHX, u8"这车得换个加长版。哎，我眼花了？怎么天都亮了？"},
        {H_WMQ, u8"看。你这胳膊怎么这么沉？照相那天，差点把我和梓轩勒死。", Gesture::Photo},
        {SP_NARR, u8"金黄的梧桐树下，少白头、黑框眼镜。刘浩翔把屏幕挪近，咧开嘴。照片里的人跟着他一起笑。"},
        {H_FZX, u8"群里的消息全回来了。还有……西山墓园的记录没了。"},
        {H_FZX, u8"我翻到了红星那晚的记录。刘浩翔，重伤。抢救成功。"}

        }),
        talk(SC_MORNING, u8"晨光", {H_CSJ,H_HZX,H_LPY,H_LHX,H_WMQ,H_QYD,H_LJZ,H_FZX}, {
            {H_QYD, u8"佳铮，你手上那四块表……"},
        {SP_NARR, u8"三个秒数一起跳了一格。最外面那一块仍是黑的。那晚付出去的四分之一生命，没有随刘浩翔一起回来。", Gesture::Talk, Shot::Broken},
        {SP_NARR, u8"李佳铮把袖口往下一拉。路那头，有人正冲他使劲挥手。", Gesture::Talk, Shot::Close, H_LJZ, H_LHX},
            {H_LHX, u8"喂！佳铮！城西早点铺的豆腐脑和油条刚出锅，胖爷饿得前胸贴后背了！"},
            {H_LJZ, u8"来了。"}
        }), EB(SC_MORNING, u8"一个都没少")
    }});

    init_sequel_data();
    for (int i = PART_TWO; i < (int)STAGES.size(); ++i) STAGES[i].id = i;
}
