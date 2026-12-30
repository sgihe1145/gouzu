static void binding_button(cairo_t* c,int action,int x,int y,int w,const char* name,bool lit=false){
    uint32_t co=lit?pixel::gold:pixel::cyan;
    ui_panel(c,x,y,w,50,.96f,co,7);
    draw_text(c,name,x+w/2,y+11,18,lit?co:pixel::paper,1,700,1);
    push_hit(x,y,w,50,HA_BIND,action);
}
static void draw_device_bindings(cairo_t* c){
    using namespace pixel;
    auto& d=g.input;
    bool pad=g.editMode==3,assign=g.binding>=0;
    int focus=assign?g.binding:d.cursor;
    const char* const* names=pad?PAD_NAME:MOUSE_NAME;
    auto map=pad?g.draft.buttons:g.draft.mouse;
    ui_panel(c,50,166,461,446,.96f,0x405d75,12);
    draw_text(c,pad?(d.connected?u8"手柄已连接":u8"等待连接手柄"):u8"鼠标 · 战斗区",82,191,21,paper,1,700);
    draw_text(c,names[focus],472,187,25,gold,1,700,2);
    // The same slot lights up on the diagram and the binding card.
    auto tint=[&](int i){
        return focus==i?gold:(pad?d.padHeld[i]:d.mouseHeld[i])?cyan:0x52718a;
    };
    if(pad){
        for(int side=0;side<2;side++){
            int x=side?362:124;
            rect(c,x,250,76,30,tint(6+side));
            rect(c,x-10,284,96,24,tint(4+side));
            draw_text(c,names[6+side],x+38,251,16,black,1,800,1);
            draw_text(c,names[4+side],x+38,283,15,black,1,800,1);
        }
        // Stepped silhouette, thumb wells and grips.
        for(int i=0;i<19;i++){
            int inset=std::max(0,5-i)*7+std::max(0,10-i)*3+std::max(0,i-15)*9;
            int notch=std::min(112,std::max(0,i-11)*23);
            for(int s:{-1,1}){
                int a=280+s*(187-inset),b=280+s*notch;
                rect(c,std::min(a,b),312+i*9,std::abs(a-b),9,i==0?0x6890a8:i>=17?0x253c54:0x354f68);
            }
        }
        rect(c,150,333,20,76,black);rect(c,122,361,76,20,black);
        for(int i=0;i<4;i++){
            int x=400+(i==2?-31:i==1?31:0),y=371+(i==0?31:i==3?-31:0);
            const uint32_t colors[]={0x95e3b8,0xff9778,0x7abbff,0xffdf7b};
            circ(c,x,y,17,black);
            circ_o(c,x,y,16,focus==i?gold:colors[i],focus==i?5:1);
            draw_text(c,names[i],x,y-13,17,colors[i],1,800,1);
            rect(c,155+(i==2?-27:i==3?27:0),366+(i==0?-27:i==1?27:0),10,10,d.padHeld[12+i]?cyan:0x69849a);
        }
        for(int s=0;s<2;s++){
            int x=s?339:221;
            circ(c,x,413,28,black);
            int a=x+int(10*(s?d.rx:d.lx)),b=413+int(10*(s?d.ry:d.ly));
            circ(c,a,b,21,tint(8+s));
            draw_text(c,names[8+s],a,b-12,15,black,1,700,1);
            rect(c,s?291:243,349,26,10,black);
        }
        kite(c,280,381,8,cyan);
    }else{
        rect(c,212,250,136,240,0x304963);
        rect(c,197,268,166,205,0x304963);
        for(int i=0;i<2;i++){
            rect(c,197+i*86,276,80,74,tint(i));
            rect(c,212+i*71,250,65,28,tint(i));
            rect(c,182,336+54*i,10,44,tint(4-i));
            draw_text(c,names[4-i],165,345+54*i,16,tint(4-i),1,700,2);
            draw_text(c,names[5+i],395,263+46*i,16,tint(5+i),1,700);
            line(c,310,278+i*46,381,278+i*46,tint(5+i),2);
        }
        rect(c,264,263,32,76,black);
        for(int j=0;j<6;j++)rect(c,270,271+j*10,20,7,tint(2));
        rect(c,197,355,166,6,black);
        kite(c,280,422,16,cyan);kite(c,280,422,9,black);
    }
    draw_text(c,pad?u8"左摇杆移动    右摇杆瞄准":u8"指向目标出招    按住普攻连击",280,517,19,paper,1,700,1);
    draw_text(c,pad?u8"松开右摇杆自动索敌    START 暂停":u8"左键优先点选界面    右键返回菜单",280,555,16,cyan,1,500,1);
    std::string hint=assign?std::string(u8"为  ")+names[focus]+u8"  选择动作，已占用的按键会自动互换。":
        u8"选一个按键，再选择战斗动作。菜单操作保持不变。";
    draw_text(c,hint,51,111,19,cyan,1,600);
    int count=pad||assign?DA_COUNT:MOUSE_COUNT;
    for(int i=0;i<count;i++){
        int x=540+i%2*355,y=166+i/2*92;
        bool lit=i==d.cursor;
        ui_panel(c,x,y,335,78,.98f,lit?gold:0x405d75,8);
        rect(c,x+13,y+12,4,54,lit?gold:0x405d75);
        if(!assign)draw_text(c,names[i],x+39,y+21,22,lit?gold:cyan,1,700);
        else if(i==map[focus])draw_text(c,u8"当前",x+39,y+24,16,cyan,1,600);
        draw_text(c,DEVICE_NAME[assign?i:map[i]],x+303,y+22,21,paper,1,700,2);
        push_hit(x,y,335,78,HA_BIND,40+i);
    }
    draw_text(c,!d.connected&&!pad?u8"滚轮每格触发一次    /    点右上角保存后生效":u8"A  确认      B  返回      LB / RB  切换设备      Y  恢复默认      START  保存",640,650,18,paper,.87f,600,1);
}
static void draw_bindings(cairo_t* c){
    using namespace pixel;
    rect(c,0,0,1280,720,0x0b1322);
    for(int i=0;i<720;i+=32)rect(c,0,i,1280,1,0x23364c,.42f);
    draw_text(c,u8"键位设置",49,36,31,paper,1,800);
    binding_button(c,1,215,34,115,u8"键盘",g.editMode==1);
    binding_button(c,2,345,34,115,u8"触控",g.editMode==2);
    binding_button(c,7,475,34,115,u8"手柄",g.editMode==3);
    binding_button(c,8,605,34,115,u8"鼠标",g.editMode==4);
    binding_button(c,5,755,34,163,u8"恢复默认");
    binding_button(c,4,939,34,130,u8"取消");
    binding_button(c,3,1090,34,140,u8"保存",true);
    if(g.editMode>=3){draw_device_bindings(c);return;}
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
