// Shared keyboard codes use uppercase ASCII. Escape, arrows, Enter, Shift
// and Tab remain available as fallback controls in both layouts.
static constexpr int BIND_KEYS[]={K_LEFT,K_RIGHT,K_UP,K_DOWN,K_ATTACK,K_S1,K_S2,K_S3,
    K_DODGE,K_QUICK_SWAP,K_SUMMON,K_INTERACT,K_TOGGLE_BTN,K_CANCEL,
    K_SLOT1,K_SLOT2,K_SLOT3,K_SLOT4,K_SLOT5,K_SLOT6,K_SLOT7,K_SLOT8,K_SLOT9};
static constexpr char KEY_DEFAULT[]="ADWSJUIO QLFBP123456789";
constexpr int BIND_COUNT=sizeof(KEY_DEFAULT)-1;
static_assert(sizeof(BIND_KEYS)/sizeof(int)==BIND_COUNT);
struct TouchPoint{int x,y;};
struct Controls {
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
