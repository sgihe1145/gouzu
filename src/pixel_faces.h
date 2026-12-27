// 头像和战场使用同一套小人。横向 14 格画发型，纵向约 19 格画全身。
namespace pixel {
struct Pen {
    cairo_t* c;
    void box(int x,int y,int w,int h,unsigned k){rect(c,x,y,w,h,k);}
    void dot(int x,int y,unsigned k){box(x,y,1,1,k);}
    void fill(unsigned k,std::initializer_list<int> p){
        auto i=p.begin();int x=*i++;cairo_move_to(c,x,*i++);
        while(i!=p.end()){x=*i++;cairo_line_to(c,x,*i++);}
        cairo_close_path(c);col(c,k);cairo_fill(c);
    }
    // 斜线落到整数格，方便精确控制发梢和细框眼镜。
    void path(unsigned k,std::initializer_list<int> p){
        auto i=p.begin();int x=*i++,y=*i++;
        while(i!=p.end()){
            int u=*i++,v=*i++,n=std::max(abs(x-u),abs(y-v));
            for(int j=0;j<=n;j++){
                int s=x+int(roundf((u-x)*j/float(std::max(1,n))));
                int t=y+int(roundf((v-y)*j/float(std::max(1,n))));
                dot(s,t,k);
            }
            x=u;y=v;
        }
    }
};
constexpr unsigned ink=0x100f21,cream=0xffedcc;
struct Dyes { unsigned hair, shine, coat, scarf; };
static constexpr Dyes dye[SP_COUNT]={
    {0x283258,0x587cc0,0x325ed3,0x5de5ff}, // 曲以达
    {0x203b41,0x44927b,0x323453,0x61eb9a}, // 才盛杰
    {0x562f39,0x9f5849,0xc48853,0xffdc8e}, // 李佳铮
    {0x382342,0x724686,0x754bc0,0xffbd42}, // 李鹏宇
    {0xc6c4dc,0xfff8e9,0xa95632,0xffbe63}, // 刘浩翔
    {0x53263d,0xad4043,0x49314c,0xff5140}, // 王明谦
    {0x203954,0x337b98,0x187e88,0xb0ffe5}, // 黄梓轩
    {0x222842,0x495783,0x374889,0x38f7ff}, // 樊宗希
    {0x322337,0x865047,0xe1ecff,0xff9835}, // 李昀泽
    {0x392135,0x973448,0x75243f,0xff475b}, // 张子牧
    {0x441e30,0x8f3943,0x681e30,0xf9b438}, // 任禹翰
    {0,0,0,0xffcb66},
    {0x1f1a3a,0x514d82,0x30314c,0xa7ddff}, // 苗恒溪
    {0x2b2838,0x514758,0x383452,0x8ce4ff}, // 林力
    {0x544c71,0x938aad,0x484373,0xd4afff}  // 霍燃
};
// # 外轮廓，+ 高光，o 主色。留空处露出额头和眉眼。
static constexpr const char* cuts[][9]={
    {"...##....###","..#oo####oo#",".##oo+ooo+oo#","#oo+++oo++ooo#",".#oo+oo++oooo#","#ooooooo..#oo#",".#ooo#o....#o#",".#oo#.#.....#",".#oo#"},
    {".....#####","...##+++++##","..#o++++oooo#",".#o++oooooooo#",".#ooooooooooo#",".#ooo#oo#o#o#",".#oo#..#..#",".#oo#","..#o#"},
    {"......##","...###oo###","..#oo+++ooo#",".#oo++++oooo#","#ooo++ooooooo#",".#oooooo#..#o#",".#ooo#o#....#",".#oo#.#","..#o#"},
    {"","....#######","..##++o++++#",".#ooo+++oooo#",".#ooooooooooo#",".#oo#########",".#oo#",".#oo#","..#o#"},
    {"....##..##","..##++##++##",".#++++++++++#","#++o++++++o++#",".#o++oo++oo+o#","#ooooo#oo#oo#",".#ooo..#....#",".#oo#","..#o#"},
    {"..##....##","#.#o####oo###","#oo+ooo++ooo#",".#o++oo+oooo##","#oo++oooooooo#",".#oo+oooo#o##","#ooooooo#.#",".#ooo#o#","..#o#.#"},
    {"....###","..##ooo#####",".#oo++++oooo#","#oo++ooooo+oo#",".#ooooo##oo+o#","#ooooo#..#ooo#",".#ooo#....#o#","#ooo#......#",".#oo#"},
    {"","....#######","..##+++++++##",".#ooooooooooo#",".#ooooooooooo#",".#oo#########",".#oo#",".#oo#",".#oo#"},
    {"#....###...##","#o###ooo###o#",".#oo++oo++oo#","#oo++ooooo+oo#",".#oooooo##ooo#","..#ooo##..#o#",".#ooo#.....#",".#oo#","..#o#"},
    {"...##.###.##","..#oo#ooo#oo#",".#oo++oo+ooo#","#oo++oo++oooo#",".#oooooo#oooo#",".#ooooo#.#oo#",".#oooo#...#o#",".#ooo#.....#",".#oo#"},
    {"","....######","..##oo++oo##",".#o++o++o++o#","#oo+oooooo+oo#","#ooooo##ooooo#","#ooo##..##ooo#",".#o#......#o#",".#o#......#o#"},
    {},
    {".....#####","...##+++++##","..#o+++ooooo#",".#o++oooooooo#",".#ooooooooooo#",".#ooo#oo#o#oo#",".#oo#..#...#o#",".#oo#......#o#",".#oo#......#o#"},
    {"","...########","..#oooooooo#",".#o+oo+++ooo#",".#oo++oooooo#",".#ooo######o#",".#oo#......#",".#oo#","..#o#"},
    {"...##..###","..#oo##ooo##",".#o++oo+oooo#","#oo+++ooooooo#",".#oooooo##ooo#","#oooooo#..#oo#",".#oooo#....#o#",".#ooo#......#","..#o#"}
};
// 在原来每格的 2×2 子格上单独刻画发束、瞳光、眼镜和领口。
// 以角色眼睛为对齐点，头像、转身和出招画面使用相同的细节。
static void portraitDetail(Pen p,int id){
    auto d=dye[id];
    bool glasses=id==H_CSJ||id==H_HZX||id==H_LJZ||id==H_LHX;
    unsigned shine=lighter(d.shine,.28f),mid=mixColor(d.hair,d.shine,.53f);
    unsigned skin=id==H_LPY||id==H_WMQ||id==SP_LIN?0xf5af75:0xffd29a;
    cairo_save(p.c);cairo_scale(p.c,.5,.5);
    if(id==H_LHX){
        p.fill(0xfffbec,{-11,-30,-4,-35,-5,-31,2,-34,0,-30,5,-33,3,-28,-4,-26,-2,-29,-9,-26});
        p.path(0x9491bb,{-9,-25,-4,-27,-6,-24});
        p.box(6,-31,3,1,shine);
    }else if(id==H_QYD||id==H_LJZ||id==H_HZX||id==SP_MIAO){
        p.fill(mid,{-12,-28,-7,-34,-1,-33,4,-35,2,-31,-4,-28,-7,-25,-7,-28,-11,-25});
        p.fill(d.shine,{-10,-29,-6,-33,-4,-33,-6,-30,1,-33,-2,-30,-7,-28});
        p.path(shine,{-10,-30,-6,-33,-4,-33});
        p.fill(d.hair,{-9,-26,1,-31,-3,-25,-5,-23,-5,-25,-8,-22});
        p.fill(d.hair,{1,-29,6,-32,11,-28,11,-24,7,-26,6,-28,3,-27,0,-24});
        p.path(mid,{4,-32,8,-31,10,-28});p.box(6,-31,2,1,d.shine);
        p.dot(-10,-28,shine);p.dot(1,-32,shine);
    }else if(id==H_LPY||id==H_FZX||id==SP_LIN){
        p.box(-8,-34,12,1,mid);p.box(-9,-33,3,1,shine);
        for(int i=0;i<5;i++)p.box(-6+4*i,-29+i%2,2,1,mid);
        p.path(d.hair,{-10,-29,-7,-28,-5,-25,-4,-27,8,-27,10,-28});
    }else{
        p.fill(mid,{-11,-33,-6,-31,1,-35,0,-32,9,-34,5,-30,1,-29,-7,-28});
        p.path(d.shine,{-10,-34,-6,-32,1,-35,0,-33,6,-34});
        p.path(shine,{-10,-34,-7,-33});p.dot(4,-34,shine);
        p.fill(d.hair,{-7,-26,-1,-30,-3,-25,3,-29,0,-24,-6,-22});
    }
    if(id!=H_FZX){
        p.box(-10,-22,3,1,0xffd39c);p.dot(-9,-21,0xd17456);
        if(glasses){
            unsigned frame=id==H_CSJ?0xc4dfdd:id==H_HZX?0x355065:ink;
            p.box(-7,-24,18,1,frame);p.box(1,-22,4,1,frame);
            for(int x:{-6,4}){
                p.box(x,-24,8,7,frame);p.box(x+1,-23,6,5,id==H_HZX?0x86d8ee:0xf6d6b5);
                p.box(x+1,-23,6,1,0xa6c2cf);
                p.path(0xffffff,{x+1,-21,x+3,-23});p.dot(x+2,-20,0xffffff);
                p.box(x+4,-22,2,4,ink);p.dot(x+4,-22,0x50405f);
                p.dot(x,-18,skin);p.dot(x+7,-18,skin);
            }
        }else{
            for(int x:{-2,8}){
                bool light=id==H_LYZ||id==SP_LIN||id==SP_ZHANG;
                p.box(x-1,-22,3,4,ink);p.box(x-2,-23,4,1,ink);
                p.box(x,-21,2,2,light?d.scarf:0x4c3b51);
                p.dot(x,-22,cream);p.dot(x+1,-18,skin);
            }
            p.box(-6,-18,3,1,0xe9886c);p.box(10,-18,2,1,0xec8969);
        }
        p.box(3,-17,2,1,0x9c4b47);
        if(id==H_WMQ){p.path(0xffab5e,{-12,-28,-6,-28,0,-29});p.box(-13,-26,3,1,0xff7061);}
        if(id==SP_ZHANG)p.path(0xb83932,{-5,-20,-2,-17});
    }else{
        p.box(-7,-23,18,1,0x177997);p.box(2,-22,5,1,0xeeffff);p.dot(9,-21,cream);
        p.path(0x87caff,{-12,-26,-10,-32,-7,-33});p.path(0x425f96,{-11,-17,-7,-16,-4,-16});
    }
    p.path(darker(d.scarf,.67f),{-8,-15,0,-13,8,-14});
    p.box(-7,-14,5,1,lighter(d.scarf,.42f));
    p.path(lighter(d.coat,.35f),{-6,-12,-2,-9,-3,-11,0,-7});
    p.box(6,-11,1,4,darker(d.coat,.55f));
    if(id==H_CSJ){p.box(-2,-12,1,6,cream);p.box(-4,-10,5,1,cream);}
    if(id==H_QYD||id==H_WMQ){
        p.path(ink,{-8,-12,-2,-6,3,-6});p.box(-3,-8,2,2,0xffca63);p.dot(-3,-8,cream);
    }
    cairo_restore(p.c);
}
static void head(Pen p,int id){
    const auto d=dye[id];
    const bool tan=id==H_LPY||id==H_WMQ||id==SP_LIN;
    const unsigned skin=tan?0xf5af75:0xffd29a,shadow=tan?0xc26747:0xed8f62;
    if(id==SP_MIAO){p.box(-7,-13,11,9,ink);p.box(-6,-13,3,7,d.hair);}
    p.box(-6,-15,13,7,ink);p.box(-4,-11,10,4,ink);
    p.box(-5,-14,11,5,shadow);p.box(-3,-13,9,5,skin);
    p.box(-6,-11,3,2,ink);p.box(-5,-11,2,2,shadow);p.dot(-5,-11,skin);
    for(int y=0;y<9;y++){
        const char* row=cuts[id][y];if(!row)continue;
        for(int x=0;row[x];x++){
            char k=row[x];
            if(k!='.')p.dot(x-7,y-19,k=='#'?ink:k=='+'?d.shine:d.hair);
        }
    }
    if(id==SP_REN){
        for(int dir:{-1,1}){
            int x=dir<0?-7:4;
            p.box(x,-20,3,5,ink);p.box(x+1,-19,1,3,0xffd865);
            p.dot(x+1-dir,-16,0xef8f3b);
        }
        p.box(-4,-12,10,4,ink);
        p.box(-2,-11,3,1,0xff4330);p.box(3,-11,2,1,0xff4330);p.dot(0,-10,0xffcb45);p.dot(3,-10,0xffcb45);
        return;
    }
    if(id==H_CSJ||id==H_LJZ||id==H_LHX||id==H_HZX){
        unsigned frame=id==H_CSJ?0x9bbab9:id==H_HZX?0x284365:ink;
        p.box(-5,-12,11,1,frame);
        for(int x:{-3,2}){
            p.box(x,-12,4,4,frame);p.box(x+1,-11,2,2,id==H_HZX?0x8af3ff:cream);
            p.dot(x+1,-11,0xffffff);
        }
    }else{
        p.box(-3,-9,2,1,shadow);p.dot(5,-9,shadow);
    }
    for(int x:{-1,4}){
        p.box(x,-11,1,2,ink);
        if(id==H_LYZ||id==SP_LIN||id==SP_ZHANG){
            p.box(x-1,-11,2,2,ink);p.box(x,-11,1,2,id==H_LYZ?0xffc918:d.scarf);
        }
    }
    if(id==H_FZX){
        p.box(-7,-14,4,6,ink);p.box(-6,-13,2,4,d.coat);p.box(-6,-12,1,2,d.scarf);
        p.box(-4,-12,10,3,ink);p.box(-2,-11,8,1,d.scarf);p.dot(2,-11,cream);
    }
    if(id==H_WMQ){p.box(-6,-14,6,1,d.scarf);p.dot(-5,-13,d.scarf);}
    if(id==SP_LIN)p.box(0,-8,4,1,0x674146);
    portraitDetail(p,id);
    if(id==SP_HUO)p.box(-5,-9,10,2,0x2f2946);
}
static void face(Pen p,int id){
    cairo_save(p.c);cairo_scale(p.c,4,4);
    auto d=dye[id];
    p.box(0,0,18,18,mixColor(0x161927,d.scarf,.26f));
    p.box(0,12,18,6,mixColor(0x161927,d.scarf,.44f));
    if(id==SP_NARR){
        p.path(d.scarf,{4,9,9,4,14,9,9,14,4,9});p.box(8,6,2,6,cream);p.box(6,8,6,2,cream);
    }else{
        cairo_translate(p.c,9,21);
        p.box(-6,-7,11,6,ink);p.box(-5,-6,9,5,d.coat);
        p.box(-6,-8,5,3,ink);p.box(-5,-7,8,2,d.scarf);p.box(0,-5,2,3,ink);
        head(p,id);
    }
    cairo_restore(p.c);
}
}
