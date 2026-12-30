#pragma once
#include "core.h"

// Only linked by the two-player factory lab. Keep regular game saves and
// input devices out of the simulation. Cooldowns live on the existing heroes.
namespace coop {
enum Button : unsigned {Left=1,Right=2,Up=4,Down=8,Attack=16,Dodge=32,Skill=64};
struct Partner {
    float x=0,y=0,stamina=MAX_STAMINA,immune=0,hurt=0,dodge=0,vx=0,vy=0,anim=0;
    int facing=1;
    bool moving=false,dodging=false;
};
inline Partner ally;
inline unsigned input=0;
inline bool localHost=true,waiting=false;
inline int finished=0;

// AI, hits and the original skill/attack routines consult the active actor.
// Scope the change to one call and never update the world a second time.
struct AsPartner {
    int active=g.active;
    void exchange(){
        std::swap(ally.x,g.playerX);std::swap(ally.y,g.playerY);
        std::swap(ally.stamina,g.stamina);
        std::swap(ally.immune,g.dodgeIFrames);std::swap(ally.hurt,g.hurtInvuln);
        std::swap(ally.dodge,g.dodgeT);std::swap(ally.dodging,g.dodging);
        std::swap(ally.vx,g.dodgeVX);std::swap(ally.vy,g.dodgeVY);
        std::swap(ally.facing,g.playerFacing);std::swap(ally.moving,g.playerMoving);
        std::swap(ally.anim,g.playerAnimT);
    }
    AsPartner(){g.active=H_LPY;exchange();}
    ~AsPartner(){exchange();g.active=active;}
    AsPartner(const AsPartner&)=delete;
};
inline void keys(unsigned bits){
    g.keyDown[K_LEFT]=bits&Left;g.keyDown[K_RIGHT]=bits&Right;
    g.keyDown[K_UP]=bits&Up;g.keyDown[K_DOWN]=bits&Down;
    g.keyDown[K_ATTACK]=bits&Attack;
    g.keyPressed[K_DODGE]=bits&Dodge;g.keyPressed[K_S1]=bits&Skill;
}
inline void start(){
    game_init();g.save=SaveData();
    start_stage(2,false,0);
    if(g.state!=GS_PLAY||g.active!=H_QYD||g.waveId!=W_MERC_OUTER)std::abort();
    g.save.screenButtons=false;g.tutorialDone=true;g.fadeBlack=0;
    g.route={};g.redQteCd=3600;g.pickups.clear();
    ally=Partner{};ally.x=g.playerX;ally.y=g.playerY-42;
    input=0;
}
inline int result(){return g.state==GS_GAMEOVER?2:g.beatClearPending?1:0;}
inline void step(unsigned host,unsigned guest){
    if(result())return;
    keys(host);input=guest;
    update_game(1.f/60);
    std::fill_n(g.keyPressed,K_COUNT,false);
}
}
