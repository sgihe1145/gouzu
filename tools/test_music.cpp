// Check actual game callbacks and data, including the combat and network routes.
#include "game_audio.h"
#include <cassert>
#include <set>
Game g;
int main(){
    using namespace score;
    init_data();assert(STAGES.size()==35);
    std::set<int> seen;
    Synth mixer;
    int16_t out[FRAMES*2];
    int count=0;
    auto run=[&](int blocks){
        audio_sync_context();
        unsigned id=context.load()&31;
        assert(id<Count);
        seen.insert(id);
        long long energy=0;
        for(int i=0;i<blocks;i++){
            mixBlock(mixer,out);
            for(int16_t v:out)energy+=std::abs(int(v));
        }
        assert(energy>0);
        return id;
    };
    g.state=GS_TITLE;assert(run(40)==Rain);
    for(const auto& stage:STAGES){
        g.stageIdx=stage.id;
        for(const auto& beat:stage.beats){
            g.curBeat=&beat;
            g.sceneId=beat.scene;g.dlgId=beat.dialogueId;g.fxId=beat.fxId;
            g.bossActive=beat.kind==BEAT_BOSS;g.bossPhaseId=beat.bossId;g.waveId=beat.waveId;
            switch(beat.kind){
                case BEAT_DIALOGUE:g.state=GS_DIALOGUE;break;
                case BEAT_WAVE:case BEAT_BOSS:g.state=GS_PLAY;break;
                case BEAT_FX:g.state=GS_FX;break;
                case BEAT_CG:g.state=GS_CG;break;
                case BEAT_CHEST:g.state=GS_CHEST;break;
                case BEAT_END:g.state=GS_CLEAR;break;
            }
            unsigned before=context.load()&31;
            unsigned id=run(45);
            if(beat.kind==BEAT_END)assert(id==before);
            if(beat.kind==BEAT_BOSS)assert(id==boss(beat.bossId).cue);
            if(beat.kind==BEAT_WAVE)assert(id==wave(beat.waveId).cue);
            if(beat.kind==BEAT_FX){
                g.fxDur=1;g.fxT=.52f;run(5);g.fxT=.72f;run(8);g.fxT=0;
            }
            if(g.state==GS_PLAY||g.state==GS_DIALOGUE){
                auto old=g.state;g.state=GS_PAUSE;
                assert(run(3)==id&&(context.load()&128));
                g.state=old;assert(run(2)==id&&!(context.load()&128));
            }
            count++;
        }
    }
    g.state=GS_ENDING;assert(run(25)==Cocoon);
    g.state=GS_CREDITS;assert(run(25)==Credits);
    g.state=GS_GAMEOVER;assert(run(25)==Defeat);
#ifdef GOUZU_RAID
    raid::active=true;raid::room=std::make_unique<raid::Room>();assert(run(46)==Lobby);
    auto& r=*raid::room;r.fight=true;r.world.begin({1,2,3,4,5});
    for(int i=1;i<=3;i++){
        r.world.hp=r.world.maximum*(4-i)*.3f;
        assert(run(55)==Raid&&int((context.load()>>5)&3)==i);
    }
    r.paused=true;assert(run(12)==Raid&&(context.load()&128));
    r.paused=false;r.world.enhanced=true;r.world.chapter=2;
    const unsigned themes[]={King,Mirror,Thunder};
    for(int i=0;i<3;i++){
        r.world.hunt=i;r.world.cut=100;
        assert(run(25)==themes[i]&&(context.load()&128));
        r.world.cut=32;
        assert(run(25)==themes[i]&&!(context.load()&128));
    }
    r.world.cut=0;r.world.victory=1;assert(run(23)==Clear);
    r.world.victory=2;assert(run(23)==Defeat);
    raid::room.reset();raid::active=false;
    for(int i=0;i<Count;i++)if(!seen.count(i))std::fprintf(stderr,"Unreached cue %s\n",songs[i].title);
    assert(seen.size()==Count);
#endif
    g_run=true;
    for(int i=0;i<SFX_COUNT;i++)audio_sfx(i);
    run(92);g_run=false;
    audio_toggle_mute();assert(g_muteReq);audio_toggle_mute();assert(!g_muteReq);
    std::printf("PASS %zu stages, %d beats, %zu cues, pauses, outcomes, %d SFX. Peak voices %d, dropped %d.\n",
        STAGES.size(),count,seen.size(),SFX_COUNT,mixer.music.peakParts,mixer.music.overflow);
    assert(!mixer.music.overflow);
}
