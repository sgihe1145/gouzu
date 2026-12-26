#include "core.h"
#include <cstdio>
#include <cstring>
#include <string>
static void save(const char* dir, const char* name) {
    std::string p = std::string(dir) + "/" + name;
    g.fadeBlack = 0.0f; g.flashWhite = 0.0f; g.flashRed = 0.0f;
    render_game_to_png(p.c_str(), 1280, 720);
    printf("shot %s\n", p.c_str());
}
int main(int argc, char** argv) {
    const char* dir = argc > 1 ? argv[1] : "screenshots";
    setenv("GOUZU_SAVE", "/dev/null", 1);
    register_fonts(); build_all_bg();
    // title
    game_init(); g.save.unlockedStage = 24; g.save.cleared = false; g.state = GS_TITLE; g.menuIdx = 2; g.time = 2.0; save(dir, "v3_title.png");
    // chapters part2 / part3
    game_init(); g.save.unlockedStage = 24; g.state = GS_CHAPTERS; g.chapterIdx = 8; g.chapterScroll = 7; g.time = 2.0; save(dir, "v3_chapters_p2.png");
    g.chapterIdx = 18; g.chapterScroll = 17; save(dir, "v3_chapters_p3.png");
    // all CGs
    game_init();
    for (int i = 0; i < CG_COUNT; i++) {
        g.state = GS_CG; g.cgId = i; g.cgT = 1.3f; g.time = 2.0; g.sceneT = 1.0;
        char nm[64]; snprintf(nm, sizeof(nm), "v3_cg_%02d.png", i); save(dir, nm);
    }
    // equipment with sample save
    game_init(); g.save.accOwned = (1u<<0)|(1u<<1)|(1u<<2)|(1u<<4)|(1u<<6)|(1u<<8)|(1u<<9)|(1u<<10)|(1u<<11)|(1u<<12)|(1u<<13);
    g.save.equipSlots[0]=8; g.save.equipSlots[1]=6; g.save.equipSlots[2]=4;
    g.save.talentLv[TAL_DODGE_CD]=2; g.save.talentLv[TAL_DODGE_IFRAME]=1; g.save.talentLv[TAL_QTE_WINDOW]=1; g.save.talentLv[TAL_SKILL_DMG]=2; g.save.talentLv[TAL_HP]=1;
    g.state = GS_EQUIP; g.equipSlot = 0; g.equipSel = 5; g.time = 2.0; save(dir, "v3_equip.png");
    // chest open (stage 9 accessory)
    game_init(); { int bi=-1; for(int i=0;i<(int)STAGES[9].beats.size();i++) if(STAGES[9].beats[i].kind==BEAT_CHEST){bi=i;break;} start_stage(9,false,bi); }
    g.state = GS_CHEST; g.chestOpened = 1; g.chestRewardKind = 0; g.chestRewardId = 0; g.time = 2.0; g.sceneT = 1.0; save(dir, "v3_chest_accessory.png");
    game_init(); { int bi=-1; for(int i=0;i<(int)STAGES[10].beats.size();i++) if(STAGES[10].beats[i].kind==BEAT_CHEST){bi=i;break;} start_stage(10,false,bi); }
    g.state = GS_CHEST; g.chestOpened = 1; g.chestRewardKind = 1; g.chestRewardId = TAL_DODGE_CD; g.save.talentLv[TAL_DODGE_CD]=1; g.time = 2.0; g.sceneT = 1.0; save(dir, "v3_chest_talent.png");
    // new scene dialogues
    struct DS { int stage; const char* name; };
    DS dss[] = { {7,"v3_scene_bridge.png"}, {8,"v3_scene_market.png"}, {16,"v3_scene_skybridge.png"}, {17,"v3_scene_cellar.png"}, {18,"v3_scene_cave.png"}, {21,"v3_scene_glacier.png"}, {23,"v3_scene_ice.png"} };
    for (auto& ds : dss) {
        game_init(); start_stage(ds.stage, false, 0);
        if (g.state == GS_DIALOGUE) { g.dlgLine = std::min(3, (int)DIALOGUES[g.dlgId].lines.size()-1); g.dlgChars=9999; g.dlgLineDone=true; }
        g.time = 2.0; g.sceneT = 1.0; save(dir, ds.name);
    }
    // battles
    struct BS { int stage; int kind; int id; const char* name; int frames; };
    BS bss[] = { {9,0,W_IRON_ALLEY,"v3_battle_alley.png",90}, {10,0,W_LIGHT_25,"v3_battle_light25.png",70}, {14,1,BOSS_OPTIC_GUARD,"v3_boss_optic.png",100},
        {15,1,BOSS_BLIND_BEAST,"v3_boss_beast.png",100}, {18,1,BOSS_ZHANG_CAVE,"v3_boss_zhang_cave.png",100}, {21,1,BOSS_ZHANG_GLACIER,"v3_boss_zhang_glacier.png",100},
        {22,1,BOSS_LINLI_1,"v3_boss_linli1.png",100}, {23,1,BOSS_LINLI_2,"v3_boss_linli2.png",100} };
    for (auto& bs : bss) {
        game_init(); start_stage(bs.stage, false, 0);
        // jump to first combat beat
        int bi = -1; for (int i=0;i<(int)STAGES[bs.stage].beats.size();i++){ int k=STAGES[bs.stage].beats[i].kind; if((bs.kind==0&&k==BEAT_WAVE)||(bs.kind==1&&k==BEAT_BOSS)){bi=i;break;} }
        start_stage(bs.stage, false, bi); g.state = GS_PLAY; g.closeDelay = 0.0f;
        if (bs.kind==0) spawn_wave_now(bs.id); else { spawn_boss_phase(bs.id); g.bossActive = true; }
        for (int i=0;i<bs.frames;i++){ g.state=GS_PLAY; update_game(1.0f/60.0f); }
        g.hitstop=0.0f; g.state=GS_PLAY; g.castFxT=0.0f; g.fadeBlack=0.0f; g.time = 2.0; save(dir, bs.name);
    }
    return 0;
}
