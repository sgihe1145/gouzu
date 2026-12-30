static void binding_button(cairo_t* c,int action,int x,int y,int w,const char* name,bool lit=false){
    uint32_t co=lit?pixel::gold:pixel::cyan;
    ui_panel(c,x,y,w,50,.96f,co,7);
    draw_text(c,name,x+w/2,y+11,18,lit?co:pixel::paper,1,700,1);
    push_hit(x,y,w,50,HA_BIND,action);
}
static void draw_bindings(cairo_t* c){
    using namespace pixel;
    rect(c,0,0,1280,720,0x0b1322);
    for(int i=0;i<720;i+=32)rect(c,0,i,1280,1,0x23364c,.42f);
    draw_text(c,u8"键位设置",49,36,31,paper,1,800);
    binding_button(c,1,275,34,140,u8"键盘",g.editMode==1);
    binding_button(c,2,430,34,140,u8"触控",g.editMode==2);
    binding_button(c,5,755,34,163,u8"恢复默认");
    binding_button(c,4,939,34,130,u8"取消");
    binding_button(c,3,1090,34,140,u8"保存",true);
    const char* hint=g.editMode==1?
        (g.padError?u8"请使用字母、数字、标点或空格。M 保留给静音。":
        u8"点选动作后按新键。已有按键自动互换，Esc 取消编辑。"):
        (g.padError?u8"这个位置会越界或遮挡其他按键。请在网格中另选一点。":
        u8"点选一个按钮，再点网格中的新位置。左侧留给动态摇杆。");
    draw_text(c,hint,51,112,20,g.padError?0xff886c:cyan,1,500);
    if(g.editMode==1){
        const char* names[]={u8"向左",u8"向右",u8"向上",u8"向下",u8"普攻",u8"第一技能",u8"连携",u8"大招",
            u8"闪避",u8"下一位",u8"支援",u8"互动",u8"屏幕按键",u8"暂停",u8"队员 1",u8"队员 2",u8"队员 3",
            u8"队员 4",u8"队员 5",u8"队员 6",u8"队员 7",u8"队员 8",u8"队员 9"};
        for(int i=0;i<BIND_COUNT;i++){
            int x=50+i%4*300,y=178+i/4*81;
            uint32_t tint=g.binding==i?gold:0x415778;
            ui_panel(c,x,y,278,67,.95f,tint,7);
            draw_text(c,names[i],x+19,y+18,20,paper,1,600);
            std::string label=g.binding==i?u8"按新键":g.draft.keys[i]==' '?u8"空格":std::string(1,g.draft.keys[i]);
            draw_text(c,label,x+253,y+16,22,g.binding==i?gold:cyan,1,700,2);
            push_hit(x,y,278,67,HA_BIND,10+i);
        }
        draw_text(c,u8"方向键、Shift、Tab 仍可使用",950,603,16,paper,.78f);
    }else{
        rect(c,560,184,718,534,0x173248,.86f);
        for(int x=560;x<1280;x+=32)rect(c,x,184,1,534,cyan,.15f);
        rect(c,560,646,192,72,black,.85f);
        draw_text(c,u8"互动区",655,666,18,paper,.7f,600,1);
        circ_o(c,145,575,74,cyan,2,.65f);
        circ(c,145,575,30,cyan,.44f);
        push_hit(560,184,720,536,HA_BIND,6);
        const char* names[]={u8"普攻",u8"技能",u8"连携",u8"大招",u8"闪避",u8"支援",u8"下一位"};
        for(int i=0;i<7;i++){
            auto p=g.draft.pad[i];
            uint32_t co=g.binding==i?gold:cyan;
            if(i==6){
                ui_panel(c,p.x-84,p.y-36,168,72,.94f,co,5);
                push_hit(p.x-84,p.y-36,168,72,HA_BIND,10+i);
            }else{
                int radius=i==0?63:i==4?47:i==5?41:45;
                circ(c,p.x,p.y,radius,black,.92f);
                circ_o(c,p.x,p.y,radius,co,2);
                draw_ui_hit_circle(p.x,p.y,radius,HA_BIND,10+i);
            }
            draw_text(c,names[i],p.x,p.y-14,20,co,1,700,1);
        }
    }
}
