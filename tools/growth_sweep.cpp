// Compare isolated normal attacks and a 20-second rotation on one stationary
// non-boss target. No combos, accelerated bot, weather or enemy shots.
#include "core.h"
#include <cstdlib>
#include <cstdio>
int main(){
    setenv("GOUZU_SAVE","/dev/null",1);
    puts("hero,stage,build,normalDPS,rotationDPS");
    for(int id=0;id<HERO_COUNT;++id){
        if(id==H_LHX)continue;
        for(int kit=0;kit<5;kit++){
            int stage=kit==0?2:kit==1?PART_TWO+4:TOWERS+3;
            double damage[2]{};
            for(int mode:{0,1})for(int seed=1;seed<=8;seed++){
                game_init();g.rngState*=seed;g.testMode=false;
                g.save=SaveData();g.save.unlockedStage=stage;
                if(kit==1){
                    g.save.equipSlots[0]=ACC_WHISTLE;g.save.equipSlots[1]=ACC_BRACER;
                    g.save.trained[TAL_SKILL_DMG]=2;
                }else if(kit==3){
                    g.save.equipSlots[0]=ACC_CRYSTAL;g.save.equipSlots[1]=ACC_MIRROR;
                    g.save.equipSlots[2]=ACC_THUNDER;g.save.trained[TAL_SKILL_DMG]=6;
                }else if(kit==4){
                    g.save.equipSlots[0]=ACC_ICE;g.save.equipSlots[1]=ACC_SCALE;
                    g.save.equipSlots[2]=ACC_CREST;g.save.trained[TAL_HP]=5;g.save.trained[TAL_QTE_WINDOW]=3;
                }
                start_stage(stage,false,0);g.state=GS_PLAY;g.closeDelay=99;g.props.clear();
                g.heroLocked=false;g.rosterCount=1;g.roster[0]=g.active=id;g.activeSlot=0;
                g.playerX=ARENA_X;g.playerY=206;g.enemies.clear();
                auto& e=spawn_enemy(ET_HEAVY,ARENA_X+38,206);
                e.hp=e.maxHp=10000;e.defense=.1f;e.spawnT=0;
                for(int f=0;f<1200;f++){
                    g.hitstop=0;g.redQteCd=100;
                    g.enemies.front().stunT=1;g.enemies.front().x=ARENA_X+38;g.enemies.front().y=206;
                    g.playerX=ARENA_X;g.playerY=206;
                    if(mode){
                        if(f%60==0)cast_skill(0);
                        if(f==120)cast_skill(2);
                    }
                    basic_attack();update_game(1.f/60);
                    if(g.state!=GS_PLAY||g.enemies.empty()||!g.enemies.front().alive)return 2;
                }
                damage[mode]+=10000-g.enemies.front().hp;
            }
            printf("%s,%d,%d,%.2f,%.2f\n",HEROES[id].name.c_str(),stage,kit,damage[0]/160,damage[1]/160);
        }
    }
}
