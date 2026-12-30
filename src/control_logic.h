// The editor operates on a draft. Leaving without Save preserves both
// the live hit areas and the last successfully saved bindings.
std::string key_name(int key){
    for(int i=0;i<BIND_COUNT;i++)if(BIND_KEYS[i]==key)
        return g.save.controls.keys[i]==' '?u8"空格":std::string(1,g.save.controls.keys[i]);
    return "";
}
void control_action(int arg){
    if(g.state!=GS_PAUSE && g.state!=GS_TITLE)return;
    if(arg==0){
        if(g.editMode)return;
        g.draft=g.save.controls;
        g.editMode=2;
#ifndef __ANDROID__
        g.editMode=1;
#endif
        if(g.input.last==Device::Pad)g.editMode=3;
        if(g.input.last==Device::Mouse)g.editMode=4;
        std::fill_n(g.keyDown,K_COUNT,false);
        std::fill_n(g.keyPressed,K_COUNT,false);
    }else if(!g.editMode)return;
    else if(arg==1||arg==2||arg==7||arg==8)g.editMode=arg>2?arg-4:arg;
    else if(arg>=40&&arg<40+DA_COUNT&&g.editMode>=3){
        int count=g.binding>=0?DA_COUNT:g.editMode==3?DA_COUNT:MOUSE_COUNT;
        int id=arg-40;
        if(id>=count)return;
        int* map=g.editMode==3?g.draft.buttons:g.draft.mouse;
        if(g.binding<0){
            g.binding=id;
            g.input.cursor=map[id];
        }else{
            int n=g.editMode==3?DA_COUNT:MOUSE_COUNT;
            for(int i=0;i<n;i++)if(map[i]==id){map[i]=map[g.binding];break;}
            map[g.binding]=id;
            g.input.cursor=g.binding;
            g.binding=-1;
        }
        return;
    }
    else if(arg==3||arg==4){
        if(arg==3){g.save.controls=g.draft;write_save(g.save);}
        g.editMode=0;
    }else if(arg==5){
        if(g.editMode==1)std::copy_n(KEY_DEFAULT,BIND_COUNT,g.draft.keys);
        else if(g.editMode==2)std::copy_n(Controls().pad,7,g.draft.pad);
        else if(g.editMode==3)std::copy_n(Controls().buttons,DA_COUNT,g.draft.buttons);
        else std::copy_n(Controls().mouse,MOUSE_COUNT,g.draft.mouse);
    }else if(arg==6 && g.editMode==2 && g.binding>=0 && g.binding<7){
        Controls next=g.draft;
        next.pad[g.binding]={int(g.mouseX),int(g.mouseY)};
        if(!next.validPad()){g.padError=true;return;}
        g.draft=next;
    }else if(g.editMode<3 && arg>=10 && arg<10+(g.editMode==1?BIND_COUNT:7)){
        g.binding=g.binding==arg-10?-1:arg-10;g.padError=false;return;
    }
    g.input.cursor=0;g.binding=-1;g.padError=false;
}
bool bind_input(int code,bool down){
    if(down)g.input.last=Device::Keys;
    if(g.editMode){
        if(!down)return true;
        if(code==27){control_action(4);return true;}
        if(g.editMode==1 && g.binding>=0 && g.binding<BIND_COUNT){
            if(!Controls::allowed(code)){g.padError=true;return true;}
            int other=g.draft.index(code);
            if(other>=0)std::swap(g.draft.keys[other],g.draft.keys[g.binding]);
            else g.draft.keys[g.binding]=char(code);
            g.binding=-1;g.padError=false;
        }
        return true;
    }
    int index=g.save.controls.index(code);
    if(index<0)return false;
    int k=BIND_KEYS[index];
    if(down&&!g.keyDown[k])g.keyPressed[k]=true;
    g.keyDown[k]=down;
    if(code==' ' && g.state!=GS_PLAY && k==K_DODGE){
        if(down&&!g.keyDown[K_CONFIRM])g.keyPressed[K_CONFIRM]=true;
        g.keyDown[K_CONFIRM]=down;
    }
    return true;
}
