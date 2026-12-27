// Replay the entire campaign with no accelerated damage, keeping rewards
// within a playthrough and resetting progression between seeds.
#include "core.h"
#include <cstdlib>
#include <cstdio>

int main(){
    setenv("GOUZU_SAVE","/dev/null",1);
    int failed=0;
    puts("seed,stage,clear,kills,hits,seconds,hpFraction");
    for(int seed=1;seed<=8;++seed){
        game_init();
        g.rngState*=seed;
        g.save=SaveData();
        g.autoBot=true;
        g.testMode=false;
        for(auto& st:STAGES){
            start_stage(st.id,false,0);
            int frame=0;
            while(g.state!=GS_GAMEOVER && g.state!=GS_CLEAR && frame<60*60*14){
                update_game(1.f/60);
                ++frame;
            }
            if(g.state!=GS_CLEAR) ++failed;
            printf("%d,%d,%d,%d,%d,%.1f,%.4f\n",seed,st.id,int(g.state==GS_CLEAR),
                   int(g.stageKills),g.totalHitsTaken,frame/60.f,g.sharedHp/g.sharedMaxHp);
        }
    }
    return failed?1:0;
}
