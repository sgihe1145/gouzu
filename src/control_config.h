// Shared keyboard codes use uppercase ASCII. Escape, arrows, Enter, Shift
// and Tab remain available as fallback controls in both layouts.
static constexpr int BIND_KEYS[]={K_LEFT,K_RIGHT,K_UP,K_DOWN,K_ATTACK,K_S1,K_S2,K_S3,
    K_DODGE,K_QUICK_SWAP,K_SUMMON,K_INTERACT,K_TOGGLE_BTN,K_CANCEL,
    K_SLOT1,K_SLOT2,K_SLOT3,K_SLOT4,K_SLOT5,K_SLOT6,K_SLOT7,K_SLOT8,K_SLOT9};
static constexpr char KEY_DEFAULT[]="ADWSJUIO QLFBP123456789";
constexpr int BIND_COUNT=sizeof(KEY_DEFAULT)-1;
static_assert(sizeof(BIND_KEYS)/sizeof(int)==BIND_COUNT);
struct TouchPoint{int x,y;};
// Slots are physical controls. Values are DeviceAction IDs, stable on disk.
// The same action cannot occupy two slots on the same device.
enum DeviceAction {DA_USE,DA_DODGE,DA_ATTACK,DA_SKILL,DA_SWAP,DA_LINK,
                   DA_SUPPORT,DA_ULT,DA_ROSTER,DA_HUD,DA_COUNT};
constexpr int DEVICE_KEY[DA_COUNT]={K_INTERACT,K_DODGE,K_ATTACK,K_S1,K_QUICK_SWAP,
                                  K_S2,K_SUMMON,K_S3,K_COUNT,K_TOGGLE_BTN};
constexpr const char* DEVICE_NAME[DA_COUNT]={u8"互动",u8"闪避",u8"普攻",u8"第一技能",u8"快切",
    u8"连携",u8"支援",u8"大招",u8"选择队员",u8"屏幕按键"};
constexpr const char* PAD_NAME[]={"A","B","X","Y","LB","RB","LT","RT","L3","R3"};
constexpr const char* MOUSE_NAME[]={u8"左键",u8"右键",u8"中键",u8"侧后",u8"侧前",u8"上滚",u8"下滚"};
constexpr int MOUSE_COUNT=7;
enum class Device {Keys,Pad,Mouse,Touch};
struct DeviceState {
    Device last=Device::Keys;
    bool connected=false,padHeld[16]{},mouseHeld[MOUSE_COUNT]{};
    float lx=0,ly=0,rx=0,ry=0;
    bool padAttack=false,mouseAttack=false,mouseAim=false;
    int cursor=0,roster=0,stickDir=-1;
    float repeat=0;
};
struct Controls {
    int buttons[DA_COUNT]={DA_USE,DA_DODGE,DA_ATTACK,DA_SKILL,DA_SWAP,DA_LINK,DA_SUPPORT,DA_ULT,DA_ROSTER,DA_HUD};
    int mouse[MOUSE_COUNT]={DA_ATTACK,DA_DODGE,DA_LINK,DA_SKILL,DA_ULT,DA_SWAP,DA_SUPPORT};
    template<int N> static bool validMap(const int (&map)[N]){
        bool seen[DA_COUNT]{};
        for(int id:map){
            if(id<0||id>=DA_COUNT||seen[id])return false;
            seen[id]=true;
        }
        return true;
    }
    char keys[BIND_COUNT+1]="ADWSJUIO QLFBP123456789";
    TouchPoint pad[7]={{1167,602},{1036,635},{1069,526},{1171,466},{922,630},{960,500},{1171,370}};
    bool validPad()const{
        constexpr int w[]={63,45,45,45,47,41,84};
        for(int i=0;i<7;i++){
            int x=pad[i].x,y=pad[i].y,h=i==6?36:w[i];
            if(x<560+w[i]||x>1278-w[i]||y<184+h||y>718-h)return false;
            if(x-w[i]<752&&y+h>646)return false;
            for(int j=0;j<i;j++){
                int dx=std::abs(x-pad[j].x),dy=std::abs(y-pad[j].y);
                if(i==6){dx=std::max(0,dx-84);dy=std::max(0,dy-36);}
                int gap=w[j]+(i==6?0:w[i]);
                if(dx*dx+dy*dy<gap*gap)return false;
            }
        }
        return true;
    }
    static bool allowed(int k){
        return k==' ' || (k>='0'&&k<='9') || (k>='A'&&k<='Z'&&k!='M') ||
            (k>0&&k<128&&std::strchr("[];,./-='",k));
    }
    bool validKeys()const{
        for(int i=0;i<BIND_COUNT;i++)if(!allowed(keys[i])||std::strchr(keys+i+1,keys[i]))return false;
        return true;
    }
    int index(int code)const{
        for(int i=0;i<BIND_COUNT;i++)if(keys[i]==code)return i;
        return -1;
    }
};
std::string key_name(int action);
bool bind_input(int code,bool down);
void control_action(int arg);

// Controller indices are shared by the SDL and Android adapters.
// Face buttons A/B/X/Y, LB/RB/LT/RT, L3/R3, Start/Select, Up/Down/Left/Right.
void gamepad_button(int index,bool down);
void gamepad_axes(float lx,float ly,float rx,float ry);
void gamepad_connected(bool connected);
void mouse_move(float x,float y);
void mouse_button(int index,bool down,float x,float y);
void release_inputs();
void touch_used();
std::string action_prompt(int key);
bool device_aim(float& x,float& y);
