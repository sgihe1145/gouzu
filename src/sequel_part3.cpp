// 第三部《悼亡的野心家》——原著章节改编（黑松庄园 → 镜瞳 → 雪线 → 因陀罗 → 白光）
#include "core.h"

static int P3D(std::initializer_list<int> cast, std::initializer_list<DLine> lines) {
    DialogueDef d; d.cast = cast; d.lines = lines;
    DIALOGUES.push_back(std::move(d));
    return (int)DIALOGUES.size() - 1;
}

void init_sequel_part3() {
    int dP3Recap = P3D({H_LJZ,H_QYD,H_LPY,H_HZX,H_FZX,SP_MIAO}, {
        {H_HZX, u8"东坡的枪声还没停。备用电源已经接上，咱们只剩几分钟。"},
        {SP_MIAO, u8"我去看长廊。门一开，你们拿了东西就走。"},
        {SP_NARR, u8"黄梓轩撬开档案室，樊宗希把深蓝色亚麻布封面的绝密卷宗塞进防水背包，死死反背在胸前。远处地面上，东坡黑松林燃起一片橙红火光——佯攻还没结束。"},
        {H_QYD, u8"盛杰他们三个把外围主力引去了东坡。我们只有几分钟。"},
        {H_LPY, u8"前面的人交给我。走。"},
        {SP_NARR, u8"水磨石长廊尽头，昏黄铁笼壁灯下，一道穿着水洗灰连帽衫、旧牛仔裤与灰色运动鞋的普通身影，踩着不紧不慢的橡胶鞋底声走出阴影。"},
        {H_FZX, u8"……不、不可能。那个人……"},
        {SP_MIAO, u8"别动。站我身后。"},
        {SP_NARR, u8"来人停在金属执勤桌前，圆脸平平无奇，左颊却有一道淡得几乎看不见的陈年灼伤浅疤。他扫了一眼地上的守卫尸体，语气随和得像在和老同事打招呼。"},
        {SP_ZHANG, u8"我就说今天水电站的故障报告看着太干净了。黄梓轩，还是李佳铮想出来的法子？"},
        {H_QYD, u8"张子牧。"},
        {SP_NARR, u8"蜘蛛切与童子切一齐出鞘。曲以达看的却是那道灼伤下面，完整无缺的颈侧。", Gesture::Talk, Shot::Close, H_QYD, SP_ZHANG},
        {SP_NARR, u8"红星，铁桥。那个人跪在那里，反复说着同一句求饶的话。刀光一过，身后还有人在喊今晚要去吃日料。", Gesture::Talk, Shot::Bridge},
        {SP_ZHANG, u8"好久不见。达哥还是这副脾气，连句寒暄都省了。看你们盯着我脖子发愣，是在纳闷当年那一刀怎么没把脑袋砍下来？"},
        {H_FZX, u8"顶着一模一样的脸，连旧伤疤都复刻得分毫不差，还肯替你挨曲以达一刀不带眨眼——三合会的手艺挺绝啊。"},
        {SP_ZHANG, u8"算不上多高明，不过是用高浓度龙血混着炼金骨泥捏出来的傀儡人。没有生命，没有灵魂，脑子里只塞了一段龙文指令和几分钟的逃跑反射。当年你们在暗网查到的资金流、炼钢厂坐标、铁桥上那个跪地求饶的蠢货，全是我亲手摆在那儿的饵。"},
        {SP_NARR, u8"每一个字都平平淡淡，却把几个人记忆里最引以为傲的一场复仇剖得血肉模糊。"},
        {H_LJZ, u8"你从一开始就是三合会的人。"},
        {SP_ZHANG, u8"准确地说，从我被安排进工附庄园那天起，我就是林董事长手底下的人。工附庄园那场雨夜，关闭炼金警报矩阵是计划的第一步；借你们的手在红星炼钢厂找到那具傀儡，踏进地下三层吵醒第五位龙王任禹翰，是第二步。"},
        {SP_ZHANG, u8"至于卢布尔雅那的双子塔——董事长本来没打算这么快见你们，只是你们查得太紧，连喀斯特黑市和勃朗峰的边都摸到了，索性借光之塔和尘之塔，把你们一块儿收进笼子里。"},
        {H_QYD, u8"从头到尾，我们全在你们的剧本里打转？"},
        {SP_ZHANG, u8"别这么说。档案室里的东西，林董事长今晚要用。看在当年一起在工附庄园吃过几顿饭的份上，把背包放下来，把樊宗希留在原地，我可以给你们留个痛快。"},
        {SP_NARR, u8"曲以达动了。十二米距离一掠而过，蜘蛛切直撩下盘，童子切反手封死退路；苗恒溪从柱影死角斜刺而出，饕餮的S形内弧直取张子牧右肋。"},
        {SP_NARR, u8"张子牧眼底掠过一缕琉璃镜面般的淡金。暗灰炼金短剑轻描淡写一翻，精准卡在双刀共振节点上；借力旋身，用后背贴着饕餮刀脊滑过，反手一扣一震，将苗恒溪震退撞上混凝土柱。"},
        {H_LJZ, u8"别留手，他一直在摸我们的发力习惯！这是条窄廊，别被他困死在这里！"},
        {SP_ZHANG, u8"不错，比工附庄园那会儿长进了不少。可惜，外面的百年酒窖，我的二十名核心卫队已经把出口全封死了。这条三米宽的走廊后面，除了两间死屋子，只有一扇焊死着双层电磁插销的检修防爆门。你们背着那个走都走不稳的技术员，往哪儿逃？"},
        {H_HZX, u8"后面那扇检修门通向喀斯特溶洞战备库！空间大，有石柱和卡车做掩体，东侧有装货斜坡直通黑松林停机坪！"},
        {SP_ZHANG, u8"那扇门从里面撬，至少要一分钟。"},
        {H_LPY, u8"给我三秒。佳铮、达哥，别让他贴过来。"},
        {SP_NARR, u8"李鹏宇托起哑光黑篮球，离垢净土压缩成半尺高压气弹，对准防爆门锁舌枢纽。曲以达与李佳铮一左一右封死三米廊道。张子牧脚下微错，暗灰短剑直取李鹏宇后心。"}
    });

    int dP3ZhangAppears = P3D({H_LJZ,H_QYD,H_LPY,H_HZX,H_FZX,SP_MIAO,SP_ZHANG}, {
        {SP_NARR, u8"李鹏宇把几乎全部剩余领域压进半尺缝隙。砰——轰隆！一声沉闷气爆，检修防爆门连同两根拇指粗精钢插销被硬生生轰出框外，砸进后方宽阔漆黑的溶洞石地。"},
        {H_LJZ, u8"退进溶洞！快！"},
        {SP_NARR, u8"曲以达、李佳铮虚晃一刀逼退张子牧，掩护着李鹏宇、黄梓轩、重伤的苗恒溪和背着档案的樊宗希冲过豁口。"},
        {SP_NARR, u8"高逾十米的天然喀斯特穹顶，惨白高棚矿灯，几十根钟乳石柱与支撑钢架；三辆哑光灰重型防弹冷链卡车怠速低吼，车厢后堆着一只只冒白霜的液氮储罐与粗重高压电缆。"},
        {SP_NARR, u8"洞外东坡方向燃着大火。隔着滚烫硝烟与碎石，三道浑身浴血的身影从东侧装货斜坡被炸开的卷帘门冲进来——刘浩翔浑身青铜光泽未褪，王鸣谦独臂拖着滚烫的狄克推多，才盛杰如一道冷电冲在最前。"},
        {H_CSJ, u8"操，还好没来晚！"},
        {H_WMQ, u8"佳铮！达哥！……等等——"},
        {SP_NARR, u8"刘浩翔脸上的得意瞬间冻死在嘴角，眼睛瞪得像铜铃。"},
        {H_LHX, u8"张……张子牧？！操他大爷的，见鬼了？！"},
        {SP_NARR, u8"张子牧站在溶洞中央，右手垂着那柄朴素得像废铁条的暗灰直刃短剑，轻轻叹了口气，像一个准备加班整理混乱货架的便利店值班员。"},
        {SP_ZHANG, u8"人倒是到齐了。省得我再分头去找。"},
        {SP_NARR, u8"惨白矿灯下，那双平凡黑眸深处，两轮剔透、冰冷、仿佛能将世间万物拆解成冷硬线条的淡金色镜面微光，彻底睁开。"}
    });

    int dP3CaveEntry = P3D({H_LJZ,H_QYD,H_LPY,H_HZX,H_FZX,SP_MIAO,SP_ZHANG}, {
        {SP_NARR, u8"张子牧轻抬左手。二十名三合会核心红巾卫队无声散开，借液压叉车、钢制货箱与石柱构成半月交叉射界，枪口却全部瞄向主角团身侧的银白色液氮储罐。"},
        {SP_ZHANG, u8"封住东侧斜坡和两翼死角，别让他们靠近装货口，别打穿液氮罐。其余的，我自己来。"},
        {SP_NARR, u8"枪声短促点射，封死通往斜坡的水泥空地。液氮罐一旦破裂气化，零下一百九十度的寒雾与窒息氮气第一个吞没的就是被困在中央的人。"},
        {H_LJZ, u8"不能被按死在这儿！梓轩、苗恒溪，护着樊宗希退到第二辆冷链车底盘后面！剩下的人，撕开正面！"},
        {SP_NARR, u8"曲以达双刀直扑张子牧；李鹏宇篮球三次折射绕后；才盛杰贴着卡车底盘阴影切入刹那极速。三个方向同时合击，卡塞尔老牌专员撞上都要交代半条命。"},
        {SP_NARR, u8"张子牧头也不回，按旋转方向一卸一拍，十余斤炼金篮球像被按停的陀螺一样脱力滚开；暗灰短剑提前半秒横在才盛杰必经的弦线上，逼得少年强行拧腰，只在手臂留下一道血口。"},
        {H_LJZ, u8"退后！不要单独近身跟他换招！他的眼睛能提前读出我们的发力路线和弹道几何！"},
        {SP_NARR, u8"张子牧镜瞳一缩，视线锁住第二辆冷链车后的樊宗希：“原来文件藏在后面。左翼五人，压制车尾，把那个背包的技术员逼出来。”"},
        {H_LHX, u8"妈的，偷老王的火还敢拿回来烤老子？！"},
        {SP_NARR, u8"黄梓轩风王之瞳压缩出八米风廊，王鸣谦君焰化作赤金火龙直扑张子牧。可张子牧镜瞳亮到极致，吐出一串同源龙文——逆风反卷，风王之瞳被从正中撕开，随后左手燃起镜像君焰，反扑向王鸣谦与黄梓轩。"},
        {SP_NARR, u8"刘浩翔横身挡在两人面前，青铜御座硬吃下镜像火浪，胸前衣料焦黑，吐出一大口滚烫鲜血，左肋骨裂彻底错位。"},
        {SP_ZHANG, u8"原来如此。氧气配比收束得不错，就是单手挥剑，火核偏左了三度。装神弄鬼的把戏，能骗我一次，骗不了第二次。"}
    });

    int dP3MirrorCave = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO,SP_ZHANG}, {
        {SP_NARR, u8"溶洞战备库。二十名红巾卫队卡死东侧斜坡；三辆冷链卡车与液氮罐隔开战场。张子牧站在支撑钢架下，暗灰短剑平举。"},
        {SP_ZHANG, u8"空间确实比走廊大了些。可惜，这间溶洞的东侧装货铁闸门已经落了双层死锁。你们还能往哪儿逃？"},
        {SP_NARR, u8"张子牧彻底睁开镜瞳。整座溶洞在他视网膜里剥离色彩，坍缩成精确到毫米与毫秒的透明几何线：曲以达右肋旧伤造成的半寸滞重，才盛杰左肩绷带下渗血的起跑倾角，李鹏宇篮球的配重中心与钟乳石柱的折射夹角。"},
        {SP_NARR, u8"曲以达双刀正面锁退路，李鹏宇三次折射球偷袭后脑，才盛杰刹那幽影绝杀左肋——三路合击被镜瞳逐一拆开。张子牧以最小幅度侧身、最省力微调格挡，把每一道必杀滑开半寸。"},
        {H_LPY, u8"他的镜瞳能提前读出弹道几何。近战拆不过，就用范围压死他！"},
        {H_WMQ, u8"老黄！开风道，正东方向，收窄十米，避开西边液氮罐！"},
        {SP_NARR, u8"王鸣谦与黄梓轩的风火合击再次被张子牧以镜瞳解析、反转、复制。赤金火浪在溶洞中炸开，热浪与碎冰横扫前排。"},
        {SP_NARR, u8"缩在第二辆冷链车后的樊宗希趁乱扯开防水背包，掰碎《逆潮协议》封皮上的火漆，借着头顶漏下的矿灯光疯狂扫读。"},
        {H_FZX, u8"疯子……林力真他妈是个彻头彻尾的疯子……"},
        {SP_NARR, u8"卷宗标题：《逆潮协议：第五君主提前苏醒与源茧次代种血清提取总案》。林力不是普通的世俗野心家，而是对太古龙类怀着病态虔诚的狂热信徒。他要在今夜午夜零点地脉共振峰值，把十年提炼的逆潮催化液灌入任禹翰巨茧，以数万伏高压共鸣阵列提前唤醒龙王，趁胚胎活性巅峰抽出一管源茧原液，直接注入自己颈侧大动脉，强行突破人类血统壁垒成为次代种。"},
        {H_FZX, u8"佳铮！别恋战了！文件看完了——林力已经带着门禁卡在勃朗峰地底实验室了！他要在今晚午夜十二点给自己注射源茧原液！咱们只剩不到三个小时！而且庄园北侧黑松林停机坪留了一架满油待命的 Airbus H145，编号S5-L02！抢飞机，直接飞勃朗峰！"},
        {SP_NARR, u8"张子牧脸上的松弛彻底消失：“不计代价！杀掉那个拿文件的技术员，把卷宗抢回来！”"},
        {SP_ZHANG, u8"原来那份文件里还写了直升机。留你们不得。"},
        {SP_NARR, u8"张子牧脚下旧灰色运动鞋猛然蹬地，整个人如切开浓烟的灰魅，直扑第二辆冷链车后的苗恒溪与樊宗希。曲以达赤红着眼横刀拦截，才盛杰再次提刀侧翼截停，却被镜瞳借风压一吹一挑，从夹缝中滑穿。"},
        {H_LJZ, u8"苗恒溪，别管防守，开冥照把前面这片矿灯光全搅碎！鹏宇，别砸人——轰塌我们头顶右上方那两排钢制货架和那根风化石拱！所有人，抓紧樊宗希——准备冲东侧斜坡！"},
        {SP_NARR, u8"张子牧的镜瞳第一次骤然微缩。李佳铮迎着扑面而来的冰冷剑锋，轻轻吐出一声令整座沸腾溶洞骤然静止的宣判。"},
        {H_LJZ, u8"言灵·时间零。"}
    });

    int dP3CaveEnd = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO,SP_ZHANG}, {
        {SP_NARR, u8"时间零只撑开不到两秒。李鹏宇的压缩气炮轰塌头顶风化石拱，钢制货架与钟乳石柱倾泻而下，把张子牧与红巾卫队隔在烟尘之后。"},
        {SP_NARR, u8"“冲破斜坡！直升机在停机坪！”樊宗希把《逆潮协议》死死护在胸前嘶吼。"},
        {SP_NARR, u8"才盛杰一爪削断最近两名红巾的枪管，借着刹那从碎石与火焰里撕开一条血路。王鸣谦单手君焰轰开侧门，刘浩翔以青铜御座撞翻叉车。九个人冲上东侧装货斜坡，黑松林夜风与焦糊松脂味迎面扑来。"},
        {SP_ZHANG, u8"跑得掉吗。"},
        {SP_NARR, u8"张子牧从碎石烟尘中走出，灰色连帽衫沾满石灰，圆脸上却毫无怒意。他抬头望向西北方黑松林上方——那里传来第一声沉闷的旋翼破风声。"}
    });

    int dP3Helipad = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO}, {
        {SP_NARR, u8"黑松林停机坪。两枚照明弹飘落在松林上方，旧马厩与半山腰油库烧成一片橙红。三合会红巾卫队从石墙掩体后压上，子弹打在覆霜的松枝上簌簌落雪。"},
        {SP_NARR, u8"灰黑色双发 H145 停在水泥坪正中。苗恒溪第一个登上驾驶舱，左手稳稳握住总距杆；樊宗希跟着钻进副驾，战术小刀两下剪断 GPS 加密发信盒和黑匣子遥测天线。"},
        {H_FZX, u8"信标掐死了！旋翼刹车解除！快点火，那帮狗崽子的车灯已经照到屁股底下了！冷车应急热启，从点火到满载九人离地至少要四十五秒到一分钟！"},
        {H_LJZ, u8"鹏宇、鸣谦、梓轩、浩翔，守正面！达哥、盛杰，清两翼狙击手！苗恒溪、宗希，把飞机拉起来！"},
        {H_WMQ, u8"给老子起飞！狄克推多今天还没喝够血！"},
        {SP_NARR, u8"松林边缘亮起一片手电与枪口焰。张子牧带着剩余红巾从防火道尽头追来，枪声与旋翼逐渐升高的咆哮混成一片。"}
    });

    int dP3Takeoff = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO,SP_ZHANG}, {
        {SP_NARR, u8"旋翼转速终于跳进绿色极限区。苗恒溪右手猛然拉起总距杆，机身离地三米，狂暴下洗流把停机坪的积雪与火星卷成白色漩涡。"},
        {SP_NARR, u8"张子牧借着复刻的风压凌空跃起三米，暗灰短剑直取舱外起落架滑橇与液压油管。机舱里李鹏宇与王鸣谦来不及起身，苗恒溪正全力拉升避开前方松树梢。"},
        {SP_NARR, u8"才盛杰整个人挂在舱门外。左肩血被旋翼风吹成细雾，他右手反握贤者之石翡翠爪子刀，借着机身拉升的惯性自上而下劈出一道翠绿弯弧。"},
        {SP_NARR, u8"金铁爆鸣。张子牧虎口一震，被从四米半空硬生生劈落回地面。苗恒溪同时将总距杆拉到底、周期变距杆前压，H145 擦着覆雪松梢呼啸拔升。"},
        {H_LJZ, u8"拉上来！"},
        {SP_NARR, u8"李佳铮与曲以达一左一右扣住才盛杰的小臂与战术腰带，把人拖进客舱。才盛杰反手拉上舱门，枪声、火光与寒风被隔绝在金属舱壁之外。"},
        {SP_NARR, u8"地面上，张子牧稳稳落地，低头看了一眼短剑刃口上那道极细白痕。"},
        {SP_NARR, u8"地面。三合会的部下冲到张子牧面前。“二当家！S5-L02和《逆潮协议》都被抢走了！要不要通知防空暗哨？”", Gesture::Talk, Shot::Close, SP_ZHANG},
        {SP_ZHANG, u8"不用。通知外围收殓伤员，溶洞里的备用液氮卡车不必再发，主批次早就运进勃朗峰了。"},
        {SP_ZHANG, u8"他们开的是H145，巡航最多两百四十公里，为了躲防空雷达只能贴着山谷低空盲飞，还要硬闯前面那片强降雪乱流，到勃朗峰雪线至少两个半小时。给克拉根福边境机场打招呼，把三号机库的高速公务专机拉上跑道，走三合会欧洲特许外交通道直飞沙莫尼西侧接驳点，再换雪地艇和冰川专梯。点齐庄园剩余十二名死忠，十分钟后出发。我会比他们早二十分钟落地。"},
        {H_LHX, u8"妈的……差点被那孙子从半空薅下去。胖爷这条命又续上了。"},
        {SP_MIAO, u8"全员坐稳。前面的暴风雪云团很大，我会把高度压到三千米以下，贴着山谷走。"}
    });

    int dP3Protocol = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO}, {
        {SP_NARR, u8"三千米高空。雪不是飘下来的，是横着砸在挡风玻璃上的。H145 贴着阿尔卑斯山谷低空穿行，客舱里只有暗红顶灯与引擎的轰鸣。"},
        {SP_NARR, u8"黄梓轩替刘浩翔处理胸口与双臂的二度灼伤，给左肋固定夹板；王鸣谦用弹力绷带重新勒紧左肩；苗恒溪左胸绷带渗血，却仍单手稳稳握住操纵杆。"},
        {SP_NARR, u8"李佳铮摊开《逆潮协议》，一页页把林力的计划剖开。"},
        {H_HZX, u8"第一步，逆潮催化液。三合会耗费十年，从高血统龙骨残片与纯混血种骨髓里提炼高活性炼金药剂，借超低温液氮冷链导管泵入任禹翰的休眠巨茧。"},
        {H_HZX, u8"第二步，高压电击共鸣。他们在勃朗峰地底隔离舱外铺了数千米耐击穿绝缘电缆，搭成能承受数万伏瞬时电流的高压炼金共鸣阵列。午夜零点，地脉弱磁共振峰值，蓝冰对龙文与生物电信号的屏蔽衰减降到谷底——林力会用狂暴电流配合自身血统强行震醒巨茧。"},
        {H_LPY, u8"第三步，抽源茧原液。"},
        {H_HZX, u8"对。巨茧被迫提前苏醒、外壳裂开活性裂口的那两分钟里，胚胎胎膜会分泌极高纯度的原始君主精血。林力要在午夜零点整把它扎进自己颈侧大动脉。若他扛过前三十秒基因撕裂，就能冲破人类血统上限，获得堪比次代种的龙王级力量。"},
        {H_WMQ, u8"他疯了？纯血龙王茧里的原血，普通混血种沾一滴就得化成血水。"},
        {SP_NARR, u8"李佳铮翻过第五章，停在倒数第二页末尾。那里三页纸几乎空白，只在顶端盖着一行鲜红印章：第三阶段，第五君主苏醒后现场处置与控制方案，暂缺。"},
        {H_LJZ, u8"不对。催化液配比、液氮流速、电缆阵列、注射窗口，全都精确到零点五秒，唯独最关键的三页全空着。连起草协议的技术官和张子牧都不知道林力把任禹翰叫醒后要干什么。"},
        {H_QYD, u8"先杀任禹翰，再唤醒任禹翰。他到底图什么？"},
        {H_LJZ, u8"想不通就先别死磕。不管林力藏着什么底牌，唯一的物理解法是一样的——零点前冲进实验室，把源茧原液和高压阵列一起砸碎。"},
        {SP_NARR, u8"曲以达靠在舱壁边，指尖摩挲着蜘蛛切上一道被张子牧短剑震出的细白痕。李鹏宇睁开眼：“假的死了，真的才算露头。账没平，说明还有机会亲手平一次。”"},
        {SP_NARR, u8"又是那一刀。起步、出鞘、落点。从工附练刀第一天起，他就在删掉多余的动作。十年过去，刀走得越准，镜子里那个人就越早等在那里。", Gesture::Talk, Shot::Bridge},
        {H_QYD, u8"下次再遇上他，我不会再用以前的刀路了。", Gesture::Talk, Shot::Close, H_QYD, H_LPY},
        {SP_NARR, u8"驾驶舱里，苗恒溪面对剧烈侧风，手腕稳如磐石。才盛杰从吧台暗格里翻出一只保温壶，倒了七分满的热黑咖啡，放进她手边的杯架。"},
        {H_CSJ, u8"张子牧给自己备的黑咖啡，没加糖，凑合提神。手腕别硬撑，刚才在下面被那孙子暗劲震过，再拉两个小时杆，你这条胳膊就真废了。"},
        {SP_NARR, u8"苗恒溪端起纸杯抿了一小口，视线没有离开合成地形雷达。"},
        {SP_MIAO, u8"左肩的狙击伤，没伤到骨头吧？", Gesture::Talk, Shot::Close, H_CSJ, SP_MIAO},
        {H_CSJ, u8"擦了点皮肉，死不了。"},
        {SP_NARR, u8"毯子又往下滑了一寸。才盛杰把它掖回她膝上。刚换过的白纱布从他左肩露出一角。", Gesture::Talk, Shot::Close, H_CSJ, SP_MIAO},
        {SP_MIAO, u8"我看见你挂在起落架外头挡张子牧那一刀了。如果当时飞机再早拉升半秒，你抓不住滑橇。"},
        {H_CSJ, u8"你不是卡得刚刚好吗？"},
        {SP_NARR, u8"苗恒溪没接话。热气拂过她的嘴角。副驾上，樊宗希忽然把航图往回拖，一直拖回了黑松庄园。"},
        {H_FZX, u8"看这儿。克拉根福，私人机场。从庄园开车过去，不到四十分钟。"},
        {H_HZX, u8"咱们得贴着山谷飞。他换架喷气公务机，直飞沙莫尼……他会比咱们先到。", Gesture::Talk, Shot::Close, H_HZX, H_FZX},
        {SP_NARR, u8"后排，氧气面罩里白了一下。刘浩翔身上的纱布刚换过。再打一次，谁还能替他们接那场火？"},
        {H_LJZ, u8"梓轩，他在洞里接连用了风和火。接下来呢？"},
        {H_HZX, u8"出了汗。整整十秒，他只敢再抄一个镰鼬。眼睛能看会，身体却要替他付账。", Gesture::Talk, Shot::Close, H_LJZ, H_HZX},
        {H_LJZ, u8"那就把火和风都给他。时间零我得留到最后。宗希，他能从起手看出下一招，咱们平常怎么配合的，他都见过了。"},
        {H_FZX, u8"那就别配合。听我报点，该补刀的往回撤，该蓄力的给我丢块冰。让他猜。"},
        {H_QYD, u8"双刀交给我。", Gesture::Talk, Shot::Close, H_QYD, H_LJZ},
        {SP_NARR, u8"曲以达反手做了个起势。才盛杰看了他十年，从没见他把肩膀送到那个位置。"},
        {H_LJZ, u8"半秒。只要他算错半秒。盛杰，鹏宇，剩下的交给你们。"}
    });

    int dP3Arrive = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO,SP_ZHANG}, {
        {SP_NARR, u8"海拔三千六百米。暴风雪像带刃的冰晶横着抽在脸上，九个人沿蓝冰脊摸向东北方一公里外那面顶天立地的万年冰壁。", Gesture::Talk, Shot::Ridge},
        {SP_NARR, u8"冰壁下方，一道两米宽的钛合金巨门裂口透出幽蓝冷光。门前的雪坪上，十二名三合会血誓死忠呈扇形列开，反器材重狙、自动步枪、下挂高爆榴弹，枪口纹丝不动。"},
        {SP_NARR, u8"张子牧穿着黑色 Uniqlo 轻量羽绒服，旧灰色 New Balance 574 踩在雪里，手腕上那块几十块钱的 Casio 电子表在风雪里轻轻一跳。", Gesture::Talk, Shot::Close, SP_ZHANG},
        {SP_ZHANG, u8"比我算的时间慢了四分钟。低空贴着山谷硬闯强降雪乱流，确实难为你们的飞行员了。不过很遗憾，时间不够了。等你们把这片雪坪走完，里面的仪式也就该收尾了。", Gesture::Talk, Shot::Close, SP_ZHANG},
        {H_LJZ, u8"按计划，清场。"}
    });

    int dP3GlacierGate = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO,SP_ZHANG}, {
        {SP_NARR, u8"张子牧右手从兜里抽出来，向上随意抬起两根手指。两支架在冰脊制高点的反器材重狙同时轰鸣，钨芯穿甲弹撕裂风雪直锁李佳铮与曲以达；四支自动步枪织成交叉弹幕，两枚高爆震爆榴弹划着弧线砸向蓝冰脊。", Gesture::Talk, Shot::Ridge},
        {H_LJZ, u8"白雾！把天盖住！"},
        {SP_NARR, u8"黄梓轩顺着山谷原有的暴风雪风向，双手一掀，把雪坪地表半尺厚的粉雪掀上半空。才盛杰借着雪雾切入右翼，翡翠爪子刀两秒抹掉重狙手与观察员；王鸣谦一剑轰进左侧步枪阵地，刘浩翔顶着残躯以青铜御座硬吃盲射，王鸣谦顺势收割。", Gesture::Talk, Shot::Ridge},

    });

    int dP3MirrorWar = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO,SP_ZHANG}, {
        {SP_NARR, u8"两名近战猎手绕大弧线扑向樊宗希。苗恒溪只将冥照压在身周半米、持续不到一秒，子弹穿过扭曲空气钉进冰岩；她反手饕餮剖开第一名猎手颈侧，又借李佳铮横刀格开第二名战刀。"},
        {SP_NARR, u8"李鹏宇掷球砸碎左侧重狙手头盔；李佳铮村雨在雪雾中划出三道秋水般的弧线，三名近战猎手咽喉与手腕同时见血。"},
        {SP_NARR, u8"十二名装备精良、足以让正规反恐队全军覆没的血誓死忠，全部倒在雪坪上。"},
        {SP_ZHANG, u8"十二个人，换了你们九十秒，顺便把你们带伤之后的底子又摸了一遍。挺划算的。", Gesture::Talk, Shot::Close, SP_ZHANG},
        {SP_NARR, u8"张子牧向前踏出一步，那柄暗灰直刃炼金短剑滑入掌心。淡金色镜面微光轰然绽放。", Gesture::Talk, Shot::Close, SP_ZHANG},
        {H_LJZ, u8"按机舱里的方案！第一阶段，逼他抄火和风，耗他的血统！", Gesture::Talk, Shot::Close, H_LJZ},
        {H_WMQ, u8"张子牧！刚才在洞里偷老子的火烧我兄弟，有种在这儿接着抄！", Gesture::Talk, Shot::Close, H_WMQ},
        {SP_NARR, u8"冰川雪坪。王鸣谦放开烈焰边界，直径十米的赤金火海顺着狄克推多向前翻涌；黄梓轩切出富氧助推风墙，风火长龙映红整面千米蓝冰绝壁。"},
        {SP_NARR, u8"张子牧一步不退。镜瞳亮到极致，解析风压矩阵与空气中潜藏的暴雪——他左脚前踏半寸，吐出一串太古龙文，直径超过五十米的巨型平推冰暴漩涡凭空成型，把风火长龙从气压切角处碾碎撕烂。"},
        {SP_NARR, u8"紧接着，他在维持风王之瞳的同一秒抬手吐出第二串龙文。君焰点燃冰刃风暴，烈焰把数吨冰雪蒸成高压蒸汽，外围寒风又将水汽冷凝成灼热冰雹与碎冰雨，砸得前排阵型人仰马翻。"},
        {H_LHX, u8"趴下！"},
        {SP_NARR, u8"刘浩翔把王鸣谦扑倒在蓝冰脊后，硬吃冰雹与灼热气浪，断肋处一口鲜血喷在雪上。张子牧眼底第一次浮出血丝与滞重。"},
        {H_FZX, u8"从这一秒开始，把你们脑子里练过的战术配合全忘干净！别问为什么，我说什么，你们就闭着眼睛干什么！李鹏宇，四点钟方向，用五成力把球往左前方十米地上那具死掉猎手的步枪钢托上砸！才盛杰，从右侧冰脊切出，速度别拉满，直奔他左肋三米处，然后急停，一刀不劈，往他靴子前面踢一脚散雪就退！李佳铮，别拔村雨，抓脚边那块巴掌大的碎蓝冰，朝他头顶上方两米空无一物的地方扔出去！"},
        {SP_NARR, u8"三道彻底违背战术常理的动作同时展开。李鹏宇的球撞上步枪钢托，叮当弹向空雪堆；才盛杰冲到三米外急停，踢起雪沫转身就退；李佳铮把碎蓝冰丢向空无一物的半空。"},
        {SP_NARR, u8"张子牧的镜瞳瞬间做出最合理也最完美的预判——风压封左肋，短剑上扬格飞正面的“暗器”。结果三道声势惊人的攻势全部落空，空剑、偏转、错位。"},
        {H_FZX, u8"哈！这孙子卡顿了！镜子最怕照见的不是高手，是连自己下一步要干嘛的神经病！", Gesture::Talk, Shot::Close, H_FZX},
        {SP_NARR, u8"可就在樊宗希准备报出第二组乱拍指令时，张子牧身后的钛合金巨门深处，传来一阵沉重十倍的恐怖低频电流轰鸣。整座勃朗峰三百米万年蓝冰都在呻吟。"},
        {H_FZX, u8"操！高压共鸣阵列开始充能预热了！最多二十五分钟！不能再耗乱拍磨时间，必须立刻撕开冰门冲进去！"},
        {SP_NARR, u8"张子牧脸上的松弛彻底消失，冰刃风暴再度提速，如十米高的旋转冰墙横亘在门前：“装神弄鬼的把戏，能骗我一次，骗不了第二次。只要我站在这扇门前，你们连一步都别想踏进去。”"},
        {SP_NARR, u8"曲以达独自走进雪坪。他左脚狼狈一滑，像失去平衡般歪身栽倒，左手蜘蛛切以怪异折角撩向小腿，右手童子切反手砸落，刀背朝前，活像一根烧火棍。"},
        {SP_ZHANG, u8"故意把架子散开，没用。只要你的骨头还长在肉里，发力就绕不开杠杆。", Gesture::Talk, Shot::Close, SP_ZHANG},
        {SP_NARR, u8"机舱里，才盛杰没看懂的那个动作。", Gesture::Talk, Shot::Shoulder},
        {SP_NARR, u8"镜瞳拆出后手——童子切半途回翻削颈。张子牧短剑直刺曲以达暴露的左肩锁骨窝，攻敌必救。曲以达却不收刀，任由灰刃割开左肩两寸深口，硬换进三尺内圈。"},
        {SP_ZHANG, u8"原来不是想骗我的眼睛。你是想贴身跟我换命。", Gesture::Talk, Shot::Close, SP_ZHANG, H_QYD},
        {H_QYD, u8"我一个人换不起。但九个人，换得起。", Gesture::Talk, Shot::Close, H_QYD, SP_ZHANG}
    });

    int dP3ZhangCaptured = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO,SP_ZHANG,SP_LIN}, {
        {H_FZX, u8"梓轩，撕开头顶那层风！鸣谦，压低火墙！翔哥，堵左边！"},
        {SP_NARR, u8"冰壁上，黑球折了回来。四条路里只剩了一条。", Gesture::Talk, Shot::Close, H_LPY, SP_ZHANG},
        {SP_NARR, u8"张子牧收拢冰暴，逆风吹偏篮球、逼退火墙，短剑刺向曲以达右肋旧伤，准备借风从刘浩翔头顶翻越。曲以达不躲，反而把左肩往前送了半寸，任由灰刃扎进左臂三角肌，随后五指如铁钳扣死张子牧持剑的右腕。"},
        {H_QYD, u8"锁住了！动手！！", Gesture::Talk, Shot::Close, H_QYD},
        {SP_NARR, u8"十米外，李佳铮等了一整夜。言灵·时间零。飞雪、白汽、血珠、火舌，所有流逝都在同一毫秒凝成琥珀。"},
        {SP_NARR, u8"张子牧眼底镜瞳缓缓转动，镜瞳解析出了时间零的太古音节——他嘴唇张开，同源的时间领域在暴雪中央与李佳铮对撞。"},
        {SP_NARR, u8"可同样的言灵，在李佳铮的领域里万物流速被压到极致；张子牧用镜瞳复制出的时间零，受血统纯度与位格上限所限，减速倍率硬生生低了一截。他看得见李佳铮的动作，自己的身体却像陷进粘稠冷油，慢了半拍。"},
        {SP_NARR, u8"李佳铮没有斩他脖颈，村雨刀脊抢先零点二秒砸在张子牧左手腕骨。张子牧闷哼，五指震开；李佳铮膝盖顶开曲以达半寸，刀尖撬出暗灰短剑，带人向左急撤，把张子牧失衡的正面与右翼彻底让了出来。"},
        {SP_NARR, u8"才盛杰早已如拉满的弓弦。音爆炸开漫天飞雪，翡翠爪子刀切进张子牧右手虎口与剑柄接缝，借狂暴动能一挑，暗灰短剑脱手飞进二十米外的雪堆；紧接着一记鞭腿扫在右膝外侧。"},
        {SP_NARR, u8"张子牧仰面跌退，身后三米盲区，一道黑铁山岳般的身影已经扎死马步。"},
        {H_LPY, u8"睡一会儿吧。", Gesture::Talk, Shot::Close, H_LPY},
        {SP_NARR, u8"李鹏宇没有用篮球。这一记是控制到毫厘的定向高频压缩气锤，厚度不足十厘米，精准轰在张子牧后颈大椎穴与枕骨交界。张子牧眼底淡金镜光闪烁两下，彻底熄灭，整个人向前一软，栽进雪地。"},
        {SP_NARR, u8"冰刃风暴骤然消散。九个人浑身浴血，在海拔三千六百米雪原上，零阵亡清光十二名死忠，活捉三合会二号人物。", Gesture::Talk, Shot::Ridge},
        {SP_MIAO, u8"别碰门！看剑尖！", Gesture::Talk, Shot::Close, SP_MIAO},
        {SP_NARR, u8"王鸣谦的狄克推多剑尖窜起半寸蓝白电晕；刘浩翔满头乱发在干燥刺鼻的臭氧风里根根倒竖。冰门裂口内，极缓慢、极沉稳的脚步声传出。", Gesture::Talk, Shot::Static},
        {SP_NARR, u8"深黑 GUSS MART 皮衣，黑黄条纹 Ralph Lauren 羊绒衬衫，Hermès 鳄鱼皮带。油腻微胖的中年男人背对透明隔离舱与冰井深处的漆黑巨茧，慢慢抬起粗短的手掌，拍了拍前襟根本不存在的雪花。", Gesture::Talk, Shot::Static},
        {SP_LIN, u8"真准时啊，孩子们。我还担心张子牧手太重，把你们全留在黑松庄园里了。看来——还是你们更懂规矩。", Gesture::Talk, Shot::Close, SP_LIN},
        {SP_NARR, u8"那双浑浊油腻的中年眼眸深处，两道令天地骤然失色的蓝白电芒，悄然撕开了暴雪长夜。"}
    });

    int dP3Indra = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO,SP_LIN}, {
        {SP_NARR, u8"林力慢条斯理地停在钛合金巨闸十米外。他先低头扫了一眼雪窝里昏迷的张子牧，嗓音沙哑松弛，听不出半分动怒。"},
        {SP_LIN, u8"养了这么多年，给了最好的场子和十二个死士，结果连几只断了腿的小耗子都拦不住。不过也好。他要是真把你们全埋在黑松庄园里，今晚这场大戏，反倒缺了几位最紧要的客人。", Gesture::Talk, Shot::Close, SP_LIN},
        {SP_NARR, u8"“最紧要的客人。”李佳铮瞳孔极轻一缩。林力根本不怕他们赶来，甚至从头到尾都在等他们亲手推开这扇雪线之下的门。"},
        {SP_NARR, u8"林力背后十米，透明防爆隔离舱里电子倒计时已经跳过十九分钟。幽蓝冰井深处，漆黑巨茧发出闷雷般的搏动；水晶抽取管里，金红色源茧原液已经填满三分之二。", Gesture::Talk, Shot::Needle},
        {H_QYD, u8"别听他废话！拖着他没意义，直接冲进去砸掉隔离舱和那管原液！"},
        {SP_NARR, u8"林力抬起粗短的右手，一米二长的深黑炼金直刀滑入掌心。他微眯的眼皮骤然睁开，两道仿佛把整片勃朗峰雷云攥进瞳孔的蓝白电芒轰然炸亮。"},
        {SP_LIN, u8"言灵·因陀罗。", Gesture::Talk, Shot::Static},
        {SP_NARR, u8"半秒绝对死寂。随后，方圆百米的雪原被沉重高压电场吞没，头顶暴雪云层疯狂坍缩成一片低垂的铅紫雷云涡旋。空气干燥锋利，满是刺鼻臭氧味。"},
        {SP_NARR, u8"鹅毛大雪在逼近林力身周三尺时被同性静电斥力凌空弹飞，他脚下三尺寸雪不沾。众人潮湿的衣襟、战术扣、金属刀柄上，同时缠上无数条蓝白电弧。", Gesture::Talk, Shot::Static},
        {H_HZX, u8"别让金属武器长时间举过头顶！方圆百米全被强行电离了！这是一个活体雷云中心！"},
        {SP_LIN, u8"只有十九分钟了。要是你们连这十米雪地都跨不过来，等会儿我就得亲自过去请你们进门了。", Gesture::Talk, Shot::Close, SP_LIN},
        {SP_NARR, u8"王鸣谦怒吼，君焰化作贴地火墙直扑林力。林力只是隔空弹了两指——轰咔！一道手腕粗的惨白电蟒顺着高温等离子火道逆啸而回，把王鸣谦连人带剑轰飞七八米。"},
        {SP_NARR, u8"同一毫秒，李鹏宇贴着地面死角掷出的篮球眼看要绕过林力砸进冰门。林力身影模糊一瞬，横滑两米堵死门缝，黑刀裹着蓝白电浆斜拍球侧，篮球倒飞砸进三十米外蓝冰脊。", Gesture::Talk, Shot::Static},
        {SP_NARR, u8"一次试探，不到三秒。王鸣谦焦黑倒地，李鹏宇绝杀被随手拍飞。实力鸿沟像冰川压在每个人心口。"},
        {SP_LIN, u8"在我的因陀罗领域里，空气是我的，风雪是我的，你们脚下这块连着高压共鸣阵列的万年蓝冰，也是我的。你们拿钢铁砍我，就是替我接引雷霆；你们拿火焰烧我，就是替我铺设电桥；你们拿速度闯我，又怎么可能跑得过光？", Gesture::Talk, Shot::Close, SP_LIN},
        {SP_NARR, u8"头顶雷云翻涌，真正的天罚级落雷正在成形。"}
    });

    int dP3Storm = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO,SP_LIN}, {
        {SP_NARR, u8"李佳铮撑开时间零，村雨、蜘蛛切与十二倍音速的翡翠爪子刀同时杀向冰门。可林力的血统硬生生挣脱六成迟滞，黑刀横扫磕飞村雨与蜘蛛切，高压电浆顺着导电刀刃灌入两人双手。"},
        {SP_NARR, u8"同一毫秒，林力肩头一抖，十五米球形雷网无差别炸开。才盛杰在距离隔离舱三米半的半空被拇指粗电弧抽中，整个人焦黑着倒飞回雪坪。", Gesture::Talk, Shot::Static},
        {SP_LIN, u8"没用的。"},
        {SP_NARR, u8"头顶三十米，水桶粗的苍白主雷蓄满电荷，轰然劈向蓝冰脊。落点下方，黄梓轩正架着半昏迷的王鸣谦，刘浩翔半跪在雪里喘气。"},
        {SP_NARR, u8"刘浩翔红着眼，把王鸣谦与黄梓轩推下三米深避雷坑，自己却迎着主雷跨出半步，双臂交错护住头脸。", Gesture::Talk, Shot::Ledge},
        {H_LHX, u8"妈的……雷公爷，冲老子来啊！"},
        {SP_NARR, u8"千钧一发，李鹏宇如炮弹般滑铲到刘浩翔脚边，双掌向上托举：", Gesture::Talk, Shot::Ledge},
        {H_LPY, u8"离垢净土——开！！", Gesture::Talk, Shot::Close, H_LPY},
        {SP_NARR, u8"他拼着脏器撕裂，将半径三米、垂直四米的湿冷含雪电离空气瞬间排空，压成一道绝对干燥的真空绝缘气壁。主雷砸下，气壁僵持零点一秒崩碎，却把八成核心电流折射偏三米，炸进右侧无人冰沟；剩下两成狂暴地电流仍把两人横扫出去。", Gesture::Talk, Shot::Ledge},
        {SP_NARR, u8"刘浩翔青铜光泽碎裂，浑身焦黑翻进雪坑；李鹏宇仰面滑出四五米，一口鲜血喷在雪上。九个浑身焦痕、残破不堪的人第一次全员挤在蓝冰脊后。"},
        {H_FZX, u8"刚才那道雷打完，电流读数一点没掉。跟他耗，我们先倒。", Gesture::Talk, Shot::Close, H_FZX},
        {H_HZX, u8"我看见裂纹了。大家别看雷云，看林力身上那层三尺厚的静电护罩，看那些雪花。", Gesture::Talk, Shot::Close, H_HZX},
        {H_HZX, u8"雪片太大，带了电就被弹开。可刚才鸣谦烧起来的那片雾，贴到他衣领上了。", Gesture::Talk, Shot::IceFog},
        {H_FZX, u8"把雪烧成水汽，再用冷风压成细雾……你能把它吹到门口吗？", Gesture::Talk, Shot::Close, H_FZX},
        {H_LJZ, u8"还有十五分钟。鸣谦烧雪，梓轩送风。鹏宇，雾一起，就带我们冲进去。", Gesture::Talk, Shot::Close, H_LJZ},

        {SP_NARR, u8"林力提着缠绕电浆的黑刀，在雷云下缓步逼近：“商量好遗言了吗，孩子们？还有十四分钟。别让我等太久。”"},
        {SP_NARR, u8"九个浑身浴血、焦痕累累却死活不肯松口的少年少女，在欧洲之巅零下二十五度的暴风雪与雷海之下，同时迈出了迎向神明的第一步。"}
    });

    int dP3FinalPlan = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO,SP_LIN}, {
        {SP_NARR, u8"王鸣谦把君焰压进雪窝底层，成吨冻雪瞬间汽化；黄梓轩以高频微型风刀把滚烫蒸汽与地表粉雪研磨成覆盖六十米的微米级极细冰雾，灌进林力周身与头顶雷云。", Gesture::Talk, Shot::IceFog},
        {SP_NARR, u8"冰晶穿透静电斥力边界，贴在皮衣与羊绒衬衫上。林力周身爆出密密麻麻的无序电火花，凝聚的蓝白电浆薄鞘被搅乱。第二道天罚落雷扎进冰雾层，在半空分叉瓦解成十几条杂乱电蛇。", Gesture::Talk, Shot::IceFog},
        {H_FZX, u8"成了！他的静电平衡乱了！"},
        {H_LJZ, u8"别废话！趁他还没把冰雾烤干，进门！"},
        {SP_NARR, u8"李鹏宇赤手空拳冲在最前，拼着内腑撕裂把领域压成一条宽一米半、直插二十米外冰门的干燥绝缘气道。才盛杰与李佳铮沿气道正中掠出，曲以达、苗恒溪从两翼白雾中贴身切入。", Gesture::Talk, Shot::IceFog},
        {SP_NARR, u8"林力却以怪物级速度与蛮力，三声金铁爆鸣连成一声，硬生生格飞蜘蛛切、砸偏饕餮、磕开村雨，把三名近战逼退。可这半秒已经够才盛杰跨过门槛。"},
        {SP_NARR, u8"林力没有回头，只重重一跺右脚。冰门内的合金地板与地底金属回流网骤然爆出跨步电压电弧，才盛杰被迫后翻滚回雪地，停在距玻璃隔离舱四米处。", Gesture::Talk, Shot::Step},
        {SP_LIN, u8"四米。挺近的。可惜，还差得远。", Gesture::Talk, Shot::Close, SP_LIN},
        {SP_NARR, u8"通道里，李佳铮的手还朝前伸着。只差四米。地板上的电弧却绕过所有人，沿门框钻回了地下。", Gesture::Talk, Shot::Step},
        {H_FZX, u8"等一下！他每放一次雷，左边那条钢槽就亮一次。实验室一直在给他供电！", Gesture::Talk, Shot::Conduit},
        {H_HZX, u8"那几根主缆上有几万伏。金属刀一碰，电就顺着胳膊回来了。", Gesture::Talk, Shot::Conduit},
        {H_LPY, u8"外面那层钢板我能砸开。里头的铜芯，谁敢碰？", Gesture::Talk, Shot::Close, H_LPY},
        {SP_NARR, u8"才盛杰把爪刀从指间翻了出来。满地跳动的电火，只有那片绿刃上干干净净。", Gesture::Talk, Shot::Edge},
        {H_FZX, u8"贤者之石！盛杰，你那把刀不导电！", Gesture::Talk, Shot::Edge},
        {SP_NARR, u8"林力不再守门，主动踏出十步，黑刀高举，一道三十米宽的蓝白等离子电弧闪爆横扫蓝冰脊。王鸣谦以君焰炸雪逼绊林力脚步；刘浩翔抱起两百多斤万年蓝冰堵住蓝冰脊缺口，硬吃闪爆，青铜光泽熄灭，口中咳血却仍护住身后的黄梓轩与樊宗希。"},
        {SP_NARR, u8"王鸣谦也被侧弧扫飞。可新一轮冰雾重新铺满雪坪，苗恒溪带着断线计划冲到李佳铮、曲以达、才盛杰、李鹏宇身旁。"},
        {SP_MIAO, u8"换个打法。我们把林力引开。鹏宇砸护槽，盛杰，跟着球走，切电缆！", Gesture::Talk, Shot::Conduit},

    });

    int dP3Injection = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO,SP_LIN}, {
        {SP_NARR, u8"两截铜芯甩上门框。第三根的绝缘层只破了半寸。短弧爆开的气浪把才盛杰掀进雪堆。", Gesture::Talk, Shot::Severed},
        {H_FZX, u8"断了两根！阵列开始限流了。还有电，都别碰门框！", Gesture::Talk, Shot::Severed},
        {SP_NARR, u8"雷云缩回冰门上空。林力第一次后退。门里传来一声沉重的心跳。", Gesture::Talk, Shot::Ridge},
        {SP_NARR, u8"隔离舱的蓝光明灭了一下。林力转身奔向卡槽里的水晶管。", Gesture::Talk, Shot::Needle},
        {SP_NARR, u8"倒计时只剩最后五分钟。黄梓轩把所有精神力拧成一道直径三米的寒风柱，把冰雾连同粉雪灌进两米宽的门缝；王鸣谦用君焰熔断门楣垂下的巨型蓝冰冰锥，遮断林力视野；李鹏宇把最后的底气压成一条通往隔离舱的绝缘走廊。"},
        {SP_NARR, u8"曲以达双刀不要命地别住黑刀，苗恒溪贴地饕餮反撩膝弯，两人以近乎自杀的贴身搏杀把林力卡死在通道正中。", Gesture::Talk, Shot::BlackBlade},
        {SP_NARR, u8"林力左手电浆拍飞苗恒溪，右臂震开曲以达，回身去抓隔离舱里的注射管。就在那一瞬，一道清澈如秋水的无镡刀光穿透白雾。"},
        {H_LJZ, u8"言灵·时间零。", Gesture::Talk, Shot::Close, H_LJZ},
        {SP_NARR, u8"李佳铮把骨髓里最后一滴龙血榨干。倒计时死死卡在十八秒。林力仍能挣脱六成迟滞，黑刀横格。李佳铮却没有拼力气——村雨在距黑刀三寸处凭空折转锐角，绕过格挡，斜斩进林力右肩锁骨下方两寸，卡在肩胛骨上。"},
        {SP_NARR, u8"林力第一次发出痛吼，黑刀不可抑制地下沉三寸。通道正中，一条通往隔离舱的笔直死线彻底敞开。"},
        {H_LJZ, u8"盛杰，别管他，砸管子！", Gesture::Talk, Shot::Close, H_LJZ},
        {SP_NARR, u8"才盛杰的左肋还在流血。十米长的通道里，爪刀拖出一道笔直的绿线。刹那，十二倍音速。", Gesture::Talk, Shot::Edge},
        {SP_NARR, u8"只剩十厘米。林力却侧过身，迎着刀刃撞了上来。", Gesture::Talk, Shot::Needle},
        {SP_NARR, u8"刀锋陷进左臂。林力借这一瞬拔出水晶管，把针头扎进了自己的右颈。", Gesture::Talk, Shot::Inject},
        {SP_NARR, u8"零点。推杆到底。第二刀反撩，整支管子碎在才盛杰手里。", Gesture::Talk, Shot::Shatter},
        {SP_NARR, u8"碎片上，一滴药液都没剩。", Gesture::Talk, Shot::Shatter},
        {SP_NARR, u8"林力丢开断管，黑色直刀砸落合金地板。他发出不似人声的嘶吼，油腻微胖的身躯以肉眼可见的速度膨胀、拔高、扭曲，皮衣与衬衫被暴涨的漆黑筋骨撑成碎布。", Gesture::Talk, Shot::Close, SP_LIN},
        {SP_NARR, u8"村雨斩开的肩伤与爪刀剖开的胸肋处，暗金鲜血凝成大片暗紫金属光泽的狰狞黑鳞，顺着脖颈、下颌、双臂疯狂蔓延；中年眼睛融化，变成两轮燃烧雷暴与岩浆的紫金竖瞳。"},
        {SP_LIN, u8"呃……呃啊啊啊啊啊——————！！！"},
        {SP_NARR, u8"活体龙化。巨茧中任禹翰也发出第一声震撼整座欧洲之巅的苏醒长鸣。隔离舱外围数千米高压电缆与共鸣阵列全部过载爆燃，失控的紫白雷霆从林力体内向外狂泄，与冰井深处冲天的幽蓝龙威对撞。"},
        {SP_NARR, u8"十厘米厚的特种防爆玻璃隔离舱壁轰然炸碎。刺目、炽白、带着毁灭性引力与斥力坍缩的超临界能量奇点，在林力脚下与冰井正上方疯狂成形。"},
        {H_LJZ, u8"退！！快退出来！！通道要炸了！"},
        {SP_NARR, u8"李佳铮冲进碎玻璃，一把拽住因极限反噬双腿发颤的才盛杰后领往外拖。曲以达抄起口吐鲜血的苗恒溪，横托着往外狂奔。九个人在雪坪上汇合，樊宗希死死护着《逆潮协议》："},
        {H_FZX, u8"往西南裂谷退！去直升机那儿！！", Gesture::Talk, Shot::Close, H_FZX},
        {SP_NARR, u8"才盛杰回头接过苗恒溪。黄梓轩和王鸣谦一人一边，架住了刘浩翔。", Gesture::Talk, Shot::Relay},
        {SP_NARR, u8"才跑出去不到十米，曲以达忽然停下。雪窝里，半只灰球鞋露在外头。", Gesture::Talk, Shot::Buried},
        {SP_NARR, u8"刚才林力从那条腿上跨过去，连头都没低。张子牧还躺在原地。", Gesture::Talk, Shot::Buried},
        {SP_NARR, u8"半秒。红星铁桥，李昀泽没说完的那句话。曲以达的左臂又疼了起来。", Gesture::Talk, Shot::Bridge},
        {SP_NARR, u8"他记起在黑松长廊里，李佳铮忽然僵住的眼神。协议空着的第三阶。林力说的“最紧要的客人”。", Gesture::Talk, Shot::Close, H_QYD},
        {SP_NARR, u8"张子牧可能知道答案。可就算他什么也不知道，他们真能跟林力一样，跨过去吗？", Gesture::Talk, Shot::Buried},
        {H_LJZ, u8"带上他！", Gesture::Talk, Shot::Close, H_LJZ},
        {SP_NARR, u8"曲以达俯身攥住羽绒服的肩领。左臂的伤口崩开了。还没等他开口，李鹏宇已经在身边蹲下。", Gesture::Talk, Shot::Lift},
        {SP_NARR, u8"张子牧的重量落上李鹏宇的背。九个人，带着一个昏迷的叛徒，朝西南裂谷跑去。", Gesture::Talk, Shot::Carry},
        {SP_NARR, u8"二十米。三十米。四十米。", Gesture::Talk, Shot::Retreat},

        {SP_NARR, u8"不够快了。", Gesture::Talk, Shot::Retreat},
    });

    int dP3Epilogue = P3D({H_LJZ,H_QYD,H_CSJ,H_LPY,H_LHX,H_WMQ,H_HZX,H_FZX,SP_MIAO,SP_ZHANG}, {
        {SP_NARR, u8"钛合金闸门消失了。光先追了上来。又过了一拍，他们才听到那声巨响。", Gesture::Talk, Shot::Snow},
        {SP_NARR, u8"最后半秒，雪地上的白光，和多年前工附庄园那场雨叠在了一起。栀子花被高温烤焦的味道。", Gesture::Talk, Shot::Garden},
        {SP_NARR, u8"李佳铮抬手挡住破裂的镜片，另一只手握紧村雨。曲以达的双刀上，冰和血冻在一起。", Gesture::Talk, Shot::Close, H_LJZ, H_QYD},
        {SP_NARR, u8"才盛杰伏下身，把苗恒溪护进怀里。爪子刀还在他右手里。", Gesture::Talk, Shot::Relay},
        {SP_NARR, u8"李鹏宇低下头，护住肩上昏迷的张子牧。", Gesture::Talk, Shot::Carry},
        {SP_NARR, u8"黄梓轩和王鸣谦一左一右，架住了几乎失去意识的刘浩翔。樊宗希把那本深蓝色的卷宗按在胸口。", Gesture::Talk, Shot::Support},
        {SP_NARR, u8"十道身影，连同风雪一起，失去了影子。", Gesture::Talk, Shot::White},
        {SP_NARR, u8"九个人都听见了。林力沙哑的嗓音里，叠着一道比冰川更古老的龙吟。", Gesture::Talk, Shot::White},
        {SP_NARR, u8"“今以汝之血，献吾主之重生。”", Gesture::Talk, Shot::White},
        {SP_NARR, u8"白光吞没了一切。", Gesture::Talk, Shot::White}
    });

    auto DB = [](int scene, int dlg, const char* obj) { Beat b{}; b.kind = BEAT_DIALOGUE; b.scene = scene; b.dialogueId = dlg; b.fxId = -1; b.waveId = -1; b.bossId = -1; b.objective = obj; return b; };
    auto WB = [](int scene, int wave, const char* obj) { Beat b{}; b.kind = BEAT_WAVE; b.scene = scene; b.dialogueId = -1; b.fxId = -1; b.waveId = wave; b.bossId = -1; b.objective = obj; return b; };
    auto BB = [](int scene, int boss, const char* obj) { Beat b{}; b.kind = BEAT_BOSS; b.scene = scene; b.dialogueId = -1; b.fxId = -1; b.waveId = -1; b.bossId = boss; b.objective = obj; return b; };
    auto CB = [](int scene, int cg, const char* obj) { Beat b{}; b.kind = BEAT_CG; b.scene = scene; b.cgId = cg; b.dialogueId = -1; b.fxId = -1; b.waveId = -1; b.bossId = -1; b.objective = obj; return b; };
    auto HB = [](int scene, int kind, int arg, int serial, int tier, const char* obj) { Beat b{}; b.kind = BEAT_CHEST; b.scene = scene; b.chestKind = kind; b.chestArg = arg; b.chestSerial = serial; b.chestTier = tier; b.dialogueId = -1; b.fxId = -1; b.waveId = -1; b.bossId = -1; b.objective = obj; return b; };
    auto EB = [](int scene, const char* obj) { Beat b{}; b.kind = BEAT_END; b.scene = scene; b.dialogueId = -1; b.fxId = -1; b.waveId = -1; b.bossId = -1; b.objective = obj; return b; };

    // 《悼亡的野心家》前十二章按行动地点连续编排，沿用主线的对白、战斗和检查点。
    auto scene = [&](int bg, const char* location, std::initializer_list<int> cast, std::initializer_list<DLine> lines) {
        return DB(bg,P3D(cast,lines),location);
    };
    STAGES.push_back({ PART_THREE, u8"第三部 · 第一至三章", u8"门后之人", u8"我听见了。每一颗子弹落地的声音。", true, {
        scene(SC_SKYBRIDGE,u8"凌晨四点零一分 · 门后之人",{H_LJZ,H_CSJ,SP_MIAO,SP_LIN}, {
            {SP_NARR, u8"一滴血从黑刃上滑了下来。它还没落地，握刀的人已经转过了头。", Gesture::Talk, Shot::Drop},
            {H_LJZ, u8"我的时间零还在。", Gesture::Talk, Shot::Close, H_LJZ, SP_LIN},
            {H_FZX, u8"后台开了！门卡权限 L-001……林氏集团董事长，林力！", Gesture::Talk, Shot::Radio},
            {SP_LIN, u8"外头那个敲键盘的小子，手脚倒挺快。", Gesture::Talk, Shot::Close, SP_LIN},
            {SP_NARR, u8"爪刀离他的咽喉还差一臂。林力抽刀，苗恒溪向前栽下去。再往前半步，才盛杰的膝盖就会撞上她的伤口。"},
            {H_CSJ, u8"收刀！别碰她！", Gesture::Catch},
            {SP_NARR, u8"血滴落在钢板上。才盛杰跪了下去。电梯门在他眼前合拢。", Gesture::Talk, Shot::Drop},
            {H_CSJ, u8"苗恒溪？……纱布，谁身上还有纱布！", Gesture::Talk, Shot::Close, H_CSJ, SP_MIAO},
            {H_HZX, u8"别往门边去！踢脚线底下全在冒烟！", Gesture::Talk, Shot::Smoke}
        }),
        scene(SC_SKYBRIDGE,u8"毒雾与背影",{H_LPY,H_HZX,H_CSJ,H_LJZ,H_QYD,H_LHX}, {
            {H_LPY, u8"靠拢。净土里就这点空气……最多一分钟。", Gesture::Talk, Shot::Smoke},
            {H_WMQ, u8"两头都焊死了。砸玻璃？这儿离地两百米！", Gesture::Talk, Shot::Smoke},
            {H_HZX, u8"等等。烟都往上走，怎么我头顶上这一绺，反倒往下压？", Gesture::Talk, Shot::Smoke},
            {H_LJZ, u8"主排风井。顺着它能下到光塔。"},
            {H_QYD, u8"别急着割！里头还有一道闸。外栅一破，压差就会把它压下来。左上角，两指宽，听见合页响了么？", Gesture::Talk, Shot::Close, H_QYD, H_LJZ},
            {H_LHX, u8"佳铮，踩我手上。别嫌胖爷手滑。", Gesture::Talk, Shot::Close, H_LHX, H_LJZ},
            {SP_NARR, u8"第一下，外栅落地。第二下没响。再生金属弯成一张拉满的弓，硬生生卡住了合页。"},
            {H_LHX, u8"梓轩你先上！别往我背上看，快！"},
            {H_CSJ, u8"苗恒溪，手搭我肩上。……算了，我给你系牢。", Gesture::Carry}
        }),
        scene(SC_SPILLWAY,u8"排污口 · 最后一通通讯",{H_QYD,H_LHX,H_LJZ,H_CSJ}, {
            {H_FZX, u8"二十四层货梯！看见了没有？我把抱闸给你们炸开！", Gesture::Talk, Shot::Radio},
            {SP_NARR, u8"耳麦里敲键盘的声音盖过了枪声。货梯猛地一沉。", Gesture::Talk, Shot::Radio},
            {SP_NARR, u8"十二层。才盛杰劈偏两颗擦过衣摆的铅弹，左臂挨了一下。他先把背上的人往上托了托。", Gesture::Carry},
            {H_FZX, u8"老地方……汇合。", Gesture::Talk, Shot::Radio},
            {H_QYD, u8"宗希？我听见你那边有脚步声。宗希！", Gesture::Talk, Shot::Radio},
            {SP_NARR, u8"出水口外，探照灯一盏接一盏亮起来。前排的人还没来得及抬枪，曲以达已经听清了每一根手指扣动扳机的声音。"},
            {H_LJZ, u8"以达，别再往上推了！再往上，你还能分得清谁是我们吗？", Gesture::Talk, Shot::Close, H_LJZ, H_QYD},
            {H_QYD, u8"你带他们走。我给你们开路。", Gesture::Talk, Shot::Close, H_QYD, H_LJZ}
        }),
        WB(SC_SPILLWAY,W_SPILLWAY,u8"血限之外 · 突破河床"),
        scene(SC_SPILLWAY,u8"旧城石阶",{H_LJZ,H_QYD,H_HZX}, {
            {SP_NARR, u8"越野车撞上桥墩。斜坡上还有十几个人。曲以达听着那些急促的心跳，竟舍不得走了。", Gesture::Talk, Shot::Close, H_QYD},
            {H_LJZ, u8"曲以达！", Gesture::Talk, Shot::Close, H_LJZ, H_QYD},
            {H_LJZ, u8"走！", Gesture::Talk, Shot::Close, H_LJZ, H_QYD},
            {SP_NARR, u8"一只脚已经踏出去了。鞋跟在水泥地上碾了个半圈。他把刀尖转了回来。"},
            {H_HZX, u8"接住他！……达哥？达哥！"},
            {SP_NARR, u8"又走了一公里。李佳铮背上的人再没应过声。", Gesture::Support}
        }),EB(SC_SPILLWAY,u8"血限之外")
    }});
    STAGES.push_back({ PART_THREE+1,u8"第三部 · 第四至六章",u8"失联之城",u8"十四天。",false,{
        scene(SC_SPILLWAY,u8"失联之城 · 水闸房",{H_LJZ,H_WMQ,H_HZX,H_LPY}, {
            {H_WMQ, u8"见着宗希，我得让他给我买十个牛角包。"},
            {SP_NARR, u8"街角的屏幕换了画面。八张通缉照，连苗恒溪都有。李佳铮从头数到尾，又数了一遍。", Gesture::Talk, Shot::Wanted},
            {H_LJZ, u8"少了宗希。"},
            {SP_NARR, u8"老地方。车窗上五个弹孔，车门全敞着。地上有道拖痕，血迹边上压扁了一只银色的薄荷糖盒。", Gesture::Talk, Shot::Tin},
            {H_WMQ, u8"他出发前还蹲在棚子底下吃这个。我过去看看。", Gesture::Talk, Shot::Close, H_WMQ, H_LJZ},
            {H_LJZ, u8"别动。磨砂窗后面留着人。照片上少的那一个，正好能把我们引回这院子。", Gesture::Halt},
            {SP_NARR, u8"一行人沿原路退回水闸房。谁也没去捡那只铁盒。"},
            {H_HZX, u8"飞机烧了，卡全冻了。达哥醒不了，苗恒溪的伤等不到我们翻过边境。"},
            {H_LJZ, u8"回城。黑市认现金，那儿有大夫。"},
            {H_LPY, u8"回去以后呢？宗希的屏幕都叫人砸了。"},
            {H_LJZ, u8"他们用的车，总得有人换胎。运东西，总要有人搬。先把人救活，再去找这些人。"}
        }),
        scene(SC_ROOM207,u8"喀斯特黑旅馆 · 207",{H_CSJ,H_LJZ,H_LPY}, {
            {H_CSJ, u8"现金全在这儿。再加这块全金迪通拿。两间房，找个能做胸腔引流的大夫。", Gesture::Talk, Shot::Watch},
            {SP_NARR, u8"独眼老头掂着表，眼睛却落在才盛杰背上。墙上贴着他们八个人的照片。", Gesture::Talk, Shot::Watch},
            {H_LJZ, u8"赏钱当然比这表值钱。你想想，来发赏钱的人会让你看清他们的脸，再放你回来开店吗？", Gesture::Talk, Shot::Close, H_LJZ},
            {SP_NARR, u8"铁抽屉合上了。隔着二〇七的门，只听得见镊子碰着弯盘，叮。又过了很久，叮。", Gesture::Talk, Shot::Bed},
            {SP_NARR, u8"才盛杰一直坐在地上。门开时他站得太急，搁在膝上的饕餮险些掉下去。", Gesture::Talk, Shot::Bed},
            {H_LJZ, u8"进去守着吧。盐水滴完这袋之前，记得换。", Gesture::Talk, Shot::Close, H_LJZ, H_CSJ},
            {SP_NARR, u8"第三个夜里，她烧得发抖。隔壁送来的半块黑麦面包，硬得掰不开了。", Gesture::Talk, Shot::Bed}
        }),
        scene(SC_ROOM207,u8"第十四天 · 醒于静默",{SP_MIAO,H_CSJ,H_QYD,H_LJZ}, {
            {SP_NARR, u8"她先看床脚。饕餮还在。再往上，是个坐在木凳上、两只手交叠着的人。", Gesture::Talk, Shot::Bed},
            {SP_NARR, u8"他没叫人。把被子折起来，垫在她背后，才把搪瓷缸递了过去。", Gesture::Talk, Shot::Bed},
            {SP_MIAO, u8"多久？", Gesture::Talk, Shot::Close, SP_MIAO, H_CSJ},
            {H_CSJ, u8"十四天。"},
            {SP_MIAO, u8"樊宗希呢？", Gesture::Talk, Shot::Close, SP_MIAO, H_CSJ},
            {H_CSJ, u8"……没接到他。"},
            {SP_MIAO, u8"秘党那边？"},
            {H_CSJ, u8"全断了。你别一口气问这么多，先喝水。"},
            {SP_NARR, u8"搪瓷缸沿碰了一下他的手腕。那里空着，只剩一圈颜色浅些的皮肤。", Gesture::Talk, Shot::EmptyWrist},
            {H_QYD, u8"佳铮，陪我去趟黑市。宗希给咱们留的东西，得有人去取。", Gesture::Talk, Shot::Close, H_QYD, H_LJZ},
            {H_LJZ, u8"把帽檐压低。咱俩这两颗脑袋，够人家干一辈子了。"}
        }),EB(SC_ROOM207,u8"醒于静默")
    }});
    STAGES.push_back({ PART_THREE+2,u8"第三部 · 第七至九章",u8"黑市拾尘",u8"两张过磅单，一台永远不上网的工作站。",true,{
        scene(SC_KARST_MARKET,u8"黑市外围 · 旧车行",{H_QYD,H_LJZ}, {
            {SP_NARR, u8"四张百元欧钞压在酒瓶底下。修车的终于肯讲了。两周前，凌晨四点，他替一辆车换过右后轮。", Gesture::Talk, Shot::Receipt},
            {SP_NARR, u8"隔着车门，有人用英语说话。还有一声脆响。他把两只手腕并在一起，碰了一下。"},
            {H_QYD, u8"手铐。……你说轮胎上还粘着东西？", Gesture::Talk, Shot::Close, H_QYD, H_LJZ},
            {H_QYD, u8"这松针，城郊长不出来。押宗希的车去过西北，海拔七八百米往上的黑松林。"},
            {H_LJZ, u8"西北有几百个采石场。得问问还有谁跑过这条线。"},
            {SP_NARR, u8"货商说没接过这单活。那一瞬，他的心跳从八十多下蹿到了一百二。", Gesture::Talk, Shot::Close, H_QYD},
            {H_QYD, u8"再想想。那批液氮，谁接的货？"},
            {SP_NARR, u8"再出来时，他们手里多了两张过磅单。绝缘电缆、六箱服务器配件，同一处山脚卸货。", Gesture::Talk, Shot::Receipt},
            {SP_NARR, u8"暗河边，松动的砖后藏着一只防震箱。铅封完好。箱扣咔哒一响，巷口划拳的声音停了。"},
            {H_QYD, u8"别回头。刚才那帮醉鬼，一个都不喘了。"},
            {H_LJZ, u8"箱子拿稳。不能让他们跟到旅馆。"}
        }),
        WB(SC_KARST_MARKET,W_BOUNTY,u8"黑市暗巷 · 截断追兵"),
        scene(SC_ROOM207,u8"离线推演",{H_HZX,H_QYD,H_LPY,SP_MIAO,H_LHX,H_LJZ}, {
            {H_HZX, u8"宗希这台工作站，连无线模块都拆了。地图倒全在。按车重、山路和松林的位置筛……还剩七条山谷。", Gesture::Talk, Shot::Map},
            {H_QYD, u8"液氮循环泵和服务器都要吃电。找变电站。", Gesture::Talk, Shot::Map},
            {H_HZX, u8"我找了三遍。这七个地方，方圆五公里，连根高压线都没有。", Gesture::Talk, Shot::Map},
            {H_LHX, u8"柴油机呢？工地上用的那种，一大箱子。"},
            {H_HZX, u8"那就得不停往里运油。过磅单上怎么一辆油车都没有？"},
            {SP_NARR, u8"滴答。棚顶渗下来的水又落进搪瓷缸里。", Gesture::Talk, Shot::Map},
            {H_LPY, u8"山里有的是水。老黄，换张图。"},
            {H_HZX, u8"地下暗河……再叠上老林场的地籍图。等会儿，另外六个点都对不上。就这儿，有落差，还有栋老宅子！", Gesture::Talk, Shot::Map},
            {SP_NARR, u8"苗恒溪一直靠在门框边。那幢灰石主楼刚转到正面，她就伸手按住了屏幕。", Gesture::Talk, Shot::Map},
            {SP_MIAO, u8"黑松庄园。林氏在这儿经营了三十年。", Gesture::Talk, Shot::Close, SP_MIAO}
        }),
        scene(SC_ROOM207,u8"孤注之议",{H_CSJ,H_LJZ,SP_MIAO,H_HZX,H_LHX,H_WMQ}, {
            {SP_MIAO, u8"以达不能再爆血，鸣谦只剩一条胳膊能用。强攻，生还率不到一成。我建议撤去奥地利。"},
            {H_CSJ, u8"等宗希的尸体漂进暗河，我们再回家？", Gesture::Talk, Shot::Close, H_CSJ, SP_MIAO},
            {SP_MIAO, u8"他炸开货梯抱闸的时候，救出来的也有我。", Gesture::Talk, Shot::Close, SP_MIAO, H_CSJ},
            {H_CSJ, u8"那天我要是也先算算，跳下去救一个肺穿了孔的人，几成能活？", Gesture::Talk, Shot::Close, H_CSJ, SP_MIAO},
            {SP_NARR, u8"二〇七的木凳还抵在床沿。她低头看了一眼。", Gesture::Talk, Shot::Bed},
            {SP_MIAO, u8"……才盛杰。"},
            {H_LJZ, u8"先别走。坐下，帮我看这张一九二八年的地籍图。我们只进地窖，接到宗希就撤。推到最后还是不行，我听你的。", Gesture::Talk, Shot::Map},
            {H_HZX, u8"水电站跳闸，到柴油机接管，中间差十八秒。", Gesture::Talk, Shot::Map},
            {SP_MIAO, u8"十八秒够你们进院子。出去呢？马厩的兵三十秒就能堵住地窖。"},
            {H_WMQ, u8"那就等灯亮了再烧马厩。他们敢让火顺着油桶烧到战备库？", Gesture::Talk, Shot::Close, H_WMQ, H_LHX},
            {H_LHX, u8"我替鸣谦挡，盛杰掐掉重火力。谁也别在东坡上恋战。"},
            {H_LJZ, u8"你跟以达先到西墙。暗门有独立电源，得靠你的冥照。万一退路被堵，停机坪上有飞机，我们当中也只有你能开。", Gesture::Talk, Shot::Close, H_LJZ, SP_MIAO},
            {SP_MIAO, u8"……四成半。", Gesture::Talk, Shot::Map},
            {SP_NARR, u8"她把那张地籍图转回自己面前。"},
            {SP_MIAO, u8"把西墙放大。"},
            {SP_NARR, u8"散会时，才盛杰已经走到门外。背后传来一阵纸响。苗恒溪把绷带和止痛药收进了夹克。"},
            {SP_MIAO, u8"等救出樊宗希，如果还能活着离开这座山谷……卡塞尔的账归卡塞尔，我欠你的那条命，我私下还你。", Gesture::Talk, Shot::Close, H_CSJ, SP_MIAO},
            {H_CSJ, u8"留着吧，别真死了让我没地方收账。"}
        }),EB(SC_ROOM207,u8"孤注之议")
    }});
    STAGES.push_back({ PART_THREE+3,u8"第三部 · 第十至十二章",u8"十八秒之暗",u8"那十八秒里，整座山只有东坡是亮的。",true,{
        scene(SC_EAST_PINE,u8"黑松与暗水 · 引水渠",{H_HZX,H_LPY,H_LJZ}, {
            {H_HZX, u8"主进水口，三点八个大气压。只要它以为水道堵了，就会自己停机。", Gesture::Talk, Shot::Map},
            {SP_NARR, u8"两百米上方。曲以达和苗恒溪伏在西墙外，探照灯的白斑刚从他们背上移开。", Gesture::Talk, Shot::Cellar},
            {H_LPY, u8"净土。就封管口这三秒。", Gesture::Talk, Shot::Water},
            {SP_NARR, u8"李鹏宇把气壁压成一面薄盾。水花停在他掌下。控制室里，两秒半，表针跌到零点一。第三秒，机组跳闸。", Gesture::Talk, Shot::Water},
            {H_QYD, u8"灯灭了。走！", Gesture::Talk, Shot::Cellar},
            {H_HZX, u8"还剩十六秒！走维修暗道！"},
            {SP_NARR, u8"常春藤下，检修盖抬起。李佳铮先露出头，接着是浑身滴水的李鹏宇。黄梓轩抬起手腕，表面幽光一闪。", Gesture::Talk, Shot::Hatch},
            {H_HZX, u8"十三秒。柴油机在预热。"},
            {SP_NARR, u8"偏门咔哒一声开了。两双靴子下了台阶。第一束手电光扫到第三级，灭了。", Gesture::Talk, Shot::Cellar},
            {H_HZX, u8"十秒。"},
            {SP_NARR, u8"曲以达松开第一人的手腕。另一边，李佳铮托住第二人下坠的腰带。两只弹匣差一点就碰在了一起。", Gesture::Talk, Shot::Close, H_QYD, H_LJZ},
            {SP_NARR, u8"李鹏宇把两个昏过去的守卫拖进木箱后头。黄梓轩已经跪在酒窖门口。"},
            {H_HZX, u8"六秒。磁力锁断电了，还剩个铜的。", Gesture::Talk, Shot::Lock},
            {SP_NARR, u8"门开。曲以达、苗恒溪、黄梓轩、李鹏宇。最后一只手从里面拽住门栓。", Gesture::Talk, Shot::Hatch},
            {H_LJZ, u8"还剩两秒。"},
            {SP_NARR, u8"同一刻，东坡。王鸣谦的手刚按上剑柄，才盛杰就摁住了他的手腕。", Gesture::Talk, Shot::Pine},
            {H_CSJ, u8"再等。咱们得让他们看清哪儿着火。", Gesture::Talk, Shot::Pine},
            {SP_NARR, u8"十七。门栓落死。酒窖外，探照灯的灯丝开始泛红。", Gesture::Talk, Shot::Cellar},
            {H_WMQ, u8"十八。……君焰！", Gesture::Talk, Shot::Flare}
        }),
        WB(SC_EAST_PINE,W_EAST_PINE,u8"东坡佯攻 · 牵制红巾"),
        scene(SC_MANOR_CELLAR,u8"地下维修道 · 十八秒之暗",{SP_MIAO,H_HZX,H_LJZ,H_QYD,H_LPY}, {
            {SP_NARR, u8"柴油机一响，马厩外的油桶就炸开了。跑向主楼的靴子在碎石上急刹，掉头奔向火光。", Gesture::Talk, Shot::Pine},
            {SP_NARR, u8"旧马厩二楼，一团枪焰。才盛杰偏了半寸，落地时鞋底在碎石上滑出去半米。左肩的夹克已经湿了。", Gesture::Talk, Shot::Pine},
            {H_CSJ, u8"二楼有冷枪！往高处撤！", Gesture::Talk, Shot::Pine},
            {SP_NARR, u8"同一声爆炸，隔着酒窖的石墙，只震得瓶底轻轻一碰。", Gesture::Talk, Shot::Cellar},
            {SP_MIAO, u8"别碰门。有电池。冥照只能让光束偏半寸，梓轩，贴着我。", Gesture::Hide},
            {H_HZX, u8"嘘。锁舌还没落下去。", Gesture::Talk, Shot::Lock},
            {SP_NARR, u8"他把耳朵贴上铜板。一声细响。门松了。后面还有个声音，比刚才那声更轻。", Gesture::Talk, Shot::Lock},
            {H_FZX, u8"眼镜兄，这十四天你问了八十遍，标点都不换。三合会按字数给你发工资啊？", Gesture::Talk, Shot::Close, H_FZX},
            {H_QYD, u8"……是他。", Gesture::Talk, Shot::Close, H_QYD}
        }),
        scene(SC_MANOR_CELLAR,u8"法拉第铁牢",{H_FZX,H_QYD,H_LJZ,H_HZX}, {
            {SP_NARR, u8"门开了。审讯官还没转过身，身后那根电棍已经落了地。", Gesture::Talk, Shot::Lock},
            {H_FZX, u8"……你们这帮人，找个地方要找十四天？", Gesture::Talk, Shot::Close, H_FZX, H_QYD},
            {H_QYD, u8"嫌慢？你那破箱子里，倒是给放两颗薄荷糖啊。", Gesture::Talk, Shot::Close, H_QYD, H_FZX},
            {H_LJZ, u8"右腿能动么？上来，我背你。"},
            {H_FZX, u8"等等。对面那扇门。", Gesture::Talk, Shot::Close, H_FZX, H_LJZ},
            {H_HZX, u8"东坡的人还在拿命给咱们拖时间！"},
            {H_FZX, u8"他们审了我十四天。我也听了他们十四天。林力要上勃朗峰，复活第五君主。代号，逆潮。"},
            {H_FZX, u8"没网，没卫星。咱们现在跑了，连他会从哪儿进去都不知道。那份纸档案，得带走。", Gesture::Talk, Shot::Close, H_FZX, H_HZX}
        }),EB(SC_MANOR_CELLAR,u8"法拉第铁牢")
    }});

    STAGES.push_back({ MANOR+0, u8"第三部 · 第十三章", u8"死而复生者", u8"好久不见。", true, {
        DB(SC_MANOR_CELLAR, dP3Recap, u8"黑松庄园 · 档案室"),
        DB(SC_MANOR_CELLAR, dP3ZhangAppears, u8"地窖长廊 · 死而复生者"),
        WB(SC_MANOR_CELLAR, W_MANOR_ESCAPE, u8"黑松庄园 · 核心红巾卫队"),
        HB(SC_MANOR_CELLAR, 0, 10, 8, 3, u8"战后宝箱 · 黑松庄园徽记"),
        DB(SC_MANOR_CELLAR, dP3CaveEntry, u8"喀斯特战备库 · 液氮与镜瞳"),
        EB(SC_MANOR_CELLAR, u8"第十三章 · 终")
    }});

    STAGES.push_back({ MANOR+1, u8"第三部 · 第十四章", u8"镜中之刃", u8"镜瞳不会过载，也不会变蠢。能压爆的，只有这具血肉之躯。", true, {
        DB(SC_MANOR_CAVE, dP3MirrorCave, u8"喀斯特溶洞 · 镜瞳"),
        BB(SC_MANOR_CAVE, BOSS_ZHANG_CAVE, u8"张子牧 · 镜瞳"),
        DB(SC_MANOR_CAVE, dP3CaveEnd, u8"逆潮协议 · 夺路"),
        HB(SC_MANOR_CAVE, 1, TAL_QTE_WINDOW, 9, 3, u8"战后宝箱 · 时之隙"),
        EB(SC_MANOR_CAVE, u8"第十四章 · 终")
    }});

    STAGES.push_back({ MANOR+2, u8"第三部 · 第十五章", u8"绝境夺翼", u8"抢飞机，直飞勃朗峰！", true, {
        DB(SC_PINE_HELIPAD, dP3Helipad, u8"黑松林停机坪 · H145"),
        WB(SC_PINE_HELIPAD, W_HELIPAD, u8"旋翼热启 · 守机战"),
        DB(SC_PINE_HELIPAD, dP3Takeoff, u8"离地三米 · 绝境夺翼"),
        HB(SC_PINE_HELIPAD, 0, 11, 10, 3, u8"战后宝箱 · H145飞行表"),
        EB(SC_PINE_HELIPAD, u8"第十五章 · 终")
    }});

    STAGES.push_back({ MANOR+3, u8"第三部 · 第十六章", u8"午夜逆潮", u8"唯独最关键的三页，全空着。", false, {
        DB(SC_H145_CABIN, dP3Protocol, u8"H145机舱 · 逆潮协议"),
        CB(SC_H145_CABIN, CG_HELI, u8"暴风雪夜航"),
        DB(SC_GLACIER_GATE, dP3Arrive, u8"勃朗峰 · 雪线之下"),
        EB(SC_GLACIER_GATE, u8"第十六章 · 终")
    }});

    STAGES.push_back({ MANOR+4, u8"第三部 · 第十七至十八章", u8"破镜之局", u8"九个人，换得起。", true, {
        DB(SC_GLACIER_GATE, dP3GlacierGate, u8"冰门雪坪 · 十二血誓死忠"),
        WB(SC_GLACIER_GATE, W_GLACIER_ELITES, u8"雪坪清场"),
        HB(SC_GLACIER_GATE, 1, TAL_DODGE_CD, 11, 3, u8"战后宝箱 · 风之残影 II"),
        DB(SC_GLACIER_GATE, dP3MirrorWar, u8"镜瞳 · 冰刃与镜像君焰"),
        BB(SC_GLACIER_GATE, BOSS_ZHANG_GLACIER, u8"张子牧 · 冰川镜瞳"),
        DB(SC_GLACIER_GATE, dP3ZhangCaptured, u8"破镜 · 活捉张子牧"),
        HB(SC_GLACIER_GATE, 0, 12, 12, 4, u8"战后宝箱 · 镜瞳棱镜"),
        EB(SC_GLACIER_GATE, u8"第十七至十八章 · 终")
    }});

    STAGES.push_back({ MANOR+5, u8"第三部 · 第十九章", u8"因陀罗之域", u8"你们拿速度闯我，又怎么可能跑得过光？", true, {
        DB(SC_GLACIER_GATE, dP3Indra, u8"冰门之前 · 林力"),
        CB(SC_GLACIER_GATE, CG_INDRA, u8"因陀罗之域"),
        BB(SC_GLACIER_GATE, BOSS_LINLI_1, u8"林力 · 因陀罗"),
        DB(SC_GLACIER_GATE, dP3Storm, u8"雷海拉锯 · 极细冰雾"),
        HB(SC_GLACIER_GATE, 1, TAL_SKILL_DMG, 13, 4, u8"战后宝箱 · 龙血回响"),
        EB(SC_GLACIER_GATE, u8"第十九章 · 终")
    }});

    STAGES.push_back({ MANOR+6, u8"第三部 · 第二十章", u8"雷海斩线", u8"别管他，砸管子。", true, {
        DB(SC_GLACIER_GATE, dP3FinalPlan, u8"蓝冰雪坪 · 最终战术"),
        BB(SC_GLACIER_GATE, BOSS_LINLI_2, u8"林力 · 雷海斩线"),
        HB(SC_GLACIER_GATE, 0, 13, 14, 4, u8"战后宝箱 · 因陀罗雷核"),
        DB(SC_GLACIER_ICE, dP3Injection, u8"断缆之后 · 最后五分钟"),
        EB(SC_GLACIER_ICE, u8"第二十章 · 终")
    }});

    STAGES.push_back({ MANOR+7, u8"第三部 · 第二十一章", u8"源茧 · 白光", u8"今以汝之血，献吾主之重生。", false, {
        CB(SC_GLACIER_ICE, CG_WHITE, u8"白光"),
        DB(SC_GLACIER_ICE, dP3Epilogue, u8"白光吞没了一切"),
        EB(SC_GLACIER_ICE, u8"第三部 · 未完待续")
    }});
}
