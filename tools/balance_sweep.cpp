// Replay the entire campaign with no accelerated damage, keeping rewards
// within a playthrough and resetting progression between seeds.
#include "core.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
int main(int argc,char** argv){
    setenv("GOUZU_SAVE","/dev/null",1);
    bool quick=false,retry=false;int route=0;
    for(int i=1;i<argc;++i){
        if(!strcmp(argv[i],"--quick-only"))quick=true;
        else if(!strcmp(argv[i],"--retry"))retry=true;
        else if(!strcmp(argv[i],"--skill"))route=1;
        else if(!strcmp(argv[i],"--guard"))route=2;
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
            if(route){
                int skill[]={TAL_SKILL_DMG,TAL_DODGE_IFRAME,TAL_QTE_WINDOW,TAL_HP,TAL_DODGE_CD};
                int guard[]={TAL_HP,TAL_DODGE_CD,TAL_DODGE_IFRAME,TAL_QTE_WINDOW,TAL_SKILL_DMG};
                for(int i=0;i<TAL_COUNT;i++){
                    int id=route==1?skill[i]:guard[i];
                    g.save.trained[id]+=std::min(g.save.unspent(),TALENTS[id].maxLv-talent_lv(id));
                }
                int attack[]={8,12,13,1,0,4,3};
                int support[]={9,14,10,7,6,2,0};
                int slot=0;
                for(int i=0;i<7&&slot<3;i++){
                    int id=route==1?attack[i]:support[i];
                    if(accessory_owned(id))equip_accessory_slot(slot++,id);
                }
            }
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
