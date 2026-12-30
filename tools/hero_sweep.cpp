// Compare isolated normal attacks and a 20-second rotation on one stationary
// non-boss target. No combos, upgrades, accelerated bot, weather or enemy shots.
#include "core.h"
#include <cstdlib>
#include <cstdio>
int main(){
    setenv("GOUZU_SAVE","/dev/null",1);
    puts("hero,stage,normalDPS,rotationDPS");
    for(int id=0;id<HERO_COUNT;++id){
        if(id==H_LHX)continue;
        for(int stage:{2,TOWERS}){
            double damage[2]{};
            for(int mode:{0,1})for(int seed=1;seed<=8;seed++){
                game_init();g.rngState*=seed;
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
            printf("%s,%d,%.2f,%.2f\n",HEROES[id].name.c_str(),stage,damage[0]/160,damage[1]/160);
        }
    }
}
