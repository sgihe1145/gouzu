// All platforms dispatch here on the game thread. Edge actions share the
// keyboard queue. Held attacks stay separate so releasing one device cannot
// interrupt another device's attack.
static float pad_move_x(){return g.input.lx+g.input.padHeld[15]-g.input.padHeld[14];}
static float pad_move_y(){return g.input.ly+g.input.padHeld[13]-g.input.padHeld[12];}
void touch_used(){g.input.last=Device::Touch;}
void release_inputs(){
    auto& d=g.input;
    bool connected=d.connected;
    auto last=d.last;
    int cursor=d.cursor,roster=d.roster;
    d=DeviceState{};
    d.connected=connected;d.last=last;d.cursor=cursor;d.roster=roster;
    std::fill_n(g.keyDown,K_COUNT,false);
    std::fill_n(g.keyPressed,K_COUNT,false);
    g.joyHeld=g.joyActive=false;
    g.joyX=g.joyY=0;
}
void gamepad_connected(bool connected){
    auto& d=g.input;
    d.connected=connected;
    if(connected)return;
    std::fill_n(d.padHeld,16,false);
    d.lx=d.ly=d.rx=d.ry=0;
    d.stickDir=-1;d.padAttack=false;
    if(d.last==Device::Pad){
        d.last=Device::Keys;
        if(g.state==GS_PLAY&&!g.rosterOpen)trigger_action(HA_PAUSE);
    }
}
std::string action_prompt(int key){
    auto& c=g.save.controls;
    if(g.input.last==Device::Pad){
        for(int i=0;i<DA_COUNT;i++)if(DEVICE_KEY[c.buttons[i]]==key)return PAD_NAME[i];
    }else if(g.input.last==Device::Mouse){
        for(int i=0;i<MOUSE_COUNT;i++)if(DEVICE_KEY[c.mouse[i]]==key)return MOUSE_NAME[i];
    }
    return key_name(key);
}
void gamepad_axes(float lx,float ly,float rx,float ry){
    auto& d=g.input;
    auto radial=[](float x,float y,float min,float& a,float& b){
        float len=std::hypot(x,y);
        float factor=len>min?(std::min(1.f,len)-min)/((1-min)*len):0.f;
        a=x*factor;b=y*factor;
    };
    radial(lx,ly,.18f,d.lx,d.ly);
    radial(rx,ry,.23f,d.rx,d.ry);
    if(d.lx||d.ly||d.rx||d.ry)d.last=Device::Pad;
}
void mouse_move(float x,float y){g.mouseX=x;g.mouseY=y;}
bool device_aim(float& x,float& y){
    auto& d=g.input;
    if(d.mouseAim||d.mouseAttack){
        float mx=g.mouseX-(160+2*(g.playerX-g.camX)),my=g.mouseY-2*(g.playerY-14);
        if(std::hypot(mx,my)<12)return false;
        x=mx;y=my*1.2f;
    }else if(d.rx||d.ry){
        x=d.rx;y=d.ry*1.2f;
    }else return false;
    float len=std::hypot(x,y);
    x/=len;y/=len;
    return true;
}
static void field_action(int action,bool mouse,bool hold){
    if(action==DA_ROSTER){trigger_action(HA_ROSTER_OPEN);return;}
    if(action==DA_ATTACK&&hold)(mouse?g.input.mouseAttack:g.input.padAttack)=true;
    if(mouse&&(action==DA_ATTACK||action==DA_SKILL||action==DA_LINK||action==DA_ULT))
        g.input.mouseAim=true;
    g.keyPressed[DEVICE_KEY[action]]=true;
}
// Directions 0..3 are up, down, left, right. Horizontal traversal reaches
// every entry even when the final row is incomplete.
static void navigate(int dir){
    auto move=[dir](int& pos,int n,int width){
        if(n<=0)return;
        int step=dir==0?-width:dir==1?width:dir==2?-1:1;
        pos=(pos+step+width*n)%n;
    };
    if(g.editMode>=3)move(g.input.cursor,g.binding>=0||g.editMode==3?DA_COUNT:MOUSE_COUNT,2);
    else if(g.rosterOpen)move(g.input.roster,g.rosterCount,std::min(3,g.rosterCount));
    else if(g.state!=GS_PLAY&&!g.editMode){
        constexpr int keys[]={K_UP,K_DOWN,K_LEFT,K_RIGHT};
        g.keyPressed[keys[dir]]=true;
    }
}
static void device_frame(float dt){
    auto& d=g.input;
    if(g.state==GS_PLAY&&!g.rosterOpen){d.stickDir=-1;return;}
    int dir=-1;
    if(std::max(std::abs(d.lx),std::abs(d.ly))>.53f)
        dir=std::abs(d.lx)>std::abs(d.ly)?(d.lx<0?2:3):(d.ly<0?0:1);
    bool changed=dir!=d.stickDir;
    d.stickDir=dir;
    if(dir!=-1&&(changed||(d.repeat-=dt)<=0)){
        navigate(dir);
        d.repeat=changed?.38f:.14f;
    }
}
void gamepad_button(int i,bool down){
    auto& d=g.input;
    if(i<0||i>=16||d.padHeld[i]==down)return;
    d.padHeld[i]=down;
    int action=i<DA_COUNT?g.save.controls.buttons[i]:-1;
    if(!down){if(action==DA_ATTACK)d.padAttack=false;return;}
    d.last=Device::Pad;
    if(g.editMode){
        if(i==1){
            if(g.binding>=0){d.cursor=g.binding;g.binding=-1;g.padError=false;}
            else control_action(4);
        }else if(i==10)control_action(3);
        else if(g.editMode<3)control_action(7);
        else if(i==4||i==5)control_action(g.editMode==3?8:7);
        else if(i==3)control_action(5);
        else if(i>=12)navigate(i-12);
        else if(i==0)control_action(40+d.cursor);
        return;
    }
    if(i>=12){navigate(i-12);return;}
    if(g.rosterOpen){
        if(i==0)trigger_action(HA_ROSTER_PICK,d.roster);
        else if(i==1||i==10||action==DA_ROSTER)trigger_action(HA_ROSTER_CLOSE);
        return;
    }
    if(i==11&&(g.state==GS_TITLE||g.state==GS_PAUSE)){control_action(0);return;}
    if(i==10&&(g.state==GS_PLAY||g.state==GS_DIALOGUE||g.state==GS_PAUSE)){
        g.keyPressed[K_CANCEL]=true;return;
    }
    if(g.state==GS_CHEST&&g.chestOpened==1&&g.chestRewardKind==0&&i>=2&&i<=4){
        trigger_action(HA_CHEST_SLOT,i-2);
        return;
    }
    if(g.state==GS_PLAY){
        if(i==11&&!g.tutorialDone)trigger_action(HA_TUTOR_SKIP);
        if(action>=0)field_action(action,false,true);
    }else if(i==0||i==10)g.keyPressed[K_CONFIRM]=true;
    else if(i==1)g.keyPressed[K_CANCEL]=true;
    else if(i==3&&g.state==GS_EQUIP)g.keyPressed[K_S1]=true;
    else if(i==2&&g.state==GS_EQUIP)g.keyPressed[K_BACKSPACE]=true;
}
void mouse_button(int i,bool down,float x,float y){
    auto& d=g.input;
    if(i<0||i>=MOUSE_COUNT)return;
    int action=g.save.controls.mouse[i];
    if(!down){
        d.mouseHeld[i]=false;
        if(action==DA_ATTACK)d.mouseAttack=false;
        return;
    }
    if(i<5&&d.mouseHeld[i])return;
    d.mouseHeld[i]=i<5;
    mouse_move(x,y);
    d.last=Device::Mouse;
    if(i==0){
        for(auto it=g.hits.rbegin();it!=g.hits.rend();++it){
            auto h=*it;
            float dx=x-h.x,dy=y-h.y;
            if(h.circle?dx*dx+dy*dy<=h.w*h.w:dx>=0&&dy>=0&&dx<=h.w&&dy<=h.h){
                trigger_action(h.action,h.arg);
                // The next paint owns the new menu's hit list.
                if(g.state!=GS_PLAY||g.rosterOpen)g.hits.clear();
                return;
            }
        }
    }
    if(g.editMode||g.rosterOpen||g.state!=GS_PLAY){
        if(i==1){
            if(g.editMode)control_action(4);
            else g.keyPressed[K_CANCEL]=true;
        }else if(i>=5)navigate(i-5);
        return;
    }
    field_action(action,true,i<5);
}
