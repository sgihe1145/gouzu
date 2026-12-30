// Included by android_main.cpp. Only the render thread dispatches game actions.
// Android may report one control as both an analog axis and a digital key.
namespace android_input {
enum class Kind { Touch, Key, PadKey, PadMotion, Mouse, MouseKey, Added, Removed };
struct Event {
    Kind kind;
    int device=0, action=0, code=0;
    float x=0, y=0, rx=0, ry=0, lt=0, rt=0, hatX=0, hatY=0, scroll=0;
};
static std::vector<Event> messages;
static int padId=-1, mouseId=-1;
static int buttons=0, axes=0, mouseMask=0, mouseKeys=0;
static float lastX=0, lastY=0, wheel=0;
static std::vector<int> controllers;
static bool has_pad(int id){
    return std::find(controllers.begin(),controllers.end(),id)!=controllers.end();
}
static void set_pad(int id){
    if(id==padId)return;
    if(padId!=-1)gamepad_connected(false);
    padId=id;
    buttons=axes=0;
    if(id!=-1)gamepad_connected(true);
}
static void device(const Event& m){
    if(m.kind==Kind::Added){
        if(!has_pad(m.device))controllers.push_back(m.device);
        if(padId==-1)set_pad(m.device);
    }else{
        controllers.erase(std::remove(controllers.begin(),controllers.end(),m.device),controllers.end());
        if(m.device==padId)set_pad(controllers.empty()?-1:controllers.front());
        if(m.device==mouseId){
            for(int i=0;i<5;++i)if((mouseMask|mouseKeys)&(1<<i))mouse_button(i,false,lastX,lastY);
            mouseId=-1;mouseMask=mouseKeys=0;wheel=0;
        }
    }
}
static int pad_key(int code,bool fromPad){
    switch(code){
        case AKEYCODE_BUTTON_A:return 0;
        case AKEYCODE_BUTTON_B:return 1;
        case AKEYCODE_BUTTON_X:return 2;
        case AKEYCODE_BUTTON_Y:return 3;
        case AKEYCODE_BUTTON_L1:return 4;
        case AKEYCODE_BUTTON_R1:return 5;
        case AKEYCODE_BUTTON_L2:return 6;
        case AKEYCODE_BUTTON_R2:return 7;
        case AKEYCODE_BUTTON_THUMBL:return 8;
        case AKEYCODE_BUTTON_THUMBR:return 9;
        case AKEYCODE_BUTTON_START:return 10;
        case AKEYCODE_BUTTON_SELECT:return 11;
        case AKEYCODE_DPAD_CENTER:return fromPad?0:-1;
        case AKEYCODE_DPAD_UP:case AKEYCODE_DPAD_DOWN:
        case AKEYCODE_DPAD_LEFT:case AKEYCODE_DPAD_RIGHT:
            return fromPad?12+code-AKEYCODE_DPAD_UP:-1;
        default:return -1;
    }
}
static void pad(const Event& m){
    if(!has_pad(m.device))controllers.push_back(m.device);
    if(padId!=m.device){
        // Do not let idle reports from another controller steal the active stick.
        if(padId!=-1 && (m.kind!=Kind::PadKey || m.action!=AKEY_EVENT_ACTION_DOWN))return;
        set_pad(m.device);
    }
    const int old=buttons|axes;
    if(m.kind==Kind::PadKey){
        if(m.action==AKEY_EVENT_ACTION_DOWN)buttons|=1<<m.code;
        else buttons&=~(1<<m.code);
    }else if(m.action==AMOTION_EVENT_ACTION_CANCEL){
        buttons=axes=0;
        gamepad_axes(0,0,0,0);
    }else{
        gamepad_axes(m.x,m.y,m.rx,m.ry);
        auto threshold=[](int button,float value){
            int bit=1<<button;
            if(value>=.55f)axes|=bit;
            if(value<=.35f)axes&=~bit;
        };
        threshold(6,m.lt);threshold(7,m.rt);
        threshold(12,-m.hatY);threshold(13,m.hatY);
        threshold(14,-m.hatX);threshold(15,m.hatX);
    }
    const int held=buttons|axes;
    for(int i=0;i<16;i++)if((old^held)&(1<<i))gamepad_button(i,(held&(1<<i))!=0);
}
static void mouse(const Event& m){
    mouseId=m.device;
    int old=mouseMask|mouseKeys;
    bool inside=true;
    if(m.kind==Kind::MouseKey){
        if(m.action==AKEY_EVENT_ACTION_DOWN)mouseKeys|=1<<m.code;
        else mouseKeys&=~(1<<m.code);
    }else{
        float x=0,y=0;
        inside=to_design(m.x,m.y,x,y);
        if(inside){lastX=x;lastY=y;mouse_move(x,y);}
        mouseMask=m.code&31;
        if(m.action==AMOTION_EVENT_ACTION_CANCEL){mouseMask=mouseKeys=0;wheel=0;}
        else if(m.action==AMOTION_EVENT_ACTION_DOWN && mouseMask==0)mouseMask=1;
        else if(m.action==AMOTION_EVENT_ACTION_UP)mouseMask=0;
        if(inside && m.action==AMOTION_EVENT_ACTION_SCROLL){
            wheel+=m.scroll;
            if(std::fabs(wheel)>=.95f){
                int b=wheel>0?5:6;
                mouse_button(b,true,x,y);
                mouse_button(b,false,x,y);
                wheel=0;
            }
        }
    }
    int held=mouseMask|mouseKeys;
    for(int i=0;i<5;i++)if((old^held)&(1<<i)){
        bool down=(held&(1<<i))!=0;
        if(inside||!down)mouse_button(i,down,lastX,lastY);
    }
}
}
