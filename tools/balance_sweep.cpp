// Replay the entire campaign with no accelerated damage, keeping rewards
// within a playthrough and resetting progression between seeds.
#include "core.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
int main(int argc,char** argv){
    setenv("GOUZU_SAVE","/dev/null",1);
    bool quick=false,retry=false;
    for(int i=1;i<argc;++i){
        if(!strcmp(argv[i],"--quick-only"))quick=true;
        else if(!strcmp(argv[i],"--retry"))retry=true;
        else return 2;
    }
    int failed=0;
    puts("seed,stage,clear,kills,hits,seconds,hpFraction");
    for(int seed=1;seed<=8;++seed){
        game_init();
        g.rngState*=seed;
        g.save=SaveData();
        g.autoBot=true;
        g.quickBot=quick;
        g.testMode=false;
        for(auto& st:STAGES){
            start_stage(st.id,false,0);
            int frame=0;
            while(g.state!=GS_GAMEOVER && g.state!=GS_CLEAR && frame<60*60*14){
                update_game(1.f/60);
                ++frame;
            }
            printf("%d,%d,%d,%d,%d,%.1f,%.4f\n",seed,st.id,int(g.state==GS_CLEAR),
                   int(g.stageKills),g.totalHitsTaken,frame/60.f,g.sharedHp/g.sharedMaxHp);
            // Keep first-attempt failures visible in the CSV. Use the actual
            // game-over action and log the retry separately before continuing.
            if(retry && g.state==GS_GAMEOVER){
                trigger_action(HA_RETRY_BEAT);
                int extra=0;
                while(g.state!=GS_GAMEOVER && g.state!=GS_CLEAR && extra<60*60*14){
                    update_game(1.f/60);
                    ++extra;
                }
                fprintf(stderr,"retry seed=%d stage=%d clear=%d seconds=%.1f hpFraction=%.4f\n",
                        seed,st.id,int(g.state==GS_CLEAR),extra/60.f,g.sharedHp/g.sharedMaxHp);
            }
            if(g.state!=GS_CLEAR) ++failed;
        }
    }
    return failed?1:0;
}
