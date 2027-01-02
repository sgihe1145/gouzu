#pragma once
#include "core.h"
#include "music_player.h"
#ifdef GOUZU_RAID
#include "../raid/control.h"
#endif

namespace score {
inline Mix chapter(int stage,int scene,int dialogue){
    if(stage==6||stage==INTERLUDE+5||scene==SC_MORNING)return {Bell};
    if(stage==0)return {Rain};
    if(stage==1)return {Club};
    if(stage==2||stage==3)return {Stairs};
    if(stage<INTERLUDE){
        if(dialogue==DLG_LIU_LAST||dialogue==DLG_AFTER_ERASE||scene==SC_DAWN)return {Erase};
        return stage==5?Mix{Erase}:Mix{King};
    }
    if(stage<PART_TWO){
        if(stage==INTERLUDE+2)return {Lost};
        if(stage==INTERLUDE+4)return {Reverse};
        return {Highway};
    }
    if(stage<PART_THREE){
        if(scene==SC_SKYBRIDGE||stage==PART_THREE-1)return {Lost};
        return {Mist};
    }
    if(stage<MANOR)return {Lost};
    if(stage>=MANOR+7)return {Cocoon};
    return stage>=MANOR+3?Mix{Snow}:Mix{Pine};
}
inline Mix boss(int id){
    switch(id){
        case BOSS_ZHANG_1:case BOSS_WYVERN:return {Dragon,1};
        case BOSS_ZHANG_2:return {Dragon,3};
        case BOSS_REN_1:case BOSS_REN_2:case BOSS_REN_3:case BOSS_REN_4:
            return {King,std::min(3,id-BOSS_REN_1+1)};
        case BOSS_HUO:return {Hunt,2};
        case BOSS_REMNANT:return {Reverse,3};
        case BOSS_OPTIC_GUARD:return {Twin,2};
        case BOSS_BLIND_BEAST:return {Dust,3};
        case BOSS_ZHANG_CAVE:return {Mirror,1};
        case BOSS_ZHANG_GLACIER:return {Mirror,3};
        case BOSS_LINLI_1:return {Thunder,1};
        case BOSS_LINLI_2:return {Thunder,3};
        default:return {Chase,2};
    }
}
inline Mix wave(int id){
    switch(id){
        case W_MERC_OUTER:case W_HALL_HORDE:case W_HALL_TURRETS:
        case W_HEAVY_1:case W_HEAVY_2:case W_HEAVY_3:return {Foundry,id>=W_HEAVY_1?2:1};
        case W_HOUNDS:return {Hunt,1};
        case W_IRON_ALLEY:return {Twin,1};
        case W_LIGHT_25:case W_LIGHT_28:return {Light,1};
        case W_DARK_11:case W_DARK_22:return {Dust,1};
        case W_SPILLWAY:case W_BOUNTY:case W_EAST_PINE:
        case W_MANOR_ESCAPE:case W_HELIPAD:return {Rescue,1};
        case W_GLACIER_ELITES:return {Thunder,1};
        default:return {Chase,1};
    }
}
inline Mix cinematic(int id){
    switch(id){
        case FX_LEIYIN:return {Chase,2};
        case FX_LASER_TRAP:case FX_BRONZE_GATE:return {Foundry,2};
        case FX_WIND_FIRE:case FX_ZHANG_SLASH:return {Dragon,3};
        case FX_GUNGNIR:case FX_ERASE:return {Erase};
        case FX_TIME_ZERO:return {Reverse,3};
        case FX_DAWN:return {Bell};
        default:return {Rain};
    }
}
// Called on the game thread only. The audio callback never reads gameplay
// objects, including the guest's replicated world.
inline Mix sceneMix(const Game& game){
#ifdef GOUZU_RAID
    if(raid::active){
        if(!raid::fighting())return {Lobby};
        auto& w=raid::room->world;
        if(w.victory)return {w.victory==1?Clear:Defeat};
        if(w.enhanced&&w.chapter>1){
            auto m=boss(w.phaseId());
            m.duck=raid::room->paused||w.cut>63;
            return m;
        }
        return {Raid,w.phase(),raid::room->paused};
    }
#endif
    switch(game.state){
        case GS_TITLE:case GS_CHAPTERS:case GS_HELP:case GS_EQUIP:return {Rain};
        case GS_ENDING:return {Cocoon};
        case GS_CREDITS:return {Credits};
        case GS_GAMEOVER:return {Defeat};
        case GS_CLEAR:case GS_CHEST:return {Clear};
        case GS_FX:return cinematic(game.fxId);
        case GS_PLAY:
            if(!game.route.walkIn){
                if(game.bossActive)return boss(game.bossPhaseId);
                if(game.curBeat&&game.curBeat->kind==BEAT_BOSS)return boss(game.curBeat->bossId);
                if(game.curBeat&&game.curBeat->kind==BEAT_WAVE)return wave(game.curBeat->waveId);
                if(game.waveId>=0)return wave(game.waveId);
            }
            break;
        default:break;
    }
    return chapter(game.stageIdx,game.sceneId,game.dlgId);
}
}
