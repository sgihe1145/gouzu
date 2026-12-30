#pragma once

// GTK owns the window and event loop. SDL supplies standardized controller
// mappings (including hotplug) without initializing a second video backend.
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <algorithm>
#include <cmath>

namespace desktop_input {
inline int mouse_index(unsigned button) {
    switch(button) {
        case 1: return 0; // primary
        case 3: return 1; // secondary
        case 2: return 2; // middle
#ifdef _WIN32
        case 4: return 3;
        case 5: return 4;
#endif
        case 8: return 3;
        case 9: return 4;
        default: return -1;
    }
}

class Controller {
    SDL_GameController* device = nullptr;
    SDL_JoystickID instance = -1;
    bool initialized = false;
    bool held[16]{};
    Sint16 sticks[4]{};
    bool waitNeutral[2]{};

    void detach() {
        if(!device)return;
        gamepad_connected(false);
        SDL_GameControllerClose(device);
        device=nullptr;
        instance=-1;
        std::fill_n(held,16,false);
        std::fill_n(sticks,4,Sint16(0));
        waitNeutral[0]=waitNeutral[1]=false;
    }
    void attach() {
        const int count=SDL_NumJoysticks();
        for(int i=0;i<count;++i){
            if(!SDL_IsGameController(i))continue;
            device=SDL_GameControllerOpen(i);
            if(!device)continue;
            instance=SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(device));
            gamepad_connected(true);
            return;
        }
    }
    void button(int i,bool down,bool focused) {
        if(held[i]==down)return;
        held[i]=down;
        if(focused)gamepad_button(i,down);
    }
    void trigger(int i,Sint16 value,bool focused) {
        // Hysteresis prevents a partially pressed trigger from double casting.
        button(i,value>(held[i]?10500:17000),focused);
    }
    static float unit(Sint16 n) {return n<0?n/32768.f:n/32767.f;}

public:
    bool init(){
        SDL_SetMainReady();
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
#ifdef _WIN32
        SDL_SetHint(SDL_HINT_JOYSTICK_THREAD,"1");
#endif
        initialized=SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER)==0;
        if(initialized)attach();
        return initialized;
    }
    void shutdown(){
        if(!initialized)return;
        detach();
        SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
        initialized=false;
    }
    void poll(bool focused){
        if(!initialized)return;
        static constexpr SDL_GameControllerButton keys[]={
            SDL_CONTROLLER_BUTTON_A,SDL_CONTROLLER_BUTTON_B,SDL_CONTROLLER_BUTTON_X,
            SDL_CONTROLLER_BUTTON_Y,SDL_CONTROLLER_BUTTON_LEFTSHOULDER,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
            SDL_CONTROLLER_BUTTON_INVALID,SDL_CONTROLLER_BUTTON_INVALID,
            SDL_CONTROLLER_BUTTON_LEFTSTICK,SDL_CONTROLLER_BUTTON_RIGHTSTICK,
            SDL_CONTROLLER_BUTTON_START,SDL_CONTROLLER_BUTTON_BACK,
            SDL_CONTROLLER_BUTTON_DPAD_UP,SDL_CONTROLLER_BUTTON_DPAD_DOWN,
            SDL_CONTROLLER_BUTTON_DPAD_LEFT,SDL_CONTROLLER_BUTTON_DPAD_RIGHT
        };
        SDL_Event event;
        // Preserve taps that begin and end in the same GTK frame.
        while(SDL_PollEvent(&event)){
            if(event.type==SDL_CONTROLLERDEVICEADDED&&!device)attach();
            if(!device)continue;
            if(event.type==SDL_CONTROLLERDEVICEREMOVED&&event.cdevice.which==instance){
                detach();
                attach();
            }else if((event.type==SDL_CONTROLLERBUTTONDOWN||event.type==SDL_CONTROLLERBUTTONUP)
                     &&event.cbutton.which==instance){
                for(int i=0;i<16;++i)if(keys[i]==event.cbutton.button)
                    button(i,event.type==SDL_CONTROLLERBUTTONDOWN,focused);
            }else if(event.type==SDL_CONTROLLERAXISMOTION&&event.caxis.which==instance){
                if(event.caxis.axis==SDL_CONTROLLER_AXIS_TRIGGERLEFT)trigger(6,event.caxis.value,focused);
                if(event.caxis.axis==SDL_CONTROLLER_AXIS_TRIGGERRIGHT)trigger(7,event.caxis.value,focused);
            }
        }
        if(!device)return;
        if(!SDL_GameControllerGetAttached(device)){detach();attach();return;}
        // Reconcile the current device state even if the OS dropped a release.
        for(int i=0;i<16;++i)if(keys[i]!=SDL_CONTROLLER_BUTTON_INVALID)
            button(i,SDL_GameControllerGetButton(device,keys[i])!=0,focused);
        trigger(6,SDL_GameControllerGetAxis(device,SDL_CONTROLLER_AXIS_TRIGGERLEFT),focused);
        trigger(7,SDL_GameControllerGetAxis(device,SDL_CONTROLLER_AXIS_TRIGGERRIGHT),focused);
        bool moved=false;
        for(int i=0;i<4;i+=2){
            Sint16 x=SDL_GameControllerGetAxis(device,SDL_GameControllerAxis(i));
            Sint16 y=SDL_GameControllerGetAxis(device,SDL_GameControllerAxis(i+1));
            if(!focused||waitNeutral[i/2]){
                waitNeutral[i/2]=std::hypot(float(x),float(y))>6000;
                x=y=0;
            }
            if(sticks[i]!=x||sticks[i+1]!=y)moved=true;
            sticks[i]=x;sticks[i+1]=y;
        }
        if(focused&&moved)
            gamepad_axes(unit(sticks[0]),unit(sticks[1]),unit(sticks[2]),unit(sticks[3]));
    }
};
}
