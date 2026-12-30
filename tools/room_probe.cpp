// Feasibility probe only. No render loop, actual player connections or save writes.
// Pass a trace path to compare the same script across different compilers.
#include "core.h"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <numeric>

static void trace(const char* path){
    std::ofstream out(path);
    out<<std::setprecision(9)<<"stage,beat,tick,state,current_beat,hp,x,y,enemies,projectiles,first_enemy_hp,first_enemy_x,rng\n";
    game_init();
    for(const auto& stage:STAGES){
        for(int beat=0;beat<int(stage.beats.size());beat++){
            auto kind=stage.beats[beat].kind;
            if(kind!=BEAT_WAVE&&kind!=BEAT_BOSS)continue;
            // Each arena starts clean. Script does not read previous outcomes.
            int id=stage.id;
            g=Game();
            g.rngState=0x9E3779B97F4A7C15ULL;
            start_stage(id,false,beat);
            g.tutorialDone=true;
            for(int tick=0;tick<600;++tick){
                g.keyDown[K_RIGHT]=tick<60;
                g.keyDown[K_ATTACK]=tick>=30;
                g.keyPressed[K_S1]=tick==115;
                g.keyPressed[K_DODGE]=tick==200;
                g.keyPressed[K_S3]=tick==315;
                update_game(1.f/60);
                std::fill_n(g.keyPressed,K_COUNT,false);
                auto e=g.enemies.empty()?nullptr:&g.enemies.front();
                out<<id<<','<<beat<<','<<tick<<','<<int(g.state)<<','<<g.beatIdx<<','<<g.sharedHp<<','<<g.playerX<<','<<g.playerY<<','
                   <<g.enemies.size()<<','<<g.projs.size()<<','<<(e?e->hp:0)<<','<<(e?e->x:0)<<','<<g.rngState<<'\n';
            }
        }
    }
    if(!out)std::exit(2);
}
struct Stats {
    std::vector<int> bytes;
    int mobs=0,shots=0,zones=0,over=0,solo=0;
    void sample(){
        int n=g.enemies.size(),p=g.projs.size(),z=g.zones.size();
        // Explicit budget, NOT a complete serialized state. 32 for room,
        // 2 x 48 for players. Static props and cosmetic effects are local.
        int b=32+2*48+32*n+20*p+20*z+8*int(g.pickups.size());
        bytes.push_back(b);
        mobs=std::max(mobs,n);shots=std::max(shots,p);zones=std::max(zones,z);
        over+=b>1100;
        int available=0;
        for(int i=0;i<g.rosterCount;i++)available+=hero_usable(g.roster[i]);
        solo+=available<2||g.heroLocked;
    }
    void report(int id){
        if(bytes.empty()){printf("%d,0,0,0,0,0,0,0,0,0\n",id);return;}
        std::sort(bytes.begin(),bytes.end());
        printf("%d,%zu,%d,%d,%d,%d,%.1f,%d,%d,%d\n",id,bytes.size(),solo,mobs,shots,zones,
          std::accumulate(bytes.begin(),bytes.end(),0.)/bytes.size(),
          bytes[(bytes.size()*95-1)/100],bytes.back(),over);
    }
};
int main(int argc,char** argv){
    setenv("GOUZU_SAVE","/dev/null",1);
    if(argc==2){trace(argv[1]);return 0;}
    using Clock=std::chrono::steady_clock;
    int cleared=0,total=0;
    Stats all;
    std::vector<int> times;
    std::vector<Stats> stages;
    for(int seed=1;seed<=8;seed++){
        game_init();g.rngState*=seed;g.save=SaveData();
        g.autoBot=true;g.testMode=false;
        stages.resize(STAGES.size());
        for(auto& st:STAGES){
            start_stage(st.id,false,0);
            for(int f=0;f<60*60*14&&g.state!=GS_CLEAR&&g.state!=GS_GAMEOVER;f++){
                auto t=Clock::now();
                update_game(1.f/60);
                auto end=Clock::now();
                if(g.state!=GS_PLAY||f%3)continue;
                times.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(end-t).count());
                stages.at(st.id).sample();all.sample();
            }
            ++total;cleared+=g.state==GS_CLEAR;
        }
    }
    if(times.empty())return 1;
    std::sort(times.begin(),times.end());
    fprintf(stderr,"clear=%d/%d sampled_update_ns median=%d p95=%d p99=%d\n",
        cleared,total,times[times.size()/2],times[(times.size()*95-1)/100],times[(times.size()*99-1)/100]);
    puts("stage,samples,solo_or_locked,max_enemies,max_projectiles,max_zones,est_mean_B,est_p95_B,est_max_B,over_1100");
    for(size_t i=0;i<stages.size();i++)stages[i].report(i);
    all.report(-1);
}
