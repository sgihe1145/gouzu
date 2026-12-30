// Run on a desktop without a physical pad attached, using SDL 2.0.14+.
// c++ -std=c++17 -I src tools/sdl_input_test.cpp $(pkg-config --cflags --libs sdl2) -o /tmp/test-sdl
#include <array>
#include <cstdio>
#include <cstdlib>

static bool connected;
static int connections;
static int pressed[16],released[16];
static std::array<float,4> axes;

static void gamepad_connected(bool on){connected=on;if(on)++connections;}
static void gamepad_button(int i,bool on){(on?pressed[i]:released[i])++;}
static void gamepad_axes(float lx,float ly,float rx,float ry){axes={lx,ly,rx,ry};}

#include "desktop_input.h"

static void require(bool value,const char* what) {
    if(!value){
        std::fprintf(stderr,"FAIL %s (SDL: %s)\n",what,SDL_GetError());
        std::exit(1);
    }
}
int main(){
    using namespace desktop_input;
    require(mouse_index(1)==0 && mouse_index(3)==1 && mouse_index(2)==2 &&
            mouse_index(8)==3 && mouse_index(9)==4 && mouse_index(0)==-1,"mouse buttons");
#ifdef _WIN32
    require(mouse_index(4)==3 && mouse_index(5)==4,"Win32 X buttons");
#endif
    Controller pad;
    require(pad.init(),"controller subsystem");
    require(!SDL_WasInit(SDL_INIT_VIDEO),"no SDL window");
    require(!connected,"disconnect physical controllers before running");
    auto attach=[&](){
        int i=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
            SDL_CONTROLLER_AXIS_MAX,SDL_CONTROLLER_BUTTON_MAX,0);
        require(i>=0&&SDL_IsGameController(i),"virtual gamepad");
        pad.poll(true);
        require(connected,"hotplug");
        return i;
    };
    int index=attach();
    SDL_Joystick* joy=SDL_JoystickOpen(index);
    require(joy!=nullptr,"open");
    auto push=[&](int b,int value){require(SDL_JoystickSetVirtualButton(joy,b,value)==0,"set button");};
    auto axis=[&](int a,int value){require(SDL_JoystickSetVirtualAxis(joy,a,value)==0,"set axis");};
    const int buttons[]={SDL_CONTROLLER_BUTTON_A,SDL_CONTROLLER_BUTTON_B,
        SDL_CONTROLLER_BUTTON_X,SDL_CONTROLLER_BUTTON_Y,
        SDL_CONTROLLER_BUTTON_LEFTSHOULDER,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
        -1,-1,SDL_CONTROLLER_BUTTON_LEFTSTICK,SDL_CONTROLLER_BUTTON_RIGHTSTICK,
        SDL_CONTROLLER_BUTTON_START,SDL_CONTROLLER_BUTTON_BACK,SDL_CONTROLLER_BUTTON_DPAD_UP,
        SDL_CONTROLLER_BUTTON_DPAD_DOWN,SDL_CONTROLLER_BUTTON_DPAD_LEFT,SDL_CONTROLLER_BUTTON_DPAD_RIGHT};
    for(int i=0;i<16;i++){
        if(buttons[i]<0)continue;
        push(buttons[i],1);pad.poll(true);pad.poll(true);
        require(pressed[i]==1 && !released[i],"press once");
        push(buttons[i],0);pad.poll(true);
        require(released[i]==1,"release once");
    }
    for(int i:{6,7}){
        int trigger=i==6?SDL_CONTROLLER_AXIS_TRIGGERLEFT:SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
        axis(trigger,30000);pad.poll(true);
        axis(trigger,-5000);pad.poll(true);
        require(pressed[i]==1 && !released[i],"trigger hysteresis");
        axis(trigger,-32768);pad.poll(true);
        require(released[i]==1,"trigger released");
    }
    axis(0,32767);axis(1,-16384);axis(2,-32768);axis(3,16384);pad.poll(true);
    require(axes[0]>.99f && axes[1]==-.5f && axes[2]==-1.f && axes[3]>.49f,"both sticks");
    for(int i=0;i<4;++i)axis(i,0);
    pad.poll(true);
    require(axes==std::array<float,4>{},"sticks centered");
    push(buttons[0],1);SDL_JoystickUpdate();
    push(buttons[0],0);SDL_JoystickUpdate();
    pad.poll(true);
    require(pressed[0]==2 && released[0]==2,"tap between ticks");
    push(buttons[2],1);axis(0,32767);pad.poll(false);pad.poll(true);
    require(pressed[2]==1 && axes[0]==0,"ignore background input until neutral");
    push(buttons[2],0);axis(0,0);pad.poll(true);
    push(buttons[2],1);axis(0,32767);pad.poll(true);
    require(pressed[2]==2&&axes[0]==1,"re-arm after refocus");
    SDL_JoystickClose(joy);
    require(SDL_JoystickDetachVirtual(index)==0,"detach");pad.poll(true);
    require(!connected,"disconnected");
    index=attach();
    require(connections==2,"reconnect");
    SDL_JoystickDetachVirtual(index);
    pad.shutdown();
    require(!connected,"shutdown");
    puts("SDL PASS: mouse map, 16 buttons, analog sticks, triggers, tap, focus and hotplug");
}
