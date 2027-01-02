// 狗族：工附晨曦 — 游戏逻辑（原生 C++17）
#include "core.h"
#include "update_ui.h"
#ifdef GOUZU_RAID
#include "../raid/control.h"
#endif
#ifdef GOUZU_P2P
#include "../p2p/arena.h"
#endif
#include <fstream>
#ifdef _WIN32
#include <windows.h>
#undef near
#endif
#include <sstream>
#include <cstdlib>

Game g;
#ifdef GOUZU_RAID
#include "../raid/story_actors.h"
#else
template<class F>static void each_target(F visit){visit();}
#endif
static bool g_restoringBeat = false;
// 难度与手感参数（本轮调整）
static const float SKILL_DMG_MUL = 0.25f;            // 角色技能伤害削减为原来的四分之一
static const float PLAYER_DMG_MUL = 0.68f;           // 玩家全部伤害整体下调（难度提高）
static const float ENEMY_DMG_MUL = 1.45f;            // 敌人与 Boss 伤害倍率
static const float ENEMY_BULLET_COUNT_MUL = 0.82f;   // 扇形/环形弹幕数量倍率（下调子弹密度）
static const float ENEMY_BULLET_SPEED_MUL = 0.52f;   // 敌方弹幕减速，让走位与闪避来得及反应
static const float ENEMY_ATK_RATE = 0.39f;           // 敌人攻击频率进一步降低（计时器推进倍率 0.44→0.39）
static void fx_ring(float,float,float,int,float,float,float);
static void fx_beam(float,float,float,float,float,int,float,float);
static void start_combo_chain();
static bool summon_liu_skill();
static void resolve_red_qte_success();
static void try_player_interact();
static void sync_shared_hp();

static int last_stage() { return STAGES.empty() ? 0 : (int)STAGES.size() - 1; }
static int stage_cap() { return STAGES.empty() ? MANOR + 7 : (int)STAGES.size() - 1; }

// ============================ 永久成长：饰品与天赋球 ============================
static bool wearing(KeepsakeId id) {
    for (int slot : g.save.equipSlots) if (slot == id) return true;
    return false;
}
float equip_atk_mul() { float v = 0.0f; for (int i = 0; i < 3; i++) { int id = g.save.equipSlots[i]; if (id >= 0 && id < ACC_COUNT) v += ACCESSORIES[id].atk; } return 1.0f + v; }
float equip_hp_mul()  { float v = 0.0f; for (int i = 0; i < 3; i++) { int id = g.save.equipSlots[i]; if (id >= 0 && id < ACC_COUNT) v += ACCESSORIES[id].hp; } return 1.0f + v; }
float equip_speed_mul(){ float v = 0.0f; for (int i = 0; i < 3; i++) { int id = g.save.equipSlots[i]; if (id >= 0 && id < ACC_COUNT) v += ACCESSORIES[id].speed; } return 1.0f + v; }
int talent_lv(int id) { if (id < 0 || id >= TAL_COUNT) return 0; return std::max(0, std::min(TALENTS[id].maxLv, g.save.talentLv[id]+g.save.trained[id])); }
float talent_skill_mul() { return 1.0f + 0.06f * (float)talent_lv(TAL_SKILL_DMG); }
float talent_hp_mul() { return 1.0f + 0.04f * (float)talent_lv(TAL_HP); }
float stamina_rate() { return 24.f + 2.4f*talent_lv(TAL_DODGE_CD); }
float talent_dodge_iframe() { return 0.02f * (float)talent_lv(TAL_DODGE_IFRAME); }
float talent_qte_window() { return 0.04f * (float)talent_lv(TAL_QTE_WINDOW); }
bool accessory_owned(int id) { return id >= 0 && id < ACC_COUNT && (g.save.accOwned & (1u << id)) != 0; }
void grant_accessory(int id) { if (id >= 0 && id < ACC_COUNT) g.save.accOwned |= (1u << id); }
void grant_talent(int id) { if (id >= 0 && id < TAL_COUNT) {
    auto& s=g.save;
    s.talentLv[id]=std::min(TALENTS[id].maxLv,s.talentLv[id]+1);
    s.trained[id]=std::min(s.trained[id],TALENTS[id].maxLv-s.talentLv[id]);
} }
int get_equipped_accessory(int slot) { if (slot < 0 || slot >= 3) return -1; return g.save.equipSlots[slot]; }
int get_owned_accessories(int* out, int maxN) {
    int n = 0;
    for (int i = 0; i < ACC_COUNT && n < maxN; i++) if (accessory_owned(i)) out[n++] = i;
    return n;
}
void refresh_stage_stats(bool preserveHp) {
    if (STAGES.empty()) return;
    float oldMax = g.sharedMaxHp;
    float base = 138.0f + 9.0f * (float)g.rosterCount;
    float newMax = base * equip_hp_mul() * talent_hp_mul();
    float ratio = oldMax > 0.01f ? clampf(g.sharedHp / oldMax, 0.0f, 1.0f) : 1.0f;
    g.sharedMaxHp = newMax;
    if (preserveHp) g.sharedHp = newMax * ratio; else g.sharedHp = std::min(g.sharedHp, newMax);
    sync_shared_hp();
}
void equip_accessory_slot(int slot, int accId) {
    if (slot < 0 || slot >= 3 || !accessory_owned(accId)) return;
    // 如果该饰品已戴在另一槽位，则交换两槽
    for (int i = 0; i < 3; i++) if (g.save.equipSlots[i] == accId && i != slot) { g.save.equipSlots[i] = g.save.equipSlots[slot]; break; }
    g.save.equipSlots[slot] = accId;
    refresh_stage_stats(true); write_save(g.save);
}
void unequip_slot(int slot) {
    if (slot < 0 || slot >= 3) return;
    g.save.equipSlots[slot] = -1;
    refresh_stage_stats(true); write_save(g.save);
}

// ============================ 工具 ============================
float frand() {
    g.rngState ^= g.rngState << 13; g.rngState ^= g.rngState >> 7; g.rngState ^= g.rngState << 17;
    return (float)((g.rngState >> 11) & ((1ULL << 53) - 1)) / (float)(1ULL << 53);
}
float frandRange(float a, float b) { return a + (b - a) * frand(); }
int irand(int a, int b) { return a + (int)(frand() * (float)(b - a + 1)) % (b - a + 1); }
uint32_t mixColor(uint32_t a, uint32_t b, float t) {
    t = clampf(t, 0, 1);
    int ar = (a >> 16) & 255, ag = (a >> 8) & 255, ab = a & 255;
    int br = (b >> 16) & 255, bg = (b >> 8) & 255, bb = b & 255;
    return ((int)lerpf(ar, br, t) << 16) | ((int)lerpf(ag, bg, t) << 8) | (int)lerpf(ab, bb, t);
}
uint32_t hexColor(uint32_t hex, float alpha) { (void)alpha; return hex & 0xFFFFFF; }

static float clampX(float x) { return clampf(x, g.arenaL + 10.0f, g.arenaR - 10.0f); }
static float clampY(float y) { return clampf(y, g.arenaT + 10.0f, g.arenaB - 10.0f); }
bool in_arena(float x, float y, float pad) {
    return x >= g.arenaL + pad && x <= g.arenaR - pad &&
           y >= g.arenaT + pad && y <= g.arenaB - pad;
}
static bool collides_props(float x, float y, float r) {
    for (const auto& pr : g.props) {
        if (!pr.solid) continue;
        if (x + r > pr.x && x - r < pr.x + pr.w && y + r * 0.72f > pr.y && y - r * 0.72f < pr.y + pr.h) return true;
    }
    return false;
}
static int wave_step_count(int waveId);
static constexpr float LEG = Game::Route::leg;
static void radio(int id,const char* line) {
    g.route.speaker=id; g.route.line=line; g.route.voiceT=2.3f;
}
static void route_voice(int wave, int step) {
    switch(wave) {
        case W_MERC_OUTER: if(!step) radio(H_QYD,u8"高炉二层，三个狙击手。"); else radio(H_FZX,u8"竖井开了！沿管线往里走！"); break;
        case W_HALL_HORDE: if(!step) radio(H_WMQ,u8"一股铁锈味。都往我身后站！"); else if(step==2)radio(H_LHX,u8"听见没？那扇门后面还有动静。");break;
        case W_HALL_TURRETS: if(!step)radio(H_CSJ,u8"两挺机枪归我拆了！"); break;
        case W_HEAVY_1: if(!step)radio(H_HZX,u8"鸣谦，等风眼合上！");break;
        case W_HOUNDS: if(!step)radio(H_CSJ,u8"达哥，别听了！看我的刀！");break;
        case W_IRON_ALLEY: if(!step)radio(H_LPY,u8"茶要凉了。速战速决。");break;
        case W_LIGHT_28: if(step==1)radio(H_QYD,u8"玻璃后面还有脚步声。");break;
        case W_DARK_11: if(!step)radio(H_LHX,u8"贴紧我！这条走廊胖爷包了！");break;
        case W_SPILLWAY: if(step)radio(H_LJZ,u8"曲以达！回来！");break;
        case W_EAST_PINE: if(!step)radio(H_CSJ,u8"东坡这把火，得让整座山都看见。");break;
        case W_MANOR_ESCAPE: if(step)radio(H_FZX,u8"卷宗在我这儿。走！");break;
        case W_GLACIER_ELITES: if(step==2)radio(H_CSJ,u8"到冰门了。别散！");break;
        default: break;
    }
}
void configure_scene_arena(int scene) {
    g.route={};
    int cols = 16, rows = 12;
    switch (scene) {
        case SC_PROLOGUE: cols = 16; rows = 12; break;
        case SC_CLUB: cols = 12; rows = 9; break;
        case SC_GARAGE: cols = 16; rows = 10; break;
        case SC_FACTORY: cols = 13; rows = 10; break;
        case SC_TUNNEL: cols = 9; rows = 12; break;
        case SC_HALL: cols = 14; rows = 10; break;
        case SC_GATE: cols = 12; rows = 11; break;
        case SC_FURNACE: cols = 11; rows = 10; break;
        case SC_RESONANCE: cols = 17; rows = 8; break;
        case SC_INVERTED: cols = 17; rows = 11; break;
        case SC_THRONE: cols = 15; rows = 11; break;
        case SC_ABYSS: cols = 15; rows = 11; break;
        case SC_DAWN: cols = 17; rows = 9; break;
        case SC_CEMETERY: cols = 12; rows = 10; break;
        case SC_DRAGON_BRIDGE: cols = 12; rows = 9; break;
        case SC_KARST_MARKET: cols = 16; rows = 11; break;
        case SC_IRON_ALLEY: cols = 11; rows = 9; break;
        case SC_HALF_MOUNTAIN: cols = 16; rows = 10; break;
        case SC_TOWER_LIGHT_25: cols = 17; rows = 6; break;
        case SC_TOWER_LIGHT_28: cols = 15; rows = 11; break;
        case SC_TOWER_LIGHT_32: cols = 14; rows = 12; break;
        case SC_TOWER_DARK_11: cols = 16; rows = 7; break;
        case SC_TOWER_DARK_22: cols = 15; rows = 6; break;
        case SC_TOWER_DARK_34: cols = 12; rows = 10; break;
        case SC_SKYBRIDGE: cols = 15; rows = 9; break;
        case SC_MANOR_CELLAR: cols = 16; rows = 7; break;
        case SC_MANOR_CAVE: cols = 16; rows = 11; break;
        case SC_PINE_HELIPAD: cols = 17; rows = 10; break;
        case SC_H145_CABIN: cols = 10; rows = 7; break;
        case SC_GLACIER_GATE: cols = 16; rows = 11; break;
        case SC_GLACIER_ICE: cols = 14; rows = 10; break;
        default: break;
    }
    g.arenaCols = cols; g.arenaRows = rows;
    // 场景逻辑坐标 x 36..444、y 62..350，24px 方格；房间居中于 (240,206)
    float halfW = cols * 12.0f, halfH = rows * 12.0f;
    float Ls = 240.0f - halfW, Rs = 240.0f + halfW;
    float T = 206.0f - halfH, B = 206.0f + halfH;
    g.arenaL = 360.0f + Ls; g.arenaR = 360.0f + Rs; g.arenaT = T; g.arenaB = B;
    g.props.clear(); g.pickups.clear();
    // 只让部分章节需要玩家自行推进/操作机关，其余保持清怪后自动衔接
    g.exitMode = (scene == SC_FACTORY) ? 1 : ((scene == SC_HALL || scene == SC_FURNACE) ? 2 : 0);
    g.exitGateActive = false; g.exitGateOpen = false; g.exitGateT = 0.0f; g.consoleUsed = false;
    g.interactPrompt = false; g.interactPromptT = 0.0f; g.interactPromptKind = 0; g.nearConsoleId = -1; g.pickupNoticeT = 0.0f;
    float W = Rs - Ls, H = B - T;
    auto PX = [&](float f) { return Ls + W * f; };
    auto PY = [&](float f) { return T + H * f; };
    auto prop = [&](int kind, float fx, float fy, float w, float h, bool solid = true) {
        ArenaProp pr; pr.kind = kind; pr.x = clampf(PX(fx) - w * 0.5f, Ls + 8.0f, Rs - w - 8.0f); pr.y = clampf(PY(fy) - h * 0.5f, T + 8.0f, B - h - 8.0f);
        pr.w = w; pr.h = h; pr.solid = solid; pr.id = (int)g.props.size(); g.props.push_back(pr);
    };
    auto heal = [&](int kind, float fx, float fy) {
        ArenaPickup pk; pk.kind = kind; pk.x = PX(fx); pk.y = PY(fy); g.pickups.push_back(pk);
    };
    switch (scene) {
        case SC_PROLOGUE:
            prop(1, 0.16f, 0.25f, 28, 28); prop(2, 0.84f, 0.25f, 22, 22);
            prop(8, 0.18f, 0.78f, 20, 20); prop(1, 0.82f, 0.78f, 28, 28);
            break;
        case SC_CLUB:
            prop(3, 0.22f, 0.25f, 34, 24); prop(3, 0.78f, 0.25f, 34, 24);
            prop(3, 0.22f, 0.78f, 34, 24); prop(3, 0.78f, 0.78f, 34, 24);
            break;
        case SC_GARAGE:
            prop(6, 0.15f, 0.28f, 26, 30); prop(0, 0.50f, 0.12f, 64, 12);
            prop(1, 0.84f, 0.30f, 28, 28); prop(7, 0.18f, 0.80f, 18, 18);
            break;
        case SC_FACTORY:
            prop(0, 0.22f, 0.18f, 58, 14); prop(1, 0.80f, 0.25f, 30, 30);
            prop(7, 0.20f, 0.80f, 18, 18); prop(1, 0.74f, 0.80f, 28, 28);
            break;
        case SC_TUNNEL:
            prop(0, 0.16f, 0.50f, 12, 56); prop(0, 0.84f, 0.55f, 12, 48);
            prop(6, 0.75f, 0.22f, 24, 28); prop(1, 0.25f, 0.82f, 26, 26);
            break;
        case SC_HALL:
            prop(2, 0.16f, 0.20f, 22, 22); prop(2, 0.84f, 0.20f, 22, 22);
            prop(2, 0.16f, 0.80f, 22, 22); prop(2, 0.84f, 0.80f, 22, 22);
            prop(3, 0.74f, 0.74f, 32, 22);
            break;
        case SC_GATE:
            prop(8, 0.18f, 0.22f, 20, 20); prop(8, 0.82f, 0.22f, 20, 20);
            prop(2, 0.18f, 0.80f, 22, 22); prop(2, 0.82f, 0.80f, 22, 22);
            break;
        case SC_FURNACE:
            prop(0, 0.18f, 0.20f, 52, 14); prop(7, 0.82f, 0.28f, 18, 18);
            prop(6, 0.22f, 0.80f, 24, 28); prop(1, 0.80f, 0.78f, 28, 28);
            break;
        case SC_ABYSS:
            prop(5, 0.16f, 0.24f, 26, 30); prop(5, 0.84f, 0.24f, 26, 30);
            prop(5, 0.18f, 0.80f, 26, 30); prop(5, 0.82f, 0.78f, 26, 30);
            break;
        case SC_DAWN:
            prop(10, 0.25f, 0.22f, 44, 22); prop(1, 0.80f, 0.30f, 28, 28);
            prop(10, 0.72f, 0.80f, 36, 20); prop(7, 0.20f, 0.80f, 18, 18);
            break;
        case SC_CEMETERY:
            prop(4, 0.20f, 0.24f, 24, 30); prop(4, 0.80f, 0.24f, 24, 30);
            prop(4, 0.22f, 0.80f, 24, 30); prop(4, 0.78f, 0.80f, 24, 30);
            break;
        case SC_DRAGON_BRIDGE:
            prop(2, 0.16f, 0.30f, 18, 34); prop(2, 0.84f, 0.30f, 18, 34);
            break;
        case SC_KARST_MARKET:
            prop(2, 0.16f, 0.24f, 28, 38); prop(2, 0.84f, 0.24f, 28, 38);
            prop(2, 0.16f, 0.78f, 28, 38); prop(2, 0.84f, 0.78f, 28, 38);
            break;
        case SC_IRON_ALLEY:
            prop(7, 0.18f, 0.22f, 18, 18); prop(1, 0.82f, 0.24f, 28, 28);
            prop(7, 0.80f, 0.80f, 18, 18); prop(10, 0.24f, 0.80f, 36, 18);
            break;
        case SC_HALF_MOUNTAIN:
            prop(3, 0.18f, 0.22f, 34, 22); prop(6, 0.82f, 0.22f, 24, 30);
            prop(6, 0.18f, 0.80f, 24, 30); prop(1, 0.80f, 0.80f, 28, 26);
            break;
        case SC_TOWER_LIGHT_25:
            prop(2, 0.12f, 0.26f, 18, 30); prop(2, 0.88f, 0.26f, 18, 30);
            prop(2, 0.12f, 0.76f, 18, 30); prop(2, 0.88f, 0.76f, 18, 30);
            break;
        case SC_TOWER_LIGHT_28:
            prop(2, 0.16f, 0.22f, 22, 34); prop(2, 0.84f, 0.22f, 22, 34);
            prop(2, 0.16f, 0.78f, 22, 34); prop(2, 0.84f, 0.78f, 22, 34);
            break;
        case SC_TOWER_LIGHT_32:
            prop(5, 0.16f, 0.20f, 24, 34); prop(5, 0.84f, 0.20f, 24, 34);
            prop(5, 0.16f, 0.80f, 24, 34); prop(5, 0.84f, 0.80f, 24, 34);
            prop(2, 0.50f, 0.16f, 20, 24);
            break;
        case SC_TOWER_DARK_11:
            prop(0, 0.34f, 0.12f, 70, 12); prop(0, 0.70f, 0.86f, 70, 12);
            prop(1, 0.14f, 0.26f, 26, 26); prop(1, 0.86f, 0.74f, 26, 26);
            break;
        case SC_TOWER_DARK_22:
            prop(0, 0.38f, 0.12f, 84, 12); prop(0, 0.70f, 0.86f, 84, 12);
            prop(6, 0.14f, 0.50f, 22, 30); prop(7, 0.86f, 0.50f, 18, 18);
            break;
        case SC_TOWER_DARK_34:
            prop(7, 0.18f, 0.24f, 18, 18); prop(7, 0.82f, 0.24f, 18, 18);
            prop(10, 0.20f, 0.80f, 36, 18); prop(10, 0.78f, 0.80f, 36, 18);
            prop(1, 0.50f, 0.16f, 28, 24);
            break;
        case SC_SKYBRIDGE:
            prop(2, 0.12f, 0.24f, 18, 30); prop(2, 0.88f, 0.24f, 18, 30);
            prop(2, 0.12f, 0.76f, 18, 30); prop(2, 0.88f, 0.76f, 18, 30);
            break;
        case SC_MANOR_CELLAR:
            prop(0, 0.34f, 0.12f, 72, 12); prop(0, 0.70f, 0.86f, 72, 12);
            prop(6, 0.14f, 0.26f, 22, 28); prop(1, 0.86f, 0.74f, 28, 28);
            break;
        case SC_MANOR_CAVE:
            prop(5, 0.16f, 0.30f, 24, 34); prop(5, 0.84f, 0.30f, 24, 34);
            prop(1, 0.22f, 0.78f, 30, 28); prop(10, 0.76f, 0.78f, 44, 22);
            prop(7, 0.50f, 0.16f, 18, 18);
            break;
        case SC_PINE_HELIPAD:
            prop(7, 0.18f, 0.26f, 18, 18); prop(1, 0.82f, 0.28f, 28, 28);
            prop(10, 0.24f, 0.80f, 40, 20); prop(1, 0.78f, 0.80f, 28, 28);
            break;
        case SC_GLACIER_GATE:
            prop(5, 0.14f, 0.26f, 26, 36); prop(5, 0.86f, 0.26f, 26, 36);
            prop(10, 0.20f, 0.80f, 42, 20); prop(10, 0.80f, 0.80f, 42, 20);
            prop(7, 0.50f, 0.15f, 18, 18);
            break;
        case SC_GLACIER_ICE:
            prop(6, 0.16f, 0.26f, 24, 32); prop(6, 0.84f, 0.26f, 24, 32);
            prop(0, 0.50f, 0.12f, 72, 12); prop(7, 0.22f, 0.80f, 18, 18); prop(7, 0.78f, 0.80f, 18, 18);
            break;
        default: break;
    }
    // 原布景以左上角为原点，角色和碰撞使用从 360 开始的世界坐标。
    heal(scene % 3, 0.50f, 0.14f);
    heal((scene + 1) % 3, 0.32f, 0.88f);
    // 需要启动机关的场景：控制台放在场景内可绕行的位置
    if (g.exitMode == 2) prop(9, 0.60f, 0.26f, 26, 26, true);
    int wave=g.curBeat && g.curBeat->kind==BEAT_WAVE ? g.curBeat->waveId : -1;
    auto& road=g.route;
    road.active=wave>W_PROLOGUE_2 && wave_step_count(wave)>1;
    road.stretches=road.active ? wave_step_count(wave) : 1;
    float extra=(road.stretches-1)*LEG;
    road.start=g.arenaL; road.finish=g.arenaR+extra; road.next=g.arenaR-64;
    if(road.active) {
        g.exitMode=scene==SC_HALL && wave==W_HALL_TURRETS ? 2 : 1;
        for(auto& pr:g.props) if(pr.kind==9 && g.exitMode==1) pr.kind=1;
    }
    // 控制台、补给与掩体随路线分布，中央留一条能直接跑通的路。
    for(auto& pr:g.props) {
        pr.x+=360;
        if(pr.kind==9){pr.x=road.finish-104;pr.y=206-pr.h/2;pr.solid=false;continue;}
        if(road.active && pr.x>ARENA_X) pr.x+=extra;
        if(fabsf(pr.y+pr.h*.5f-206)<45) pr.y=g.arenaT+9;
    }
    if(road.active)for(int i=1;i<road.stretches;i++){
        ArenaProp pr{}; pr.id=g.props.size(); pr.kind=1;pr.w=30;pr.h=23;pr.solid=true;
        pr.x=g.arenaR+(i-1)*LEG+40;pr.y=i%2?g.arenaB-62:g.arenaT+28;
        g.props.push_back(pr);
    }
    for(auto& pk:g.pickups) pk.x+=360;
    if(road.active && !g.pickups.empty())g.pickups.back().x+=extra;
    if(wave<0) {g.props.clear();g.pickups.clear();g.exitMode=0;}
    g.exitGateX = road.finish - 22.0f;
    g.exitGateY = (g.arenaT + g.arenaB) * 0.5f + 12.0f;
    if (g.exitGateY > g.arenaB - 34.0f) g.exitGateY = g.arenaB - 34.0f;
}
static int count_utf8(const std::string& s) {
    int n = 0; for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++; return n;
}
// Group by actual recipient and damage family, never by screen proximity.
static void combat_number(float x,float y,int target,float amount,int kind){
    if(amount<=0)return;
    int count=0,first=-1,taken=0;
    for(int j=0;j<int(g.texts.size());++j){
        auto& t=g.texts[j];
        if(!t.kind)continue;
        if(first<0)first=j;
        ++count;
        if(t.target==target&&t.maxLife-t.life<.165f&&
           (kind==t.kind||(kind<=N_CRIT&&t.kind<=N_CRIT))){
            t.amount+=amount;t.kind=std::max(kind,t.kind);
            t.x=x;t.y=y;return;
        }
        if(fabsf(x-t.x)<60&&fabsf(y-t.y)<38)taken|=1<<t.lane;
    }
    if(count>=8)g.texts.erase(g.texts.begin()+first);
    FloatText t;t.kind=kind;t.amount=amount;t.target=target;
    while(t.lane<3&&(taken&(1<<t.lane)))++t.lane;
    t.x=x;t.y=y;t.vy=0;t.maxLife=t.life=.64f;
    g.texts.push_back(t);
}
void add_text(float x, float y, const std::string& text, int color, float size, bool crit) {
    // 战斗中的招式、换人和机关均有实时画面反馈，只保留伤害与回复数字。
    if(g.state==GS_PLAY && !text.empty() && static_cast<unsigned char>(text.front())>=128)return;
    if (g.texts.size() > 90) g.texts.erase(g.texts.begin());
    FloatText t; t.x = x + frandRange(-5, 5); t.y = y; t.vy = crit ? -52 : -40; t.life = crit ? 0.95f : 0.75f; t.maxLife = t.life;
    t.text = text; t.color = color; t.size = size; t.crit = crit; g.texts.push_back(t);
}
void add_particle(float x, float y, float z, float vx, float vy, float vz, float life, float size, int color, int kind, float grav) {
    if (g.parts.size() > 1000) return;
    Particle p; p.x = x; p.y = y; p.z = z; p.vx = vx; p.vy = vy; p.vz = vz; p.life = life; p.maxLife = life;
    p.size = size; p.color = color; p.kind = kind; p.grav = grav; p.drag = 1.2f; p.a = frand() * 6.28f; g.parts.push_back(p);
}
void add_burst(float x, float y, int count, int color, float speed, float life, int kind, float grav) {
    for (int i = 0; i < count; i++) {
        float a = frandRange(0, 6.28318f); float sp = speed * frandRange(0.35f, 1.0f);
        add_particle(x, y, frandRange(4, 24), cosf(a) * sp, sinf(a) * sp * 0.55f, frandRange(30, 130) * (kind == 1 ? 0.8f : 1.0f),
                     life * frandRange(0.6f, 1.0f), frandRange(1.2f, 2.8f), color, kind, grav);
    }
}
void add_ghost(float x, float y, int hero, float life, float alpha, int facing) {
    if (g.ghosts.size() > 48) g.ghosts.erase(g.ghosts.begin());
    Ghost gh; gh.x = x; gh.y = y; gh.hero = hero; gh.life = life; gh.maxLife = life; gh.alpha = alpha; gh.facing = facing; gh.mode = 0; g.ghosts.push_back(gh);
}
void add_fx(const Fx& f) {
    // HUD 已显示释放的技能名，不在目标和地面预警上再绘制同一句。
    if(g.castingSkill && f.kind==FXK_TEXT) return;
    if (g.fxs.size() > 120) g.fxs.erase(g.fxs.begin()); g.fxs.push_back(f); }
void add_zone(const Zone& z0) {
    Zone z = z0;if(z.fromPlayer)z.strikeClass=std::max(z.strikeClass,g.strikeClass); z.id = g.nextZoneId++;
    if (z.fromPlayer && g.castingSkill) z.dmg *= SKILL_DMG_MUL * talent_skill_mul();
    g.zones.push_back(z);
}
static constexpr size_t MAX_PROJECTILES = 901;
void add_projectile(const Projectile& p0) {
    if (g.projs.size() >= MAX_PROJECTILES) return;
    Projectile p = p0;if(p.fromPlayer)p.strikeClass=std::max(p.strikeClass,g.strikeClass); p.id = g.nextProjId++; if (p.color == 0) p.color = 0xFFFFFF; if (p.ttl <= 0) p.ttl = 3.0f;
    if (p.fromPlayer) {
        if (g.castingSkill) { float sm = SKILL_DMG_MUL * talent_skill_mul(); p.dmg *= sm; if (p.explodeDmg > 0.0f) p.explodeDmg *= sm; }
    } else {
        p.vx *= ENEMY_BULLET_SPEED_MUL; p.vy *= ENEMY_BULLET_SPEED_MUL;
    }
    g.projs.push_back(p);
}
// ============================ 敌方弹幕工具（元气骑士式密度） ============================
static void enemy_shot(float x, float y, float ang, float speed, float radius, float dmg, int color, ProjKind kind = PK_ENEMY_BULLET, float ttl = 4.2f) {
    Projectile p; p.fromPlayer = false; p.kind = kind; p.x = x; p.y = y; p.z = 22.0f;
    p.vx = cosf(ang) * speed; p.vy = sinf(ang) * speed * 0.78f; p.radius = radius; p.dmg = dmg; p.ttl = ttl; p.color = color;
    add_projectile(p);
}
static void enemy_fan(float x, float y, float base, int n, float spread, float speed, float radius, float dmg, int color, ProjKind kind = PK_ENEMY_BULLET) {
    if (n <= 0) return;
    n = std::max(1, (int)roundf((float)n * ENEMY_BULLET_COUNT_MUL));
    for (int i = 0; i < n; i++) {
        float a = base + (n > 1 ? ((float)i / (float)(n - 1) - 0.5f) * spread : 0.0f);
        enemy_shot(x, y, a, speed, radius, dmg, color, kind);
    }
}
static void enemy_ring(float x, float y, int n, float offset, float speed, float radius, float dmg, int color, ProjKind kind = PK_ENEMY_BULLET, float ttl = 4.6f) {
    if (n <= 0) return;
    n = std::max(1, (int)roundf((float)n * ENEMY_BULLET_COUNT_MUL));
    for (int i = 0; i < n; i++) {
        float a = offset + (float)i / (float)n * 6.28318f;
        enemy_shot(x, y, a, speed, radius, dmg, color, kind, ttl);
    }
}
static Fx makeFx(FxKind kind, float x, float y, float life, int color, float radius = 20) {
    Fx f; f.kind = kind; f.x = x; f.y = y; f.life = life; f.color = color; f.radius = radius; return f;
}

// ============================ 存档 ============================
static std::string save_path() { const char* e = getenv("GOUZU_SAVE"); return e && *e ? std::string(e) : std::string("gouzu_save.cfg"); }
void load_save(SaveData& s) {
    s = SaveData();
    std::ifstream in(save_path());
    if(!in || in.peek()==EOF){in.close();in.clear();in.open(save_path()+".bak");}
    if (!in) return;
    int fileVer = 0;
    std::string line;
    while (std::getline(in, line)) {
        auto eq = line.find('='); if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        int iv = atoi(v.c_str());
        if(k=="controller"||k=="mouse"){
            std::istringstream stream(v);
            Controls next;
            auto load=[&](auto& slots,auto& dest){
                for(int& value:slots)if(!(stream>>value))return;
                std::string extra;
                if(!(stream>>extra)&&Controls::validMap(slots))
                    std::copy_n(slots,sizeof(slots)/sizeof(int),dest);
            };
            if(k=="controller")load(next.buttons,s.controls.buttons);
            else load(next.mouse,s.controls.mouse);
        }else if(k=="keymap" && v.size()==BIND_COUNT){
            std::copy_n(v.data(),BIND_COUNT,s.controls.keys);
            if(!s.controls.validKeys())std::copy_n(KEY_DEFAULT,BIND_COUNT,s.controls.keys);
        }else if(k=="layout"){
            std::istringstream stream(v);
            Controls layout;
            for(auto& p:layout.pad)stream>>p.x>>p.y;
            if(stream && layout.validPad())std::copy_n(layout.pad,7,s.controls.pad);
        }else if (k == "arrived") s.arrived=iv!=0;
        else if (k == "version") { fileVer = iv; s.version = iv; }
        else if (k == "unlockedStage") s.unlockedStage = std::max(0, std::min(stage_cap(), iv));
        else if (k == "cleared") s.cleared = iv != 0;
        else if (k == "lyzUnlocked") s.lyzUnlocked = iv != 0;
        else if(k=="camera")s.camera=std::clamp(iv,0,2);
        else if (k == "screenButtons") s.screenButtons = iv != 0;
        else if (k == "resumeStage") s.resumeStage = std::max(0, std::min(stage_cap(), iv));
        else if (k == "resumeBeat") s.resumeBeat = std::max(0, iv);
        else if (k == "resumeDlgLine") s.resumeDlgLine = std::max(0, iv);
        else if (k == "hasResume") s.hasResume = iv != 0;
        else if(k=="bestStage")s.bestStage=std::clamp(iv,0,stage_cap());
        else if (k == "accOwned") s.accOwned = (uint32_t)strtoul(v.c_str(), nullptr, 10);
        else if (k == "claimedChests") s.claimedChests = strtoull(v.c_str(), nullptr, 10);
        else if (k == "equip0") s.equipSlots[0] = iv;
        else if (k == "equip1") s.equipSlots[1] = iv;
        else if (k == "equip2") s.equipSlots[2] = iv;
        else if(k.size()==5&&k.compare(0,4,"hunt")==0&&k[4]>='0'&&k[4]<'0'+HERO_COUNT){
            int id=k[4]-'0';unsigned bits=unsigned(std::max(0,iv));
            s.orbs[id]=bits&65535;s.orbPath[id]=std::min(2,int(bits>>16&3));s.crests[id]=bits>>18&7;
        }
        else if(k.size()==6&&k.rfind("train",0)==0&&k[5]>='0'&&k[5]<'0'+TAL_COUNT)s.trained[k[5]-'0']=iv;
        else if (k.rfind("talent", 0) == 0) { int ti = atoi(k.c_str() + 6); if (ti >= 0 && ti < TAL_COUNT) s.talentLv[ti] = std::max(0, std::min(TALENTS[ti].maxLv, iv)); }
    }
    // 兼容旧版（只有第一部）：通关第一部的老存档自动接续神犬之渊，不丢失已解锁李昀泽
    if (fileVer > 0 && fileVer < 3) {
        if (s.cleared) {
            s.cleared = false; s.lyzUnlocked = true;
            if (s.unlockedStage < 7) s.unlockedStage = 7;
            s.hasResume = true; s.resumeStage = 7; s.resumeBeat = 0; s.resumeDlgLine = 0;
        }
    } else if (fileVer == 3) {
        // 在第一部和原第二部之间插入六章，节拍、对白行号、宝箱序号不变。
        auto migrate = [](int i) { return i < INTERLUDE ? i : std::min(stage_cap(), i + INTERLUDE_LENGTH); };
        s.unlockedStage = migrate(s.unlockedStage);
        s.resumeStage = migrate(s.resumeStage);
    }
    // 3.1 先补入《神犬之渊》，再和格式 4 一起迁移第三部旧关卡。
    if (fileVer == 3 || fileVer == 4) {
        auto shift = [](int i) { return i < PART_THREE ? i : std::min(stage_cap(), i + RESCUE_LENGTH); };
        s.unlockedStage = shift(s.unlockedStage);
        s.resumeStage = shift(s.resumeStage);
    }
    for (int i = 0; i < 3; i++) if (s.equipSlots[i] < 0 || s.equipSlots[i] >= ACC_COUNT) s.equipSlots[i] = -1;
    s.bestStage=std::max(s.bestStage,s.unlockedStage);
    int left=s.budget();
    for(int i=0;i<TAL_COUNT;i++){
        s.trained[i]=std::clamp(s.trained[i],0,std::min(left,TALENTS[i].maxLv-s.talentLv[i]));
        left-=s.trained[i];
    }
    // v6 splits the auction and the atrium. Never replay fights or move chest bits.
    if (fileVer > 0 && fileVer < 6 && s.hasResume) {
        const int st=s.resumeStage;
        int& b=s.resumeBeat;
        if(st==PART_TWO+1 && (b==4 || (b==3 && s.resumeDlgLine>=18))) {
            b=(b==4 ? 5 : 4);
            s.resumeDlgLine=0;
        } else if(st==TOWERS+1 && (b==3 || b==4)) {
            ++b;
        }
        // Restart just the rewritten conversations, keeping all other bookmarks.
        if ((st==PART_TWO+1 && (b==0 || b==3)) || (st==TOWERS && (b==0 || b==2)) ||
            (st==ALLEY && b==5) || (st==TOWERS+1 && b==0) ||
            (st>=TOWERS+3 && st<=TOWERS+5 && (b==0 || b==2)) ||
            (st==SNOWLINE && (b==0 || b==3)) ||
            (st==MANOR+5 && b==3) || (st==MANOR+6 && (b==0 || b==3)))
            s.resumeDlgLine=0;
    }
    s.version = 6;
    // 只补发已过章节的纪念物，不改旧存档的配装、宝箱和续玩位置。
    for (const auto& a : ACCESSORIES)
        if (a.rewardStage >= 0 && s.unlockedStage > a.rewardStage) s.accOwned |= 1u << a.id;
    s.accOwned &= ((1u << ACC_COUNT) - 1u);
}
void write_save(const SaveData& s) {
    const std::string file=save_path();
    if(file=="/dev/null")return;
    // Keep the original v3.4 format. Never truncate a checkpoint on a failed write.
    const std::string temp=file+".tmp";
    std::ofstream out(temp);
    if (!out) return;
    out << "arrived=" << int(s.arrived) << "\n";
    out << "version=6\n" << "unlockedStage=" << s.unlockedStage << "\n" << "cleared=" << (s.cleared ? 1 : 0) << "\n"
        << "camera=" << s.camera << "\n" << "lyzUnlocked=" << (s.lyzUnlocked ? 1 : 0) << "\n" << "screenButtons=" << (s.screenButtons ? 1 : 0) << "\n"
        << "resumeStage=" << s.resumeStage << "\n" << "resumeBeat=" << s.resumeBeat << "\n" << "resumeDlgLine=" << s.resumeDlgLine << "\n"
        << "hasResume=" << (s.hasResume ? 1 : 0) << "\n"
        << "accOwned=" << (unsigned long)s.accOwned << "\n" << "claimedChests=" << (unsigned long long)s.claimedChests << "\n"
        << "equip0=" << s.equipSlots[0] << "\n" << "equip1=" << s.equipSlots[1] << "\n" << "equip2=" << s.equipSlots[2] << "\n";
    for(int j=0;j<HERO_COUNT;j++)out<<"hunt"<<j<<"="<<(s.orbs[j]|(s.orbPath[j]<<16)|(s.crests[j]<<18))<<"\n";
    out<<"bestStage="<<std::max(s.bestStage,s.unlockedStage)<<"\n";
    for(int i=0;i<TAL_COUNT;i++)out<<"train"<<i<<"="<<s.trained[i]<<"\n";
    for (int i = 0; i < TAL_COUNT; i++) out << "talent" << i << "=" << s.talentLv[i] << "\n";
    out<<"controller=";
    for(int id:s.controls.buttons)out<<id<<" ";
    out<<"\nmouse=";
    for(int id:s.controls.mouse)out<<id<<" ";
    out<<"\n";
    out<<"keymap="<<s.controls.keys<<"\nlayout=";
    for(auto p:s.controls.pad)out<<p.x<<" "<<p.y<<" ";
    out<<"\n";
    out.close();
    if(!out){std::remove(temp.c_str());return;}
    const std::string backup=file+".bak";
    std::ifstream source(file,std::ios::binary);
    if(source && source.peek()!=EOF){
        std::ofstream previous(backup,std::ios::binary);
        previous<<source.rdbuf();
    }
    source.close();
#ifdef _WIN32
    if(!MoveFileExA(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        std::remove(temp.c_str());
#else
    if(std::rename(temp.c_str(),file.c_str())!=0)std::remove(temp.c_str());
#endif
}
// 随时保存当前进度：切后台、暂停、节拍切换都会调用
void game_save_checkpoint() {
#ifdef GOUZU_RAID
    if(raid::active)return;
#endif
    // 从标题进入选章、帮助或装备界面时，退出游戏仍须保留原有续玩位置。
    if (g.curBeat && !STAGES.empty() && g.state != GS_TITLE && g.state != GS_CLEAR && g.state != GS_ENDING && g.state != GS_CREDITS) {
        int st = std::max(0, std::min((int)STAGES.size() - 1, g.stageIdx));
        int bt = std::max(0, std::min((int)STAGES[st].beats.size() - 1, g.beatIdx));
        if (STAGES[st].beats[bt].kind != BEAT_END) {
            g.save.hasResume = true; g.save.resumeStage = st; g.save.resumeBeat = bt;
            bool dialogue = g.state==GS_DIALOGUE || (g.state==GS_PAUSE && g.pauseFrom==GS_DIALOGUE);
            g.save.arrived=dialogue && g.route.goal;
            g.save.resumeDlgLine = (dialogue && g.dlgId >= 0) ? std::max(0, g.dlgLine) : 0;
            g.save.unlockedStage = std::max(g.save.unlockedStage, st);
        }
    }
    write_save(g.save);
}
// 动态触屏摇杆：在左侧任意位置按下即生成摇杆中心，拖动即移动
void touch_joystick_begin(float dx, float dy) {
    g.joyHeld = true;
    g.joyOriginX = clampf(dx, 96.0f, 520.0f);
    g.joyOriginY = clampf(dy, 300.0f, 656.0f);
    g.joyX = 0.0f; g.joyY = 0.0f;
}
void touch_joystick_update(float dx, float dy) {
    if (!g.joyHeld) return;
    float vx = (dx - g.joyOriginX) / 62.0f, vy = (dy - g.joyOriginY) / 62.0f;
    float len = sqrtf(vx * vx + vy * vy);
    if (len < 0.14f) { g.joyX = 0.0f; g.joyY = 0.0f; return; }
    float m = clampf((len - 0.14f) / 0.86f, 0.0f, 1.0f);
    g.joyX = vx / len * m; g.joyY = vy / len * m;
}

// ============================ 初始化 / 标题 ============================
void game_init() {
    g = Game();
    init_data();
    load_save(g.save);
    g.state = GS_TITLE;
    g.menuIdx = (g.save.unlockedStage > 0 || g.save.cleared || g.save.hasResume) ? 0 : 1;
    g.titleT = 0;
    g.sceneId = SC_PROLOGUE;
    for (int i = 0; i < HERO_COUNT; i++) { g.heroes[i] = HeroState(); g.heroes[i].hp = HEROES[i].maxHp; }
    g.rngState = 0x9E3779B97F4A7C15ULL;
}
void start_title() {
    g.state = GS_TITLE; g.rosterOpen = false; g.menuIdx = (g.save.unlockedStage > 0 || g.save.cleared || g.save.hasResume) ? 0 : 1;
    g.pauseFrom=GS_PLAY;
    g.titleT = 0; g.sceneId = SC_PROLOGUE; g.sceneT = 0; g.dlgId = -1; g.fxId = -1; g.curBeat = nullptr;
    g.joyHeld = false; g.joyX = 0; g.joyY = 0; g.rosterOpen = false; g.comboSelecting = false; g.comboAnimating = false; g.heroLocked = false;
    g.enemies.clear(); g.projs.clear(); g.zones.clear(); g.fxs.clear(); g.ghosts.clear();
    g.shake = 0; g.fadeBlack = 0; g.flashWhite = 0; g.flashRed = 0; g.slowmoT = 0.0f; g.redQteActive = false; g.redQteT = 0.0f; g.redQteEnemyId = -1;
}
void update_title(float dt) {
    g.titleT++;
    int n = 6;
#ifdef GOUZU_RAID
    ++n;
#endif
    if (g.keyPressed[K_UP]) { g.menuIdx = (g.menuIdx + n - 1) % n; }
    if (g.keyPressed[K_DOWN]) { g.menuIdx = (g.menuIdx + 1) % n; }
    if(g.menuIdx==0 && !g.save.hasResume && !g.save.cleared && !g.save.unlockedStage)
        g.menuIdx=g.keyPressed[K_UP]?n-1:1;
    if (g.keyPressed[K_CONFIRM]) {
        int index=g.menuIdx;
#ifdef GOUZU_RAID
        if(index==2){raid::action(raid::Open);return;}
        if(index>2)--index;
#endif
        switch (index) {
            case 0: trigger_action(HA_MENU_CONTINUE); break;
            case 1: trigger_action(HA_MENU_START); break;
            case 2: trigger_action(HA_MENU_CHAPTERS); break;
            case 3: trigger_action(HA_MENU_EQUIP); break;
            case 4: trigger_action(HA_MENU_HELP); break;
            default: trigger_action(HA_MENU_QUIT); break;
        }
    }
    (void)dt;
}

// ============================ 队伍 / 章节 ============================
bool stage_has_liu(int stageIdx) {
    // 按剧情数据动态判断：该阶段对话登场角色里包含刘浩翔才提供支援技能
    if (stageIdx < 0 || stageIdx >= (int)STAGES.size()) return false;
    for (const Beat& b : STAGES[stageIdx].beats) {
        if (b.kind != BEAT_DIALOGUE || b.dialogueId < 0 || b.dialogueId >= (int)DIALOGUES.size()) continue;
        for (int c : DIALOGUES[b.dialogueId].cast) if (c == H_LHX) return true;
    }
    return false;
}
bool can_summon_liu() {
    return !g.liuFallen && stage_has_liu(g.stageIdx);
}
static void sync_shared_hp() {
    float ratio = g.sharedMaxHp > 0.01f ? clampf(g.sharedHp / g.sharedMaxHp, 0.0f, 1.0f) : 0.0f;
#ifdef GOUZU_RAID
    if(raid::live){g.heroes[g.active].hp=HEROES[g.active].maxHp*ratio;return;}
#endif
    for (int i = 0; i < HERO_COUNT; i++) g.heroes[i].hp = HEROES[i].maxHp * ratio;
}
bool hero_usable(int id) {
    if (id < 0 || id >= HERO_COUNT) return false;
    if (id == H_FZX && g.stageIdx >= PART_THREE && g.stageIdx < MANOR) return false;
    if (id == H_LHX) return false; // 刘浩翔改为独立支援技能，不在轮换队伍中
    return g.sharedHp > 0.01f;
}
void ensure_roster() {
    if (g.stageIdx == 0) {
        g.roster[0] = H_QYD; g.roster[1] = H_LYZ; g.rosterCount = 2;
    } else {
        static const int SQ[7] = {H_QYD, H_CSJ, H_LJZ, H_LPY, H_WMQ, H_HZX, H_FZX};
        for (int i = 0; i < 7; i++) g.roster[i] = SQ[i];
        // 宗希失联期间保留原有按键顺序，救出后恢复。
        g.rosterCount = g.stageIdx >= PART_THREE && g.stageIdx < MANOR ? 6 : 7;
        // 通关终章后，李昀泽的「回响」加入队伍，成为任意章节可用的第八人
        if ((g.save.lyzUnlocked || g.save.cleared) && g.stageIdx != 0) { g.roster[g.rosterCount++] = H_LYZ; }
    }
    if (g.activeSlot < 0 || g.activeSlot >= g.rosterCount) g.activeSlot = 0;
    g.active = g.roster[g.activeSlot];
}
int current_hero_id() { return g.active; }
HeroState& cur_hero() { return g.heroes[g.active]; }
static void reset_party_full() {
    for (int i = 0; i < HERO_COUNT; i++) {
        g.heroes[i] = HeroState();
        g.heroes[i].hp = HEROES[i].maxHp;
    }
}
// 每次从原始定义重新取值，避免回放旧章节时带入后期言灵。
static void configure_story_skills(int st) {
    static const HeroDef originals[]={HEROES[0],HEROES[1],HEROES[2],HEROES[3],HEROES[4],HEROES[5],HEROES[6],HEROES[7],HEROES[8]};
    for(int i=0;i<HERO_COUNT;i++) HEROES[i]=originals[i];
    auto skill=[](int hero,int index,const char* name,const char* desc){
        auto& s=HEROES[hero].skills[index]; s.name=name; s.desc=desc;
    };
    skill(H_CSJ,0,u8"刹那·残影突袭",u8"追斩标记目标后，1.35 秒内再按一次可追加突进。");
    if(st>=SNOWLINE) skill(H_CSJ,2,u8"刹那·十二倍音速",u8"翡翠爪刀高速穿过敌阵，折返斩击后以音爆收招。");
    if(st==2) skill(H_LPY,0,u8"审判·折射",u8"篮球击中炼金机枪时延迟其开火，伤害提高一半。");
    if(st>=ALLEY){
        HEROES[H_LJZ].role=u8"村雨 · 时间零";
        skill(H_LJZ,0,u8"时间零·御刀",u8"时间零中普攻加速。再次施放召回村雨，回程断弹，接刀后普攻追斩。");
        HEROES[H_LPY].role=u8"炼金篮球 · 离垢净土";
        skill(H_LPY,0,u8"离垢净土",u8"气墙维持 2.6 秒，普攻变为贯穿快球，至多偏转五弹并蓄压。");
        skill(H_LPY,2,u8"净土·气轨炮",u8"消耗全部气压强化贯穿炮。三格起命中产生冲击波。");
        skill(H_LPY,1,u8"连携·风暴气轨",u8"李鹏宇与黄梓轩接力，以风眼聚敌。");
        skill(H_LJZ,1,u8"连携·时停折射",u8"李佳铮与李鹏宇接力，在时间零里折射篮球。");
    }
    if(st>=TOWERS) skill(H_QYD,0,u8"镰鼬·听风",u8"风刃展开声纹网，每刃可断一弹。佩戴耳机可额外标记目标。");
    if(st==PART_THREE) skill(H_QYD,0,u8"镰鼬·血限",u8"本战首次风刃震慑死侍，短暂显出弹道，三路均可标记。");
    if(st>=MANOR) skill(H_FZX,0,u8"天演·推演",u8"超频时预判更远的弹道，解析首领蓄力落点。");
    if(st>=TOWERS) skill(H_WMQ,0,u8"君焰·穿隙",u8"青铜守护内收束火焰，剑气贯穿整列敌人。仍可点燃风眼。");
}
void start_stage(int stageIdx, bool freeMode, int startBeat) {
    if (STAGES.empty()) init_data();
    stageIdx = std::max(0, std::min((int)STAGES.size() - 1, stageIdx));
    g.quickCd=0;
    configure_story_skills(stageIdx);
    g.stageIdx = stageIdx; g.stageFromFree = freeMode; g.stageStartBeat = startBeat;
    reset_party_full();
    g.liuFallen = (stageIdx >= 5 && stageIdx < INTERLUDE + 2); // 第一部炼钢厂/墓园；第二、三部浩翔仍在场
    if (g.liuFallen) g.heroes[H_LHX].hp = 0;
    g.activeSlot = 0; g.active = 0;
    ensure_roster();
    // 共享血量：队伍人数越多总血条越长；全队共用一条，归零即失败
    g.sharedMaxHp = (138.0f + 9.0f * (float)g.rosterCount) * equip_hp_mul() * talent_hp_mul();
    g.sharedHp = g.sharedMaxHp; sync_shared_hp();
    g.hurtInvuln = 0; g.heroLocked = false; g.forcedHero = -1;
    g.liuSummonCd = 0; g.liuSummonT = 0; g.liuHp = 0; g.liuMaxHp = 220.0f; g.liuX = 0; g.liuY = 300.0f; g.liuGuardR = 132.0f;
    g.stageKills = 0; g.stageDamage = 0; g.stageDeaths = 0; g.totalHitsTaken = 0; g.maxCombo = 0; g.comboCount = 0; g.comboT = 0;
    g.lyzEverUsed = (stageIdx == 0); g.lyzWatch = stageIdx >= INTERLUDE ? 3 : 4; g.haste = 0; g.hasteT = 0; g.riposteT = 0; g.timeZeroT = 0; g.barrierT = 0; g.bronzeT = 0; g.overclockT = 0; g.sonarT = 0; g.gravitySlowT = 0;
    g.stageStartTime = (float)g.time; g.stageClock = 0; g.stageStartHpSum = g.sharedHp;
    g.enemies.clear(); g.projs.clear(); g.zones.clear(); g.fxs.clear(); g.ghosts.clear(); g.texts.clear();
    g.waveId = -1; g.waveSpawned = false; g.bossActive = false; g.bossPhaseId = -1; g.bossId = -1; g.bossPtr = nullptr;
    g.beatClearPending = false; g.beatEndDelay = 0; g.closeDelay = 0; g.dodgeIFrames = 0; g.dodging = false; g.stamina=MAX_STAMINA;
    g.playerX = 500; g.playerY = 300; g.playerVX = g.playerVY = 0; g.playerFacing = 1; g.dodgeVX = g.dodgeVY = 0;
    g.camX = ARENA_X - 240; g.shake = 0; g.shakeX = g.shakeY = 0; g.hitstop = 0;
    g.flashWhite = 0; g.flashRed = 0; g.fadeBlack = 1.0f; g.fade = 0; g.curBeat = nullptr; g.rosterOpen = false;
    g.joyHeld = false; g.joyX = 0; g.joyY = 0; for (int pi = 0; pi < 7; pi++) g.pressFx[pi] = 0.0f; g.castFxT = 0.0f; g.comboAnimating = false; g.comboAnimA = g.comboAnimB = -1; g.comboHandoffT = 0.0f; g.comboHandoffFrom = g.comboHandoffTo = -1; g.redQteActive = false; g.redQteT = 0.0f; g.redQteEnemyId = -1; g.slowmoT = 0.0f; g.redQteCd = 5.0f + frandRange(0.0f, 3.0f); g.redQteFxT = 0.0f; g.redQteFxKind = 0;
    g.comboSelecting = false; g.comboAnimating = false; g.comboAnimT = 0; g.comboHandoffT = 0.0f; g.comboHandoffFrom = g.comboHandoffTo = -1; g.comboChain.clear(); for (int ci = 0; ci < HERO_COUNT; ci++) g.comboUsed[ci] = false; g.comboUIT = 0; g.comboAutoT = 0;
    g.tutorialDone = (stageIdx != 0); g.tutorialStep = 0; g.tutorialT = 0; g.tutAttacked = false; g.tutDodged = false; g.tutCombo = false; g.tutSpared=g.tutPerfect=g.tutMoved=g.tutUltimate=g.tutSkill=false;
    g.relayLanding=0;g.pauseFrom=GS_PLAY;
    g.dlgId = -1; g.fxId = -1; g.fxEvent = 0;
    g.beatIdx = std::max(0, std::min(startBeat, (int)STAGES[stageIdx].beats.size() - 1));
    g.state = GS_PLAY;
    begin_beat();
}
static void prep_party_for_combat() {
    // 序章恢复 12%，其后恢复 6% 共享生命，重置护盾与短冷却
    g.sharedHp = std::min(g.sharedMaxHp, g.sharedHp + g.sharedMaxHp * (g.stageIdx==0?.12f:.06f));
    sync_shared_hp();
    for (int i = 0; i < g.rosterCount; i++) {
        int id = g.roster[i];
        HeroState& h = g.heroes[id];
        h.touch={};h.shield = 0; h.shieldT = 0; h.invuln = 0; h.hitFlash = 0;
        for (int j = 0; j < 3; j++) h.cd[j] = std::min(h.cd[j], 1.2f);
    }
    g.playerX = std::max(ARENA_X - 185.0f, g.playerX); g.playerY = clampY(g.playerY);
    g.playerX = 500; g.playerY = 300; g.playerFacing = 1;
    g.dodgeIFrames = 0; g.dodging = false; g.haste = 0; g.hasteT = 0; g.riposteT = 0; g.timeZeroT = 0; g.barrierT = 0; g.bronzeT = 0; g.overclockT = 0; g.gravitySlowT = 0;
    g.hurtInvuln = 0; g.liuSummonT = 0; g.liuHp = 0;
    g.heroes[g.active].invuln = std::max(g.heroes[g.active].invuln, 0.9f);
}
void snapshot_beat() {
    for (int i = 0; i < HERO_COUNT; i++) {
        g.snapHp[i] = g.heroes[i].hp;
        for (int j = 0; j < 3; j++) g.snapCd[i][j] = g.heroes[i].cd[j];
    }
    g.snapSharedHp = g.sharedHp;
    g.snapActive = g.active; g.snapSlot = g.activeSlot; g.snapLyzWatch = g.lyzWatch; g.snapLiuFallen = g.liuFallen;
}
void restore_snapshot() {
    for (int i = 0; i < HERO_COUNT; i++) {
        g.heroes[i].hp = g.snapHp[i];
        for (int j = 0; j < 3; j++) g.heroes[i].cd[j] = g.snapCd[i][j];
        g.heroes[i].shield = 0; g.heroes[i].shieldT = 0; g.heroes[i].invuln = 0.8f; g.heroes[i].hitFlash = 0;
    }
    g.sharedHp = g.snapSharedHp; sync_shared_hp();
    g.active = g.snapActive; g.activeSlot = g.snapSlot; g.lyzWatch = g.snapLyzWatch; g.liuFallen = g.snapLiuFallen;
    g.playerX = 500; g.playerY = 300; g.playerVX = g.playerVY = 0; g.playerFacing = 1;
    g.dodgeIFrames = 0; g.dodging = false; g.stamina=MAX_STAMINA; g.dodgeT = 0;
    g.haste = 0; g.hasteT = 0; g.riposteT = 0; g.timeZeroT = 0; g.barrierT = 0; g.bronzeT = 0; g.overclockT = 0; g.sonarT = 0; g.gravitySlowT = 0;
    g.hurtInvuln = 0.8f; g.liuSummonT = 0; g.liuHp = 0; g.liuSummonCd = 0; g.heroLocked = false; g.forcedHero = -1;
    g.comboCount = 0; g.comboT = 0; g.hitstop = 0; g.shake = 0; g.flashWhite = 0; g.flashRed = 0; g.rosterOpen = false;
    g.joyHeld = false; g.joyX = 0; g.joyY = 0;
    g.state = GS_PLAY;
    g_restoringBeat = true;
    begin_beat();
    g_restoringBeat = false;
}

// ============================ 对话 ============================
void start_dialogue(int id) {
    if (id < 0 || id >= (int)DIALOGUES.size() || DIALOGUES[id].lines.empty()) { next_beat(); return; }
    g.dlgId = id; g.dlgLine = 0; g.dlgChars = 0; g.dlgLineDone = false; g.beatT = 0;
    g.state = GS_DIALOGUE;
}
void advance_dialogue() {
    if (g.state != GS_DIALOGUE || g.dlgId < 0 || g.dlgId >= (int)DIALOGUES.size()) return;
    auto& lines = DIALOGUES[g.dlgId].lines;
    if (!g.dlgLineDone) { g.dlgChars = (float)count_utf8(lines[g.dlgLine].text); g.dlgLineDone = true; return; }
    g.dlgLine++;
    if (g.dlgLine >= (int)lines.size()) { g.dlgId = -1; next_beat(); return; }
    g.dlgChars = 0; g.dlgLineDone = false; g.beatT = 0; audio_sfx(SFX_BLIP);
}
void update_dialogue(float dt) {
    if (g.dlgId < 0 || g.dlgId >= (int)DIALOGUES.size()) { next_beat(); return; }
    auto& lines = DIALOGUES[g.dlgId].lines;
    if (g.dlgLine >= (int)lines.size()) { next_beat(); return; }
    int total = count_utf8(lines[g.dlgLine].text);
    float speed = g.autoBot ? 220.0f : 46.0f;
    g.dlgChars += dt * speed;
    if (g.dlgChars >= (float)total) { g.dlgChars = (float)total; g.dlgLineDone = true; }
    g.beatT += dt;
    if (g.autoBot && g.dlgLineDone && g.beatT > 0.35f) advance_dialogue();
    else if (g.keyPressed[K_CONFIRM]) advance_dialogue();
}

// ============================ 节拍 ============================
static void reset_beat_runtime() {
    g.story = {};
    g.relayLanding = 0; g.pauseFrom = GS_PLAY;
    g.beatT = 0; g.waveId = -1; g.waveSpawned = false; g.waveStep = 0; g.bossActive = false; g.bossPhaseId = -1; g.bossId = -1; g.bossPtr = nullptr;
    g.closeDelay = 0; g.beatEndDelay = 0; g.beatClearPending = false; g.beatClearT = 0; g.fxEvent = 0;
    g.enemies.clear(); g.projs.clear(); g.zones.clear(); g.fxs.clear(); g.ghosts.clear(); g.texts.clear();
    g.haste = 0; g.hasteT = 0; g.riposteT = 0; g.timeZeroT = 0; g.barrierT = 0; g.bronzeT = 0; g.overclockT = 0; g.sonarT = 0; g.gravitySlowT = 0;
    g.dodgeIFrames = 0; g.dodging = false; g.dodgeT = 0;
    g.heroLocked = false; g.forcedHero = -1;
    g.castFxT = 0.0f; g.castingSkill = false; g.ignoreSkillCost = false;
    g.redQteActive = false; g.redQteT = 0.0f; g.redQteEnemyId = -1; g.redQteFxT = 0.0f; g.redQteFxKind = 0; g.slowmoT = 0.0f; g.redQteCd = 5.0f + frandRange(0.0f, 3.0f);
    g.comboSelecting = false; g.comboAnimating = false; g.comboAnimT = 0; g.comboHandoffT = 0.0f; g.comboHandoffFrom = g.comboHandoffTo = -1; g.comboChain.clear(); for (int ci = 0; ci < HERO_COUNT; ci++) g.comboUsed[ci] = false;
    g.cgId = -1; g.cgT = 0.0f; g.chestOpened = 0; g.chestT = 0; g.chestEquippedSlot = -1;
    if (g.curBeat) { g.sceneId = g.curBeat->scene; }
    configure_scene_arena(g.sceneId);
}
// 特定剧情强制指定出战角色（该战斗节拍内锁定换人；其余战斗可自由换人/连携）
static int forced_hero_for_beat(int st, int bt) {
    if (st < 0 || st >= (int)STAGES.size()) return -1;
    if (bt < 0 || bt >= (int)STAGES[st].beats.size()) return -1;
    const Beat& b = STAGES[st].beats[bt];
    if (b.kind == BEAT_WAVE) {
        switch (b.waveId) {
            case W_IRON_ALLEY: case W_DARK_22: return H_LPY;
            case W_LIGHT_25: case W_BOUNTY: return H_LJZ;
            case W_LIGHT_28: case W_SPILLWAY: return H_QYD;
            case W_DARK_11: case W_EAST_PINE: return H_WMQ;
            case W_MANOR_ESCAPE: return H_FZX;
            case W_GLACIER_ELITES: return H_CSJ;
            default: break;
        }
    }
    if (b.kind == BEAT_BOSS) {
        switch (b.bossId) {
            case BOSS_OPTIC_GUARD: return H_LJZ;
            case BOSS_ZHANG_GLACIER: return H_QYD;
            case BOSS_BLIND_BEAST: return H_LPY;
            case BOSS_LINLI_1: return H_HZX;
            case BOSS_LINLI_2: return H_LPY;
            case BOSS_ZHANG_CAVE: return H_LJZ;
            default: break;
        }
    }
    if (b.kind == BEAT_WAVE && st == 0) {
        return (b.waveId == W_TUTORIAL || b.waveId == W_PROLOGUE_2) ? H_QYD : -1;
    }
    if (b.kind == BEAT_BOSS && st == 0 && b.bossId == BOSS_WYVERN) return H_LYZ; // 李昀泽迎战纯血亚龙
    if (st == 2) {
        if (b.kind == BEAT_WAVE && b.waveId == W_MERC_OUTER) return H_QYD;
        if (b.kind == BEAT_WAVE && b.waveId == W_HALL_HORDE) return H_WMQ;   // 君焰清场
        if (b.kind == BEAT_WAVE && b.waveId == W_HALL_TURRETS) return H_LPY; // 审判篮球对机枪
    }
    if (st == 3) {
        if (b.kind == BEAT_WAVE && b.waveId == W_HEAVY_1) return H_HZX;     // 风王之瞳
        if (b.kind == BEAT_WAVE && b.waveId == W_HEAVY_2) return H_WMQ;     // 君焰重装
    }
    if (st == 4) {
        if (b.kind == BEAT_BOSS && b.bossId == BOSS_REN_1) return H_CSJ;    // 刹那对王权
        if (b.kind == BEAT_BOSS && b.bossId == BOSS_REN_2) return H_QYD;    // 双刀接烛龙
    }
    if (st == 5) {
        if (b.kind == BEAT_BOSS && (b.bossId == BOSS_REN_3 || b.bossId == BOSS_REN_4)) return H_LJZ; // 时间零·千刃
    }
    return -1;
}
// Short approaches reuse the movement controls, with no timer or fight.
static const char* approach_goal() {
    int d=g.curBeat->dialogueId;
    if(d==DLG_TUNNEL_DESCEND)return u8"排风竖井 · 靠近光栅";
    if(d==DLG_BRONZE_DOOR)return u8"中转大厅 · 找到青铜门";
    if(g.stageIdx==INTERLUDE+1 && g.beatIdx==2)return u8"倒悬古城 · 检查排水沟";
    if(g.stageIdx==TOWERS+4 && g.beatIdx==0)return u8"光塔三十二层 · 找配电箱";
    if(g.stageIdx==TOWERS+5 && g.beatIdx==0)return u8"尘塔三十四层 · 追踪爪痕";
    if(g.stageIdx==MANOR+3 && g.sceneId==SC_GLACIER_GATE)return u8"勃朗峰 · 沿冰脊靠近巨门";
    return nullptr;
}
void begin_beat() {
    if (STAGES.empty()) init_data();
    if (g.stageIdx < 0 || g.stageIdx >= (int)STAGES.size()) return;
    auto& beats = STAGES[g.stageIdx].beats;
    if (g.beatIdx < 0 || g.beatIdx >= (int)beats.size()) { finish_stage(); return; }
    g.curBeat = &beats[g.beatIdx];
    reset_beat_runtime();
    g.sceneId = g.curBeat->scene; g.sceneT = 0; g.curBeat = &beats[g.beatIdx];
    if (!g_restoringBeat && g.curBeat->kind != BEAT_END) {
        // 每次进入新节拍静默存档，玩家退出后可从当前位置继续
        g.save.arrived=false;
        g.save.hasResume = true; g.save.resumeStage = g.stageIdx; g.save.resumeBeat = g.beatIdx; g.save.resumeDlgLine = 0;
        g.save.unlockedStage = std::max(g.save.unlockedStage, g.stageIdx);
        write_save(g.save);
    }
    if (g.curBeat->kind == BEAT_DIALOGUE) {
        // 竖井落地后仍能控制角色，靠近第一道光栅才开始本段原有对白。
        if(const char* goal=approach_goal()){
            g.route.goal=goal;
            g.props.clear();g.pickups.clear();
            g.state=GS_PLAY;g.camX=360;g.dlgId=-1;
            g.playerX=g.arenaL+36;g.playerY=206;g.playerFacing=1;
            g.route.active=g.route.passage=g.route.walkIn=true;
            g.arenaR+=116;g.route.finish=g.arenaR;g.route.start=g.playerX;
            if(g.sceneId==SC_GATE)radio(H_HZX,u8"烟散了。看大厅尽头，门上有龙文。");
            if(g.sceneId==SC_INVERTED)radio(H_FZX,u8"先别追霍燃。沟边有个人，一直没动。");
            if(g.sceneId==SC_TOWER_LIGHT_32)radio(H_QYD,u8"听，墙根有马达声。顺着线走。");
            if(g.sceneId==SC_TOWER_DARK_34)radio(H_LHX,u8"灰里这几道印，快赶上我的胳膊了。");
            if(g.sceneId==SC_GLACIER_GATE)radio(H_LJZ,u8"飞机留在裂谷。沿冰脊走，别露头。");
            g.route.next=g.arenaR-64;
            g.interactPrompt=false;g.interactPromptKind=0;
            g.liuSummonT=0;g.playerMoving=false;g.comboCount=0;
            if(!g_restoringBeat)snapshot_beat();
            return;
        }
        start_dialogue(g.curBeat->dialogueId);
        return;
    }
    if (g.curBeat->kind == BEAT_CG) {
        g.cgId = g.curBeat->cgId; g.cgT = 0.0f; g.beatT = 0.0f;
        g.state = GS_CG;
        return;
    }
    if (g.curBeat->kind == BEAT_CHEST) {
        g.chestBeat = g.beatIdx; g.chestT = 0; g.chestEquippedSlot = -1;
        g.chestRewardKind = g.curBeat->chestKind; g.chestRewardId = g.curBeat->chestArg;
        int serial = g.curBeat->chestSerial;
        bool claimed = serial >= 0 && serial < 64 && ((g.save.claimedChests >> serial) & 1ULL);
        g.chestOpened = claimed ? 2 : 0;
        g.state = GS_CHEST; g.beatT = 0.0f;
        return;
    }
    if (g.curBeat->kind == BEAT_FX) {
        g.state = GS_FX; start_fx(g.curBeat->fxId);
        return;
    }
    if (g.curBeat->kind == BEAT_END) {
        finish_stage();
        return;
    }
    if (g.curBeat->kind == BEAT_WAVE || g.curBeat->kind == BEAT_BOSS) {
        if (!g_restoringBeat) prep_party_for_combat();
        // 特定剧情强制切到指定角色出战，并锁定该节拍的换人
        int fh = forced_hero_for_beat(g.stageIdx, g.beatIdx);
        if (fh >= 0) {
            int slot = -1; for (int i = 0; i < g.rosterCount; i++) if (g.roster[i] == fh) { slot = i; break; }
            if (slot < 0 && g.rosterCount < 9) { slot = g.rosterCount; g.roster[g.rosterCount++] = fh; }
            if (slot >= 0) { g.activeSlot = slot; g.active = fh; }
            g.heroLocked = false; g.forcedHero = fh; // 剧情指定仅作为该节拍的默认出战角色，玩家仍可自由换人

        } else { g.heroLocked = false; g.forcedHero = -1; }
        if (!g_restoringBeat) snapshot_beat();
        g.state = GS_PLAY;
        g.playerX = g.arenaL + (g.arenaR - g.arenaL) * 0.27f;
        g.playerY = (g.arenaT + g.arenaB) * 0.5f + 28.0f;
        g.camX = ARENA_X - 240;
        if (g.curBeat->kind == BEAT_WAVE) {
            g.waveId = g.curBeat->waveId; g.waveSpawned = false; g.waveStep = 0; g.closeDelay = 0.45f;
        } else {
            g.bossPhaseId = g.curBeat->bossId; g.bossActive = true; g.closeDelay = 0.55f;
        }

    }
}
void next_beat() {
    if (g.stageIdx < 0 || g.stageIdx >= (int)STAGES.size()) return;
    g.beatIdx++;
    if (g.beatIdx >= (int)STAGES[g.stageIdx].beats.size()) { finish_stage(); return; }
    g.fxId = -1;
    begin_beat();
}
void finish_stage() {
    g.beatClearPending = false; g.bossActive = false;
    int last = last_stage();
    g.save.unlockedStage = std::max(g.save.unlockedStage, std::min(last, g.stageIdx + 1));
    g.newKeepsake = -1;
    for (const auto& a : ACCESSORIES) {
        if (a.rewardStage != g.stageIdx || accessory_owned(a.id)) continue;
        grant_accessory(a.id);
        g.newKeepsake = a.id;
    }
    if (g.stageIdx >= 6) g.save.lyzUnlocked = true; // 第一部结束即解锁李昀泽回响
    if (g.stageIdx >= last) {
        g.save.cleared = true; g.save.lyzUnlocked = true; g.save.unlockedStage = last;
        g.save.hasResume = false; g.save.resumeDlgLine = 0;
    } else {
        // 无缝续接：直接预存下一段剧情的起点
        g.save.hasResume = true; g.save.resumeStage = g.stageIdx + 1; g.save.resumeBeat = 0; g.save.resumeDlgLine = 0;
    }
    write_save(g.save);
    // 不弹章节结算菜单：仅用极短的淡出过场自动进入后续剧情
    g.state = GS_CLEAR; g.titleT = 0; g.pauseIdx = 0; g.menuIdx = 0; g.fxId = -1; g.dlgId = -1; g.fadeBlack = 0.0f; g.rosterOpen = false; g.comboSelecting = false; g.comboAnimating = false; g.heroLocked = false;
    g.flashWhite = std::max(g.flashWhite, 0.18f);
}

// ============================ 交互动作 ============================
#include "control_logic.h"
#include "device_logic.h"
void trigger_action(HitAction a, int arg) {
    if(a==HA_UPDATE){if(g.state==GS_TITLE&&!g.editMode&&appUpdate::manual)appUpdate::manual();return;}
#ifdef GOUZU_RAID
    if(a==HA_RAID){raid::action(arg);return;}
    if(raid::active){
        if(a==HA_BASIC)g.keyPressed[K_ATTACK]=true;
        if(a==HA_DODGE)g.keyPressed[K_DODGE]=true;
        if(a==HA_SKILL&&arg>=0&&arg<3)g.keyPressed[K_S1+arg]=true;
        return;
    }
#endif
    if(a==HA_BIND){control_action(arg);return;}
    if(g.editMode)return;
    if(a==HA_TUTOR_SKIP){
        if(!g.tutorialDone&&g.redQteActive){
            g.redQteActive=false;g.redQteEnemyId=-1;g.redQteCd=4;
        }
        g.tutorialDone=true;return;
    }
    if (a == HA_MENU_START || a == HA_MENU_CONTINUE || a == HA_MENU_CHAPTERS || a == HA_MENU_HELP || a == HA_CHAPTER ||
        a == HA_BACK_TITLE || a == HA_RESUME || a == HA_RESTART_BEAT || a == HA_RETRY_BEAT || a == HA_CONTINUE || a == HA_PAUSE ||
        a == HA_ROSTER_OPEN || a == HA_ROSTER_CLOSE || a == HA_COMBO_PICK || a == HA_COMBO_CANCEL ||
        a == HA_MENU_EQUIP || a==HA_TRAIN || a==HA_INVEST || a == HA_EQUIP_SLOT || a == HA_EQUIP_ITEM || a == HA_EQUIP_UNEQUIP || a == HA_EQUIP_CLOSE || a == HA_EQUIP_BACK ||
        a == HA_CHEST_OPEN || a == HA_CHEST_TAKE || a == HA_CHEST_SLOT || a == HA_CG_NEXT) audio_sfx(SFX_UI);
    switch (a) {
        case HA_MENU_START:
            if (g.state == GS_TITLE) {
                // 从头开始一段完整故事：清空当前续玩点，保留已解锁的隐藏角色
                g.save.bestStage=std::max(g.save.bestStage,g.save.unlockedStage);
                g.save.unlockedStage = 0; g.save.cleared = false;
                g.save.hasResume = false; g.save.resumeStage = 0; g.save.resumeBeat = 0; g.save.resumeDlgLine = 0;
                write_save(g.save);
                start_stage(0, false, 0);
            }
            break;
        case HA_MENU_CONTINUE:
            if (g.state == GS_TITLE) {
                if (g.save.hasResume) {
                    int st = std::max(0, std::min(last_stage(), g.save.resumeStage));
                    int bt = std::max(0, std::min((int)STAGES[st].beats.size() - 1, g.save.resumeBeat));
                    bool arrived=g.save.arrived;
                    int dl = g.save.resumeDlgLine;
                    start_stage(st, false, bt);
                    if((dl>0 || arrived) && g.route.walkIn){
                        g.route.passage=g.route.walkIn=false;
                        start_dialogue(g.curBeat->dialogueId);
                    }
                    if (dl > 0 && g.state == GS_DIALOGUE && g.dlgId >= 0 && g.dlgId < (int)DIALOGUES.size()) {
                        int li = std::min(dl, (int)DIALOGUES[g.dlgId].lines.size() - 1);
                        g.dlgLine = li; g.dlgChars = 9999.0f; g.dlgLineDone = true;
                    }
                } else if (g.save.cleared) {
                    g.state = GS_ENDING; g.titleT = 0; g.time = 1.0; g.sceneId = SC_GLACIER_ICE; g.fadeBlack = 0.0f;
                } else start_stage(std::max(0, std::min(last_stage(), g.save.unlockedStage)), false, 0);
            }
            break;
        case HA_MENU_CHAPTERS:
            if (g.state == GS_TITLE) { g.state = GS_CHAPTERS; g.chapterIdx = std::max(0, std::min(last_stage(), g.save.unlockedStage)); g.chapterScroll = std::max(0, std::min(last_stage()-7, g.chapterIdx-3)); }
            break;
        case HA_MENU_EQUIP:
            if (g.state == GS_TITLE || g.state == GS_PAUSE) {
                g.equipFrom = (g.state == GS_PAUSE) ? 1 : 0;
                g.equipSlot = 0; g.equipSel = 0; g.equipMsg = u8"选择槽位，再选择一件已拥有的饰品。"; g.equipMsgT = 2.0f;
                g.training=false; g.state = GS_EQUIP; g.rosterOpen = false;
            }
            break;
        case HA_MENU_HELP:
            if (g.state == GS_TITLE) { g.state = GS_HELP; g.helpFrom = 0; }
            break;
        case HA_MENU_QUIT:
            g.quitRequested = true; break;
        case HA_CHAPTER_PAGE:
            if (g.state == GS_CHAPTERS) {
                g.chapterScroll = std::max(0, std::min(last_stage() - 7, g.chapterScroll + arg));
                g.chapterIdx = g.chapterScroll;
            }
            break;
        case HA_CHAPTER:
            if (g.state == GS_CHAPTERS && arg >= 0 && arg < (int)STAGES.size()) {
                if (arg <= g.save.unlockedStage || g.chapterUnlockedAll || g.save.cleared) start_stage(arg, false, 0);
            }
            break;
        case HA_BACK_TITLE:
            start_title(); break;
        case HA_RESUME:
            if (g.state == GS_PAUSE) { g.state = g.pauseFrom; g.pauseFrom = GS_PLAY; }
            break;
        case HA_RESTART_BEAT:
        case HA_RETRY_BEAT:
            if (g.state == GS_PAUSE || g.state == GS_GAMEOVER || g.state == GS_PLAY) restore_snapshot();
            break;
        case HA_CONTINUE:
            if (g.state == GS_FX) { if (g.fxT > 0.5f) g.fxT = g.fxDur; }
            else if (g.state == GS_CLEAR) {
                if (g.stageIdx >= last_stage()) { g.state = GS_ENDING; g.titleT = 0; g.sceneId = SC_GLACIER_ICE; g.fadeBlack = 0.0f; }
                else start_stage(g.stageIdx + 1, false, 0);
            } else if (g.state == GS_ENDING) { g.state = GS_CREDITS; g.titleT = 0; }
            break;
        case HA_CG_NEXT:
            if (g.state == GS_CG) { g.cgId = -1; next_beat(); }
            break;
        case HA_CHEST_OPEN:
            if (g.state == GS_CHEST && g.chestOpened == 0) open_chest_now();
            break;
        case HA_CHEST_TAKE:
            if (g.state == GS_CHEST) claim_chest_reward();
            break;
        case HA_CHEST_SLOT:
            if (g.state == GS_CHEST && g.chestOpened == 1 && g.chestRewardKind == 0 && g.chestRewardId >= 0) {
                equip_accessory_slot(arg, g.chestRewardId); g.chestEquippedSlot = arg;
                g.equipMsg = std::string(u8"已装备至槽位 ") + std::to_string(arg + 1); g.equipMsgT = 2.0f;
            }
            break;
        case HA_TRAIN:
            if(g.state==GS_EQUIP)g.training=!g.training;
            break;
        case HA_INVEST:
            if(g.state==GS_EQUIP && g.training){
                if(arg==TAL_COUNT)for(int& rank:g.save.trained)rank=0;
                else if(arg>=0&&arg<TAL_COUNT){
                    g.track=arg;
                    if(g.save.unspent()>0&&talent_lv(arg)<TALENTS[arg].maxLv)++g.save.trained[arg];
                }
                refresh_stage_stats(true);
                write_save(g.save);
            }
            break;
        case HA_EQUIP_SLOT:
            if (g.state == GS_EQUIP) g.equipSlot = std::max(0, std::min(2, arg));
            break;
        case HA_EQUIP_ITEM:
            if (g.state == GS_EQUIP && arg >= 0 && arg < ACC_COUNT && accessory_owned(arg)) {
                int owned[ACC_COUNT];
                int n = get_owned_accessories(owned, ACC_COUNT);
                g.equipSel = std::find(owned, owned + n, arg) - owned;
                equip_accessory_slot(g.equipSlot, arg);
                g.equipMsg = std::string(ACCESSORIES[arg].name) + u8" 已装备至槽位 " + std::to_string(g.equipSlot + 1);
                g.equipMsgT = 2.0f;
            }
            break;
        case HA_EQUIP_UNEQUIP:
            if (g.state == GS_EQUIP) { unequip_slot(g.equipSlot); g.equipMsg = u8"已卸下该槽位饰品。"; g.equipMsgT = 2.0f; }
            break;
        case HA_EQUIP_CLOSE:
        case HA_EQUIP_BACK:
            if (g.state == GS_EQUIP) {
                write_save(g.save);
                if (g.equipFrom == 1) { g.state = GS_PAUSE; g.pauseIdx = 0; } else g.state = GS_TITLE;
            }
            break;
        case HA_DIALOGUE_ADVANCE:
            if (g.state == GS_DIALOGUE) advance_dialogue();
            else if (g.state == GS_FX) { if (g.fxT > 0.5f) g.fxT = g.fxDur; }
            break;
        case HA_PAUSE:
            if (g.state==GS_PLAY || g.state==GS_DIALOGUE) {
                g.pauseFrom=g.state; g.rosterOpen=false; g.state=GS_PAUSE; g.pauseIdx=0;
                g.pressFx[5]=1; game_save_checkpoint();
            } else if (g.state==GS_PAUSE) { g.state=g.pauseFrom; g.pauseFrom=GS_PLAY; }
            break;
        case HA_NEXT_HERO:
            if(g.state==GS_PLAY && !g.rosterOpen && g.comboHandoffT<=0) next_alive_hero();
            break;
        case HA_CREDITS_BACK:
            if (g.state == GS_CREDITS) start_title();
            break;
        case HA_SHAKE:
            g.save.camera=(g.save.camera+2)%3;
            write_save(g.save);break;
        case HA_TOGGLE_BTN:
            g.save.screenButtons = !g.save.screenButtons; write_save(g.save); break;
        case HA_SWITCH:
            if (g.state == GS_PLAY && !g.comboSelecting && !g.comboAnimating) switch_hero(arg);
            break;
        case HA_ROSTER_OPEN:
            if (g.state == GS_PLAY && !g.comboSelecting && !g.comboAnimating) {
                g.input.roster=g.activeSlot;
                g.rosterOpen = true; g.joyX = 0.0f; g.joyY = 0.0f; g.joyHeld = false; g.pressFx[5] = 1.0f;
            }
            break;
        case HA_ROSTER_CLOSE:
            if (g.state == GS_PLAY) g.rosterOpen = false;
            break;
        case HA_ROSTER_PICK:
            if (g.state == GS_PLAY && g.rosterOpen && arg >= 0 && arg < g.rosterCount) {
                int target = g.roster[arg];
                if (target == g.active) { g.rosterOpen = false; break; }
                if (hero_usable(target)) { switch_hero(arg, true); g.rosterOpen = false; }
                else audio_sfx(SFX_UI);
            }
            break;
        case HA_SKILL:
            if (g.state == GS_PLAY && !g.route.walkIn && !g.comboAnimating) cast_skill(arg);
            break;
        case HA_BASIC:
            if (g.state == GS_PLAY && !g.route.walkIn && !g.comboAnimating) basic_attack();
            break;
        case HA_DODGE:
            if (g.state == GS_PLAY && !g.route.walkIn && !g.comboAnimating) do_dodge();
            break;
        case HA_SUMMON_LIU:
            if (g.state == GS_PLAY && !g.route.walkIn && !g.comboAnimating) summon_liu_skill();
            break;
        case HA_INTERACT:
            if (g.state == GS_PLAY && !g.comboAnimating) try_player_interact();
            break;
        case HA_COMBO_PICK:
        case HA_COMBO_CANCEL:
            break; // 连携已改为瞬发单次换人，不再有停帧选择界面
        default: break;
    }
}
void update_menu(float dt) {
    if (g.state != GS_TITLE) g.titleT += (int)(dt * 1000.0f);
    if (g.state == GS_TITLE) { update_title(dt); return; }
    if (g.state == GS_CHAPTERS) {
        int n = (int)STAGES.size();
        if (g.keyPressed[K_UP]) g.chapterIdx = (g.chapterIdx + n - 1) % n;
        if (g.keyPressed[K_DOWN]) g.chapterIdx = (g.chapterIdx + 1) % n;
        if (g.chapterIdx < g.chapterScroll) g.chapterScroll = g.chapterIdx;
        if (g.chapterIdx >= g.chapterScroll + 8) g.chapterScroll = g.chapterIdx - 7;
        g.chapterScroll = std::max(0, std::min(n-8, g.chapterScroll));
        if (g.keyPressed[K_CONFIRM]) trigger_action(HA_CHAPTER, g.chapterIdx);
        if (g.keyPressed[K_CANCEL]) trigger_action(HA_BACK_TITLE);
    } else if (g.state == GS_HELP) {
        if (g.keyPressed[K_CONFIRM] || g.keyPressed[K_CANCEL]) trigger_action(HA_BACK_TITLE);
    } else if (g.state == GS_PAUSE) {
        int n = g.pauseFrom==GS_DIALOGUE ? 2 : 6;
        if (g.keyPressed[K_UP]) g.pauseIdx = (g.pauseIdx + n - 1) % n;
        if (g.keyPressed[K_DOWN]) g.pauseIdx = (g.pauseIdx + 1) % n;
        if (g.keyPressed[K_CANCEL]) { trigger_action(HA_RESUME); return; }
        if (g.keyPressed[K_CONFIRM]) {
            if (g.pauseIdx == 0) trigger_action(HA_RESUME);
            else if (g.pauseFrom==GS_DIALOGUE) trigger_action(HA_BACK_TITLE);
            else if (g.pauseIdx == 1) trigger_action(HA_RESTART_BEAT);
            else if (g.pauseIdx == 2) trigger_action(HA_MENU_EQUIP);
            else if (g.pauseIdx == 3) trigger_action(HA_TOGGLE_BTN);
            else if(g.pauseIdx==4)trigger_action(HA_SHAKE);
            else trigger_action(HA_BACK_TITLE);
        }
    } else if (g.state == GS_CG) {
        if (g.keyPressed[K_CONFIRM] || g.keyPressed[K_CANCEL] || g.keyPressed[K_INTERACT]) trigger_action(HA_CG_NEXT);
    } else if (g.state == GS_CHEST) {
        if (g.keyPressed[K_CONFIRM] || g.keyPressed[K_CANCEL] || g.keyPressed[K_INTERACT]) {
            if (g.chestOpened == 0) trigger_action(HA_CHEST_OPEN); else trigger_action(HA_CHEST_TAKE);
        }
    } else if (g.state == GS_EQUIP) {
        if(g.keyPressed[K_S1]){trigger_action(HA_TRAIN);return;}
        if(g.training){
            if(g.keyPressed[K_UP])g.track=(g.track+TAL_COUNT-1)%TAL_COUNT;
            if(g.keyPressed[K_DOWN])g.track=(g.track+1)%TAL_COUNT;
            if(g.keyPressed[K_CONFIRM])trigger_action(HA_INVEST,g.track);
            if(g.keyPressed[K_BACKSPACE])trigger_action(HA_INVEST,TAL_COUNT);
            if(g.keyPressed[K_CANCEL])trigger_action(HA_TRAIN);
            return;
        }
        if (g.keyPressed[K_LEFT]) { g.equipSlot = (g.equipSlot + 2) % 3; trigger_action(HA_EQUIP_SLOT, g.equipSlot); }
        if (g.keyPressed[K_RIGHT]) { g.equipSlot = (g.equipSlot + 1) % 3; trigger_action(HA_EQUIP_SLOT, g.equipSlot); }
        int owned[ACC_COUNT]; int n = get_owned_accessories(owned, ACC_COUNT);
        if (n > 0) {
            if (g.keyPressed[K_UP]) g.equipSel = (g.equipSel + n - 1) % n;
            if (g.keyPressed[K_DOWN]) g.equipSel = (g.equipSel + 1) % n;
            if (g.equipSel >= n) g.equipSel = 0;
            if (g.keyPressed[K_CONFIRM]) trigger_action(HA_EQUIP_ITEM, owned[g.equipSel]);
        }
        if (g.keyPressed[K_BACKSPACE]) trigger_action(HA_EQUIP_UNEQUIP);
        if (g.keyPressed[K_CANCEL]) trigger_action(HA_EQUIP_BACK);
    } else if (g.state == GS_CLEAR) {
        // 短暂黑场过渡后自动续播下一段剧情（也可按确认键直接衔接）
        if (g.titleT >= (g.newKeepsake >= 0 ? 3200 : 650) || g.keyPressed[K_CONFIRM] || g.keyPressed[K_CANCEL]) trigger_action(HA_CONTINUE);
    } else if (g.state == GS_GAMEOVER) {
        if (g.keyPressed[K_CONFIRM]) trigger_action(HA_RETRY_BEAT);
        if (g.keyPressed[K_CANCEL]) trigger_action(HA_BACK_TITLE);
    } else if (g.state == GS_ENDING) {
        if (g.keyPressed[K_CONFIRM]) trigger_action(HA_CONTINUE);
        if (g.keyPressed[K_CANCEL]) trigger_action(HA_BACK_TITLE);
    } else if (g.state == GS_CREDITS) {
        if (g.keyPressed[K_CONFIRM] || g.keyPressed[K_CANCEL]) trigger_action(HA_CREDITS_BACK);
    }
}

// ============================ 战后宝箱 / 剧情 CG / 装备界面 ============================
void open_chest_now() {
    if (g.state != GS_CHEST || g.chestOpened != 0 || !g.curBeat) return;
    int serial = g.curBeat->chestSerial;
    if (serial >= 0 && serial < 64) { g.save.claimedChests |= (1ULL << serial); }
    int kind = g.curBeat->chestKind;
    int arg = g.curBeat->chestArg;
    if (kind == 0) {
        if (arg < 0 || arg >= ACC_COUNT) arg = 0;
        grant_accessory(arg);
        g.chestRewardKind = 0; g.chestRewardId = arg;
    } else {
        if (arg < 0 || arg >= TAL_COUNT) arg = TAL_DODGE_CD;
        // 已满级时自动改发尚未满级的天赋球，避免浪费宝箱
        if (g.save.talentLv[arg] >= TALENTS[arg].maxLv) {
            for (int i = 0; i < TAL_COUNT; i++) if (g.save.talentLv[i] < TALENTS[i].maxLv) { arg = i; break; }
        }
        grant_talent(arg);
        g.chestRewardKind = 1; g.chestRewardId = arg;
    }
    g.chestOpened = 1;
    write_save(g.save);
    audio_sfx(SFX_CLEAR);
}
void claim_chest_reward() {
    if (g.state != GS_CHEST) return;
    g.chestOpened = 0; g.chestBeat = -1;
    next_beat();
}
void update_cg(float dt) {
    g.cgT += dt;
    if (g.autoBot && g.cgT > 0.8f) { g.cgId = -1; next_beat(); }
}
void update_chest(float dt) {
    (void)dt; g.chestT++;
    if (g.autoBot) {
        if (g.chestOpened == 0 && g.chestT > 25) open_chest_now();
        else if (g.chestOpened >= 1 && g.chestT > 70) { g.chestT = 0; claim_chest_reward(); }
    }
}
void update_equip(float dt) {
    if (g.equipMsgT > 0.0f) g.equipMsgT = std::max(0.0f, g.equipMsgT - dt);
}

// ============================ 伤害 / 队伍切换 ============================
static void fx_impact_fx(float x, float y, float size, int color, float angle);
static void fx_ring(float,float,float,int,float,float,float);
static void fx_beam(float,float,float,float,float,int,float,float);
static void start_combo_chain();
static bool summon_liu_skill();
static void update_tutorial_step(float dt);
static void fx_sigil_fx(float x, float y, float radius, int c1, int c2, float life, float delay);
#include "encounters.h"
struct StrikeScope{
    int old;
    explicit StrikeScope(int weight):old(g.strikeClass){g.strikeClass=weight;}
    ~StrikeScope(){g.strikeClass=old;}
};
// Hold only the struck sprite for at most two animation frames. No change to
// attack timers, hitboxes, player input, or the host's simulation clock.
static void touch_enemy(Enemy& e,int hero,int weight){
    auto& c=g.heroes[hero].touch;
    if(c.age<.09f&&weight<=c.weight)return;
    c={0,e.x,e.y,weight,g.playerX<=e.x?1:-1,(c.serial+1)&31,e.id};
#ifdef GOUZU_RAID
    if(raid::live)return;
#endif
    audio_sfx(touch_sound(hero,weight));
}
static bool g_fx_deathGuard = false;
static void apply_damage(Enemy& e, float dmg, bool crit, int color, bool big, bool ignoreDefense, int sourceHero, float knockX, float knockY, bool silent) {
    if (!e.alive || e.spawnT > 0.35f) return;
#ifdef GOUZU_RAID
    raid::SourceScope owner(sourceHero);
#endif
    if(sourceHero>=0 && sourceHero<HERO_COUNT && !silent){
        auto& striker=g.heroes[sourceHero];
        if(crit&&wearing(ACC_CRYSTAL)&&striker.crystalCd<=0){
            striker.crystalCd=2;
            striker.cd[0]=std::max(0.f,striker.cd[0]-.8f);
            if(wearing(ACC_MIRROR))e.markT=std::max(e.markT,1.1f);
        }
        if(!e.boss){
            if(e.stance==5){
                e.stance=0;e.stunT=.55f;e.recover=2.7f;
                fx_ring(e.x,e.y,.24f,0x83ffcf,26,0,0);
            }
            if(e.guard>0){
                bool flank=(g.playerX-e.x)*e.dirX+(g.playerY-e.y)*e.dirY<0;
                if(flank||g.castingSkill||big||crit||ignoreDefense){
                    e.guard=0;e.stance=0;e.recover=1.3f;e.stunT=.75f;
                    fx_ring(e.x,e.y,.24f,0xffca76,33,0,0);
                    dmg*=1.2f;
                }else dmg*=.45f;
            }
            if(e.ward>0)dmg*=.72f;
        }
    }
    if(e.scanT>0 && !silent && sourceHero>=0 && sourceHero!=H_FZX){
        dmg*=1.18f;
        if(e.scanT>1.6f)fx_ring(e.x,e.y,.16f,0x76eeff,22,0,8);
    }
    if (e.markT > 0) dmg *= 1.25f;
    if (sourceHero>=0 && !silent) {
        if (e.type==ET_TURRET && sourceHero==H_LPY && g.stageIdx==2) {
            dmg*=1.5f;
            e.shootCd=std::max(e.shootCd,.52f);
            add_burst(e.x,e.y,4,0xFFE394,120,.18f,1,0);
        }
        if (e.type==ET_ZHANG_MIRROR && e.openingT<=0) {
            // 镜瞳跟上同一个人的节奏。换手后在不同角度夹击，给本体留下破绽。
            if (e.mirrorHero!=sourceHero) {
                if(e.mirrorT>0 && e.mirrorCount>=3) {
                    e.openingT=1.65f;
                    add_burst(e.x,e.y,14,0xFFDA85,175,.31f,1,0);
                }
                e.mirrorHero=sourceHero; e.mirrorCount=0;
            }
            e.mirrorT=2.2f;
            if(++e.mirrorCount>3) dmg*=.66f;
        }
        if (e.type==ET_BLIND_BEAST && e.openingT<=0) dmg*=.8f;
        if (e.type==ET_LINLI && e.phaseId==BOSS_LINLI_2 && e.gridLive()) {
            if(sourceHero==H_LPY && !e.exposed) {
                e.exposed=true;
                add_burst(e.x,e.y,12,0xCCEEFF,200,.32f,1,0);
            } else if(e.exposed && sourceHero==H_CSJ) {
                --e.feeders;
                add_burst(e.x,e.y,12,0x74FFC0,160,.35f,1,0);
                if(!e.gridLive()) {e.openingT=4; g.story.sweepT=0; audio_sfx(SFX_BOOM);}
            }
            dmg*=1.f-.055f*e.feeders;
        }
        duel_hit(e,sourceHero);
        if(e.openingT>0) dmg*=1.32f;
    }
    // 青铜守护代伤后，下一次直击触发反击；持续伤害不消耗窗口。
    if (sourceHero >= 0 && !silent && g.riposteT > 0) {
        g.riposteT = 0;
        dmg += 8.0f;
        fx_impact_fx(e.x, e.y, 36, 0xFFD079, 0.6f);
    }
#ifdef GOUZU_RAID
    if(raid::live&&sourceHero>=0){
        const auto& w=*raid::live->view;
        for(int i=0;i<raid::seats;i++)if(w.team[i]&&w.hero(i)==sourceHero){
            const auto& b=w.builds[i];
            if(b.rank&&b.path==0){
                if(!crit&&!silent)crit=frand()<.09f+.012f*b.rank;
                if(crit||e.openingT>0)dmg*=1.12f+.027f*b.rank;
            }
            if(b.crests&1&&g.castingSkill)dmg*=1.1f;
            if(b.crests&2&&w.player[i].perfect>0)dmg*=1.3f;
            if(b.crests&4&&e.openingT>0)dmg*=1.18f;
            break;
        }
    }
#endif
    if (crit) dmg *= 1.65f;
    if (!ignoreDefense) dmg *= (1.0f - clampf(e.defense, 0.0f, 0.75f));
    if (sourceHero >= 0) dmg *= PLAYER_DMG_MUL * equip_atk_mul() * (g.castingSkill ? SKILL_DMG_MUL * talent_skill_mul() : 1.0f); // 技能伤害再削减，并计入饰品/天赋增幅
    if (g.autoBot && g.testMode) dmg *= 2.4f; // 仅自动通关测试夹具加速，正常游玩不生效
    dmg = std::max(1.0f, dmg);
    if(e.boss && !e.duel.broken){
        const float floor=boss_floor(e);
        if(floor<=0 && e.phaseId>=0 && e.phaseId<BOSS_COUNT)
            dmg*=e.hp>e.maxHp*.48f?.65f:.42f;
        if(floor>0){
            dmg=std::min(dmg*.65f,std::max(0.f,e.hp-floor));
            if(dmg<=0){e.duel.pulse=std::max(e.duel.pulse,.14f);return;}
        }
    }
    if(!silent&&sourceHero>=0&&sourceHero<HERO_COUNT){
        int weight=std::max(g.strikeClass,crit?2:(big||g.castingSkill)?1:0);
        if(e.boss&&e.openingT>0&&e.duel.pulse>.2f)weight=4;
        touch_enemy(e,sourceHero,weight);
        auto& a=g.story;
        if(a.impactT<.08f || crit || big){
            a.impactT=std::max(a.impactT,(crit||big||g.castingSkill)?.156f:.11f);
            a.impactX=e.x;a.impactY=e.y;a.striker=sourceHero;
        }
    }
    if(e.boss){
        e.lossHp=std::max(e.lossHp,e.hp);
        e.lossHold=.19f;
    }
    float loss=std::min(e.hp,dmg);
    e.hp -= dmg; e.flash = 0.16f; e.hitFlashT = 0.14f;
    float resist = e.boss ? 0.05f : (e.type == ET_HEAVY ? 0.35f : (e.type == ET_TURRET ? 0.0f : 1.0f));
    e.knockVx += knockX * resist; e.knockVy += knockY * resist;
    float km = sqrtf(e.knockVx * e.knockVx + e.knockVy * e.knockVy);
    if (km > 460.0f) { e.knockVx *= 460.0f / km; e.knockVy *= 460.0f / km; }
    int tc = crit ? 0xFFE27A : (color == 0 ? 0xFFFFFF : mixColor(color, 0xFFFFFF, 0.55f));
    if(!silent)combat_number(e.x,e.y-(e.boss?89.f:e.radius+38),e.id,loss,
        e.openingT>0?N_BREAK:crit?N_CRIT:big||g.castingSkill?N_HEAVY:N_HIT);
    add_burst(e.x, e.y, big ? 8 : (crit ? 4 : 2), color == 0 ? 0xFFFFFF : color, big ? 220.0f : 95.0f, 0.36f, 1, 50);
    g.stageDamage += dmg;
    if (!silent) {
        g.comboCount++; g.comboT = 2.4f; if (g.comboCount > g.maxCombo) g.maxCombo = g.comboCount;
        if (big) { g.shake = std::max(g.shake, 0.35f); }
        else if (crit) g.shake = std::max(g.shake, 0.12f);
        // 命中爆闪：星芒 + 冲击环 + 碎光，让每次攻击都有明确反馈
        if (g.fxs.size() < 100 && (big || crit || frand() < 0.62f)) {
            float isz = big ? 34.0f : (crit ? 27.0f : 20.0f + (e.boss ? 6.0f : 0.0f));
            fx_impact_fx(e.x, e.y - e.radius * 0.15f, isz, tc, frandRange(0.0f, 6.28318f));
        }
    }
    if (e.hp <= 0.0f) {
        e.hp = 0.0f;
        if (e.alive) {
            e.alive = false; e.deathT = 0.0f; g.stageKills++;
            audio_sfx(e.boss ? SFX_BOSS_DOWN : SFX_KILL);
            Fx r = makeFx(FXK_RING, e.x, e.y, 0.42f, color == 0 ? 0xFFFFFF : color, e.boss ? 160.0f : e.radius * 3.2f);
            r.z = 8; add_fx(r);
            add_burst(e.x, e.y, e.boss ? 42 : 12, color == 0 ? 0xFFFFFF : color, e.boss ? 340.0f : 170.0f, e.boss ? 0.9f : 0.5f, 1, e.boss ? 40.0f : 120.0f);
            if (!e.boss && (e.type == ET_MUTANT || (e.type == ET_DEADPOOL && e.variant == 1))) {
                enemy_ring(e.x, e.y - 6.0f, e.type == ET_MUTANT ? 8 : 5, frandRange(0.0f, 6.28318f), 148.0f, 4.0f, 3.8f, 0xFF7AAA);
            }
            if (e.phaseId == BOSS_HUO || e.phaseId == BOSS_REMNANT) {
                g.flashWhite = std::max(g.flashWhite, 0.18f);
                g.redQteActive = false;
                for (auto& p : g.projs) if (!p.fromPlayer) p.dead = true;
            } else if (e.boss) {
                g.flashWhite = std::max(g.flashWhite, 0.8f); g.shake = 1.3f;
                add_text(e.x, e.y - 96.0f, u8"击破", 0xFFE9A8, 24.0f, true);
                Fx t = makeFx(FXK_TEXT, e.x, e.y - 70.0f, 1.8f, 0xFFE9A8, 26.0f); t.text = u8"击破"; add_fx(t);
            }
            if (g_fx_deathGuard) { /* reserved */ }
        }
    }
    (void)sourceHero;
}
void damage_enemy(Enemy& e, float dmg, bool crit, float knockX, float knockY, int color, bool big, int sourceHero) {
    apply_damage(e, dmg, crit, color, big, false, sourceHero, knockX, knockY, false);
}
void damage_enemy_ignore_iframe(Enemy& e, float dmg, int color, bool big) {
    apply_damage(e, dmg, false, color, big, true, -1, 0, 0, false);
}
void damage_all_in_radius(float x, float y, float r, float dmg, int color, bool big, bool ignoreDefense, int sourceHero) {
    int count = 0;
    for (auto& e : g.enemies) {
        if (!e.alive) continue;
        float rr = r + e.radius * 0.6f;
        float dx = e.x - x, dy = (e.y - y) * 1.35f;
        if (dx * dx + dy * dy > rr * rr) continue;
        float dist = std::max(1.0f, sqrtf((e.x - x) * (e.x - x) + (e.y - y) * (e.y - y)));
        float kx = (e.x - x) / dist * 70.0f, ky = (e.y - y) / dist * 40.0f;
        bool crit = frand() < 0.12f;
        apply_damage(e, dmg, crit, color, big && count < 2, ignoreDefense, sourceHero, kx, ky, false);
        count++;
    }
}
void ignite_enemy(Enemy& e, float dur, float dps) {
    if (!e.alive) return;
    if (g.castingSkill) dps *= SKILL_DMG_MUL * talent_skill_mul();
    e.burnT = std::max(e.burnT, dur); e.burnDps = std::max(e.burnDps, dps);
    if (frand() < 0.5f) add_particle(e.x + frandRange(-8, 8), e.y, frandRange(8, 30), frandRange(-10, 10), 0, frandRange(30, 70), 0.4f, 2.4f, 0xFF9A3C, 1, 0);
}
bool all_enemies_dead() {
    for (auto& e : g.enemies) if (e.alive) return false;
    return true;
}
Enemy* nearest_enemy(float x, float y, float maxDist, int excludeId) {
    Enemy* best = nullptr; float bd = maxDist;
    for (auto& e : g.enemies) {
        if (!e.alive || e.id == excludeId) continue;
        float d = dist2(x, y, e.x, e.y) - e.radius * 0.5f;
        if (d < bd) { bd = d; best = &e; }
    }
    return best;
}
std::vector<Enemy*> enemies_in_radius(float x, float y, float r) {
    std::vector<Enemy*> out;
    for (auto& e : g.enemies) if (e.alive && dist2(x, y, e.x, e.y) <= r + e.radius * 0.5f) out.push_back(&e);
    return out;
}
float enemy_speed_scale() { return g.timeZeroT > 0.0f ? 0.14f : 1.0f; }

static bool roll_crit(int hero) {
    float c = 0.11f;
    if (hero == H_CSJ) c = 0.2f;
    if (hero == H_FZX && g.overclockT > 0) c = 0.18f;
    if(wearing(ACC_CRYSTAL))c+=.09f;
    return frand() < c;
}
static void aim_dir(float& dx, float& dy) {
    if(device_aim(dx,dy))return;
    Enemy* t = nearest_enemy(g.playerX, g.playerY, 600.0f);
    if (t) { dx = t->x - g.playerX; dy = (t->y - g.playerY) * 1.2f; }
    else { dx = (float)g.playerFacing; dy = 0.0f; }
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.001f) { dx = (float)g.playerFacing; dy = 0.0f; len = 1.0f; }
    dx /= len; dy /= len;
}
static float segment_dist(float px, float py, float ax, float ay, float bx, float by) {
    float abx = bx - ax, aby = by - ay; float l2 = abx * abx + aby * aby;
    float t = l2 > 0.0001f ? clampf(((px - ax) * abx + (py - ay) * aby) / l2, 0, 1) : 0.0f;
    float cx = ax + abx * t, cy = ay + aby * t;
    return dist2(px, py, cx, cy);
}

// A real handoff slips through the attack. Keep the player on a switch
// or behind cover if they were not steering when they changed heroes.
static void entry_dodge(){
    if(g.state!=GS_PLAY||g.route.walkIn||g.beatClearPending)return;
    float dx=float(g.keyDown[K_RIGHT])-g.keyDown[K_LEFT]+g.joyX+pad_move_x();
    float dy=float(g.keyDown[K_DOWN])-g.keyDown[K_UP]+g.joyY+pad_move_y();
    float len=std::hypot(dx,dy);
    float speed=len>.18f?345.f/len:0;
    g.dodgeVX=dx*speed;g.dodgeVY=dy*speed*.72f;
    g.dodging=true;g.dodgeT=.13f;
    g.dodgeIFrames=std::max(g.dodgeIFrames,.34f+talent_dodge_iframe());
    for(int i=1;i<=3;i++)
        add_ghost(g.playerX-(speed?g.dodgeVX*.024f:g.playerFacing*7)*i,
            g.playerY-g.dodgeVY*.024f*i,g.active,.2f+.02f*i,.64f-.13f*i,g.playerFacing);
    if(g.redQteActive)resolve_red_qte_success();
}
void switch_hero(int slot, bool force) {
    if (slot < 0 || slot >= g.rosterCount) return;
    if (g.state != GS_PLAY && g.state != GS_PAUSE && !force) return;
    if (g.comboSelecting || g.comboAnimating) return;
    int target = g.roster[slot];
    if (target == g.active) return;
    if (!hero_usable(target)) return;
    if (g.switchCd > 0.0f && !force) return;
    int old = g.active;
    // 只读取将在 0.14 秒内穿过当前位置的弹道，横穿远处的子弹不触发。
    bool timely=false;
    if(g.story.counterCd<=0 && g.switchCd<=0 && !g.rosterOpen && !g.redQteActive && !g.dodging){
        for(const auto& p:g.projs){
            if(p.fromPlayer||p.dead||p.delay>0||p.suspended||p.homing>0||p.kind==PK_ENEMY_SNIPER)continue;
            float x=g.playerX-p.x,y=g.playerY-p.y;
            float v2=p.vx*p.vx+p.vy*p.vy;
            float t=(x*p.vx+y*p.vy)/std::max(1.f,v2);
            if(t>0&&t<.14f*enemy_speed_scale()&&std::hypot(x-t*p.vx,y-t*p.vy)<p.radius+9){timely=true;break;}
        }
        for(const auto& e:g.enemies)if(e.alive&&!e.boss&&e.windupT>0&&e.windupT<.12f&&
            (e.type==ET_DEADPOOL||e.type==ET_REDSCARF||e.type==ET_HEAVY)&&
            dist2(e.x,e.y,g.playerX,g.playerY)<e.radius+28)timely=true;
    }
    g.relayLanding = 0;
    g.activeSlot = slot; g.active = target;
    g.switchCd = 0.45f; g.switchFlash = 0.45f; audio_sfx(SFX_SWITCH);
    g.heroes[target].invuln = std::max(g.heroes[target].invuln, 0.45f);
    g.dodging = false; g.bronzeT = 0; g.dodgeT = 0;
    entry_dodge();
    add_ghost(g.playerX, g.playerY, old, 0.35f, 0.55f, g.playerFacing);
    Fx f = makeFx(FXK_RING, g.playerX, g.playerY, 0.38f, HEROES[target].color, 46.0f); f.z = 10; add_fx(f);
    add_burst(g.playerX, g.playerY, 10, HEROES[target].color, 150.0f, 0.45f, 1, 40.0f);
    if(timely){
        g.story.counterCd=4.f;g.story.counterT=.37f;
        g.castFxHero=target;g.castFxSlot=0;g.castFxT=.31f;
        if(auto* t=nearest_enemy(g.playerX,g.playerY,260)){
            if(target==H_CSJ||wearing(ACC_OWL)) t->markT=std::max(t->markT,1.8f);
            if(target==H_WMQ||target==H_LYZ){t->burnT=2;t->burnDps=4;}
            if(target==H_LJZ||target==H_FZX)t->slowT=.85f;
            if(target==H_LPY)add_shield(9,1.5f);
            float push=target==H_HZX?175.f:35.f;
            apply_damage(*t,HEROES[target].atkDmg*1.45f,false,HEROES[target].color,true,false,target,
                         (t->x>g.playerX?push:-push),0,false);
            if(target==H_QYD&&t->alive)apply_damage(*t,6,false,0xc4ffff,false,false,target,0,0,true);
        }
        audio_sfx(SFX_SKILL);
    }
}
int next_hero_slot() {
    // The five cooperative bosses use a stable cycle. Keep the full party,
    // numeric shortcuts and combo slots intact, even during the opening.
    int order[HERO_COUNT],count=0;
    auto append=[&](int hero){
        for(int j=0;j<count;j++)if(g.roster[order[j]]==hero)return;
        for(int j=0;j<g.rosterCount;j++)if(g.roster[j]==hero){order[count++]=j;return;}
    };
    if(g.curBeat && g.curBeat->kind==BEAT_BOSS)switch(g.curBeat->bossId){
        case BOSS_ZHANG_GLACIER:case BOSS_OPTIC_GUARD:append(H_QYD);append(H_LJZ);append(H_CSJ);break;
        case BOSS_BLIND_BEAST:append(H_LPY);append(H_HZX);break;
        case BOSS_LINLI_1:append(H_HZX);append(H_LPY);break;
        case BOSS_LINLI_2:append(H_LPY);append(H_CSJ);break;
        default:break;
    }
    for(int i=0;i<g.rosterCount;i++)append(g.roster[i]);
    int position=0;
    for(int j=0;j<count;j++)if(order[j]==g.activeSlot)position=j;
    for (int step = 1; step <= count; step++) {
        int slot = order[(position+step)%count];
        int id = g.roster[slot];
        if (id != g.active && hero_usable(id)) return slot;
    }
    return -1;
}
void next_alive_hero() {
    if(g.quickCd>0) return;
    int old=g.active, slot=next_hero_slot();
    if(slot>=0)switch_hero(slot,true);
    if(g.active!=old) g.quickCd=4.f;
}
void heal_active(float amount) {
    if (g.sharedHp <= 0.0f) return;
    float before = g.sharedHp;
    g.sharedHp = std::min(g.sharedMaxHp, g.sharedHp + amount);
    sync_shared_hp();
    if (g.sharedHp - before > 0.5f) {
        combat_number(g.playerX,g.playerY-55,-1-g.active,g.sharedHp-before,N_HEAL);
    }
}
void add_shield(float amount, float dur) {
    HeroState& h = cur_hero(); h.shield += amount; h.shieldT = std::max(h.shieldT, dur);
    add_text(g.playerX, g.playerY - 48.0f, u8"青铜壁垒", 0xFFD98A, 15.0f, false);
}
static bool bronze_rescue(float d){
    if(d>=g.sharedHp && wearing(ACC_GUARD) && !g.story.saved && can_summon_liu()){
        g.story.saved=true;g.story.guardT=.82f;g.hurtInvuln=.85f;
        g.sharedHp=std::max(1.f,g.sharedHp);sync_shared_hp();
        add_burst(g.playerX,g.playerY-10,14,0xffc77a,155,.37f,1,45);
        audio_sfx(SFX_SWITCH);return true;
    }
    return false;
}
void take_damage(float dmg, float srcX, bool ignoreIframe) {
    (void)srcX;
    if (g.state != GS_PLAY || g.sharedHp <= 0.0f) return;
    HeroState& h = cur_hero();
    if(!ignoreIframe&&g.dodging&&g.dodgeIFrames>0&&talent_lv(TAL_DODGE_IFRAME)>=2)
        g.story.echoT=std::max(g.story.echoT,1.8f);
    if (!ignoreIframe && (g.dodgeIFrames > 0.0f || g.hurtInvuln > 0.0f || h.invuln > 0.0f)) return;
    float d = dmg * ENEMY_DMG_MUL * (1.0f - HEROES[g.active].defense);
#ifdef GOUZU_RAID
    // Campaign shares a 200 HP pool. Each raid seat has 100 HP, with
    // fewer opportunities to be revived in a duo.
    if(raid::live){
        const auto& w=*raid::live->view;
        d*=(.55f+.075f*(w.size-2))/(talent_hp_mul()*equip_hp_mul());
        if(w.expanded){
            d*=1+.035f*w.tier;
            if(w.hunt==raid::Thunder&&w.size<=3)d*=w.size==2?.80f:.91f;
        }
    }
#endif
    if (g.barrierT > 0.0f) d *= 0.32f;
    // 刘浩翔支援：在其守护范围内替全队扛下大部分伤害
    if (g.liuSummonT > 0.0f && g.liuHp > 0.0f) {
        float rr = g.liuGuardR;
        if (dist2(g.playerX, g.playerY, g.liuX, g.liuY) <= rr) {
            float absorb = d * 0.80f;
            if (absorb > g.liuHp) absorb = g.liuHp;
            g.liuHp -= absorb; d -= absorb; g.riposteT = 1.25f;
            add_burst(g.liuX, g.liuY - 18.0f, 6, 0xFFD38A, 130.0f, 0.32f, 1, 40.0f);
            if (g.liuHp <= 0.01f) {
                g.liuHp = 0.0f; g.liuSummonT = 0.0f;
                g.liuSummonCd = std::max(g.liuSummonCd, 6.0f);
                { Fx lr = makeFx(FXK_RING, g.liuX, g.liuY, 0.6f, 0xFFD38A, 110.0f); lr.z = 8.0f; add_fx(lr); }
                add_burst(g.liuX, g.liuY - 14.0f, 24, 0xFFE0A0, 230.0f, 0.6f, 1, 80.0f);
                add_text(g.liuX, g.liuY - 64.0f, u8"青铜壁垒破碎", 0xFFD38A, 18.0f, true);
                g.shake = std::max(g.shake, 0.45f);
            }
        }
    }
    if(d>=8&&wearing(ACC_SCALE)&&h.scaleCd<=0){
        h.scaleCd=7;d*=.55f;
        g.riposteT=1.75f;
        fx_ring(g.playerX,g.playerY,.29f,0xb5a3f4,34,0,8);
    }
    if(d>0&&wearing(ACC_ICE)&&h.iceCd<=0&&g.sharedHp-d<g.sharedMaxHp*.35f){
        h.iceCd=30;h.shield=std::max(h.shield,g.sharedMaxHp*.13f);
        h.shieldT=std::max(h.shieldT,4.f);
        fx_ring(g.playerX,g.playerY,.4f,0x9eeaff,42,0,8);
    }
    if (h.shield > 0.0f) {
        float s = std::min(h.shield, d); h.shield -= s; d -= s;
        add_burst(g.playerX, g.playerY, 5, 0xFFD98A, 110.0f, 0.35f, 1, 60.0f);
    }
    if (d < 0.5f) { g.hurtInvuln = std::max(g.hurtInvuln, 0.12f); h.shieldT = std::max(h.shieldT, 1.0f); return; }
    g.haste = 0; g.hasteT = 0;
    if(bronze_rescue(d))return;
    float lost=std::min(d,g.sharedHp);
    g.sharedHp -= d; if (g.sharedHp < 0.0f) g.sharedHp = 0.0f; sync_shared_hp();
    audio_sfx(SFX_HURT);
    g.hurtInvuln = 0.62f; h.hitFlash = 0.3f;
    g.flashRed = std::max(g.flashRed, std::min(0.5f, 0.12f + d / 65.0f));
    g.shake = std::max(g.shake, std::min(0.8f, 0.32f + d / 80.0f));
    g.stageDamage += d; g.totalHitsTaken++; g.comboCount = 0; g.comboT = 0.0f;
    combat_number(g.playerX,g.playerY-55,-1-g.active,lost,N_HURT);
    add_burst(g.playerX, g.playerY, 7, 0xFF6A5A, 130.0f, 0.4f, 1, 120.0f);
#ifdef GOUZU_RAID
    if(raid::live)return; // the team can still revive this seat
#endif
    if (g.sharedHp <= 0.01f) {
        g.stageDeaths++;
        Fx r = makeFx(FXK_RING, g.playerX, g.playerY, 0.5f, HEROES[g.active].color, 70.0f); r.z = 10; add_fx(r);
        add_burst(g.playerX, g.playerY, 20, 0xFF7A6A, 190.0f, 0.7f, 1, 100.0f);
        add_text(g.playerX, g.playerY - 52.0f, u8"共享生命归零", 0xFF6A6A, 20.0f, true);
        g.shake = std::max(g.shake, 0.8f);
        g.state = GS_GAMEOVER; g.pauseIdx = 0; g.titleT = 0; g.rosterOpen = false; g.comboSelecting = false; g.comboAnimating = false; g.redQteActive = false; g.slowmoT = 0.0f; audio_sfx(SFX_GAMEOVER);
    }
}

// ============================ 普攻 / 闪避 ============================
static void melee_swing(float range, float dmg, int color, float knock, bool burn, int hero) {
    float dx, dy;
    if(!device_aim(dx,dy)){
        Enemy* t = nearest_enemy(g.playerX, g.playerY, range + 45.0f);
        if (t) { dx = t->x - g.playerX; dy = (t->y - g.playerY) * 1.2f; }
        else { dx = (float)g.playerFacing; dy = 0.0f; }
    }
    float len = sqrtf(dx * dx + dy * dy); if (len < 0.001f) { dx = (float)g.playerFacing; dy = 0; len = 1; }
    dx /= len; dy /= len;
    if (fabsf(dx) > 0.15f) g.playerFacing = dx >= 0 ? 1 : -1;
    float ang = atan2f(dy, dx);
    FxKind slashKind = (hero == H_WMQ) ? FXK_FIRE_SLASH : ((hero == H_QYD || hero == H_HZX) ? FXK_WIND_SLASH : FXK_SLASH);
    Fx f = makeFx(slashKind, g.playerX + dx * 10.0f, g.playerY + dy * 6.0f, 0.22f, color, range);
    f.angle = ang; f.arc = 2.2f; f.z = 16.0f; f.hero = hero;
    f.a = (frand() < 0.5f) ? 1.0f : -1.0f;
    add_fx(f);
    if(hero==H_QYD||cur_hero().comboStep%3==0){
        Fx second=f;second.angle+=f.a*.34f;second.radius*=.82f;
        second.a=-f.a;second.delay=.052f;second.arc=1.85f;
        add_fx(second);
    }
    bool hitAny = false;
    for (auto& e : g.enemies) {
        if (!e.alive || e.spawnT > 0.35f) continue;
        float ex = e.x - g.playerX, ey = (e.y - g.playerY) * 1.2f;
        float d = sqrtf(ex * ex + ey * ey);
        if (d > range + e.radius) continue;
        float dot = d > 0.001f ? (ex * dx + ey * dy) / d : 1.0f;
        if (dot < -0.22f && d > range * 0.62f) continue;
        bool crit = roll_crit(hero);
        bool expert=talent_lv(TAL_SKILL_DMG)>=2;
        if(expert && hero==H_CSJ && g.haste==3 && !hitAny)e.markT=std::max(e.markT,1.15f);
        if(expert && hero==H_QYD && range>=90 && !hitAny)g.story.wind=1;
        apply_damage(e, dmg, crit, color, false, false, hero, dx * knock, dy * knock * 0.55f, false);
        if(hero==H_QYD && !hitAny && range<90)g.story.wind=std::min(2,g.story.wind+1);
        if (hero == H_LJZ && e.alive && g.timeZeroT > 0 && e.timeCuts < 3) ++e.timeCuts;
        if (burn) ignite_enemy(e, expert?3.f:2.f,expert?6.f:4.f);
        hitAny = true;
    }
    if (hitAny && hero == H_CSJ) {
        g.haste = std::min(3,g.haste+1);
        g.hasteT = 1.6f;
    }
    if (hitAny) g.shake = std::max(g.shake, hero == H_LHX ? 0.20f : 0.13f);
}
static void shoot_basic(ProjKind kind, float speed, float dmg, float radius, int pierce, int color, float homing, float explodeR, float explodeDmg, int bounces, float ttl) {
    float dx, dy; aim_dir(dx, dy);
    if (fabsf(dx) > 0.15f) g.playerFacing = dx >= 0 ? 1 : -1;
    auto fireOne = [&](float angleOff) {
        float ca = cosf(angleOff), sa = sinf(angleOff);
        float rx = dx * ca - dy * sa, ry = dx * sa + dy * ca;
        Projectile p; p.fromPlayer = true; p.kind = kind; p.x = g.playerX + rx * 13.0f; p.y = g.playerY + ry * 7.0f; p.z = 20.0f;
        p.vx = rx * speed; p.vy = ry * speed * 0.72f; p.radius = radius; p.dmg = dmg; p.ttl = ttl; p.pierce = pierce;
        p.hero = g.active; p.color = color; p.homing = homing; p.explodeR = explodeR; p.explodeDmg = explodeDmg; p.bounces = bounces; p.bounceMax = bounces;
        add_projectile(p);
    };
    fireOne(0.0f);
    if (g.active == H_FZX && g.overclockT > 0.0f) fireOne(frand() < 0.5f ? 0.085f : -0.085f);
    Fx b = makeFx(FXK_SHARD_BURST, g.playerX + dx * 14.0f, g.playerY + dy * 8.0f, 0.16f, color, 26.0f); b.z = 20; add_fx(b);
    float mx = g.playerX + dx * 18.0f, my = g.playerY + dy * 10.0f - 12.0f;
    fx_impact_fx(mx, my, 15.0f, color, atan2f(dy, dx));
    for (int i = 0; i < 5; i++) {
        float a = atan2f(dy, dx) + frandRange(-0.5f, 0.5f); float sp = frandRange(170.0f, 290.0f);
        add_particle(mx, my, frandRange(10, 24), cosf(a) * sp, sinf(a) * sp * 0.6f, frandRange(10, 40), frandRange(0.18f, 0.32f), frandRange(1.3f, 2.3f), i % 2 ? color : 0xFFFFFF, 2, 0.0f);
    }
}
void basic_attack() {
    if (g.state != GS_PLAY) return;
    HeroState& h = cur_hero();
    if (h.hp <= 0.0f || h.atkCd > 0.0f) return;
    int id = g.active;
    if (g.dodging && g.dodgeT > 0.08f) return;
    bool expert=talent_lv(TAL_SKILL_DMG)>=2;
    float mult = h.strikeT>0?(wearing(ACC_BRACER)?1.55f:1.35f):1.f;
    h.strikeT=0;
    float interval = HEROES[id].atkInterval;
    if(id==H_LJZ && g.stageIdx>=ALLEY && g.timeZeroT>0)interval*=.76f;
    if (id == H_FZX && g.overclockT > 0.0f) interval *= 0.78f;
    h.atkCd = interval; h.comboStep++; g.pressFx[0] = 1.0f; g.tutAttacked = true; audio_sfx(SFX_ATTACK);
    // 普攻起手拖尾：残影 + 角色主题色直线速度火星
    {
        add_ghost(g.playerX - g.playerFacing * 6.0f, g.playerY, id, 0.22f, 0.42f, g.playerFacing);
        float adx, ady; aim_dir(adx, ady);
        float abase = atan2f(ady, adx);
        auto& a=g.story;a.attackT=.24f;a.attackAngle=abase;a.attacker=id;
        if(a.echoT>0){
            a.echoT=0;
            add_ghost(g.playerX,g.playerY-19,id,.34f,.86f,g.playerFacing);
            Projectile mirror;mirror.fromPlayer=true;mirror.kind=PK_BLOOD_BLADE;
            mirror.hero=id;mirror.x=g.playerX;mirror.y=g.playerY-12;mirror.z=16;
            mirror.vx=adx*444;mirror.vy=ady*444;mirror.homing=6;mirror.delay=.08f;
            mirror.dmg=HEROES[id].atkDmg*.83f;mirror.color=0xffdc82;mirror.ttl=.64f;
            add_projectile(mirror);
        }
        bool wet=g.sceneId==SC_PROLOGUE||g.sceneId==SC_FACTORY||g.sceneId==SC_IRON_ALLEY||
            g.sceneId==SC_GLACIER_GATE||g.sceneId==SC_GLACIER_ICE||g.sceneId==SC_SPILLWAY||
            g.sceneId==SC_HIGHWAY||g.sceneId==SC_RESONANCE||g.sceneId==SC_THRONE;
        if(wet&&a.arcCd<=0&&(wearing(ACC_THUNDER)||(id==H_FZX&&g.overclockT>0))){
            if(auto* first=nearest_enemy(g.playerX,g.playerY,180)){
                if(auto* other=nearest_enemy(first->x,first->y,140,first->id)){
                    a.arcX=first->x;a.arcY=first->y;a.arcEndX=other->x;a.arcEndY=other->y;
                    a.arcCd=1.8f;
                    apply_damage(*other,14,false,0x92eaff,false,false,id,0,0,true);
                }
            }
        }
        for (int i = 0; i < 6; i++) {
            float a = abase + frandRange(-0.42f, 0.42f); float sp = frandRange(160.0f, 320.0f);
            add_particle(g.playerX + adx * 8.0f, g.playerY + ady * 5.0f - 10.0f, 14.0f, cosf(a) * sp, sinf(a) * sp * 0.62f, frandRange(8, 26), frandRange(0.18f, 0.30f), frandRange(1.4f, 2.4f), i % 2 ? HEROES[id].color2 : 0xFFFFFF, 2, 0.0f);
        }
    }
    switch (id) {
        case H_QYD: {
            auto& c=g.story;
            bool cross=c.wind>=2;
            if(cross){
                c.wind=0;
                float x,y;aim_dir(x,y);
                for(int sign:{-1,1}){
                    auto f=makeFx(FXK_WIND_SLASH,g.playerX+x*36,g.playerY+y*28,.24f,0xc3ffff,61);
                    f.angle=atan2f(y,x)+sign*.74f;f.z=17;f.hero=id;add_fx(f);
                }
            }
            melee_swing(cross?94:70,HEROES[id].atkDmg*mult*(cross?1.54f:1.f),0x8FD8FF,cross?76:36,false,id);
            break;
        }
        case H_CSJ: melee_swing(54.0f, HEROES[id].atkDmg * mult, 0x6BFFB0, 42.0f, false, id); break;
        case H_LJZ: {
            bool follow=g.story.catchT>0;
            g.story.catchT=0;
            if(follow){
                if(expert){
                    h.cd[0]=std::max(0.f,h.cd[0]-1.2f);
                    mult*=1.22f;
                }
                float x,y;aim_dir(x,y);
                add_ghost(g.playerX,g.playerY,id,.32f,.9f,g.playerFacing);
                fx_beam(g.playerX,g.playerY-14,g.playerX+x*143,g.playerY+y*143-14,.21f,0xcaffff,5,0);
                g.hurtInvuln=std::max(g.hurtInvuln,.18f);
            }
            melee_swing(follow?143:78,HEROES[id].atkDmg*mult*(follow?1.85f:1.f),
                        g.stageIdx>=ALLEY?0xA7EFFF:0xFFD28A,70,false,id);
            break;
        }
        case H_LHX: melee_swing(60.0f, HEROES[id].atkDmg * mult, 0xFFD28A, 95.0f, false, id); break;
        case H_WMQ: melee_swing(78.0f, HEROES[id].atkDmg * mult, 0xFF8A3C, 65.0f, true, id); break;
        case H_LPY:{
            bool air=g.stageIdx>=ALLEY && g.story.pureT>0;
            bool bank=h.comboStep%3==0;
            shoot_basic(PK_BASKETBALL,air?620:440,HEROES[id].atkDmg*mult*(bank?(expert?1.57f:1.32f):1.f),
                air?13:9,air?2:bank&&expert?1:0,air?0xcaffff:bank?0xffd36b:0xc08aff,air?2:0,0,0,3,1.5f);
            break;
        }
        case H_HZX: shoot_basic(PK_WIND_BLADE, 430.0f, HEROES[id].atkDmg*mult, 8.0f, 2, 0x8FF0E4, 2.4f, 0.0f, 0.0f, 0, 1.3f); break;
        case H_FZX: shoot_basic(PK_DATA_BOLT, 540.0f, HEROES[id].atkDmg * mult * (g.overclockT > 0 ? .81f : 1.0f), 6.0f, 1, 0x6FE8FF, 2.0f, 0.0f, 0.0f, 0, 1.15f); break;
        case H_LYZ: shoot_basic(PK_EMBER, 400.0f, HEROES[id].atkDmg*mult*.71f, 8.0f, 0, 0xFF9A5A, 0.8f, expert?55.f:38.0f, 9.f*mult, 0, 1.35f); break;
        default: melee_swing(64.0f, 10.0f, 0xFFFFFF, 50.0f, false, id); break;
    }
}
void do_dodge() {
    if (g.state != GS_PLAY) return;
    if (g.stamina<DODGE_COST || g.dodging || cur_hero().hp <= 0.0f) return;
    float ix = ((g.keyDown[K_RIGHT] ? 1.0f : 0.0f) - (g.keyDown[K_LEFT] ? 1.0f : 0.0f)) + g.joyX+pad_move_x();
    float iy = ((g.keyDown[K_DOWN] ? 1.0f : 0.0f) - (g.keyDown[K_UP] ? 1.0f : 0.0f)) + g.joyY+pad_move_y();
    if (g.autoBot && fabsf(ix) + fabsf(iy) < 0.1f) { ix = -1.0f; iy = 0.0f; }
    float len = sqrtf(ix * ix + iy * iy);
    if (len < 0.15f) { ix = (float)(-g.playerFacing); iy = 0.0f; len = 1.0f; }
    ix /= len; iy /= len;
    g.dodging = true; g.dodgeT = 0.2f; g.stamina-=DODGE_COST; g.dodgeIFrames = 0.34f + talent_dodge_iframe(); audio_sfx(SFX_DODGE);
    if(wearing(ACC_WHISTLE))cur_hero().strikeT=1.4f;
    g.dodgeVX = ix * 600.0f; g.dodgeVY = iy * 600.0f * 0.72f;
    if (fabsf(ix) > 0.2f) g.playerFacing = ix >= 0 ? 1 : -1;
    g.pressFx[4] = 1.0f; g.tutDodged = true;
    // 闪避起手拖尾：沿反方向留下连续高亮残影
    for (int i = 1; i <= 6; i++) add_ghost(g.playerX - ix * i * 13.0f, g.playerY - iy * i * 8.5f, g.active, 0.30f + i * 0.02f, 0.68f - i * 0.075f, g.playerFacing);
    add_burst(g.playerX, g.playerY, 12, HEROES[g.active].color, 170.0f, 0.38f, 1, 20.0f);
    add_burst(g.playerX, g.playerY, 5, 0xFFFFFF, 120.0f, 0.24f, 2, 0.0f);
    g.shake = std::max(g.shake, 0.12f);
    add_text(g.playerX, g.playerY - 30.0f, u8"闪", 0xD8F4FF, 13.0f, false);
    if (g.redQteActive) resolve_red_qte_success(); // 0.8 秒内闪避 → 完美闪避慢放 + 无条件角色技能
}

// ============================ 技能公共小工具 ============================
static void fx_ring(float x, float y, float life, int color, float radius, float radius2 = 0.0f, float z = 8.0f) {
    Fx f = makeFx(FXK_RING, x, y, life, color, radius); f.radius2 = radius2; f.z = z; add_fx(f);
}
static void fx_text(float x, float y, const std::string& s, int color, float size, float life = 1.2f) {
    if(g.state==GS_PLAY)return;
    Fx f = makeFx(FXK_TEXT, x, y, life, color, size); f.text = s; add_fx(f);
}
static void fx_beam(float x1, float y1, float x2, float y2, float life, int color, float width, float delay = 0.0f) {
    Fx f = makeFx(FXK_BEAM, x1, y1, life, color, width); f.x2 = x2; f.y2 = y2; f.z = 22.0f; f.delay = delay; add_fx(f);
}
static void fx_linewarn(float x1, float y1, float x2, float y2, float life, int color, float width) {
    Fx f = makeFx(FXK_LINE_WARN, x1, y1, life, color, width); f.x2 = x2; f.y2 = y2; f.z = 6.0f; add_fx(f);
}
static void fx_pillar(float x, float y, float life, int color, float radius) {
    Fx f = makeFx(FXK_PILLAR, x, y, life, color, radius); f.z = 0; add_fx(f);
}
static void ghost_trail(float x0, float y0, float x1, float y1, int count, float life = 0.28f) {
    int id = g.active;
    for (int i = 1; i <= count; i++) {
        float t = (float)i / (float)(count + 1);
        add_ghost(lerpf(x0, x1, t), lerpf(y0, y1, t), id, life, 0.42f, g.playerFacing);
    }
}
static void fx_impact_fx(float x, float y, float size, int color, float angle) {
    Fx f = makeFx(FXK_IMPACT, x, y, 0.26f, color, size);
    f.z = 20.0f; f.a = angle; f.hero = g.active; add_fx(f);
}
static void fx_sigil_fx(float x, float y, float radius, int c1, int c2, float life, float delay) {
    Fx f = makeFx(FXK_SIGIL, x, y, life, c1, radius);
    f.aux = c2; f.z = 2.0f; f.a = frandRange(0.0f, 6.28318f); f.delay = delay; add_fx(f);
}

// ============================ 专属连携链 / 刘浩翔支援 / 教学 ============================
// 每位角色只与固定搭档连携（最多 2 人）：曲以达↔才盛杰/李昀泽，才盛杰→李佳铮，李佳铮→李鹏宇，
// 李鹏宇→黄梓轩，黄梓轩→王明谦，王明谦→樊宗希，樊宗希→曲以达；李昀泽→曲以达/才盛杰。
// 序章（曲以达+李昀泽）：曲以达→李昀泽→曲以达；主线七人：曲以达→才盛杰→李佳铮→李鹏宇→黄梓轩→王明谦→樊宗希；
// 通关八人：曲以达→李昀泽→才盛杰→李佳铮→李鹏宇→黄梓轩→王明谦→樊宗希。
static const float COMBO_CD = 15.0f;
static float chain_cooldown(){
    if(wearing(ACC_CREST))g.stamina=std::min(MAX_STAMINA,g.stamina+(wearing(ACC_BELL)?30.f:18.f));
    return COMBO_CD*(1-.06f*talent_lv(TAL_QTE_WINDOW));
}
static const float COMBO_ANIM_DUR = 0.20f; // 连携演出定格时间：0.2 秒
static const int COMBO_NEXT[HERO_COUNT][2] = {
    { H_CSJ, H_LYZ },   // 曲以达：才盛杰（双刃疾影）/ 李昀泽（最后的嘱托）
    { H_LJZ, -1 },      // 才盛杰：李佳铮（刹那时停）
    { H_LPY, -1 },      // 李佳铮：李鹏宇（时停审判）
    { H_HZX, -1 },      // 李鹏宇：黄梓轩（风暴审判）
    { -1, -1 },         // 刘浩翔：支援角色，不参与连携
    { H_FZX, -1 },      // 王明谦：樊宗希（君焰协议）
    { H_WMQ, -1 },      // 黄梓轩：王明谦（风火轮转）
    { H_QYD, -1 },      // 樊宗希：曲以达（疾风协议）
    { H_QYD, H_CSJ }    // 李昀泽：曲以达（余烬回响）/ 才盛杰（余烬刹那）
};
int combo_partner_rank(int from, int cand) {
    if (from < 0 || from >= HERO_COUNT || cand < 0 || cand >= HERO_COUNT || cand == from) return 99;
    for (int i = 0; i < 2; i++) if (COMBO_NEXT[from][i] == cand) return i;
    return 99;
}
const char* combo_bond_name(int a, int b) {
    if (a == H_QYD && b == H_LYZ) return u8"最后的嘱托";
    if (a == H_LYZ && b == H_QYD) return u8"余烬回响";
    if (a == H_QYD && b == H_CSJ) return u8"双刃疾影";
    if (a == H_CSJ && b == H_LJZ) return u8"刹那时停";
    if (a == H_LJZ && b == H_LPY) return g.stageIdx>=ALLEY ? u8"时停折射" : u8"时停审判";
    if (a == H_LPY && b == H_HZX) return g.stageIdx>=ALLEY ? u8"风暴气轨" : u8"风暴审判";
    if (a == H_HZX && b == H_WMQ) return u8"风火轮转";
    if (a == H_WMQ && b == H_FZX) return u8"君焰协议";
    if (a == H_FZX && b == H_QYD) return u8"疾风协议";
    if (a == H_LYZ && b == H_CSJ) return u8"余烬刹那";
    return u8"并肩作战";
}
int combo_collect_candidates(int* outSlots, int maxN) {
    if (!g.comboSelecting && !g.comboAnimating) return 0;
    int starter = g.comboChain.empty() ? g.active : g.comboChain.back();
    struct Cand { int slot; int rank; int order; };
    Cand arr[9]; int n = 0;
    for (int i = 0; i < g.rosterCount; i++) {
        int h = g.roster[i];
        if (h == H_LHX || h == starter || g.comboUsed[h] || !hero_usable(h)) continue;
        int rk = combo_partner_rank(starter, h);
        if (rk >= 2) continue; // 只允许固定专属搭档，绝不显示无关角色
        arr[n].slot = i; arr[n].rank = rk; arr[n].order = i; n++;
    }
    for (int i = 1; i < n; i++) { Cand c = arr[i]; int j = i - 1; while (j >= 0 && (arr[j].rank > c.rank || (arr[j].rank == c.rank && arr[j].order > c.order))) { arr[j + 1] = arr[j]; j--; } arr[j + 1] = c; }
    int out = std::min(n, maxN);
    if (outSlots) for (int i = 0; i < out; i++) outSlots[i] = arr[i].slot;
    return n;
}
static bool combo_has_any_partner(int starter) {
    for (int i = 0; i < g.rosterCount; i++) {
        int h = g.roster[i];
        if (h == starter || h == H_LHX) continue;
        if (combo_partner_rank(starter, h) < 2 && hero_usable(h)) return true;
    }
    return false;
}
static void combo_clear_bullets(float x, float y, float radius) {
    for (auto& p : g.projs) if (!p.fromPlayer && !p.dead && dist2(p.x, p.y, x, y) <= radius) {
        p.dead = true;
        add_burst(p.x, p.y, 3, 0xFFE9C0, 110.0f, 0.26f, 1, 0.0f);
    }
}
// 每个专属组合都有独立编排：动作衔接、元素反应、场地效果与专属追击，而不是把搭档旧技能换个名字。
static void combo_execute_edge(int from, int to, int idx) {
    StrikeScope link(4);
    int cA = HEROES[from].color, cA2 = HEROES[from].color2;
    int cB = HEROES[to].color, cB2 = HEROES[to].color2;
    Enemy* target = nearest_enemy(g.playerX, g.playerY, 1000.0f);
    float tx = target ? target->x : g.playerX + g.playerFacing * 100.0f;
    float ty = target ? target->y : g.playerY;
    tx = clampX(tx); ty = clampY(ty);
    if (fabsf(tx - g.playerX) > 4.0f) g.playerFacing = tx >= g.playerX ? 1 : -1;
    float angT = atan2f((ty - g.playerY) * 1.1f, tx - g.playerX);
    float baseDmg = 38.0f + idx * 7.0f;
    const int HERO_EDGE = to;
    auto sl = [&](FxKind k, float x, float y, float a, float rad, int col, float arc = 2.15f, float delay = 0.0f) {
        Fx f = makeFx(k, x, y, 0.46f, (uint32_t)col, rad); f.angle = a; f.arc = arc; f.z = 19.0f;
        f.hero = HERO_EDGE; f.a = (cosf(a) >= 0.0f ? 1.0f : -1.0f); f.delay = delay; add_fx(f);
    };
    auto ring = [&](float x, float y, float life, int col, float rad, float delay = 0.0f) {
        (void)x; (void)y; (void)life; (void)col; (void)rad; (void)delay; // 连携技不再绘制扩散圆圈
    };
    auto burst = [&](float x, float y, int n, int col, float sp, float life, float grav, float delay = 0.0f) {
        (void)delay; add_burst(x, y, n, col, sp, life, 1, grav);
    };
    auto impactAt = [&](float x, float y, float size, int col, float angle) { fx_impact_fx(x, y - 7.0f, size, col, angle); };
    auto sig = [&](float x, float y, float rad, int c1, int c2, float life, float delay = 0.0f) { (void)x; (void)y; (void)rad; (void)c1; (void)c2; (void)life; (void)delay; };
    auto pillar = [&](float x, float y, float life, int col, float rad, float delay = 0.0f) {
        fx_pillar(x, y, life, col, rad); if (delay > 0.0f && !g.fxs.empty()) g.fxs.back().delay = delay;
    };
    auto beam = [&](float x1, float y1, float x2, float y2, float life, int col, float w, float delay = 0.0f) {
        fx_beam(x1, y1, x2, y2, life, col, w); if (delay > 0.0f && !g.fxs.empty()) g.fxs.back().delay = delay;
    };
    auto bolt = [&](float x1, float y1, float x2, float y2, float life, int col, float delay = 0.0f) {
        Fx f = makeFx(FXK_LIGHTNING, x1, y1, life, (uint32_t)col, 0.0f); f.x2 = x2; f.y2 = y2; f.z = 23.0f; f.delay = delay; add_fx(f);
    };
    auto glyph = [&](float x, float y, float life, float rad) {
        Fx f = makeFx(FXK_DATA_GLYPH, x, y, life, 0x6FE8FF, rad); f.z = 20.0f; add_fx(f);
    };
    auto proj = [&](ProjKind kind, float ang, float speed, float dmg, float radius, float ttl, int pierce, int hero, int col, float homing = 0.0f, int bounces = 0) {
        Projectile p; p.fromPlayer = true; p.kind = kind; p.x = g.playerX + cosf(ang) * 14.0f; p.y = g.playerY + sinf(ang) * 7.0f; p.z = 22.0f;
        p.vx = cosf(ang) * speed; p.vy = sinf(ang) * speed * 0.72f; p.radius = radius; p.dmg = dmg; p.ttl = ttl; p.pierce = pierce;
        p.hero = hero; p.color = (uint32_t)col; p.homing = homing; p.bounces = bounces; p.bounceMax = bounces; add_projectile(p);
    };
    auto zoneWind = [&](float x, float y, float rad, float ttl, float dmg, int hero, int col, int state) {
        Zone z; z.fromPlayer = true; z.kind = ZK_WIND_EYE; z.x = x; z.y = y; z.radius = rad; z.ttl = ttl; z.age = 0;
        z.interval = 0.22f; z.tickT = 0.06f; z.dmg = dmg; z.pull = 250.0f; z.hero = hero; z.color = (uint32_t)col; z.state = state; add_zone(z);
    };
    auto ghostsAround = [&](float cx, float cy, float rad, int count, int which) {
        for (int i = 0; i < count; i++) {
            float a = i * 6.28318f / (float)count + 0.5f;
            add_ghost(clampX(cx + cosf(a) * rad), clampY(cy + sinf(a) * rad * 0.55f), i % 2 ? from : to, 0.34f, 0.48f, i % 2 ? 1 : -1);
        }
    };
    float hitR = 132.0f;

    if (from == H_QYD && to == H_CSJ) {
        // 双刃疾影：曲以达风刃开路 → 才盛杰沿风轨交错爪斩，青绿×翠绿 X 形交叉，残影穿透
        for (int i = 0; i < 6; i++) {
            float a = i * 0.5236f + 0.32f;
            sl(i % 2 ? FXK_SLASH : FXK_WIND_SLASH, tx, ty - 6.0f, a, 92.0f + i * 5.0f, i % 2 ? cB : cA, 2.3f, i * 0.025f);
        }
        sl(FXK_WIND_SLASH, tx, ty - 10.0f, 0.85f, 120.0f, cA, 2.75f, 0.12f);
        sl(FXK_SLASH, tx, ty - 10.0f, 2.42f, 114.0f, cB, 2.75f, 0.14f);
        ghostsAround(tx, ty, 62.0f, 4, 0);
        for (int i = 0; i < 3; i++) { float a = i * 2.094f + 0.4f; impactAt(tx + cosf(a) * 26.0f, ty + sinf(a) * 14.0f, 34.0f + i * 5.0f, i % 2 ? cB : cA2, a); }
        ring(tx, ty, 0.46f, cA, 120.0f); ring(tx, ty, 0.58f, cB, 88.0f, 0.05f);
        sig(tx, ty, 78.0f, cA, cB, 0.56f, 0.0f);
        burst(tx, ty - 8.0f, 28, cB2, 320.0f, 0.55f, 20.0f);
        proj(PK_WIND_CRESCENT, angT, 490.0f, 20.0f, 9.0f, 1.4f, 2, to, cA, 2.0f);
        proj(PK_BLOOD_BLADE, angT + 0.18f, 460.0f, 21.0f, 8.0f, 1.5f, 1, to, cB, 3.5f);
        proj(PK_BLOOD_BLADE, angT - 0.18f, 460.0f, 21.0f, 8.0f, 1.5f, 1, to, cB, 3.5f);
        damage_all_in_radius(tx, ty, 142.0f, baseDmg * 1.15f, cB, true, true, to);
        damage_all_in_radius(tx, ty, 122.0f, baseDmg * 0.55f, cA, false, true, to);
        combo_clear_bullets(tx, ty, 132.0f);
        g.shake = std::max(g.shake, 1.0f); g.flashWhite = std::max(g.flashWhite, 0.34f);
    } else if (from == H_CSJ && to == H_LJZ) {
        // 刹那斩：才盛杰加速冲入 → 李佳铮拔刀截击，青绿残影与金色刀线交错（无时停）
        for (int i = 0; i < 8; i++) {
            float a = i * 0.7854f + 0.25f;
            beam(tx - cosf(a) * 150.0f, ty - sinf(a) * 86.0f, tx + cosf(a) * 150.0f, ty + sinf(a) * 86.0f, 0.48f, i % 2 ? cA : cB, 4.0f, i * 0.018f);
        }
        for (int i = 0; i < 6; i++) sl(i % 2 ? FXK_SLASH : FXK_WIND_SLASH, tx, ty - 8.0f, i * 1.047f + 0.3f, 84.0f + i * 3.0f, i % 2 ? cA : cB, 2.0f, i * 0.03f);
        sig(tx, ty, 138.0f, cB, 0xFFD890, 0.85f, 0.0f);
        sig(tx, ty, 84.0f, cA, cB2, 0.62f, 0.10f);
        ring(tx, ty, 0.55f, cB, 210.0f); ring(tx, ty, 0.78f, 0xFFE8A8, 156.0f, 0.08f);
        for (int i = 0; i < 4; i++) { float a = i * 1.5708f + 0.4f; impactAt(tx + cosf(a) * 44.0f, ty + sinf(a) * 24.0f, 30.0f, i % 2 ? cA : cB2, a); }
        pillar(tx, ty, 0.6f, cB2, 30.0f, 0.06f);
        burst(tx, ty - 8.0f, 34, cA, 300.0f, 0.6f, 0.0f);
        fx_text(tx, ty - 76.0f, u8"时间零 · 斩！", 0xFFE8B0, 21.0f, 1.0f);
        damage_all_in_radius(tx, ty, 155.0f, baseDmg * 1.2f, cB, true, true, to);
        damage_all_in_radius(tx, ty, 132.0f, baseDmg * 0.6f, cA, false, true, from);
        combo_clear_bullets(tx, ty, 215.0f);
        g.shake = std::max(g.shake, 1.05f); g.flashWhite = std::max(g.flashWhite, 0.46f);
    } else if (from == H_LJZ && to == H_LPY) {
        // 时之审判：李佳铮的钟针刀线开路，李鹏宇的棱镜篮球连续折射（无时停）
        sig(tx, ty, 125.0f, 0xFFD36B, 0xB69CFF, 0.8f, 0.0f);
        for (int i = 0; i < 4; i++) { Fx sl = makeFx(i % 2 ? FXK_FIRE_SLASH : FXK_SLASH, tx, ty - 6.0f, 0.42f, i % 2 ? cB : cA, 112.0f + i * 8.0f); sl.angle = i * 1.45f + 0.3f; sl.arc = 2.2f; sl.z = 21; sl.hero = (i % 2 ? to : from); sl.delay = i * 0.025f; add_fx(sl); }
        for (int i = 0; i < 5; i++) {
            float a = 0.45f + i * 1.2566f;
            beam(tx - cosf(a) * 130.0f, ty - sinf(a) * 74.0f, tx + cosf(a) * 130.0f, ty + sinf(a) * 74.0f, 0.5f, i % 2 ? cB : 0xFFF0C0, 3.6f, i * 0.03f);
        }
        for (int i = 0; i < 5; i++) {
            float a = angT + (i - 2) * 0.42f;
            proj(PK_BASKETBALL, a, 430.0f, 27.0f, 11.0f, 2.2f, 0, to, i % 2 ? cB : cA, 0.6f, 3);
        }
        for (int i = 0; i < 4; i++) sl(i % 2 ? FXK_FIRE_SLASH : FXK_SLASH, tx, ty - 6.0f, i * 1.3f + 0.4f, 96.0f, i % 2 ? cB : cA, 2.2f, i * 0.03f);
        for (int i = 0; i < 4; i++) { float a = i * 1.5708f; impactAt(tx + cosf(a) * 34.0f, ty + sinf(a) * 20.0f, 34.0f, i % 2 ? cB : cA, a); }
        burst(tx, ty - 6.0f, 26, cB, 300.0f, 0.55f, 15.0f);
        damage_all_in_radius(tx, ty, 150.0f, baseDmg * 1.3f, cB, true, true, to);
        combo_clear_bullets(tx, ty, 170.0f);
        g.shake = std::max(g.shake, 1.0f); g.flashWhite = std::max(g.flashWhite, 0.40f);
    } else if (from == H_LPY && to == H_HZX) {
        // 风暴审判：篮球折射轨迹化作风轨，黄梓轩在其落点升起巨型风眼，将敌人卷成一团再引爆风刃
        zoneWind(tx, ty, 158.0f, 5.6f, 13.0f, to, cB, 2);
        sig(tx, ty, 142.0f, cB, cB2, 0.78f, 0.0f);
        ring(tx, ty, 0.65f, cB, 166.0f); ring(tx, ty, 0.9f, cB2, 120.0f, 0.06f);
        for (int i = 0; i < 4; i++) {
            float a = i * 1.5708f + 0.3f;
            sl(FXK_WIND_SLASH, tx, ty - 8.0f, a, 104.0f + i * 4.0f, i % 2 ? cB : cA, 2.3f, i * 0.035f);
        }
        for (int i = 0; i < 3; i++) {
            float a = angT + (i - 1) * 0.36f;
            proj(PK_BASKETBALL, a, 440.0f, 24.0f, 10.0f, 2.1f, 0, to, i % 2 ? cB : cA, 0.8f, 2);
            proj(PK_WIND_BLADE, a + 0.15f, 500.0f, 18.0f, 8.0f, 1.3f, 2, to, cB, 2.6f);
        }
        for (int i = 0; i < 3; i++) { float a = i * 2.094f; impactAt(tx + cosf(a) * 40.0f, ty + sinf(a) * 22.0f, 34.0f, cB2, a); }
        burst(tx, ty - 8.0f, 32, cB, 300.0f, 0.62f, -15.0f);
        fx_text(tx, ty - 74.0f, g.stageIdx>=ALLEY ? u8"风暴气轨" : u8"审判轨迹 · 风眼成形", 0xD8FFF8, 19.0f, 1.0f);
        damage_all_in_radius(tx, ty, 160.0f, baseDmg * 1.15f, cB, true, true, to);
        combo_clear_bullets(tx, ty, 150.0f);
        g.shake = std::max(g.shake, 0.95f); g.flashWhite = std::max(g.flashWhite, 0.34f);
    } else if (from == H_HZX && to == H_WMQ) {
        // 风火轮转：黄梓轩锁死风眼，王明谦腾空劈落君焰，风眼当场转化为火龙卷
        zoneWind(tx, ty, 140.0f, 2.4f, 12.0f, to, cB, 2);
        trigger_fire_synergy();
        // 风火轮转的余焰只保留短促高潮，不再长时间拖慢/铺满场地
        for (auto& z : g.zones) if (z.fromPlayer && (z.kind == ZK_FIRESTORM || z.kind == ZK_WIND_EYE)) { z.ttl = std::min(z.ttl, 2.4f); z.pull = std::min(z.pull, 185.0f); }
        pillar(tx, ty, 0.62f, cB, 56.0f, 0.03f);
        pillar(tx, ty, 0.52f, cA, 32.0f, 0.08f);
        sig(tx, ty, 155.0f, cB, cA, 0.9f, 0.0f);
        ring(tx, ty, 0.62f, cB, 185.0f); ring(tx, ty, 0.78f, cA, 150.0f, 0.06f); ring(tx, ty, 0.95f, 0xFFF0C0, 105.0f, 0.12f);
        for (int i = 0; i < 6; i++) {
            float a = i * 1.047f + 0.35f;
            sl(i % 2 ? FXK_WIND_SLASH : FXK_FIRE_SLASH, tx, ty - 10.0f, a, 110.0f + i * 5.0f, i % 2 ? cB : cA, 2.5f, i * 0.03f);
        }
        bolt(tx, ty - 150.0f, tx, ty - 6.0f, 0.42f, cA, 0.0f);
        bolt(tx - 70.0f, ty - 130.0f, tx - 16.0f, ty - 4.0f, 0.42f, cB2, 0.04f);
        bolt(tx + 70.0f, ty - 130.0f, tx + 16.0f, ty - 4.0f, 0.42f, cB2, 0.04f);
        for (int i = 0; i < 4; i++) { float a = i * 1.5708f + 0.2f; impactAt(tx + cosf(a) * 48.0f, ty + sinf(a) * 26.0f, 40.0f, i % 2 ? cB : cA, a); }
        burst(tx, ty - 10.0f, 24, cA, 320.0f, 0.55f, -25.0f);
        fx_text(tx, ty - 112.0f, u8"风眼锁死 · 君焰爆燃！", 0xFFE6A8, 22.0f, 0.95f);
        damage_all_in_radius(tx, ty, 185.0f, baseDmg * 1.45f, cA, true, true, to);
        combo_clear_bullets(tx, ty, 190.0f);
        g.shake = std::max(g.shake, 1.25f); g.flashWhite = std::max(g.flashWhite, 0.58f);
    } else if (from == H_WMQ && to == H_FZX) {
        // 君焰协议：王明谦的火柱为樊宗希提供热能，全息矩阵沿火焰铺开，数据光束交叉切割并清空弹幕
        pillar(tx, ty, 0.58f, cA, 44.0f, 0.0f);
        pillar(tx - 46.0f, ty + 6.0f, 0.48f, cA, 28.0f, 0.05f);
        pillar(tx + 46.0f, ty + 6.0f, 0.48f, cA, 28.0f, 0.08f);
        glyph(tx, ty, 0.85f, 190.0f);
        sig(tx, ty, 145.0f, cB, cB2, 0.8f, 0.0f);
        for (int i = 0; i < 6; i++) {
            float a = i * 0.5236f + 0.2f;
            beam(tx - cosf(a) * 140.0f, ty - sinf(a) * 80.0f, tx + cosf(a) * 140.0f, ty + sinf(a) * 80.0f, 0.5f, i % 2 ? cB : cB2, 3.4f, i * 0.025f);
        }
        for (int i = 0; i < 3; i++) {
            Zone z; z.fromPlayer = true; z.kind = ZK_HOLO_DRONE; z.x = g.playerX + cosf(i * 2.094f) * 46.0f; z.y = g.playerY + sinf(i * 2.094f) * 24.0f;
            z.radius = 10.0f; z.ttl = 2.4f; z.age = 0; z.interval = 0.32f; z.tickT = 0.08f + i * 0.05f; z.dmg = 9.0f; z.hero = H_FZX; z.color = 0x6FE8FF;
            z.angle = i * 2.094f; add_zone(z);
        }
        for (int i = 0; i < 4; i++) sl(i % 2 ? FXK_FIRE_SLASH : FXK_SLASH, tx, ty - 6.0f, i * 1.35f + 0.25f, 92.0f, i % 2 ? cA : cB, 2.1f, i * 0.025f);
        for (int i = 0; i < 3; i++) { float a = i * 2.094f + 0.5f; impactAt(tx + cosf(a) * 40.0f, ty + sinf(a) * 22.0f, 34.0f, i % 2 ? cB : cA, a); }
        combo_clear_bullets(tx, ty, 330.0f);
        bolt(tx, ty - 140.0f, tx, ty - 4.0f, 0.4f, cB, 0.0f);
        bolt(tx - 90.0f, ty - 20.0f, tx + 90.0f, ty - 20.0f, 0.4f, cA, 0.04f);
        burst(tx, ty - 8.0f, 20, cB, 290.0f, 0.50f, 0.0f);
        fx_text(tx, ty - 80.0f, u8"天演接入 · 君焰协议", 0xD8F8FF, 20.0f, 1.1f);
        damage_all_in_radius(tx, ty, 168.0f, baseDmg * 1.25f, cB, true, true, to);
        damage_all_in_radius(tx, ty, 150.0f, baseDmg * 0.6f, cA, false, true, from);
        g.shake = std::max(g.shake, 1.1f); g.flashWhite = std::max(g.flashWhite, 0.46f);
    } else if (from == H_FZX && to == H_QYD) {
        // 疾风协议：樊宗希的超频数据流为曲以达标出全部破绽，双刀沿数据风轨连续瞬闪收割
        glyph(tx, ty - 4.0f, 0.8f, 176.0f);
        sig(tx, ty, 130.0f, cA, cB, 0.76f, 0.0f);
        ring(tx, ty, 0.6f, cB, 150.0f); ring(tx, ty, 0.82f, cA, 118.0f, 0.06f);
        ghostsAround(tx, ty, 72.0f, 5, 0);
        for (int i = 0; i < 7; i++) {
            float a = i * 0.8976f + 0.2f;
            sl(i % 2 ? FXK_SLASH : FXK_WIND_SLASH, tx, ty - 8.0f, a, 98.0f + (i % 3) * 12.0f, i % 2 ? cA : cB, 2.25f, i * 0.025f);
        }
        beam(tx - 110.0f, ty - 60.0f, tx + 110.0f, ty + 60.0f, 0.45f, cB, 3.0f, 0.02f);
        beam(tx + 110.0f, ty - 60.0f, tx - 110.0f, ty + 60.0f, 0.45f, cA, 3.0f, 0.05f);
        for (int i = 0; i < 4; i++) {
            float a = angT + (i - 1.5f) * 0.25f;
            proj(PK_WIND_CRESCENT, a, 520.0f, 20.0f, 9.0f, 1.3f, 2, to, cA, 2.2f);
        }
        for (int i = 0; i < 3; i++) { float a = i * 2.094f + 0.8f; impactAt(tx + cosf(a) * 30.0f, ty + sinf(a) * 18.0f, 36.0f, i % 2 ? cA : cB2, a); }
        burst(tx, ty - 8.0f, 28, cA2, 330.0f, 0.55f, 10.0f);
        damage_all_in_radius(tx, ty, 148.0f, baseDmg * 1.25f, cA, true, true, to);
        damage_all_in_radius(tx, ty, 126.0f, baseDmg * 0.55f, cB, false, true, from);
        combo_clear_bullets(tx, ty, 140.0f);
        g.shake = std::max(g.shake, 1.0f); g.flashWhite = std::max(g.flashWhite, 0.38f);
    } else if (from == H_QYD && to == H_LYZ) {
        // 最后的嘱托：曲以达的风刃托起李昀泽的余烬，青蓝与暖金光柱交叠，照亮雨夜墓园
        sig(tx, ty, 165.0f, cA, cB, 0.95f, 0.0f);
        sig(tx, ty, 110.0f, cB, 0xFFFFFF, 0.80f, 0.08f);
        pillar(tx, ty, 0.95f, cB, 58.0f, 0.02f);
        pillar(tx, ty, 0.80f, cA, 34.0f, 0.08f);
        ring(tx, ty, 0.72f, cA, 196.0f); ring(tx, ty, 0.9f, cB2, 152.0f, 0.07f); ring(tx, ty, 1.1f, 0xFFFFFF, 92.0f, 0.13f);
        for (int i = 0; i < 6; i++) {
            float a = i * 1.047f + 0.55f;
            sl(i % 2 ? FXK_WIND_SLASH : FXK_FIRE_SLASH, tx, ty - 8.0f, a, 102.0f + i * 4.0f, i % 2 ? cA : cB, 2.25f, i * 0.03f);
        }
        for (int i = 0; i < 4; i++) {
            float a = angT + (i - 1.5f) * 0.3f;
            proj(PK_EMBER, a, 440.0f, 22.0f, 9.0f, 1.6f, 0, to, cB, 0.8f);
        }
        for (int i = 0; i < 4; i++) { float a = i * 1.5708f + 0.3f; impactAt(tx + cosf(a) * 46.0f, ty + sinf(a) * 25.0f, 40.0f, i % 2 ? cA : cB, a); }
        burst(tx, ty - 8.0f, 40, cB, 340.0f, 0.72f, -20.0f);
        fx_text(tx, ty - 90.0f, u8"最后的嘱托 · 一起活下去！", 0xFFF2D0, 23.0f, 1.5f);
        damage_all_in_radius(tx, ty, 178.0f, baseDmg * 1.45f, cB, true, true, to);
        damage_all_in_radius(tx, ty, 150.0f, baseDmg * 0.65f, cA, false, true, from);
        combo_clear_bullets(tx, ty, 190.0f);
        g.shake = std::max(g.shake, 1.1f); g.flashWhite = std::max(g.flashWhite, 0.55f);
    } else if (from == H_LYZ && to == H_QYD) {
        // 余烬回响：李昀泽的余烬先落地成三处火种，曲以达踏火而起，风刃将余烬卷成环状斩
        for (int i = 0; i < 3; i++) {
            float ox = clampX(tx + (i - 1) * 54.0f), oy = clampY(ty + (i % 2 ? 14.0f : -8.0f));
            pillar(ox, oy, 0.7f, cA, 30.0f, i * 0.05f);
            impactAt(ox, oy, 32.0f, cA2, i * 1.7f);
        }
        sig(tx, ty, 140.0f, cA, cB, 0.82f, 0.0f);
        ring(tx, ty, 0.62f, cA, 172.0f); ring(tx, ty, 0.86f, cB, 134.0f, 0.05f);
        for (int i = 0; i < 6; i++) sl(i % 2 ? FXK_FIRE_SLASH : FXK_WIND_SLASH, tx, ty - 8.0f, i * 1.047f + 0.2f, 96.0f + i * 4.0f, i % 2 ? cA : cB, 2.3f, i * 0.03f);
        for (int i = 0; i < 4; i++) {
            float a = angT + (i - 1.5f) * 0.28f;
            proj(PK_EMBER, a, 470.0f, 21.0f, 9.0f, 1.5f, 0, to, cA, 0.9f);
            proj(PK_WIND_CRESCENT, a + 0.12f, 520.0f, 19.0f, 8.0f, 1.3f, 2, to, cB, 2.4f);
        }
        burst(tx, ty - 8.0f, 36, cA2, 340.0f, 0.62f, -15.0f);
        fx_text(tx, ty - 84.0f, u8"余烬回响 · 风起！", 0xFFE7C0, 21.0f, 1.2f);
        damage_all_in_radius(tx, ty, 162.0f, baseDmg * 1.3f, cA, true, true, to);
        combo_clear_bullets(tx, ty, 160.0f);
        g.shake = std::max(g.shake, 1.0f); g.flashWhite = std::max(g.flashWhite, 0.42f);
    } else if (from == H_LYZ && to == H_CSJ) {
        // 余烬刹那：李昀泽的余烬在才盛杰脚下炸开成加速轨道，翠绿瞬闪穿过火焰（无时停）
        pillar(tx, ty, 0.72f, cA, 34.0f, 0.0f);
        ring(tx, ty, 0.55f, cA, 142.0f); ring(tx, ty, 0.7f, cB, 110.0f, 0.05f);
        sig(tx, ty, 120.0f, cA, cB, 0.7f, 0.0f);
        ghostsAround(tx, ty, 68.0f, 4, 0);
        for (int i = 0; i < 6; i++) {
            float a = i * 0.96f + 0.3f;
            sl(i % 2 ? FXK_SLASH : FXK_FIRE_SLASH, tx, ty - 8.0f, a, 92.0f + i * 5.0f, i % 2 ? cB : cA, 2.25f, i * 0.025f);
        }
        for (int i = 0; i < 3; i++) {
            float a = angT + (i - 1) * 0.3f;
            proj(PK_BLOOD_BLADE, a, 500.0f, 22.0f, 8.0f, 1.5f, 1, to, cB, 3.2f);
        }
        for (int i = 0; i < 4; i++) { float a = i * 1.5708f + 0.5f; impactAt(tx + cosf(a) * 32.0f, ty + sinf(a) * 18.0f, 32.0f, i % 2 ? cB : cA, a); }
        burst(tx, ty - 8.0f, 30, cB, 320.0f, 0.58f, 15.0f);
        damage_all_in_radius(tx, ty, 145.0f, baseDmg * 1.22f, cB, true, true, to);
        combo_clear_bullets(tx, ty, 140.0f);
        g.shake = std::max(g.shake, 0.98f); g.flashWhite = std::max(g.flashWhite, 0.36f);
    } else {
        // 兜底：任何未列出的组合只保留基础衔接冲击，不展示给玩家
        impactAt(tx, ty, 34.0f, cB, angT);
        burst(tx, ty - 8.0f, 22, cB, 260.0f, 0.5f, 0.0f);
        damage_all_in_radius(tx, ty, hitR, baseDmg, cB, true, true, to);
        combo_clear_bullets(tx, ty, 110.0f);
        g.shake = std::max(g.shake, 0.7f);
    }
    (void)cA2; (void)HERO_EDGE;
}
static int combo_pick_partner(int from) {
    // 只取固定搭档表里的下一位（最多 2 人），且必须在本关轮换队伍中
    for (int k = 0; k < 2; k++) {
        int cand = COMBO_NEXT[from][k];
        if (cand < 0 || cand == from || cand == H_LHX) continue;
        if (!hero_usable(cand)) continue;
        for (int i = 0; i < g.rosterCount; i++) if (g.roster[i] == cand) return cand;
    }
    return -1;
}
// 固定搭档不在场（或不可用）时的单人连携：只释放自身连携技，不换人、不套娃，仍进入 15 秒冷却
static void combo_solo_release(int hero) {
    HeroState& h = g.heroes[hero];
    h.cd[1]=h.cdMax[1]=chain_cooldown();
    g.pressFx[2] = 1.0f; g.tutCombo = true; audio_sfx(SFX_SKILL);
    float dx, dy; aim_dir(dx, dy); float ang = atan2f(dy, dx);
    Enemy* t = nearest_enemy(g.playerX, g.playerY, 900.0f);
    float tx = t ? t->x : g.playerX + dx * 96.0f;
    float ty = t ? t->y : g.playerY + dy * 40.0f;
    tx = clampX(tx); ty = clampY(ty);
    bool prevCast = g.castingSkill; g.castingSkill = true;
    int c1 = HEROES[hero].color, c2 = HEROES[hero].color2;
    if (hero == H_WMQ || hero == H_LYZ) fx_pillar(tx, ty, 0.6f, c1, 38.0f);
    if (hero == H_FZX || hero == H_LJZ) {
        fx_beam(g.playerX, g.playerY - 10.0f, tx, ty - 10.0f, 0.3f, c2, 3.0f);
        fx_beam(g.playerX, g.playerY - 4.0f, tx, ty - 4.0f, 0.26f, 0xFFFFFF, 1.4f, 0.03f);
    }
    for (int i = 0; i < 3; i++) {
        FxKind sk = (hero == H_WMQ || hero == H_LYZ) ? FXK_FIRE_SLASH : ((hero == H_QYD || hero == H_HZX) ? FXK_WIND_SLASH : FXK_SLASH);
        Fx sl = makeFx(sk, tx, ty - 6.0f, 0.42f, i % 2 ? c2 : c1, 86.0f + i * 10.0f);
        sl.angle = ang + (i - 1) * 0.42f; sl.arc = 2.1f; sl.z = 20.0f; sl.hero = hero; sl.a = (i % 2) ? 1.0f : -1.0f; sl.delay = i * 0.03f; add_fx(sl);
    }
    for (int i = 0; i < 10; i++) {
        float a = ang + frandRange(-0.5f, 0.5f); float sp = frandRange(140.0f, 260.0f);
        add_particle(g.playerX + cosf(a) * 12.0f, g.playerY - 10.0f, frandRange(8, 28), cosf(a) * sp, sinf(a) * sp * 0.6f, frandRange(10, 40), 0.3f, 2.0f, i % 2 ? c1 : 0xFFFFFF, 1, 15.0f);
    }
    combo_clear_bullets(tx, ty, 120.0f);
    damage_all_in_radius(tx, ty, 135.0f, 46.0f, c1, true, true, hero);
    g.castingSkill = prevCast;
    g.shake = std::max(g.shake, 0.5f); g.flashWhite = std::max(g.flashWhite, 0.12f);
    g.dodgeIFrames = std::max(g.dodgeIFrames, 0.3f); g.hurtInvuln = std::max(g.hurtInvuln, 0.3f);
    g.comboChain.clear(); g.comboChain.push_back(hero);
    g.comboHandoffT = 0.0f; g.comboHandoffFrom = g.comboHandoffTo = -1; g.comboSelecting = false; g.comboAnimating = false;
}
static void start_combo_chain() {
    if (g.state != GS_PLAY || g.sharedHp <= 0.0f) return;
    int starter = g.active; HeroState& h = cur_hero();
    if (h.cd[1] > 0.0f) return; // 冷却中，换人后不能立刻再次套娃连携
    int partner = combo_pick_partner(starter);
    if (partner < 0) { combo_solo_release(starter); return; } // 搭档不在场：单人释放连携技，不切换角色
    int slot = -1;
    for (int i = 0; i < g.rosterCount; i++) if (g.roster[i] == partner) { slot = i; break; }
    if (slot < 0) return;
    // 连携换人演出：第一人起手动作 → 第二人接上，仅暂停 0.3 秒展示动作衔接
    g.relayLanding = 0;
    g.comboHandoffFrom = starter; g.comboHandoffTo = partner;
    g.comboHandoffX = g.playerX; g.comboHandoffY = g.playerY; g.comboHandoffDir = g.playerFacing;
    g.comboHandoffDur = 0.30f; g.comboHandoffT = g.comboHandoffDur;
    g.slowmoT = 0.0f; // 连携不继承也不延长完美闪避慢放，只保留 0.3 秒接力定格
    h.cd[1]=h.cdMax[1]=chain_cooldown();
    g.pressFx[2] = 1.0f; g.tutCombo = true; audio_sfx(SFX_SKILL);
    float dx, dy; aim_dir(dx, dy); float ang = atan2f(dy, dx);
    FxKind sk = (starter == H_WMQ) ? FXK_FIRE_SLASH : ((starter == H_QYD || starter == H_HZX) ? FXK_WIND_SLASH : FXK_SLASH);
    Fx f = makeFx(sk, g.playerX + dx * 12.0f, g.playerY + dy * 7.0f, 0.32f, HEROES[starter].color, 70.0f + starter * 2.0f);
    f.angle = ang; f.arc = 2.2f; f.z = 18.0f; f.hero = starter; f.a = (g.playerFacing >= 0 ? 1.0f : -1.0f); add_fx(f);
    Fx f2 = makeFx(sk, g.playerX + dx * 14.0f, g.playerY + dy * 8.0f, 0.26f, HEROES[starter].color2, 56.0f);
    f2.angle = ang - (g.playerFacing >= 0 ? 0.35f : -0.35f); f2.arc = 1.7f; f2.z = 19.0f; f2.hero = starter; f2.a = (g.playerFacing >= 0 ? 1.0f : -1.0f); f2.delay = 0.025f; add_fx(f2);
    for (int i = 0; i < 10; i++) {
        float a = ang + frandRange(-0.55f, 0.55f); float sp = frandRange(140.0f, 280.0f);
        add_particle(g.playerX + cosf(a) * 12.0f, g.playerY - 8.0f + sinf(a) * 6.0f, frandRange(8.0f, 28.0f), cosf(a) * sp, sinf(a) * sp * 0.62f, frandRange(10.0f, 45.0f),
                     frandRange(0.2f, 0.36f), frandRange(1.4f, 2.6f), i % 2 ? HEROES[starter].color : 0xFFFFFF, i % 3 == 0 ? 2 : 1, 18.0f);
    }
    add_burst(g.playerX, g.playerY, 14, HEROES[starter].color, 210.0f, 0.4f, 1, -10.0f);
    add_ghost(g.playerX - dx * 16.0f, g.playerY - dy * 8.0f, starter, 0.32f, 0.45f, g.playerFacing);

    // 立刻换人：只有一次接力，搭档的连携技同步进入 15 秒冷却，不能继续套娃
    g.activeSlot = slot; g.active = partner;
    g.comboChain.clear(); g.comboChain.push_back(starter); g.comboChain.push_back(partner);
    for (int i = 0; i < HERO_COUNT; i++) g.comboUsed[i] = false;
    g.comboUsed[starter] = true; g.comboUsed[partner] = true;
    g.heroes[partner].cd[1]=g.heroes[partner].cdMax[1]=h.cd[1];
    bool prevCast = g.castingSkill; g.castingSkill = true;
    combo_execute_edge(starter, partner, 1);
    g.castingSkill = prevCast;
    g.heroes[partner].invuln = std::max(g.heroes[partner].invuln, 0.45f);
    g.hurtInvuln = std::max(g.hurtInvuln, 0.45f);
    g.dodgeIFrames = std::max(g.dodgeIFrames, 0.45f);
    entry_dodge();
    // 连携换人后控制权保持在搭档身上（即使该节拍原本是剧情指定角色，也不再强行拉回）
    for (int i = 0; i < HERO_COUNT; i++) g.comboUsed[i] = false;
    g.comboSelecting = false; g.comboAnimating = false; g.comboAnimT = 0.0f; g.comboUIT = 0.0f; g.comboAutoT = 0.0f;
}
static bool summon_liu_skill() {
    if (g.state != GS_PLAY || g.comboSelecting || g.comboAnimating || !can_summon_liu() || g.liuSummonCd > 0.0f || g.sharedHp <= 0.0f) return false;
    Enemy* t = nearest_enemy(g.playerX, g.playerY, 720.0f);
    float dx = t ? (t->x - g.playerX) : (float)g.playerFacing * 84.0f;
    float dy = t ? (t->y - g.playerY) * 0.5f : 0.0f;
    float len = std::max(1.0f, sqrtf(dx * dx + dy * dy));
    float lx = g.playerX + dx / len * 64.0f, ly = g.playerY + dy / len * 44.0f;
    g.liuX = clampX(lx); g.liuY = clampY(ly);
    g.liuGuardR = 132.0f;
    g.liuMaxHp = 170.0f + 10.0f * (float)g.rosterCount;
    g.liuHp = g.liuMaxHp;
    g.liuSummonT = 6.2f; g.liuSummonCd = 24.0f;
    g.pressFx[6] = 1.0f;
    audio_sfx(SFX_SKILL);
    fx_sigil_fx(g.liuX, g.liuY, 92.0f, 0xD99755, 0xFFE3A6, 0.7f, 0.0f);
    fx_ring(g.liuX, g.liuY, 0.6f, 0xFFD38A, 110.0f);
    add_burst(g.liuX, g.liuY - 12.0f, 26, 0xFFD38A, 260.0f, 0.6f, 1, 50.0f);
    add_ghost(g.playerX, g.playerY, g.active, 0.3f, 0.4f, g.playerFacing);
    add_text(g.liuX, g.liuY - 72.0f, u8"刘浩翔 · 青铜守护", 0xFFE3A6, 19.0f, true);
    g.shake = std::max(g.shake, 0.48f); g.flashWhite = std::max(g.flashWhite, 0.10f);
    return true;
}
static void update_tutorial_step(float dt) {
    if (g.tutorialDone || g.stageIdx != 0) return;
    if (!g.curBeat || g.curBeat->kind != BEAT_WAVE || g.curBeat->waveId != W_TUTORIAL) return;
    g.tutorialT += dt;
    g.tutMoved|=g.playerMoving||std::hypot(g.joyX,g.joyY)>.25f;
    bool done[]={g.tutMoved,g.tutAttacked,g.tutSkill,g.tutDodged,g.tutPerfect,
                 g.tutCombo,g.tutUltimate,g.tutorialT>3};
    int step=g.tutorialStep;
    // Slow readers may skip. A missed red flash offers another attempt.
    if(step==4 && !g.tutPerfect && !g.redQteActive && g.tutorialT>.8f)
        g.redQteCd=std::min(g.redQteCd,.75f);
    if((done[step] && g.tutorialT>1.25f) || (step!=4 && g.tutorialT>6.f)){
        g.tutorialT=0;
        if(++g.tutorialStep>=8)g.tutorialDone=true;
        audio_sfx(SFX_UI);
    }
}

static bool dash_linear(float dx, float dy, float dist, float dmg, int color, float knock, bool burn, bool inv, int fxKind = FXK_SLASH) {
    float x0 = g.playerX, y0 = g.playerY;
    float x1 = clampX(x0 + dx * dist), y1 = clampY(y0 + dy * dist * 0.72f);
    if (fabsf(dx) > 0.15f) g.playerFacing = dx >= 0 ? 1 : -1;
    bool hit = false;
    ghost_trail(x0, y0, x1, y1, 6, 0.3f);
    for (auto& e : g.enemies) {
        if (!e.alive || e.spawnT > 0.35f) continue;
        if (segment_dist(e.x, e.y, x0, y0, x1, y1) <= 34.0f + e.radius) {
            bool crit = roll_crit(g.active);
            apply_damage(e, dmg, crit, color, false, false, g.active, dx * knock, dy * knock * 0.5f, false);
            if (g.active == H_CSJ && e.alive && e.markT > 0) {
                if(!g.story.recasting && !g.ignoreSkillCost)g.story.recastT=1.35f;
                add_ghost(e.x + dx * 22, e.y, H_CSJ, 0.28f, 0.75f, -g.playerFacing);
                fx_beam(e.x-25,e.y-36,e.x+25,e.y,0.18f,0x82FFD8,3);
                apply_damage(e, 18, false, 0x82FFD8, false, false, H_CSJ, 0, 0, false);
            }
            hit = true;
            if (burn) ignite_enemy(e, 2.6f, 5.0f);
        }
    }
    Fx s = makeFx((FxKind)fxKind, x1, y1, 0.28f, color, 62.0f); s.angle = atan2f(dy, dx); s.arc = 1.7f; s.z = 16.0f; s.hero = g.active; add_fx(s);
    Fx s2 = makeFx((FxKind)fxKind, (x0 + x1) * 0.5f, (y0 + y1) * 0.5f, 0.24f, mixColor(color, 0xFFFFFF, 0.45f), 54.0f);
    s2.angle = atan2f(dy, dx) + 0.35f; s2.arc = 1.55f; s2.z = 17.0f; s2.hero = g.active; s2.delay = 0.02f; add_fx(s2);
    for (int i = 0; i < 8; i++) add_particle(lerpf(x0, x1, frandRange(0.0f, 1.0f)), lerpf(y0, y1, frandRange(0.0f, 1.0f)) - 10.0f, frandRange(8, 30),
        -dx * frandRange(120, 260) + frandRange(-20, 20), -dy * frandRange(80, 180), frandRange(0, 20), frandRange(0.18f, 0.32f), frandRange(1.5f, 2.8f), i % 2 ? color : 0xFFFFFF, 2, 0);
    g.playerX = x1; g.playerY = y1;
    if (inv) cur_hero().invuln = std::max(cur_hero().invuln, 0.38f);
    return hit;
}

// ============================ 技能实现 ============================
static void qyd_skill(int slot) {
    if (slot == 0) {
        float dx, dy; aim_dir(dx, dy);
        if(g.stageIdx>=TOWERS) g.sonarT=2.6f;
        if(g.stageIdx==PART_THREE && !g.story.bloodUsed) {
            g.story.bloodUsed=true; g.story.bloodT=g.sonarT=3.6f;
            for(auto& e:g.enemies) if(!e.boss && (e.type==ET_MUTANT || e.type==ET_HEAVY)) e.stunT=1.3f;
        }
        float base = atan2f(dy * 0.72f, dx);
        for (int i = -1; i <= 1; i++) {
            float a = base + i * 0.19f;
            Projectile p; p.fromPlayer = true; p.kind = PK_WIND_CRESCENT; p.x = g.playerX; p.y = g.playerY; p.z = 18;
            p.vx = cosf(a) * 450.0f; p.vy = sinf(a) * 450.0f; p.radius = 14; p.dmg = 21; p.ttl = 0.85f; p.pierce = 2;
            p.parries=1;
            p.sonarBlade = g.story.bloodT>0 || (i == 0 && wearing(ACC_EARPIECE));
            p.hero = H_QYD; p.color = p.sonarBlade ? 0xE6FCFF : 0x8FD8FF; p.homing = 3.0f; add_projectile(p);
        }
        Fx s = makeFx(FXK_WIND_SLASH, g.playerX, g.playerY, 0.3f, 0x9FE4FF, 66.0f); s.angle = atan2f(dy, dx); s.z = 18; s.hero = H_QYD; add_fx(s);
        fx_text(g.playerX, g.playerY - 58.0f, u8"镰鼬 · 风刃", 0xBCE9FF, 17.0f, 0.8f);
        add_burst(g.playerX, g.playerY, 12, 0x9FE4FF, 210.0f, 0.4f, 1, 10.0f);
    } else if (slot == 1) {
        g.sonarT = 2.6f; g.shake = std::max(g.shake, 0.35f);
        fx_ring(g.playerX, g.playerY, 0.6f, 0x8FE6FF, 210.0f);
        fx_ring(g.playerX, g.playerY, 0.85f, 0x5BB8FF, 180.0f);
        fx_text(g.playerX, g.playerY - 62.0f, u8"镰鼬 · 声呐", 0xBCE9FF, 19.0f, 1.1f);
        for (auto& e : g.enemies) if (e.alive) e.markT = std::max(e.markT, 6.0f);
        damage_all_in_radius(g.playerX, g.playerY, 220.0f, 14.0f, 0x8FE6FF, false, false, H_QYD);
        for (int i = 0; i < 16; i++) add_particle(g.playerX + frandRange(-60, 60), g.playerY + frandRange(-30, 30), frandRange(4, 20), frandRange(-90, 90), frandRange(-40, 40), frandRange(10, 50), 0.55f, 2.0f, 0x8FE6FF, 1, 0);
    } else {
        float dx, dy; aim_dir(dx, dy);
        fx_text(g.playerX, g.playerY - 58.0f, u8"双刀 · 疾风斩", 0xBCE9FF, 17.0f, 0.9f);
        dash_linear(dx, dy, 165.0f, 48.0f, 0xAEE6FF, 120.0f, false, true);
        { float a2 = atan2f(dy, dx); for (int i = -1; i <= 1; i += 2) { Fx sl = makeFx(FXK_WIND_SLASH, g.playerX, g.playerY, 0.24f, i > 0 ? 0xFFFFFF : 0x8FD8FF, 72.0f); sl.angle = a2 + i * 0.55f; sl.arc = 1.7f; sl.z = 18; sl.hero = H_QYD; add_fx(sl); } }
        g.shake = std::max(g.shake, 0.28f);
    }
}
static void csj_skill(int slot) {
    if (slot == 0) {
        float dx, dy; aim_dir(dx, dy);
        fx_text(g.playerX, g.playerY - 56.0f, u8"刹那 · 残影突袭", 0x9BFFD0, 16.0f, 0.8f);
        bool hit = dash_linear(dx, dy, 128.0f, 28.0f, 0x6BFFB0, 60.0f, false, true);
        if(hit)for(auto& e:g.enemies)if(e.boss&&e.alive&&e.phaseId==BOSS_REN_1&&e.spawnT<=.35f&&
            segment_dist(e.x,e.y,g.story.dashX,g.story.dashY,g.playerX,g.playerY)<=34+e.radius)break_guard(e);
        if (hit && wearing(ACC_BRACER) && g.stamina<MAX_STAMINA) {
            g.stamina=std::min(MAX_STAMINA,g.stamina+12);
            fx_ring(g.playerX, g.playerY, 0.24f, 0x75E5AE, 28);
        }
        add_burst(g.playerX, g.playerY, 10, 0x6BFFB0, 170.0f, 0.4f, 1, 15.0f);
    } else if (slot == 1) {
        fx_text(g.playerX, g.playerY - 56.0f, u8"刹那 · 音爆", 0x9BFFD0, 18.0f, 0.9f);
        fx_ring(g.playerX, g.playerY, 0.45f, 0x6BFFB0, 112.0f);
        fx_ring(g.playerX, g.playerY, 0.65f, 0xD8FFE8, 92.0f);
        for (auto& e : g.enemies) {
            if (!e.alive) continue;
            float d = dist2(g.playerX, g.playerY, e.x, e.y);
            if (d <= 108.0f + e.radius) {
                float ang = atan2f(e.y - g.playerY, e.x - g.playerX);
                apply_damage(e, 26.0f, roll_crit(H_CSJ), 0x6BFFB0, false, false, H_CSJ, cosf(ang) * 260.0f, sinf(ang) * 140.0f, false);
                if (e.alive) e.stunT = std::max(e.stunT, e.boss ? 0.6f : 1.4f);
            }
        }
        add_burst(g.playerX, g.playerY, 24, 0x9BFFD0, 280.0f, 0.5f, 1, 10.0f);
        g.shake = std::max(g.shake, 0.5f);
    } else {
        fx_text(g.playerX, g.playerY - 62.0f, HEROES[H_CSJ].skills[2].name, 0xC8FFE0, 21.0f, 1.4f);
        std::vector<int> ids; for (auto& e : g.enemies) if (e.alive) ids.push_back(e.id);
        if (!ids.empty()) {
            float lastX = g.playerX, lastY = g.playerY;
            int strikes = 8;
            for (int i = 0; i < strikes; i++) {
                int want = ids[i % ids.size()];
                Enemy* t = nullptr; for (auto& e : g.enemies) if (e.id == want && e.alive) { t = &e; break; }
                if (!t) { for (auto& e : g.enemies) if (e.alive) { t = &e; break; } }
                if (!t) break;
                float bx = clampX(t->x + (frand() < 0.5f ? -1 : 1) * (t->radius + 10.0f));
                float by = clampY(t->y + frandRange(-8, 8));
                add_ghost(bx, by, H_CSJ, 0.38f, 0.65f, bx > t->x ? -1 : 1);
                Fx s = makeFx(FXK_SLASH, t->x, t->y, 0.22f, 0x6BFFB0, 56.0f); s.angle = frandRange(0, 6.28f); s.arc = 2.4f; s.z = 18; s.hero = H_CSJ; add_fx(s);
                apply_damage(*t, 22.0f, roll_crit(H_CSJ), 0x8BFFC0, i == strikes - 1, false, H_CSJ, 0, 0, false);
                lastX = bx; lastY = by;
            }
            g.playerX = clampX(lastX); g.playerY = clampY(lastY);
            // 终结音爆：交叉音速斩与贯穿音爆线，不用圆圈
            for (int i = 0; i < 4; i++) {
                float ba = i * 0.785f + 0.35f;
                fx_beam(g.playerX - cosf(ba) * 122.0f, g.playerY - 10.0f - sinf(ba) * 68.0f, g.playerX + cosf(ba) * 122.0f, g.playerY - 10.0f + sinf(ba) * 68.0f, 0.34f, i % 2 ? 0x6BFFB0 : 0xE8FFF2, 3.0f, i * 0.02f);
                Fx sl = makeFx(FXK_SLASH, g.playerX, g.playerY - 6.0f, 0.32f, i % 2 ? 0xFFFFFF : 0x8BFFC0, 86.0f + i * 8.0f);
                sl.angle = ba + 0.5f; sl.arc = 2.0f; sl.z = 20; sl.hero = H_CSJ; sl.delay = i * 0.025f; add_fx(sl);
            }
            for (auto& e : g.enemies) {
                if (!e.alive) continue;
                if (dist2(g.playerX, g.playerY, e.x, e.y) <= 112.0f + e.radius) {
                    apply_damage(e, 42.0f, true, 0x8BFFC0, true, false, H_CSJ, 120, 0, false);
                    if (e.alive) e.stunT = std::max(e.stunT, e.boss ? 0.8f : 1.6f);
                } else {
                    float d = std::max(1.0f, dist2(g.playerX, g.playerY, e.x, e.y));
                    apply_damage(e, 22.0f, false, 0x8BFFC0, false, false, H_CSJ, (e.x - g.playerX) / d * 80.0f, 0, false);
                }
            }
            add_burst(g.playerX, g.playerY, 30, 0x9BFFD0, 300.0f, 0.55f, 1, 5.0f);
            g.shake = std::max(g.shake, 0.7f); g.flashWhite = std::max(g.flashWhite, 0.22f);
            cur_hero().invuln = std::max(cur_hero().invuln, 0.7f);
        }
    }
}
static void ljz_skill(int slot) {
    if (slot == 0) {
        // 时间零：李佳铮的招牌时停——减缓敌人与弹幕 3.6 秒，同时斩出三道钟针刀线
        g.timeZeroT = 3.6f;g.story.frozen=0;
        if(g.stageIdx>=ALLEY) {
            auto& c=g.story;
            float dx,dy; aim_dir(dx,dy);
            c.bladeX=g.playerX; c.bladeY=g.playerY;
            c.bladeFromX=clampX(c.bladeX+dx*203);
            c.bladeFromY=clampY(c.bladeY+dy*203);
            c.bladeT=.64f;c.bladeHold=wearing(ACC_SHEATH)?1.05f:0;c.recalling=false; c.bladeReturning=false; c.bladeParries=2;
            for(auto& e:g.enemies) e.bladePass=0;
        }
        g.flashWhite = std::max(g.flashWhite, 0.16f); g.shake = std::max(g.shake, 0.25f);
        for (int i = 0; i < 26; i++) add_particle(g.playerX + frandRange(-90, 90), g.playerY + frandRange(-40, 40), frandRange(8, 70), 0, 0, frandRange(5, 30), 0.8f, frandRange(1.5f, 3.2f), 0xBFE4FF, 1, 0);
        for (auto& e : g.enemies) {
            if (!e.alive) continue;
            bool hit = dist2(e.x, e.y, g.playerX, g.playerY) <= 190.0f;
            if (!hit) { for (int k = 0; k < 3; k++) { float a = 0.6f + k * 1.05f; float d = segment_dist(e.x, e.y, g.playerX, g.playerY, g.playerX + cosf(a) * 150.0f, g.playerY - 8.0f + sinf(a) * 86.0f); if (d < 30.0f + e.radius) { hit = true; break; } } }
            if (hit) {
                float ang = atan2f(e.y - g.playerY, e.x - g.playerX);
                apply_damage(e, 30.0f, roll_crit(H_LJZ), 0xBFE4FF, false, false, H_LJZ, cosf(ang) * 110.0f, sinf(ang) * 50.0f, false);
            }
        }
    } else if (slot == 1) {
        fx_text(g.playerX, g.playerY - 58.0f, u8"千刃 · 村正", 0xFFD4A0, 17.0f, 0.9f);
        for (int i = 0; i < 6; i++) {
            float a = (float)i / 6.0f * 6.28318f + frandRange(-0.2f, 0.2f);
            Projectile p; p.fromPlayer = true; p.kind = PK_BLOOD_BLADE; p.x = g.playerX + cosf(a) * 14.0f; p.y = g.playerY + sinf(a) * 8.0f; p.z = 24;
            p.vx = cosf(a) * 180.0f; p.vy = sinf(a) * 180.0f; p.radius = 8.0f; p.dmg = 19.0f; p.ttl = 2.4f; p.pierce = 0; p.hero = H_LJZ; p.color = 0xFF7A6A; p.homing = 7.0f;
            add_projectile(p);
        }
        add_burst(g.playerX, g.playerY, 12, 0xFF7A6A, 170.0f, 0.45f, 1, 20.0f);
    } else {
        do_something_for_nothing();
    }
}
static void lpy_skill(int slot) {
    if(g.stageIdx>=ALLEY && slot==2) {
        float dx,dy; aim_dir(dx,dy);
        Projectile p; p.kind=PK_BASKETBALL; p.x=g.playerX; p.y=g.playerY; p.z=17;
        p.vx=dx*735; p.vy=dy*735;
        int charge=g.story.pressure;g.story.pressure=0;
        p.radius=17+charge*2; p.dmg=144+charge*18; p.ttl=.77f;
        if(charge>=3){
            p.explodeR=46; p.explodeDmg=24;
            for(int side:{-1,1})fx_beam(p.x-dy*side*18,p.y+dx*side*18-17,
                p.x+dx*312,p.y+dy*312-17,.31f,0x8effff,3);
        } p.pierce=14;
        p.hero=H_LPY; p.color=0xCEFCFF;
        add_projectile(p);
        for(int i=1;i<=5;++i) fx_ring(p.x+dx*32*i,p.y+dy*32*i,.17f+i*.033f,0xE0FCFF,10+i*3);
        fx_beam(p.x,p.y-17,p.x+dx*184,p.y+dy*184-17,.23f,0xABFFFF,7);
        g.shake=std::max(g.shake,.31f);
        return;
    }
    if (slot == 0) {
        float dx, dy; aim_dir(dx, dy);
        Projectile p; p.fromPlayer = true; p.kind = PK_BASKETBALL; p.x = g.playerX + dx * 14.0f; p.y = g.playerY + dy * 8.0f; p.z = 20.0f;
        p.vx = dx * 430.0f; p.vy = dy * 310.0f; p.radius = 10.0f; p.dmg = 21.0f; p.ttl = 2.2f; p.hero = H_LPY; p.color = 0xFFD36B;
        p.bounces = 4; p.bounceMax = 4; add_projectile(p);
        if(g.stageIdx>=ALLEY) {
            g.story.pureT=2.6f; g.story.deflections=5;
            fx_ring(g.playerX,g.playerY,.31f,0xBEFCFF,65);
        } else fx_text(g.playerX, g.playerY - 56.0f, u8"审判 · 折射", 0xFFE1A0, 16.0f, 0.8f);
        Fx r = makeFx(FXK_FIRE_SLASH, g.playerX, g.playerY, 0.26f, 0xFFD36B, 54.0f); r.angle = atan2f(dy, dx); r.arc = 1.8f; r.z = 18; r.hero = H_LPY; add_fx(r);
        fx_beam(g.playerX + dx * 16.0f, g.playerY + dy * 8.0f - 8.0f, g.playerX + dx * 110.0f, g.playerY + dy * 60.0f - 8.0f, 0.18f, 0xFFE7A0, 2.0f);
    } else if (slot == 1) {
        fx_text(g.playerX, g.playerY - 60.0f, u8"低位审判 · 切割线", 0xFFE1A0, 18.0f, 1.0f);
        std::vector<Enemy*> targets;
        for (auto& e : g.enemies) if (e.alive) targets.push_back(&e);
        std::sort(targets.begin(), targets.end(), [](Enemy* a, Enemy* b) { return dist2(g.playerX, g.playerY, a->x, a->y) < dist2(g.playerX, g.playerY, b->x, b->y); });
        int n = std::min(3, (int)targets.size());
        for (int i = 0; i < n; i++) {
            Enemy* t = targets[i]; float tx = t->x, ty = t->y;
            for (int k = 0; k < 3; k++) {
                float a = 0.5f + k * 1.1f + i * 0.4f;
                Fx f = makeFx(FXK_BEAM, tx - cosf(a) * 95.0f, ty - sinf(a) * 58.0f, 0.45f, 0xFFD36B, 4.0f);
                f.x2 = tx + cosf(a) * 95.0f; f.y2 = ty + sinf(a) * 58.0f; f.z = 22; f.delay = k * 0.06f; add_fx(f);
            }
            Fx fw = makeFx(FXK_LINE_WARN, tx - 80.0f, ty, 0.2f, 0xFFE7B0, 3.0f); fw.x2 = tx + 80.0f; fw.y2 = ty; add_fx(fw);
            apply_damage(*t, i == 0 ? 36.0f : 26.0f, roll_crit(H_LPY), 0xFFD36B, i == 0, true, H_LPY, 0, 0, false);
            damage_all_in_radius(tx, ty, 30.0f, 10.0f, 0xFFD36B, false, true, H_LPY);
            add_burst(tx, ty, 12, 0xFFD36B, 170.0f, 0.45f, 1, 20.0f);
        }
    } else {
        fx_text(g.playerX, g.playerY - 62.0f, u8"审判 · 全场棱镜", 0xF0D8FF, 19.0f, 1.2f);
        for (int b = 0; b < 5; b++) { float ba = 0.25f + b * 1.18f; fx_beam(g.playerX, g.playerY - 10.0f, g.playerX + cosf(ba) * 190.0f, g.playerY - 10.0f + sinf(ba) * 108.0f, 0.34f, b % 2 ? 0xB69CFF : 0xFFD36B, 3.2f); }
        for (int b = 0; b < 3; b++) { Fx sl = makeFx(FXK_SLASH, g.playerX, g.playerY - 6.0f, 0.32f, b % 2 ? 0xFFD36B : 0xB69CFF, 86.0f + b * 14.0f); sl.angle = 0.4f + b * 1.05f; sl.arc = 1.9f; sl.z = 18; sl.hero = H_LPY; add_fx(sl); }
        for (int i = 0; i < 5; i++) {
            float a = (float)i / 5.0f * 6.28318f + 0.4f;
            Projectile p; p.fromPlayer = true; p.kind = PK_PLAYER_HOMING; p.x = g.playerX + cosf(a) * 18.0f; p.y = g.playerY + sinf(a) * 10.0f; p.z = 26;
            p.vx = cosf(a) * 190.0f; p.vy = sinf(a) * 120.0f; p.radius = 9.0f; p.dmg = 19.0f; p.ttl = 2.7f; p.pierce = 2; p.hero = H_LPY; p.homing = 6.5f;
            p.color = (i % 2 == 0) ? 0xFFD36B : 0xB69CFF; add_projectile(p);
        }
        add_burst(g.playerX, g.playerY, 18, 0xC6AEFF, 220.0f, 0.5f, 1, 0);
    }
}
static void lhx_skill(int slot) {
    if (slot == 0) {
        if (nearest_enemy(g.playerX, g.playerY, 500.0f)) {
            Enemy* t = nearest_enemy(g.playerX, g.playerY, 500.0f);
            if (fabsf(t->x - g.playerX) > 4.0f) g.playerFacing = t->x >= g.playerX ? 1 : -1;
        }
        g.bronzeT = 0.36f; g.bronzeHitT = 0.0f; cur_hero().invuln = std::max(cur_hero().invuln, 0.5f);
        g.shake = std::max(g.shake, 0.35f);
        fx_text(g.playerX, g.playerY - 60.0f, u8"青铜御座 · 冲撞", 0xFFE0A0, 18.0f, 0.9f);
        fx_ring(g.playerX, g.playerY, 0.4f, 0xD99755, 62.0f);
    } else if (slot == 1) {
        add_shield(48.0f, 6.5f);
        fx_text(g.playerX, g.playerY - 58.0f, u8"青铜壁垒", 0xFFE0A0, 18.0f, 1.0f);
        fx_ring(g.playerX, g.playerY, 0.55f, 0xFFD38A, 134.0f);
        fx_ring(g.playerX, g.playerY, 0.75f, 0xD99755, 110.0f);
        for (auto& e : g.enemies) {
            if (!e.alive) continue;
            if (dist2(g.playerX, g.playerY, e.x, e.y) <= 132.0f + e.radius) {
                float ang = atan2f(e.y - g.playerY, e.x - g.playerX);
                apply_damage(e, 17.0f, false, 0xFFD38A, false, false, H_LHX, cosf(ang) * 160.0f, sinf(ang) * 80.0f, false);
                if (e.alive) e.stunT = std::max(e.stunT, e.boss ? 0.5f : 1.2f);
            }
        }
        add_burst(g.playerX, g.playerY, 22, 0xFFD38A, 250.0f, 0.55f, 1, 30.0f);
        g.shake = std::max(g.shake, 0.5f);
    } else {
        fx_text(g.playerX, g.playerY - 66.0f, u8"四百斤 · 对撞", 0xFFE7B0, 22.0f, 1.3f);
        fx_ring(g.playerX, g.playerY, 0.6f, 0xFFD38A, 148.0f);
        fx_ring(g.playerX, g.playerY, 0.85f, 0xD99755, 122.0f);
        fx_ring(g.playerX, g.playerY, 1.05f, 0xFFF0C8, 92.0f);
        Fx stomp = makeFx(FXK_STOMP_RING, g.playerX, g.playerY, 0.7f, 0xFFD38A, 152.0f); stomp.z = 4; add_fx(stomp);
        for (auto& e : g.enemies) {
            if (!e.alive) continue;
            if (dist2(g.playerX, g.playerY, e.x, e.y) <= 145.0f + e.radius) {
                float ang = atan2f(e.y - g.playerY, e.x - g.playerX);
                apply_damage(e, 52.0f, true, 0xFFD38A, true, false, H_LHX, cosf(ang) * 230.0f, sinf(ang) * 110.0f, false);
                if (e.alive) e.stunT = std::max(e.stunT, e.boss ? 1.0f : 1.8f);
            }
        }
        for (int i = 0; i < 26; i++) {
            float a = frandRange(0, 6.28f); float sp = frandRange(70, 260);
            add_particle(g.playerX + cosf(a) * 18, g.playerY + sinf(a) * 8, 2, cosf(a) * sp, sinf(a) * sp * 0.5f, frandRange(60, 180), frandRange(0.4f, 0.8f), frandRange(2, 4), 0xD99755, 0, 260);
        }
        add_burst(g.playerX, g.playerY, 28, 0xFFE0A0, 300.0f, 0.6f, 1, 40.0f);
        g.shake = std::max(g.shake, 1.0f);
    }
}
static void wmq_skill(int slot) {
    if (slot == 0) {
        float dx, dy; aim_dir(dx, dy);
        Projectile p; p.fromPlayer = true; p.kind = PK_FIRE_CRESCENT; p.x = g.playerX; p.y = g.playerY; p.z = 18;
        p.vx = dx * 480.0f; p.vy = dy * 340.0f; p.radius = 20.0f; p.dmg = 27.0f; p.ttl = 0.85f; p.pierce = 2; p.hero = H_WMQ; p.color = 0xFF8A3C; p.homing = 1.2f;
        if(g.stageIdx>=TOWERS && g.liuSummonT>0 && dist2(g.playerX,g.playerY,g.liuX,g.liuY)<=g.liuGuardR) {
            p.vx*=1.4f; p.vy*=1.4f; p.pierce=10; p.dmg*=1.4f; p.color=0xFFE588;
            fx_beam(p.x,p.y-18,p.x+dx*170,p.y+dy*135-18,.24f,0xFFE588,4);
        }
        add_projectile(p);
        Fx s = makeFx(FXK_FIRE_SLASH, g.playerX, g.playerY, 0.32f, 0xFF8A3C, 76.0f); s.angle = atan2f(dy, dx); s.arc = 1.9f; s.z = 18; s.hero = H_WMQ; add_fx(s);
        fx_text(g.playerX, g.playerY - 58.0f, u8"君焰 · 烈焰斩", 0xFFC88A, 17.0f, 0.85f);
        add_burst(g.playerX, g.playerY, 16, 0xFFA040, 210.0f, 0.45f, 1, 15.0f);
        trigger_fire_synergy();
    } else if (slot == 1) {
        float dx, dy; aim_dir(dx, dy);
        fx_text(g.playerX, g.playerY - 58.0f, u8"狄克推多 · 突进", 0xFFC88A, 17.0f, 0.85f);
        float x0 = g.playerX, y0 = g.playerY;
        float x1 = clampX(x0 + dx * 132.0f), y1 = clampY(y0 + dy * 132.0f * 0.72f);
        for (int i = 0; i < 4; i++) {
            float t = (float)(i + 1) / 5.0f;
            Zone z; z.fromPlayer = true; z.kind = ZK_FIRE; z.x = lerpf(x0, x1, t); z.y = lerpf(y0, y1, t); z.radius = 26.0f; z.ttl = 2.2f;
            z.age = 0; z.interval = 0.3f; z.dmg = 6.5f; z.hero = H_WMQ; z.color = 0xFF8A3C; add_zone(z);
        }
        dash_linear(dx, dy, 132.0f, 29.0f, 0xFF8A3C, 80.0f, true, true);
        trigger_fire_synergy();
    } else {
        fx_text(g.playerX, g.playerY - 66.0f, u8"君焰 · 爆燃", 0xFFD08A, 22.0f, 1.3f);
        { float dxa, dya; aim_dir(dxa, dya); float aa = atan2f(dya, dxa); for (int i = -1; i <= 1; i++) { Fx sl = makeFx(FXK_FIRE_SLASH, g.playerX, g.playerY - 6.0f, 0.42f, i == 0 ? 0xFFE0A0 : 0xFF8A3C, 112.0f + i * 14.0f); sl.angle = aa + i * 0.55f; sl.arc = 2.1f; sl.z = 22; sl.hero = H_WMQ; sl.delay = i == 0 ? 0.0f : 0.04f; add_fx(sl); } fx_pillar(g.playerX + dxa * 46.0f, g.playerY + dya * 26.0f, 0.7f, 0xFF8A3C, 38.0f); fx_pillar(g.playerX - dxa * 36.0f, g.playerY - dya * 20.0f, 0.55f, 0xFFC65A, 26.0f); }
        Fx b = makeFx(FXK_BURST, g.playerX, g.playerY, 0.5f, 0xFF9A3C, 130.0f); b.z = 20; add_fx(b);
        for (auto& e : g.enemies) {
            if (!e.alive) continue;
            if (dist2(g.playerX, g.playerY, e.x, e.y) <= 152.0f + e.radius) {
                float ang = atan2f(e.y - g.playerY, e.x - g.playerX);
                apply_damage(e, 48.0f, roll_crit(H_WMQ), 0xFF8A3C, true, false, H_WMQ, cosf(ang) * 150.0f, sinf(ang) * 70.0f, false);
                if (e.alive) ignite_enemy(e, 4.0f, 7.0f);
            }
        }
        Zone z; z.fromPlayer = true; z.kind = ZK_FIRE; z.x = g.playerX; z.y = g.playerY; z.radius = 108.0f; z.ttl = 2.6f; z.interval = 0.35f; z.dmg = 7.5f; z.hero = H_WMQ; z.color = 0xFF8A3C; add_zone(z);
        add_burst(g.playerX, g.playerY, 34, 0xFFA040, 300.0f, 0.65f, 1, 30.0f);
        g.shake = std::max(g.shake, 0.9f); g.flashWhite = std::max(g.flashWhite, 0.2f);
        trigger_fire_synergy();
    }
}
static void hzx_skill(int slot) {
    if (slot == 0) {
        Enemy* t = nearest_enemy(g.playerX, g.playerY, 500.0f);
        float tx, ty;
        if (t) { tx = t->x; ty = t->y; }
        else { tx = g.playerX + g.playerFacing * 110.0f; ty = g.playerY; }
        tx = clampX(tx); ty = clampY(ty + 6.0f);
        Zone z; z.fromPlayer = true; z.kind = ZK_WIND_EYE; z.x = tx; z.y = ty; z.radius = 96.0f; z.ttl = 5.0f; z.age = 0; z.interval = 0.35f;
        z.tickT = 0.1f; z.dmg = 9.5f; z.pull = 135.0f; z.hero = H_HZX; z.color = 0x7DE3D8; z.state = 0; add_zone(z);
        fx_text(tx, ty - 54.0f, u8"风王之瞳 · 风眼", 0xC8FFF4, 18.0f, 1.1f);
        for (int i = 0; i < 4; i++) { Fx sl = makeFx(FXK_WIND_SLASH, tx, ty - 4.0f, 0.38f, i % 2 ? 0xFFFFFF : 0x7DE3D8, 70.0f + i * 10.0f); sl.angle = i * 1.45f + 0.2f; sl.arc = 1.75f; sl.z = 20; sl.hero = H_HZX; sl.delay = i * 0.03f; add_fx(sl); }
        g.shake = std::max(g.shake, 0.22f);
    } else if (slot == 1) {
        g.barrierT = 3.2f;
        fx_text(g.playerX, g.playerY - 58.0f, u8"风王之瞳 · 气旋屏障", 0xC8FFF4, 18.0f, 1.1f);
        fx_ring(g.playerX, g.playerY, 0.65f, 0x7DE3D8, 114.0f);
        for (auto& e : g.enemies) {
            if (!e.alive) continue;
            if (dist2(g.playerX, g.playerY, e.x, e.y) <= 112.0f + e.radius) {
                float ang = atan2f(e.y - g.playerY, e.x - g.playerX);
                apply_damage(e, 17.0f, roll_crit(H_HZX), 0x7DE3D8, false, false, H_HZX, cosf(ang) * 190.0f, sinf(ang) * 90.0f, false);
            }
        }
        for (auto& p : g.projs) if (!p.fromPlayer && dist2(p.x, p.y, g.playerX, g.playerY) < 115.0f) { p.dead = true; add_burst(p.x, p.y, 4, 0x7DE3D8, 90.0f, 0.3f, 1, 0); }
        add_burst(g.playerX, g.playerY, 20, 0x9FF0E4, 250.0f, 0.55f, 1, 0);
    } else {
        Enemy* t = nearest_enemy(g.playerX, g.playerY, 500.0f);
        float tx = t ? t->x : ARENA_X + 60.0f, ty = t ? t->y : 288.0f;
        tx = clampX(tx); ty = clampY(ty);
        Zone z; z.fromPlayer = true; z.kind = ZK_WIND_EYE; z.x = tx; z.y = ty; z.radius = 142.0f; z.ttl = 6.5f; z.age = 0; z.interval = 0.22f;
        z.tickT = 0.08f; z.dmg = 14.0f; z.pull = 235.0f; z.hero = H_HZX; z.color = 0x8FF2E6; z.state = 2; add_zone(z);
        fx_text(tx, ty - 60.0f, u8"风王之瞳 · 风暴", 0xD2FFF8, 21.0f, 1.4f);
        for (int i = 0; i < 5; i++) { Fx sl = makeFx(FXK_WIND_SLASH, tx, ty - 6.0f, 0.45f, i % 2 ? 0xD2FFF8 : 0x7DE3D8, 96.0f + i * 12.0f); sl.angle = -1.4f + i * 0.7f; sl.arc = 2.0f; sl.z = 22; sl.hero = H_HZX; sl.delay = i * 0.03f; add_fx(sl); fx_beam(tx + (i - 2) * 24.0f, ty - 4.0f, tx + (i - 2) * 36.0f, ty - 120.0f, 0.4f, 0x8FF2E6, 2.2f); }
        add_burst(tx, ty, 30, 0xA8F4EA, 280.0f, 0.7f, 1, -20.0f);
        g.shake = std::max(g.shake, 0.55f);
        trigger_fire_synergy();
    }
}
static void fzx_skill(int slot) {
    if (slot == 0) {
        g.overclockT = 5.0f; fx_text(g.playerX, g.playerY - 58.0f, u8"天演 · 超频", 0xB8F4FF, 18.0f, 1.1f);
        for (int i = -1; i <= 1; i += 2) { fx_beam(g.playerX + i * 36.0f, g.playerY - 4.0f, g.playerX + i * 36.0f, g.playerY - 70.0f, 0.34f, 0x5AD8FF, 2.2f); fx_beam(g.playerX + i * 16.0f, g.playerY - 4.0f, g.playerX + i * 52.0f, g.playerY - 50.0f, 0.3f, 0x6FE8FF, 1.8f, 0.03f); }
        fx_beam(g.playerX - 48.0f, g.playerY - 36.0f, g.playerX + 48.0f, g.playerY - 36.0f, 0.26f, 0xB8F4FF, 1.8f);
        for (int i = 0; i < 14; i++) add_particle(g.playerX + frandRange(-30, 30), g.playerY + frandRange(-14, 14), frandRange(8, 46), frandRange(-40, 40), 0, frandRange(30, 100), 0.6f, 2.2f, 0x6FE8FF, 1, 0);
    } else if (slot == 1) {
        fx_text(g.playerX, g.playerY - 62.0f, u8"天演 · 电子干扰", 0xB8F4FF, 19.0f, 1.2f);
        for (int i = 0; i < 7; i++) { float gx = g.playerX + (i - 3) * 44.0f; fx_beam(gx, g.playerY - 76.0f, gx, g.playerY + 30.0f, 0.42f, i % 2 ? 0x5AD8FF : 0xB8F4FF, 2.4f, i * 0.02f); }
        for (int i = 0; i < 4; i++) { float gy = g.playerY - 58.0f + i * 24.0f; fx_beam(g.playerX - 160.0f, gy, g.playerX + 160.0f, gy, 0.4f, 0x6FE8FF, 1.8f, i * 0.025f); }
        Fx g1 = makeFx(FXK_LIGHTNING, g.playerX - 150.0f, g.playerY - 20.0f, 0.42f, 0x6FE8FF, 0.0f); g1.x2 = g.playerX + 150.0f; g1.y2 = g.playerY - 20.0f; g1.z = 22; add_fx(g1);
        int cleared = 0;
        for (auto& p : g.projs) if (!p.fromPlayer) { p.dead = true; cleared++; add_burst(p.x, p.y, 3, 0x6FE8FF, 70.0f, 0.3f, 1, 0); }
        for (auto& e : g.enemies) {
            if (!e.alive) continue;
            e.stunT = std::max(e.stunT, e.boss ? 1.5f : 2.3f);
            apply_damage(e, 18.0f, false, 0x5AD8FF, false, false, H_FZX, 0, 0, false);
        }
        g.flashWhite = std::max(g.flashWhite, 0.22f); g.shake = std::max(g.shake, 0.3f);
        (void)cleared;
    } else {
        fx_text(g.playerX, g.playerY - 62.0f, u8"天演 · 全息矩阵", 0xC8F8FF, 20.0f, 1.3f);
        for (int i = 0; i < 4; i++) {
            Zone z; z.fromPlayer = true; z.kind = ZK_HOLO_DRONE; z.x = g.playerX + cosf(i * 1.5708f) * 50.0f; z.y = g.playerY + sinf(i * 1.5708f) * 26.0f;
            z.radius = 10.0f; z.ttl = 9.5f; z.age = 0; z.interval = 0.30f; z.tickT = 0.08f + i * 0.05f; z.dmg = 5.2f; z.hero = H_FZX; z.color = 0x6FE8FF;
            z.angle = i * 1.5708f; z.vx = cosf(i * 1.5708f) * 48.0f; z.vy = sinf(i * 1.5708f) * 24.0f; add_zone(z);
            fx_beam(g.playerX, g.playerY - 16.0f, z.x, z.y - 16.0f, 0.34f, 0x6FE8FF, 1.8f, i * 0.025f);
        }
        for (int i = 0; i < 3; i++) { Fx sl = makeFx(FXK_SLASH, g.playerX, g.playerY - 6.0f, 0.34f, i % 2 ? 0xC8F8FF : 0x5AD8FF, 78.0f + i * 10.0f); sl.angle = 0.5f + i * 1.05f; sl.arc = 1.8f; sl.z = 18; sl.hero = H_FZX; add_fx(sl); }
    }
}
static void lyz_skill(int slot) {
    HeroState& h = g.heroes[H_LYZ];
    if (slot == 0) {
        fx_text(g.playerX, g.playerY - 58.0f, u8"元素汲取", 0xFFD0A0, 17.0f, 1.0f);
        for (int i = 0; i < 5; i++) { float ea = i * 1.2566f + 0.3f; fx_beam(g.playerX + cosf(ea) * 92.0f, g.playerY - 12.0f + sinf(ea) * 52.0f, g.playerX + cosf(ea) * 12.0f, g.playerY - 12.0f + sinf(ea) * 7.0f, 0.4f, i % 2 ? 0xFF9A5A : 0xFFD0A0, 2.2f, i * 0.025f); }
        for (int i = 0; i < 3; i++) { Fx sl = makeFx(FXK_FIRE_SLASH, g.playerX, g.playerY - 6.0f, 0.34f, i % 2 ? 0xFFE0A0 : 0xFF9A5A, 72.0f + i * 12.0f); sl.angle = i * 1.05f + 0.2f; sl.arc = 1.7f; sl.z = 18; sl.hero = H_LYZ; add_fx(sl); }
        for (auto& e : g.enemies) {
            if (!e.alive) continue;
            if (dist2(g.playerX, g.playerY, e.x, e.y) <= 120.0f + e.radius) {
                float ang = atan2f(g.playerY - e.y, g.playerX - e.x);
                apply_damage(e, 22.0f, roll_crit(H_LYZ), 0xFF9A5A, false, false, H_LYZ, cosf(ang) * 110.0f, sinf(ang) * 50.0f, false);
                add_particle(e.x, e.y, frandRange(10, 30), (g.playerX - e.x) * 2.2f, (g.playerY - e.y) * 1.5f, 20.0f, 0.5f, 2.6f, 0xFFC070, 1, 0);
            }
        }
        heal_active(HEROES[H_LYZ].maxHp * 0.16f);
    } else if (slot == 1) {
        fx_text(g.playerX, g.playerY - 60.0f, u8"赤纹 · 过载", 0xFFB48A, 19.0f, 1.2f);
        fx_ring(g.playerX, g.playerY, 0.55f, 0xFF7A4A, 92.0f);
        Fx b = makeFx(FXK_BURST, g.playerX, g.playerY, 0.45f, 0xFF8A4A, 96.0f); b.z = 18; add_fx(b);
        for (auto& e : g.enemies) {
            if (!e.alive) continue;
            if (dist2(g.playerX, g.playerY, e.x, e.y) <= 88.0f + e.radius) {
                float ang = atan2f(e.y - g.playerY, e.x - g.playerX);
                apply_damage(e, 34.0f, roll_crit(H_LYZ), 0xFF8A4A, false, false, H_LYZ, cosf(ang) * 130.0f, sinf(ang) * 60.0f, false);
                if (e.alive) ignite_enemy(e, 3.5f, 6.5f);
            }
        }
        Zone z; z.fromPlayer = true; z.kind = ZK_FIRE; z.x = g.playerX; z.y = g.playerY; z.radius = 56.0f; z.ttl = 2.4f; z.interval = 0.35f; z.dmg = 6.0f; z.hero = H_LYZ; z.color = 0xFF8A4A; add_zone(z);
        add_burst(g.playerX, g.playerY, 20, 0xFF9050, 230.0f, 0.55f, 1, 25.0f);
        g.shake = std::max(g.shake, 0.45f);
    } else {
        bool lastStand = !g.ignoreSkillCost && g.sharedHp <= g.sharedMaxHp * 0.5f;
        if (!g.ignoreSkillCost) {
            g.sharedHp = std::max(1.0f,g.sharedHp - g.sharedMaxHp * 0.16f);
            sync_shared_hp();
        }
        if (lastStand) {
            for (int side : {-1,1}) fx_beam(g.playerX,g.playerY-12,g.playerX+side*92,g.playerY-108,0.45f,0xFFF2A1,6);
        }
        h.invuln = std::max(h.invuln, 1.2f);
        fx_text(g.playerX, g.playerY - 72.0f, u8"言灵 · 莱茵", 0xFFF0D0, 25.0f, 1.6f);
        fx_pillar(g.playerX, g.playerY, 1.2f, 0xFFB070, 74.0f);
        fx_pillar(g.playerX - 58.0f, g.playerY + 4.0f, 0.7f, 0xFFD8A0, 34.0f);
        fx_pillar(g.playerX + 58.0f, g.playerY + 4.0f, 0.7f, 0xFFD8A0, 34.0f);
        for (int i = 0; i < 6; i++) { Fx sl = makeFx(FXK_FIRE_SLASH, g.playerX, g.playerY - 8.0f, 0.5f, i % 2 ? 0xFFF0D0 : 0xFF9A5A, 120.0f + i * 10.0f); sl.angle = i * 1.05f + 0.2f; sl.arc = 2.1f; sl.z = 22; sl.hero = H_LYZ; sl.delay = i * 0.025f; add_fx(sl); }
        fx_beam(g.playerX, g.playerY - 10.0f, g.playerX, g.playerY - 180.0f, 0.65f, 0xFFE7C0, 7.0f);
        fx_beam(g.playerX - 100.0f, g.playerY - 52.0f, g.playerX + 100.0f, g.playerY - 52.0f, 0.45f, 0xFFFFFF, 2.4f, 0.06f);
        for (int i = 0; i < 3; i++) {
            Zone z; z.fromPlayer = true; z.kind = ZK_FIRE; z.x = clampX(g.playerX + frandRange(-90, 90)); z.y = clampY(g.playerY + frandRange(-25, 25));
            z.radius = 36.0f; z.ttl = 3.0f; z.interval = 0.4f; z.dmg = 7.0f; z.hero = H_LYZ; z.color = 0xFF9A5A; add_zone(z);
        }
        for (auto& e : g.enemies) {
            if (!e.alive) continue;
            if (dist2(g.playerX, g.playerY, e.x, e.y) <= 160.0f + e.radius) {
                float ang = atan2f(e.y - g.playerY, e.x - g.playerX);
                apply_damage(e, lastStand ? 108.0f : 85.0f, false, 0xFFB070, true, true, H_LYZ, cosf(ang) * 170.0f, sinf(ang) * 80.0f, false);
                if (e.alive) ignite_enemy(e, 4.0f, 8.0f);
            }
        }
        if (!g.ignoreSkillCost) add_text(g.playerX, g.playerY - 40.0f, u8"-16%", 0xFF7A6A, 16.0f, true);
        add_burst(g.playerX, g.playerY, 46, 0xFFB070, 360.0f, 0.8f, 1, 35.0f);
        g.flashWhite = std::max(g.flashWhite, 0.85f); g.shake = std::max(g.shake, 1.1f);
    }
}
int cast_skill_hero(int heroId, int slot) {
    if (slot < 0 || slot > 2) return 0;
    if (heroId != g.active) return 0;
    if (g.heroes[heroId].hp <= 0.0f) return 0;
    g.story.dashX=g.playerX;g.story.dashY=g.playerY;
    for(auto& e:g.enemies)if(e.alive&&e.boss&&!e.duel.broken&&e.spawnT<=.35f){
        if(e.phaseId==BOSS_WYVERN&&heroId==H_LYZ&&slot==0&&boss_cue(e).input=='U'&&
           dist2(g.playerX,g.playerY,e.x,e.y)<120+e.radius){
            for(auto& p:g.projs)if(!p.fromPlayer&&dist2(e.x,e.y,p.x,p.y)<144)p.dead=true;
            break_guard(e);
        }
        if(e.phaseId==BOSS_REN_4&&heroId==H_LJZ&&slot==2&&e.duel.step){
            break_guard(e);g.lyzWatch=std::max(0.f,g.lyzWatch-1);
        }
    }
    bool prevCast = g.castingSkill; g.castingSkill = true;
    StrikeScope cast(slot==2?3:slot==1?4:1);
    int ok = 0;
    switch (heroId) {
        case H_QYD: qyd_skill(slot); ok = 1; break;
        case H_CSJ: csj_skill(slot); ok = 1; break;
        case H_LJZ: ljz_skill(slot); ok = 1; break;
        case H_LPY: lpy_skill(slot); ok = 1; break;
        case H_LHX: lhx_skill(slot); ok = 1; break;
        case H_WMQ: wmq_skill(slot); ok = 1; break;
        case H_HZX: hzx_skill(slot); ok = 1; break;
        case H_FZX: fzx_skill(slot); ok = 1; break;
        case H_LYZ:
            if (slot == 2 && !g.ignoreSkillCost && g.sharedHp <= g.sharedMaxHp * 0.25f) { ok = 0; break; }
            lyz_skill(slot); ok = 1; break;
        default: ok = 0; break;
    }
    g.castingSkill = prevCast;
    return ok;
}
void cast_skill(int slot) {
    if (g.state != GS_PLAY || slot < 0 || slot > 2 || g.comboSelecting || g.comboAnimating) return;
    // 技能2（槽位 1）统一替换为「连携攻击」：施展起手 → 停帧 → 选择下方同伴接力，可一路串联全队
    if (slot == 1) { start_combo_chain(); return; }
    HeroState& h = cur_hero();
    if(slot==0 && g.active==H_LJZ && g.story.bladeT>0 && !g.story.bladeReturning && g.stageIdx>=ALLEY){
        auto& c=g.story;
        c.recallX=c.bladeX;c.recallY=c.bladeY;c.recalling=true;
        c.bladeHold=0;c.bladeReturning=true;c.bladeT=.32f;
        audio_sfx(SFX_ATTACK);g.pressFx[1]=1;return;
    }
    if(h.hp>0 && slot==0 && g.active==H_CSJ && g.story.recastT>0 && !g.story.recasting) {
        // 二次突进不刷新本体冷却，不再次返还闪避，也不能套娃。
        g.story.recasting=true;g.story.recastT=0;
        float dx,dy;aim_dir(dx,dy);
        g.castingSkill=true;dash_linear(dx,dy,105,19,0x76FFCA,32,false,true);g.castingSkill=false;
        g.story.recasting=false;audio_sfx(SFX_SKILL);g.pressFx[1]=1;
        return;
    }
    if (h.hp <= 0.0f || h.cd[slot] > 0.0f) return;
    if (cast_skill_hero(g.active, slot)) {
        if(slot==0)g.tutSkill=true;
        if(slot==2)g.tutUltimate=true;
        audio_sfx(SFX_SKILL);
        h.cd[slot] = HEROES[g.active].skills[slot].cd;
        if(slot==0)h.cd[slot]*=1-.02f*talent_lv(TAL_SKILL_DMG);
        h.cdMax[slot] = h.cd[slot];
        h.comboStep = 0;
        g.pressFx[1 + slot] = 1.0f;
        g.castFxT = 0.42f + slot * 0.05f; g.castFxHero = g.active; g.castFxSlot = slot;
        if(slot==2){g.story.ultimateHero=g.castFxHero;g.story.ultimateT=1.65f;}
    }
}
void trigger_fire_synergy() {
    bool any = false;
    for (auto& z : g.zones) {
        if (z.dead || !z.fromPlayer || z.kind != ZK_WIND_EYE) continue;
        bool charged = z.age >= 1.25f;
        z.kind = ZK_FIRESTORM; z.state = 1;
        if (charged) {
            z.pull *= 1.22f;
            fx_ring(z.x,z.y,0.35f,0xFFF0AB,z.radius*1.25f);
            for(auto& e:g.enemies) if(e.alive && !e.boss && dist2(e.x,e.y,z.x,z.y)<z.radius)
                e.slowT = std::max(e.slowT,1.2f);
        }
        z.radius = z.radius * 1.28f + 8.0f;
        z.ttl = std::min(3.8f, std::max(z.ttl + 0.8f, 2.4f));
        z.dmg = z.dmg * 1.35f + 3.0f;
        z.interval = std::max(0.24f, z.interval * 0.75f);
        z.pull = std::max(z.pull, 245.0f);
        z.color = 0xFF9A3C;
        Fx b = makeFx(FXK_BURST, z.x, z.y, 0.55f, 0xFF8A3C, z.radius); b.z = 16; add_fx(b);
        fx_pillar(z.x, z.y, 0.8f, 0xFF9A3C, z.radius * 0.55f);
        add_burst(z.x, z.y, 20, 0xFFA040, 260.0f, 0.55f, 1, -30.0f);
        damage_all_in_radius(z.x, z.y, z.radius * 0.85f, 24.0f, 0xFF9A3C, true, false, H_WMQ);
        if (wearing(ACC_EMBER)) {
            fx_ring(z.x, z.y, 0.38f, 0xFFD173, z.radius);
            for (auto& e : g.enemies) {
                if (!e.alive || e.boss || e.spawnT > 0.35f) continue;
                if (dist2(e.x, e.y, z.x, z.y) <= z.radius) e.stunT = std::max(e.stunT, 0.7f);
            }
        }
        any = true;
    }
    if (any) {
        g.shake = std::max(g.shake, 0.9f); g.flashWhite = std::max(g.flashWhite, 0.32f);
    }
}
void do_something_for_nothing() {
    if (g.state != GS_PLAY) return;
    fx_text(g.playerX, g.playerY - 70.0f, u8"Something for Nothing", 0xFFFFFF, 26.0f, 2.2f);
    fx_beam(g.playerX - 230.0f, g.playerY - 12.0f, g.playerX + 230.0f, g.playerY - 12.0f, 0.55f, 0xFFFFFF, 12.0f);
    fx_beam(g.playerX, g.playerY - 150.0f, g.playerX, g.playerY + 70.0f, 0.55f, 0xF4F8FF, 9.0f, 0.03f);
    for (int i = 0; i < 4; i++) { Fx sl = makeFx(FXK_SLASH, g.playerX, g.playerY - 8.0f, 0.62f, i % 2 ? 0xFFFFFF : 0xB8C8E0, 180.0f + i * 20.0f); sl.angle = i * 0.785f + 0.2f; sl.arc = 2.2f; sl.z = 24; sl.hero = H_LJZ; sl.delay = i * 0.035f; add_fx(sl); }
    Fx b = makeFx(FXK_BURST, g.playerX, g.playerY, 0.75f, 0xFFFFFF, 180.0f); b.z = 20; add_fx(b);
    for (auto& p : g.projs) if (!p.fromPlayer) { p.dead = true; add_burst(p.x, p.y, 4, 0xFFFFFF, 90.0f, 0.45f, 1, 0); }
    for (auto& z : g.zones) if (!z.fromPlayer && (z.kind == ZK_FIRE_RAIN || z.kind == ZK_BURNING_GROUND || z.kind == ZK_GRAVITY)) z.dead = true;
    for (auto& e : g.enemies) {
        if (!e.alive) continue;
        apply_damage(e, 95.0f, false, 0xFFF6E0, true, true, H_LJZ, 0, 0, false);
    }
    add_burst(g.playerX, g.playerY, 50, 0xFFFFFF, 380.0f, 1.1f, 1, -10.0f);
    g.flashWhite = std::max(g.flashWhite, 0.95f); g.shake = std::max(g.shake, 1.45f);
}

// ============================ 弹幕 ============================
static bool proj_hit_before(const Projectile& p, int id) {
    for (int i = 0; i < p.hitCount && i < 24; i++) if (p.hitIds[i] == id) return true;
    return false;
}
// 天演只外推即将擦过队员的直射弹，不替追踪弹绘制误导性的直线。
float predicted_impact(const Projectile& p) {
    if ((g.overclockT <= 0 && g.sonarT <= 0) || p.fromPlayer || p.dead || p.delay > 0 || p.homing > 0) return 0;
    float dx = g.playerX - p.x, dy = g.playerY - p.y;
    float vv = p.vx*p.vx + p.vy*p.vy;
    if (vv < 1) return 0;
    float t = (dx*p.vx + dy*p.vy) / vv;
    if (t <= 0 || t > std::min(p.ttl, (g.overclockT>0 && g.stageIdx>=MANOR ? .88f : .55f) * enemy_speed_scale())) return 0;
    if (dist2(dx,dy,t*p.vx,t*p.vy) > p.radius + 14) return 0;
    int steps = 1 + (int)(t * sqrtf(vv) / 6);
    for (int i = 1; i <= steps; ++i) {
        float u = t*i/steps;
        if (collides_props(p.x+u*p.vx,p.y+u*p.vy,1)) return 0;
    }
    return t;
}
// 仅处理普通直射弹。穿刺长枪、红光、追踪弹和蓄力狙击均不能被风刃切掉。
static void sever_bullets(float ax,float ay,float bx,float by,int& left,int tint) {
    if(left<=0) return;
    for(auto& q:g.projs) {
        if(q.dead || q.fromPlayer || q.delay>0 || q.homing>0 || q.kind!=PK_ENEMY_BULLET) continue;
        if(segment_dist(q.x,q.y,ax,ay,bx,by)>q.radius+11) continue;
        q.dead=true;
        fx_beam(q.x-9,q.y-5,q.x+10,q.y-29,.17f,tint,2.4f);
        add_burst(q.x,q.y,6,tint,130,.22f,1,0);
        if(--left==0)break;
    }
}
#ifdef GOUZU_P2P
#include "../p2p/partner.h"
#endif
void update_projectiles(float dt) {
    float scale = enemy_speed_scale();
    // 命中裂变敌人时会追加子弹，避免正在处理的引用失效。
    g.projs.reserve(MAX_PROJECTILES);
    for (size_t i = 0, count = g.projs.size(); i < count; ++i) {
        auto& p = g.projs[i];
        if (p.dead) continue;
        if (p.delay > 0.0f) { p.delay -= dt * (p.fromPlayer ? 1.0f : scale); continue; }
        // 时间零最多定住六发直射弹，解冻后沿原方向继续。狙击、追踪与红光不参与。
        if(!p.fromPlayer && g.timeZeroT>0 && p.kind==PK_ENEMY_BULLET && p.homing<=0){
            if(!p.suspended&&g.story.frozen<6&&dist2(g.playerX,g.playerY,p.x,p.y)<118){
                p.suspended=true;++g.story.frozen;
            }
            if(p.suspended)continue;
        }else p.suspended=false;
        float pdt = p.fromPlayer ? dt : dt * scale;
        p.age += pdt; p.ttl -= pdt;
        if (p.ttl <= 0.0f) { p.dead = true; continue; }
        p.spin += pdt * ((p.kind == PK_BASKETBALL) ? 13.0f : 9.0f);
        float sp = sqrtf(p.vx * p.vx + p.vy * p.vy);
        // 追踪
        if (p.homing > 0.0f && sp > 1.0f) {
            float tx = 0, ty = 0; bool has = false;
            if (p.fromPlayer) {
                Enemy* t = nullptr; float bd = 360.0f;
                for (auto& e : g.enemies) {
                    if (!e.alive || proj_hit_before(p, e.id)) continue;
                    float d = dist2(p.x, p.y, e.x, e.y); if (d < bd) { bd = d; t = &e; }
                }
                if (t) { tx = t->x; ty = t->y; has = true; }
            } else { tx = g.playerX; ty = g.playerY; has = true; }
            if (has) {
                float dx = tx - p.x, dy = ty - p.y; float dl = sqrtf(dx * dx + dy * dy);
                if (dl > 0.1f) {
                    float k = clampf(p.homing * pdt * (p.kind == PK_BLOOD_BLADE ? 1.6f : (p.fromPlayer ? 0.95f : 1.25f)), 0.0f, 0.5f);
                    float nvx = lerpf(p.vx, dx / dl * sp, k), nvy = lerpf(p.vy, dy / dl * sp, k);
                    float nl = sqrtf(nvx * nvx + nvy * nvy); if (nl > 0.01f) { p.vx = nvx / nl * sp; p.vy = nvy / nl * sp; }
                }
            }
        }
        if(p.parries>0){
            sever_bullets(p.x,p.y,p.x+p.vx*pdt,p.y+p.vy*pdt,p.parries,0x90EAFF);
            if(!p.parries && p.hero==H_QYD)g.story.wind=2;
        }
        p.x += p.vx * pdt; p.y += p.vy * pdt;
        p.angle = atan2f(p.vy, p.vx);
        // 场景障碍/掩体阻挡弹道（双方通用）
        if (collides_props(p.x, p.y, 1.0f)) {
            add_burst(p.x, p.y, 3, p.color, 90.0f, 0.20f, 2, 10.0f);
            p.dead = true; continue;
        }
        // 场地边界
        float xmin = g.arenaL - 18, xmax = g.arenaR + 18, ymin = FLOOR_MIN_Y - 36.0f, ymax = FLOOR_MAX_Y + 26.0f;
        if (p.fromPlayer) {
            if (p.bounceMax > 0) {
                if (p.x < xmin) { p.x = xmin; p.vx = fabsf(p.vx); }
                if (p.x > xmax) { p.x = xmax; p.vx = -fabsf(p.vx); }
                if (p.y < ymin) { p.y = ymin; p.vy = fabsf(p.vy); }
                if (p.y > ymax) { p.y = ymax; p.vy = -fabsf(p.vy); }
            } else if (p.x < xmin || p.x > xmax || p.y < ymin || p.y > ymax) { p.dead = true; continue; }
        } else {
            if (p.x < g.arenaL - 44 || p.x > g.arenaR + 44 || p.y < FLOOR_MIN_Y - 46 || p.y > FLOOR_MAX_Y + 36) { p.dead = true; continue; }
        }
        if(p.fromPlayer&&(p.kind==PK_EMBER||p.kind==PK_FIRE_CRESCENT)){
            for(const auto& z:g.zones)if(z.fromPlayer&&!z.dead&&z.kind==ZK_WIND_EYE&&
                    dist2(p.x,p.y,z.x,z.y)<z.radius){
                trigger_fire_synergy();break;
            }
        }
        if(!p.fromPlayer && g.story.pureT>0 && g.story.deflections>0 &&
           (p.kind==PK_ENEMY_BULLET || p.kind==PK_ENEMY_SNIPER) &&
           dist2(p.x,p.y,g.playerX,g.playerY)<=60 &&
           (p.x-g.playerX)*p.vx+(p.y-g.playerY)*p.vy<0) {
            g.story.pressure=std::min(5,g.story.pressure+1);
            if(--g.story.deflections==0 && wearing(ACC_PURE)){
                auto& cd=g.heroes[H_LPY].cd[0];
                cd=std::max(0.f,cd-1.2f);
                fx_ring(g.playerX,g.playerY,.25f,0x86ffce,60);
            }
            if(wearing(ACC_FEATHER)){
                ++g.story.caught;p.dead=true;continue;
            }
            const Enemy* target=nearest_enemy(p.x,p.y,350);
            float dx=target ? target->x-p.x : -p.vx,dy=target ? target->y-p.y : -p.vy;
            float speed=405/std::max(1.f,std::hypot(dx,dy));
            p.fromPlayer=true; p.hero=H_LPY; p.vx=dx*speed; p.vy=dy*speed;
            p.dmg=5*talent_skill_mul(); p.color=0x98FFFF; p.ttl=.93f; p.homing=0;
            p.kind=PK_PLAYER_GENERIC; p.pierce=p.bounces=p.hitCount=0;
            fx_ring(p.x,p.y,.17f,0xB2F8FF,15);
            continue;
        }
        // 刘浩翔青铜守护：范围内的敌方弹幕被吸收并消耗其耐久
        if (!p.fromPlayer && g.liuSummonT > 0.0f && g.liuHp > 0.0f) {
            float rr = g.liuGuardR;
            if (dist2(p.x, p.y, g.liuX, g.liuY) <= rr) {
                p.dead = true;
                g.liuHp -= p.dmg * 0.55f; g.riposteT = 1.25f;
                add_burst(p.x, p.y, 3, 0xFFE0A0, 105.0f, 0.24f, 1, 20.0f);
                if (g.liuHp <= 0.0f) {
                    g.liuHp = 0.0f; g.liuSummonT = 0.0f; g.liuSummonCd = std::max(g.liuSummonCd, 6.0f);
                    Fx lr = makeFx(FXK_RING, g.liuX, g.liuY, 0.6f, 0xFFD38A, 110.0f); lr.z = 8.0f; add_fx(lr);
                    add_burst(g.liuX, g.liuY - 14.0f, 24, 0xFFE0A0, 230.0f, 0.6f, 1, 80.0f);
                    add_text(g.liuX, g.liuY - 64.0f, u8"青铜壁垒破碎", 0xFFD38A, 18.0f, true);
                    g.shake = std::max(g.shake, 0.45f);
                }
                continue;
            }
        }
        // 尾迹粒子
        p.trailT -= pdt;
        if (p.trailT <= 0.0f) {
            p.trailT = 0.045f;
            int c = p.color;
            add_particle(p.x, p.y, p.z > 0 ? p.z : 18.0f, frandRange(-8, 8), frandRange(-4, 4), frandRange(-4, 8), 0.3f, p.radius > 10 ? 2.6f : 1.8f, c, 1, 0);
        }
        if (p.fromPlayer) {
            bool bounced = false;
            for (auto& e : g.enemies) {
                if (!e.alive || e.spawnT > 0.35f || proj_hit_before(p, e.id)) continue;
                if (dist2(p.x, p.y, e.x, e.y) > p.radius + e.radius + 2.0f) continue;
                float len = std::max(1.0f, sqrtf(p.vx * p.vx + p.vy * p.vy));
                float kx = p.vx / len * (p.kind == PK_BLOOD_BLADE ? 35.0f : 85.0f), ky = p.vy / len * (p.kind == PK_BLOOD_BLADE ? 18.0f : 45.0f);
#ifdef GOUZU_RAID
                raid::SourceScope source(p.hero);
#endif
                StrikeScope hit(p.strikeClass);
                bool expert=talent_lv(TAL_SKILL_DMG)>=2;
                if(expert&&p.hero==H_HZX&&p.kind==PK_WIND_BLADE&&!e.boss)e.slowT=std::max(e.slowT,.66f);
                bool crit = roll_crit(p.hero);
                apply_damage(e, p.dmg, crit, p.color, p.explodeR > 0.0f || p.kind == PK_BASKETBALL, false, p.hero, kx, ky, false);
                if(p.hero==H_FZX && e.alive && e.scanT<=0){
                    e.packetT=1.6f;
                    if(++e.packets>=(expert?2:3)){
                        e.packets=0;e.scanT=2.8f;
                        if(!e.boss){
                            e.slowT=std::max(e.slowT,.75f);
                            e.shootCd=std::max(e.shootCd,.62f);
                        }
                        fx_beam(g.playerX,g.playerY-14,e.x,e.y-14,.18f,0x7fffff,1.6f);
                    }
                }
                if (p.sonarBlade && e.alive && e.phaseId != BOSS_HUO) {
                    e.markT = std::max(e.markT, 1.8f);
                    fx_ring(e.x, e.y, 0.32f, 0x89D9FF, 34.0f);
                }
                if (p.kind == PK_FIRE_CRESCENT && e.alive) ignite_enemy(e, 3.0f, 6.0f);
                if (p.hitCount < 24) p.hitIds[p.hitCount++] = e.id;
                if (p.explodeR > 0.0f) {
                    fx_ring(p.x, p.y, 0.32f, p.color, p.explodeR);
                    add_burst(p.x, p.y, 10, p.color, 170.0f, 0.42f, 1, 30.0f);
                    damage_all_in_radius(p.x, p.y, p.explodeR, p.explodeDmg, p.color, false, false, p.hero);
                }
                if (p.pierce > 0) { p.pierce--; continue; }
                if (p.bounces > 0) {
                    Enemy* nxt = nullptr; float bd = 300.0f;
                    bool forecast = p.kind == PK_BASKETBALL && g.overclockT > 0;
                    for (auto& en : g.enemies) {
                        if (!en.alive || proj_hit_before(p, en.id)) continue;
                        float d = dist2(p.x, p.y, en.x, en.y);
                        if (d >= 300 || en.spawnT > 0.35f) continue;
                        if (forecast && (en.boss || en.maxHp >= 80)) d -= 300;
                        if (d < bd) { bd = d; nxt = &en; }
                    }
                    if (nxt) {
                        if (forecast) fx_beam(p.x,p.y-14,nxt->x,nxt->y-14,0.16f,0x77EEFF,1.6f);
                        if(p.kind==PK_BASKETBALL && p.hero==H_LPY)p.dmg*=1.1f;
                        p.bounces--; float dx = nxt->x - p.x, dy = nxt->y - p.y; float dl = std::max(0.01f, sqrtf(dx * dx + dy * dy));
                        float spd = std::max(360.0f, len);
                        p.vx = dx / dl * spd; p.vy = dy / dl * spd; p.ttl = std::max(p.ttl, 1.0f);
                        p.radius = std::min(14.0f, p.radius + 1.5f);
                        fx_ring(p.x, p.y, 0.28f, p.color, 36.0f);
                        add_burst(p.x, p.y, 8, p.color, 150.0f, 0.35f, 1, 0);
                        bounced = true;
                    }
                }
                if (!bounced) p.dead = true;
                break;
            }
        } else {
#ifdef GOUZU_P2P
            if (dist2(p.x,p.y,coop::ally.x,coop::ally.y)<p.radius+10 && coop::ally.immune<=0){
                coop::AsPartner actor;
                take_damage(p.dmg,p.x);
                p.dead=true;
                continue;
            }
#endif
            each_target([&]{
                if(p.dead)return;
                if (g.barrierT > 0.0f && dist2(p.x, p.y, g.playerX, g.playerY) < 48.0f) {
                    p.dead = true; add_burst(p.x, p.y, 5, 0x7DE3D8, 110.0f, 0.3f, 1, 0); return;
                }
                if (dist2(p.x, p.y, g.playerX, g.playerY) < p.radius + 10.0f) {
                    if (g.dodgeIFrames > 0.0f || cur_hero().invuln > 0.0f) {
                        if(g.dodging&&talent_lv(TAL_DODGE_IFRAME)>=2)g.story.echoT=std::max(g.story.echoT,1.8f);
#ifdef GOUZU_RAID
                        if(raid::live&&g.dodging&&g.dodgeT>.04f){
                            auto& me=raid::live->view->player[raid::live->current];
                            if(me.perfect<=0){
                                me.perfect=.44f;
                                if(cur_hero().returnCd<=0){
                                    cur_hero().returnCd=1.4f;
                                    g.stamina=std::min(MAX_STAMINA,g.stamina+12);
                                }
                            }
                        }
#endif
                        return;
                    }
                    take_damage(p.dmg, p.x);
                    p.dead = true; add_burst(p.x, p.y, 6, p.color, 120.0f, 0.35f, 1, 0);
                    return;
                }
            });
        }
    }
    g.projs.erase(std::remove_if(g.projs.begin(), g.projs.end(), [](const Projectile& p) { return p.dead; }), g.projs.end());
}

// ============================ 区域 ============================
static void spawn_holo_shot(Zone& z) {
    Enemy* t = nearest_enemy(z.x, z.y, 460.0f);
    if (!t) return;
    float dx = t->x - z.x, dy = t->y - z.y; float dl = std::max(0.01f, sqrtf(dx * dx + dy * dy));
    Projectile p; p.fromPlayer = true; p.kind = PK_HOLO_BEAM; p.x = z.x; p.y = z.y; p.z = 46.0f;
    p.vx = dx / dl * 580.0f; p.vy = dy / dl * 580.0f; p.radius = 5.5f; p.dmg = z.dmg; p.ttl = 0.95f; p.pierce = 0; p.hero = H_FZX; p.color = 0x6FE8FF; p.homing = 1.4f;
    add_projectile(p);
}
void update_zones(float dt) {
    float tz = (g.timeZeroT > 0.0f) ? 0.25f : 1.0f;
    for (auto& z : g.zones) {
        if (z.dead) continue;
        StrikeScope zoneStrike(z.strikeClass);
        if (z.kind == ZK_HOLO_DRONE) {
            z.age += dt;
            if (z.age >= z.ttl) { z.dead = true; add_burst(z.x, z.y, 8, 0x6FE8FF, 110.0f, 0.35f, 1, 0); continue; }
            z.angle += dt * 1.9f;
            z.x = clampX(g.playerX + cosf(z.angle) * 56.0f);
            z.y = clampY(g.playerY + sinf(z.angle * 1.3f) * 24.0f);
            z.tickT -= dt;
            if (z.tickT <= 0.0f) { z.tickT = z.interval; spawn_holo_shot(z); add_burst(z.x, z.y, 2, 0x9FF0FF, 40.0f, 0.25f, 1, 0); }
            z.tickCount += dt;
            if (z.tickCount > 0.16f) { z.tickCount = 0; add_particle(z.x, z.y, 48.0f, frandRange(-8, 8), frandRange(-4, 4), frandRange(-16, 4), 0.32f, 2.2f, 0x6FE8FF, 1, 0); }
            continue;
        }
        float zdt = z.fromPlayer ? dt : dt * tz;
        z.age += zdt;
        if (z.kind == ZK_WIND_EYE || z.kind == ZK_FIRESTORM) {
            for(auto& e:g.enemies) {
                if(!e.alive || dist2(e.x,e.y,z.x,z.y)>z.radius) continue;
                if((e.type==ET_BLIND_BEAST && z.kind==ZK_WIND_EYE) ||
                   (e.type==ET_LINLI && z.kind==ZK_FIRESTORM)) e.openingT=1.1f;
            }
            z.ttl -= zdt;
            if (z.ttl <= 0.0f) { z.dead = true; fx_ring(z.x, z.y, 0.45f, z.color, z.radius * 0.85f, 0, 6.0f); add_burst(z.x, z.y, 16, z.color, 190.0f, 0.5f, 1, -20.0f); continue; }
            for (auto& e : g.enemies) {
                if (!e.alive || e.spawnT > 0.35f) continue;
                float dx = z.x - e.x, dy = (z.y - e.y) * 1.15f; float d = sqrtf(dx * dx + dy * dy);
                if (d < z.radius * 1.35f && d > 1.5f) {
                    float w = e.boss ? 0.08f : (e.type == ET_HEAVY ? 0.35f : (e.type == ET_TURRET ? 0.0f : 1.0f));
                    float pull = z.pull * w * zdt;
                    e.x = clampX(e.x + dx / d * pull * 1.6f);
                    e.y = clampY(e.y + dy / d * pull * 0.7f);
                }
            }
            bool fire = z.kind == ZK_FIRESTORM;
            z.tickT -= zdt;
            if (z.tickT <= 0.0f) {
                z.tickT = z.interval;
                damage_all_in_radius(z.x, z.y, z.radius * 0.92f, z.dmg, z.color, fire, false, z.hero);
                if (fire) {
                    for (auto& e : g.enemies) if (e.alive && dist2(z.x, z.y, e.x, e.y) < z.radius) ignite_enemy(e, 1.6f, 5.0f);
                }
            }
            if (frand() < dt * (fire ? 22.0f : 16.0f)) {
                float a = frandRange(0, 6.28f); float rr = z.radius * frandRange(0.35f, 0.95f);
                float px = z.x + cosf(a) * rr, py = z.y + sinf(a) * rr * 0.55f;
                if (fire) add_particle(px, py, frandRange(2, 34), -cosf(a) * 120.0f + frandRange(-30, 30), -sinf(a) * 70.0f, frandRange(50, 150), frandRange(0.3f, 0.6f), frandRange(2.0f, 4.2f), frand() < 0.45f ? 0xFFE08A : 0xFF7A30, 1, -20.0f);
                else add_particle(px, py, frandRange(4, 40), -cosf(a) * 150.0f, -sinf(a) * 85.0f, frandRange(10, 60), frandRange(0.28f, 0.55f), frandRange(1.4f, 2.8f), frand() < 0.35f ? 0xFFFFFF : 0x7DE3D8, 1, 0);
            }
        } else if (z.kind == ZK_FIRE) {
            z.ttl -= zdt;
            if (z.ttl <= 0.0f) { z.dead = true; continue; }
            z.tickT -= zdt;
            if (z.tickT <= 0.0f) {
                z.tickT = z.interval;
                damage_all_in_radius(z.x, z.y, z.radius * 0.82f, z.dmg, z.color, false, false, z.hero);
            }
            if (frand() < dt * 14.0f) {
                float a = frandRange(0, 6.28f); float rr = z.radius * frandRange(0.1f, 0.9f);
                add_particle(z.x + cosf(a) * rr, z.y + sinf(a) * rr * 0.55f, frandRange(2, 14), frandRange(-12, 12), 0, frandRange(40, 95), frandRange(0.32f, 0.55f), frandRange(1.8f, 3.4f), frand() < 0.5f ? 0xFFD070 : 0xFF7A30, 1, -20.0f);
            }
        } else if (z.kind == ZK_GRAVITY) {
            z.ttl -= zdt;
            if (z.ttl <= 0.0f) { z.dead = true; fx_ring(z.x, z.y, 0.4f, z.color, z.radius * 0.8f, 0, 6.0f); continue; }
            each_target([&]{
                float dx = z.x - g.playerX, dy = (z.y - g.playerY) * 1.15f; float d = sqrtf(dx * dx + dy * dy);
                if (d < z.radius * 1.75f && d > 1.5f && g.state == GS_PLAY) {
                    float pull = z.pull * zdt * (d < z.radius ? 1.15f : 0.62f);
                    g.playerX = clampX(g.playerX + dx / d * pull * 1.45f);
                    g.playerY = clampY(g.playerY + dy / d * pull * 0.72f);
                    g.gravitySlowT = 0.15f;
                }
            });
            z.tickT -= zdt;
            if (z.tickT <= 0.0f) {
                z.tickT = z.interval;
                each_target([&]{if (dist2(g.playerX, g.playerY, z.x, z.y) < z.radius) take_damage(z.dmg, z.x);});
            }
            if (frand() < dt * 34.0f) {
                float a = frandRange(0, 6.28f); float rr = z.radius * frandRange(0.3f, 1.0f);
                add_particle(z.x + cosf(a) * rr, z.y + sinf(a) * rr * 0.55f, frandRange(4, 46), -cosf(a) * 130.0f, -sinf(a) * 70.0f, frandRange(-10, 25), frandRange(0.35f, 0.65f), frandRange(1.6f, 3.0f), frand() < 0.3f ? 0xFFE0A0 : 0xB88CFF, 1, 0);
            }
        } else if (z.kind == ZK_FIRE_RAIN) {
            z.delay -= zdt;
            if (z.delay <= 0.0f) {
                fx_ring(z.x, z.y, 0.42f, 0xFFB060, z.radius);
                Fx b = makeFx(FXK_BURST, z.x, z.y, 0.4f, 0xFFA040, z.radius); b.z = 16; add_fx(b);
                fx_pillar(z.x, z.y, 0.35f, 0xFFB050, z.radius * 0.5f);
                add_burst(z.x, z.y, 18, 0xFF9A3C, 210.0f, 0.55f, 1, 80.0f);
                each_target([&]{if (dist2(g.playerX, g.playerY, z.x, z.y) < z.radius + 8.0f) take_damage(z.dmg, z.x);});
                g.shake = std::max(g.shake, 0.22f);
                z.dead = true; continue;
            }
        } else if (z.kind == ZK_BRONZE_SLAM) {
            z.ttl -= zdt; if (z.ttl <= 0.0f) z.dead = true;
        } else if (z.kind == ZK_BURNING_GROUND) {
            z.ttl -= zdt;
            if (z.ttl <= 0.0f) { z.dead = true; continue; }
            z.tickT -= zdt;
            if (z.tickT <= 0.0f) {
                z.tickT = z.interval;
                each_target([&]{if (dist2(g.playerX, g.playerY, z.x, z.y) < z.radius + 4.0f) take_damage(z.dmg, z.x);});
            }
            if (frand() < dt * 34.0f) {
                float a = frandRange(0, 6.28f); float rr = z.radius * frandRange(0.05f, 0.85f);
                add_particle(z.x + cosf(a) * rr, z.y + sinf(a) * rr * 0.5f, frandRange(2, 12), frandRange(-15, 15), 0, frandRange(50, 130), frandRange(0.3f, 0.6f), frandRange(1.8f, 3.6f), frand() < 0.5f ? 0xFFF2D0 : 0xFFB050, 1, -15.0f);
            }
        } else {
            z.ttl -= zdt; if (z.ttl <= 0.0f) z.dead = true;
        }
    }
    g.zones.erase(std::remove_if(g.zones.begin(), g.zones.end(), [](const Zone& z) { return z.dead; }), g.zones.end());
}

// ============================ 特效实体 / 粒子 ============================
void update_fx_entities(float dt) {
    for (auto& f : g.fxs) {
        if (f.dead) continue;
        if (f.delay > 0.0f) { f.delay -= dt; continue; }
        f.t += dt;
        if (f.t >= f.life) f.dead = true;
    }
    g.fxs.erase(std::remove_if(g.fxs.begin(), g.fxs.end(), [](const Fx& f) { return f.dead; }), g.fxs.end());
}
static void update_texts(float dt) {
    for (auto& t : g.texts) { t.life -= dt; t.y += t.vy * (float)dt; t.vy *= (float)std::max(0.0, 1.0 - 2.2 * dt); }
    g.texts.erase(std::remove_if(g.texts.begin(), g.texts.end(), [](const FloatText& t) { return t.life <= 0.0f; }), g.texts.end());
}
static void update_ghosts(float dt) {
    for (auto& gh : g.ghosts) gh.life -= dt;
    g.ghosts.erase(std::remove_if(g.ghosts.begin(), g.ghosts.end(), [](const Ghost& gh) { return gh.life <= 0.0f; }), g.ghosts.end());
}
void update_particles(float dt) {
    for (auto& p : g.parts) {
        p.life -= dt;
        if (p.life <= 0.0f) continue;
        if (p.kind >= 3) {
            if (p.kind == 4) { p.x += (p.vx + sinf(p.a + p.life * 4.5f) * 26.0f) * dt; p.y += p.vy * dt; p.a += dt * 2.0f; }
            else { p.x += p.vx * dt; p.y += p.vy * dt; }
            if (p.x < -30 || p.x > 510 || p.y < -40 || p.y > 400) p.life = 0.0f;
            continue;
        }
        p.vz -= p.grav * dt;
        p.z += p.vz * dt;
        if (p.z < 0.0f) {
            p.z = 0.0f;
            if (p.kind == 0 || p.kind == 2) {
                if (p.vz < -50.0f) p.vz = -p.vz * 0.32f; else { p.vz = 0.0f; p.vx *= 0.55f; p.vy *= 0.55f; p.life = std::min(p.life, 0.12f); }
            } else { p.life = std::min(p.life, 0.08f); p.vz = 0.0f; }
        }
        float drag = std::max(0.0f, 1.0f - p.drag * dt);
        p.vx *= drag; p.vy *= drag;
        p.x += p.vx * dt; p.y += p.vy * dt * 0.72f;
    }
    g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [](const Particle& p) { return p.life <= 0.0f; }), g.parts.end());
}
void add_screen_particles_ambient(float dt) {
    if (g.parts.size() > 880) return;
    int sc = g.state == GS_TITLE ? SC_PROLOGUE : g.sceneId;
    bool rain = (sc == SC_PROLOGUE || sc == SC_FACTORY);
    bool leaves = (sc == SC_CEMETERY);
    bool embers = (sc == SC_FURNACE || sc == SC_ABYSS || sc == SC_PROLOGUE || sc == SC_DAWN);
    bool dust = (sc == SC_CLUB || sc == SC_GARAGE || sc == SC_TUNNEL || sc == SC_HALL || sc == SC_GATE || sc == SC_CEMETERY);
    if (rain) {
        int n = (sc == SC_PROLOGUE) ? 2 : 2;
        for (int i = 0; i < n; i++) if (frand() < dt * 95.0f) {
            add_particle(frandRange(-30, 500), frandRange(-30, -5), 0, frandRange(-110, -65), frandRange(430, 540), 0, frandRange(0.65f, 0.95f), frandRange(8.0f, 15.0f), frand() < 0.25f ? 0xD8ECFF : 0x9CC4F0, 3, 0);
        }
        if (sc == SC_FACTORY && frand() < dt * 40.0f) {
            add_particle(frandRange(0, 480), frandRange(250, 360), 0, frandRange(-40, 40), frandRange(-20, 20), 0, 0.35f, 10.0f, 0xBFD4E8, 6, 0);
        }
    }
    if (leaves && frand() < dt * 7.0f) {
        add_particle(frandRange(-20, 490), frandRange(-30, 60), 0, frandRange(-34, 6), frandRange(30, 62), 0, 9.0f, frandRange(2.8f, 4.8f), frand() < 0.5f ? 0xE8C060 : (frand() < 0.5f ? 0xE07A40 : 0x9AB860), 4, 0);
    }
    if (embers && frand() < dt * (sc == SC_ABYSS ? 40.0f : 26.0f)) {
        int col = sc == SC_ABYSS ? (frand() < 0.45f ? 0xC890FF : (frand() < 0.5f ? 0xFF8A4A : 0xFFD070)) : (frand() < 0.5f ? 0xFF9A3C : 0xFFD070);
        add_particle(frandRange(0, 480), frandRange(60, 370), 0, frandRange(-14, 18), frandRange(-42, -12), 0, frandRange(1.4f, 3.0f), frandRange(1.2f, 2.6f), col, 5, 0);
    }
    if (dust && frand() < dt * 9.0f) {
        add_particle(frandRange(0, 480), frandRange(30, 350), 0, frandRange(-9, 9), frandRange(-8, 4), 0, frandRange(2.2f, 4.0f), frandRange(1.0f, 2.0f), sc == SC_CLUB ? 0xFFE9C0 : 0xBFD0E0, 5, 0);
    }
}

// ============================ 敌人配置 / 生成 ============================
static void sequel_enemy_scale(float& hpMul, float& dmgMul) {
    int st = g.stageIdx;
    if (st < PART_TWO) { hpMul = 1.0f; dmgMul = 1.0f; return; }
    if (st < PART_THREE) { float t = (float)(st - PART_TWO) / 9.0f; hpMul = 1.0f + 0.45f * t; dmgMul = 1.0f + 0.25f * t; return; }
    float t = clampf((float)(st - MANOR) / 6.0f, 0.0f, 1.0f);
    hpMul = 1.45f + 0.45f * t; dmgMul = 1.25f + 0.25f * t;
}
Enemy& spawn_enemy(EnemyType type, float x, float y, int variant, bool boss) {
    Enemy e; e.id = g.nextEnemyId++; e.type = type; e.variant = variant; e.boss = boss;
    e.x = clampX(x); e.y = clampY(y); e.facing = -1; e.animT = frandRange(0, 6.28f);
    e.spawnT = 0.6f; e.attackCd = frandRange(0.32f, 0.62f); e.shootCd = frandRange(0.42f, 0.85f); e.specialCd = frandRange(0.30f, 0.65f);
    switch (type) {
        case ET_DEADPOOL:
            e.name = u8"死侍"; e.maxHp = e.hp = 34; e.radius = 11; e.speed = 50; e.dmg = 7; e.defense = 0;
            if (variant == 1) { e.name = u8"裂变死侍"; e.maxHp = e.hp = 24; e.radius = 9.2f; e.speed = 82; e.dmg = 6; }
            else if (variant == 2) { e.name = u8"死侍"; e.maxHp = e.hp = 48; e.radius = 12.5f; e.speed = 40; e.dmg = 9; e.defense = 0.05f; }
            break;
        case ET_MUTANT:
            e.name = u8"裂变死侍"; e.maxHp = e.hp = 23; e.radius = 9; e.speed = 90; e.dmg = 6; e.defense = 0; break;
        case ET_HEAVY:
            e.name = u8"重装死侍"; e.maxHp = e.hp = 138; e.radius = 18; e.speed = 30; e.dmg = 15; e.defense = 0.2f;
            if (variant == 1) { e.maxHp = e.hp = 170; e.dmg = 17; e.radius = 19; }
            break;
        case ET_MERC:
            e.name = u8"雇佣兵"; e.maxHp = e.hp = 42; e.radius = 11; e.speed = 48; e.dmg = 6; e.defense = 0.05f;
            if (variant == 1) { e.name = u8"重装雇佣兵"; e.maxHp = e.hp = 62; e.dmg = 7; e.radius = 12.5f; e.speed = 40; }
            break;
        case ET_SNIPER:
            e.name = u8"狙击手"; e.maxHp = e.hp = 34; e.radius = 10; e.speed = 34; e.dmg = 13; e.defense = 0; break;
        case ET_TURRET:
            e.name = u8"重型炼金机枪"; e.maxHp = e.hp = 132; e.radius = 16; e.speed = 0; e.dmg = 5; e.defense = 0.15f;
            if (variant == 1) { e.maxHp = e.hp = 160; e.dmg = 6; }
            break;
        case ET_WYVERN:
            e.name = u8"纯血亚龙"; e.maxHp = e.hp = 270; e.radius = 36; e.speed = 24; e.dmg = 12; e.defense = 0.06f;
            e.spawnT = 1.1f; break;
        case ET_ZHANG:
            e.name = u8"张子牧"; e.maxHp = e.hp = 320; e.radius = 16; e.speed = 70; e.dmg = 14; e.defense = 0.06f;
            e.spawnT = 1.0f; break;
        case ET_REN:
            e.name = u8"任禹翰"; e.maxHp = e.hp = 450; e.radius = 42; e.speed = 28; e.dmg = 14; e.defense = 0.12f;
            e.spawnT = 1.1f; break;
        case ET_REDSCARF:
            e.name = variant == 1 ? u8"红巾队长" : u8"红巾精锐";
            e.maxHp = e.hp = variant == 1 ? 96 : 70; e.radius = 11; e.speed = variant == 1 ? 74 : 64; e.dmg = variant == 1 ? 11 : 9; e.defense = 0.08f;
            break;
        case ET_POISON:
            e.name = u8"高阶畸变死侍"; e.maxHp = e.hp = 150; e.radius = 13; e.speed = 60; e.dmg = 12; e.defense = 0.08f;
            if (variant == 1) { e.name = u8"高阶死侍"; e.maxHp = e.hp = 120; e.speed = 76; e.dmg = 11; }
            break;
        case ET_OPTIC_GUARD:
            e.name = u8"光之塔守门队长"; e.maxHp = e.hp = 640; e.radius = 15; e.speed = 74; e.dmg = 15; e.defense = 0.08f; e.spawnT = 1.0f; break;
        case ET_BLIND_BEAST:
            e.name = u8"盲眼重甲死侍"; e.maxHp = e.hp = 780; e.radius = 28; e.speed = 34; e.dmg = 21; e.defense = 0.18f; e.spawnT = 1.1f; break;
        case ET_ZHANG_MIRROR:
            e.name = u8"张子牧"; e.maxHp = e.hp = 820; e.radius = 16; e.speed = 78; e.dmg = 16; e.defense = 0.07f; e.spawnT = 1.0f; break;
        case ET_LINLI:
            e.name = u8"林力"; e.maxHp = e.hp = 1120; e.radius = 24; e.speed = 42; e.dmg = 20; e.defense = 0.14f; e.spawnT = 1.1f; break;
        default: break;
    }
    if (!boss && g.stageIdx >= PART_TWO) {
        float hm = 1.0f, dm = 1.0f; sequel_enemy_scale(hm, dm);
        e.maxHp *= hm; e.hp = e.maxHp; e.dmg *= dm;
    }
    if (variant == 1 && (type == ET_DEADPOOL || type == ET_MERC || type == ET_HEAVY || type == ET_TURRET || type == ET_REDSCARF)) e.attackCd = frandRange(0.4f, 0.8f);
    g.enemies.push_back(e);
    return g.enemies.back();
}
void add_enemy(float x, float y, EnemyType type, int variant) { spawn_enemy(type, x, y, variant, false); }

static void enemy_melee_ai(Enemy& e, float edt, float d, float dx, float dy, float windup, float cooldown, float reach) {
    if (e.attackCd > 0.0f) e.attackCd -= edt * ENEMY_ATK_RATE;
    e.facing = dx >= 0 ? 1.0f : -1.0f;
    if (e.state == 0) {
        float stop = reach * 0.55f + e.radius;
        if (d > stop) {
            float step = e.speed * edt;
            float nx = dx / d * step, ny = dy / d * step * 0.72f;
            e.x = clampX(e.x + nx); e.y = clampY(e.y + ny);
        }
        if (d < stop + 16.0f && e.attackCd <= 0.0f) { e.state = 1; e.stateT = windup; }
    } else if (e.state == 1) {
        e.stateT -= edt;
        if (e.stateT <= 0.0f) {
            if (d < reach + 14.0f) {
                take_damage(e.dmg, e.x);
                Fx s = makeFx(FXK_SLASH, (e.x + g.playerX) * 0.5f, (e.y + g.playerY) * 0.5f, 0.2f, 0xFF5A4A, 32.0f);
                s.angle = atan2f(dy, dx); s.arc = 1.6f; s.z = 12; add_fx(s);
            }
            e.state = 0; e.attackCd = cooldown * 0.66f + frandRange(0.0f, 0.22f);
        }
    }
}
#include "squad_ai.h"
void update_enemy(Enemy& e, float dt) {
    if (!e.alive) {
        if ((e.phaseId==BOSS_HUO || e.phaseId==BOSS_REMNANT) && e.deathT<0.58f && e.deathT+dt>=0.58f)
            audio_sfx(SFX_CLEAR);
        e.deathT += dt;
        return;
    }
    e.flash = std::max(0.0f, e.flash - dt); e.hitFlashT = std::max(0.0f, e.hitFlashT - dt); e.animT += dt;
    if (e.spawnT > 0.0f) { e.spawnT -= dt; if (e.spawnT < 0.0f) e.spawnT = 0.0f; return; }
    e.ward=std::max(0.f,e.ward-dt);
    if(e.stunT>0&&e.stance){
        e.stance=0;e.guard=0;e.recover=std::max(e.recover,.9f);
    }
    // 点燃
    if (e.burnT > 0.0f) {
        e.burnT -= dt;
        if (e.burnT <= 0.0f) e.burnDps = 0.0f;
        if (e.burnDps > 0.0f && e.spawnT <= 0.35f) {
            // 持续伤害只在第一跳停留，避免点燃期间白条一直不动。
            if(e.boss && e.lossHp<=e.hp){e.lossHp=e.hp;e.lossHold=.12f;}
            float bd = std::min(e.burnDps * dt,std::max(0.f,e.hp-boss_floor(e))); e.hp -= bd; g.stageDamage += bd;
            if (frand() < dt * 7.0f) add_particle(e.x + frandRange(-7, 7), e.y, frandRange(6, 26), frandRange(-10, 10), 0, frandRange(30, 70), 0.35f, 2.2f, 0xFF9A3C, 1, 0);
            if (e.hp <= 0.0f) { apply_damage(e, 1.0f, false, 0xFF8A3C, false, true, -1, 0, 0, true); if (!e.alive) return; }
        }
    }
    if(e.boss)update_duel(e,dt);
    e.openingT=std::max(0.f,e.openingT-dt);
    e.mirrorT=std::max(0.f,e.mirrorT-dt);
    if(e.mirrorT<=0) { e.mirrorHero=-1; e.mirrorCount=0; }
    if(e.packetT>0 && (e.packetT-=dt)<=0)e.packets=0;
    if(e.scanT>0)e.scanT-=dt;
    if (e.markT > 0.0f) e.markT -= dt;
    if (e.slowT > 0.0f) e.slowT -= dt;
    if (e.stunT > 0.0f) { e.stunT -= dt; if (frand() < dt * 3.0f) add_particle(e.x + frandRange(-8, 8), e.y - 20, frandRange(4, 15), frandRange(-8, 8), 0, frandRange(8, 24), 0.35f, 2.0f, 0xFFE27A, 1, 0); }
    // 击退惯性
    if (fabsf(e.knockVx) + fabsf(e.knockVy) > 1.0f) {
        e.x = clampX(e.x + e.knockVx * dt); e.y = clampY(e.y + e.knockVy * dt);
        float k = std::max(0.0f, 1.0f - 9.0f * dt); e.knockVx *= k; e.knockVy *= k;
    }
    if (e.stunT > 0.0f) return;
    float edt = dt * enemy_speed_scale() * (e.slowT > 0.0f ? 0.5f : 1.0f);
    if(e.boss){
        // 盲兽追随撞击声，而非继续追踪玩家。
        if(e.phaseId==BOSS_BLIND_BEAST&&e.duel.step&&!e.duel.broken){
            e.x=clampX(lerpf(e.x,e.aimX,dt*1.1f));e.y=clampY(lerpf(e.y,e.aimY,dt*1.1f));
            e.facing=e.aimX>=e.x?1:-1;
            if(e.duel.window<=0){
                e.duel.window=1.5f;
                if(dist2(e.x,e.y,g.playerX,g.playerY)<56)take_damage(13,e.x);
                fx_ring(e.x,e.y,.3f,0xffac69,56);
            }
        }else update_boss(e,edt);
        return;
    }
    if (g.sceneId==SC_IRON_ALLEY || g.sceneId==SC_TOWER_DARK_22 || g.sceneId==SC_TOWER_LIGHT_25)
        edt*=1.14f;
    float dx = g.playerX - e.x, dy = g.playerY - e.y;
    float d = std::max(0.001f, sqrtf(dx * dx + dy * dy));
    // 侧翼猎犬先伏地锁定落点，扑击时不再跟踪。每次扑击只判定一次。
    if (e.type == ET_DEADPOOL && e.variant == 3 && e.id % 3 == 0) {
        if (e.act == 0) {
            e.actT += edt;
            if (e.actT >= 0.52f) {
                e.act = 1;
                e.actT = 0;
                e.rewindX = e.x; e.rewindY = e.y;
            }
            return;
        }
        if (e.act == 1) {
            e.actT += edt;
            float f = std::min(1.0f,e.actT / 0.19f);
            e.x = lerpf(e.rewindX,e.aimX,f); e.y = lerpf(e.rewindY,e.aimY,f);
            if (f >= 1) {
                if (dist2(g.playerX,g.playerY,e.x,e.y) < 29) take_damage(13,e.x);
                e.act = -1; e.specialCd = 1.7f; e.attackCd = 0.65f;
            }
            return;
        }
        e.specialCd -= edt;
        if (e.specialCd <= 0 && e.state == 0 && d < 210) {
            e.act = 0; e.actT = 0; e.aimX = g.playerX; e.aimY = g.playerY;
            e.facing = dx > 0 ? 1 : -1;
            return;
        }
    }
    if(squad_step(e,edt,d,dx,dy))return;
    switch (e.type) {
        case ET_DEADPOOL: {
            float sp = e.speed;
            if (e.variant == 1) sp *= (1.0f + 0.22f * sinf(e.animT * 5.0f));
            float oldSpeed = e.speed; e.speed = sp;
            enemy_melee_ai(e, edt, d, dx, dy, e.variant == 1 ? 0.24f : 0.34f, e.variant == 2 ? 1.35f : 1.1f, e.variant == 2 ? 36.0f : 29.0f);
            e.speed = oldSpeed;
            break;
        }
        case ET_POISON: {
            enemy_melee_ai(e, edt, d, dx, dy, 0.30f, e.variant == 1 ? 0.90f : 1.02f, e.variant == 1 ? 36.0f : 34.0f);
            break;
        }
        case ET_MERC: {
            if (e.shootCd > 0.0f) e.shootCd -= edt * ENEMY_ATK_RATE;
            e.facing = dx >= 0 ? 1.0f : -1.0f;
            if (e.state == 0) {
                float ux = dx / d, uy = dy / d;
                if (d < 105.0f) { e.x = clampX(e.x - ux * 58.0f * edt); e.y = clampY(e.y - uy * 58.0f * edt * 0.72f); }
                else if (d > 190.0f) { e.x = clampX(e.x + ux * e.speed * edt); e.y = clampY(e.y + uy * e.speed * edt * 0.72f); }
                else { float dir = sinf(e.animT * 1.7f + (float)e.id) >= 0 ? 1.0f : -1.0f; e.x = clampX(e.x - uy * dir * 42.0f * edt); e.y = clampY(e.y + ux * dir * 30.0f * edt); }
                if (e.shootCd <= 0.0f && d < 420.0f && g.state == GS_PLAY) {
                    e.state = 1; e.stateT = e.variant == 1 ? 0.26f : 0.20f; e.aimX = g.playerX; e.aimY = g.playerY;
                    e.shootCd = (e.variant == 1 ? 0.78f : 0.66f) + frandRange(0.0f, 0.15f);
                }
            } else {
                e.stateT -= edt;
                if (e.stateT <= 0.0f) {
                    float ax = e.aimX - e.x, ay = (e.aimY - e.y) * 1.15f; float base = atan2f(ay, ax);
                    float spd = e.variant == 1 ? 290.0f : 265.0f; float radius = e.variant == 1 ? 4.8f : 4.2f; float dmg = e.dmg * 0.72f;
                    if (e.variant == 1) {
                        enemy_fan(e.x, e.y - 6.0f, base, 7, 0.78f, spd, radius, dmg, 0xFFD45A);
                        enemy_ring(e.x, e.y - 6.0f, 8, e.animT, 158.0f, 4.2f, dmg * 0.85f, 0xFFB050, PK_ENEMY_ORB);
                    } else {
                        enemy_fan(e.x, e.y - 6.0f, base, 5, 0.46f, spd, radius, dmg, 0xFFD45A);
                    }
                    Fx b = makeFx(FXK_BURST, e.x + cosf(base) * 14.0f, e.y + sinf(base) * 8.0f, 0.12f, 0xFFE08A, 10.0f); b.z = 16; add_fx(b);
                    e.state = 0;
                }
            }
            break;
        }
        case ET_SNIPER: {
            if (e.state == 0) {
                if (e.shootCd > 0.0f) e.shootCd -= edt * ENEMY_ATK_RATE;
                float ux = dx / d, uy = dy / d; e.facing = dx >= 0 ? 1.0f : -1.0f;
                if (d < 120.0f) { e.x = clampX(e.x - ux * 62.0f * edt); e.y = clampY(e.y - uy * 62.0f * edt * 0.72f); }
                else if (d > 235.0f) { e.x = clampX(e.x + ux * 36.0f * edt); e.y = clampY(e.y + uy * 36.0f * edt * 0.72f); }
                if (e.shootCd <= 0.0f && d < 440.0f && g.state == GS_PLAY) {
                    e.state = 1; e.stateT = 0.58f; e.aimX = g.playerX; e.aimY = g.playerY;
                    float lx = e.aimX - e.x, ly = (e.aimY - e.y) * 1.15f; float ll = std::max(0.01f, sqrtf(lx * lx + ly * ly));
                    fx_linewarn(e.x, e.y, e.x + lx / ll * 620.0f, e.y + ly / ll * 620.0f * 0.72f, 0.58f, 0xFF4A4A, 2.2f);
                }
            } else {
                e.stateT -= edt;
                if (e.stateT <= 0.0f) {
                    float lx = e.aimX - e.x, ly = (e.aimY - e.y) * 1.15f; float ll = std::max(0.01f, sqrtf(lx * lx + ly * ly));
                    Projectile p; p.fromPlayer = false; p.kind = PK_ENEMY_SNIPER; p.x = e.x; p.y = e.y; p.vx = lx / ll * 780.0f; p.vy = ly / ll * 780.0f; p.radius = 4.5f; p.dmg = e.dmg; p.ttl = 2.4f; p.color = 0xFF5A4A; add_projectile(p);
                    fx_beam(e.x, e.y, e.x + lx / ll * 200.0f, e.y + ly / ll * 200.0f * 0.72f, 0.16f, 0xFFB0A0, 3.0f);
                    float railBase = atan2f(ly, lx);
                    enemy_fan(e.x, e.y - 6.0f, railBase, 5, 0.6f, 205.0f, 4.2f, e.dmg * 0.45f, 0xFF8A6A);
                    add_burst(e.x, e.y, 5, 0xFFD0A0, 110.0f, 0.3f, 1, 0);
                    e.state = 0; e.shootCd = 1.02f + frandRange(0.0f, 0.20f);
                }
            }
            break;
        }
        case ET_TURRET: {
            if (e.state == 0) {
                if (e.shootCd > 0.0f) e.shootCd -= edt * ENEMY_ATK_RATE;
                e.facing = dx >= 0 ? 1.0f : -1.0f;
                if (e.shootCd <= 0.0f && d < 520.0f && g.state == GS_PLAY) {
                    e.state = 1; e.actStep = e.variant == 1 ? 11 : 9; e.specialCd = 0.0f; e.shootCd = 1.02f + frandRange(0.0f, 0.18f);
                    enemy_ring(e.x, e.y - 6.0f, 12, e.animT, 152.0f, 4.4f, e.dmg * 0.70f, 0xFFB050, PK_ENEMY_ORB);
                }
            } else {
                e.specialCd -= edt * ENEMY_ATK_RATE;
                if (e.specialCd <= 0.0f) {
                    e.specialCd = 0.080f;
                    float base = atan2f((g.playerY - e.y) * 1.15f, g.playerX - e.x) + sinf(e.animT * 2.4f) * 0.11f + frandRange(-0.05f, 0.05f);
                    enemy_shot(e.x + cosf(base) * 16.0f, e.y + sinf(base) * 8.0f, base, 315.0f, 4.2f, e.dmg * 0.85f, 0xFFD45A);
                    Fx b = makeFx(FXK_BURST, e.x + cosf(base) * 16.0f, e.y + sinf(base) * 8.0f, 0.1f, 0xFFE08A, 9.0f); b.z = 22; add_fx(b);
                    e.actStep--;
                    if (e.actStep <= 0) e.state = 0;
                }
            }
            break;
        }
        default: break;
    }
}
void update_enemies(float dt) {
    // 简单分离，避免堆叠
    for (size_t i = 0; i < g.enemies.size(); i++) {
        Enemy& a = g.enemies[i]; if (!a.alive || a.boss || a.spawnT > 0.0f || a.type == ET_TURRET) continue;
        for (size_t j = i + 1; j < g.enemies.size(); j++) {
            Enemy& b = g.enemies[j]; if (!b.alive || b.boss || b.spawnT > 0.0f || b.type == ET_TURRET) continue;
            float dx = b.x - a.x, dy = (b.y - a.y) * 1.25f; float d = sqrtf(dx * dx + dy * dy);
            float minD = a.radius + b.radius - 2.0f;
            if (d < minD && d > 0.01f) {
                float push = (minD - d) * 0.5f * std::min(1.0f, dt * 12.0f);
                float ux = dx / d, uy = dy / d;
                a.x = clampX(a.x - ux * push); a.y = clampY(a.y - uy * push * 0.6f);
                b.x = clampX(b.x + ux * push); b.y = clampY(b.y + uy * push * 0.6f);
            }
        }
    }
    for (size_t i = 0; i < g.enemies.size(); i++) {
        Enemy& e = g.enemies[i];
#ifdef GOUZU_P2P
        if(dist2(e.x,e.y,coop::ally.x,coop::ally.y)<dist2(e.x,e.y,g.playerX,g.playerY)){
            coop::AsPartner actor;
            update_enemy(e,dt);
        }else
#endif
        update_enemy(e, dt);
        if (e.alive && !e.boss) {
            for (const auto& pr : g.props) {
                if (!pr.solid) continue;
                if (e.x + e.radius > pr.x && e.x - e.radius < pr.x + pr.w && e.y + e.radius * 0.72f > pr.y && e.y - e.radius * 0.72f < pr.y + pr.h) {
                    float left = (pr.x - e.radius) - e.x, right = (pr.x + pr.w + e.radius) - e.x;
                    float up = (pr.y - e.radius * 0.72f) - e.y, down = (pr.y + pr.h + e.radius * 0.72f) - e.y;
                    float bx = fabsf(left) < fabsf(right) ? left : right;
                    float by = fabsf(up) < fabsf(down) ? up : down;
                    if (fabsf(bx) < fabsf(by)) e.x = clampX(e.x + bx); else e.y = clampY(e.y + by);
                }
            }
        }
    }
    g.enemies.erase(std::remove_if(g.enemies.begin(), g.enemies.end(), [](const Enemy& e) {
        return !e.alive && e.deathT > (e.boss ? 3.2f : 1.15f);
    }), g.enemies.end());
}

// ============================ 波次 ============================
static Enemy* enemy_by_id(int id) {
    for (auto& e : g.enemies) if (e.id == id) return &e;
    return nullptr;
}
static void pick_spawn_pos(bool right, float& x, float& y) {
    float W = g.arenaR - g.arenaL, H = g.arenaB - g.arenaT;
    for (int t = 0; t < 12; t++) {
        x = right ? frandRange(g.arenaL + W * 0.54f, g.arenaR - 18.0f) : frandRange(g.arenaL + 18.0f, g.arenaL + W * 0.46f);
        y = frandRange(g.arenaT + 18.0f, g.arenaB - 14.0f);
        if (dist2(x, y, g.playerX, g.playerY) > 62.0f && !collides_props(x, y, 12.0f)) return;
    }
}
static int wave_step_count(int waveId) {
    switch (waveId) {
        case W_TUTORIAL: return 2;
        case W_PROLOGUE_2: return 2;
        case W_MERC_OUTER: return 2;
        case W_HALL_HORDE: return 3;
        case W_HALL_TURRETS: return 2;
        case W_HEAVY_1: return 2;
        case W_HEAVY_2: return 2;
        case W_IRON_ALLEY: return 3;
        case W_LIGHT_25: return 1;
        case W_LIGHT_28: return 3;
        case W_DARK_11: return 3;
        case W_DARK_22: return 1;
        case W_MANOR_ESCAPE: return 2;
        case W_HELIPAD: return 2;
        case W_SPILLWAY: case W_EAST_PINE: return 2;
        case W_BOUNTY: return 1;
        case W_HOUNDS:
        case W_GLACIER_ELITES: return 3;
        default: return 1;
    }
}
static Enemy& put_enemy(EnemyType type, float x, float y, int variant, int fxColor) {
    if(g.route.active) {
        if(g.waveStep>0 || type==ET_SNIPER || type==ET_TURRET) {
            x=clampX(g.arenaR-frandRange(36,196));
            y=clampY(y);
        }
        for(int k=0;k<14 && (collides_props(x,y,14)||dist2(x,y,g.playerX,g.playerY)<70);k++){
            x=clampX(g.arenaR-frandRange(25,194));y=frandRange(g.arenaT+22,g.arenaB-22);
        }
    }
    Enemy& e = spawn_enemy(type, x, y, variant, false);
    Fx r = makeFx(FXK_RING, e.x, e.y, 0.45f, fxColor, e.radius * 2.6f + 12.0f); r.z = 6.0f; add_fx(r);
    add_burst(e.x, e.y, 6, fxColor, 90.0f, 0.45f, 1, -30.0f);
    return e;
}
static void spawn_wave_step(int waveId, int step) {
    float x, y;
    switch (waveId) {
        case W_SPILLWAY: {
            for (int i=0;i<2;i++) {
                pick_spawn_pos(i==0,x,y);
                put_enemy(step ? ET_HEAVY : ET_MUTANT,x,y,step,0xFFA467);
            }
            for (int i=0;i<3;i++) {
                pick_spawn_pos(i!=0,x,y);
                put_enemy(i==2 ? ET_REDSCARF : ET_MERC,x,y,1,0xFF525A);
            }
            break;
        }
        case W_BOUNTY:
            for (int i=0;i<3;i++) {
                pick_spawn_pos(i==0,x,y);
                Enemy& hunter=put_enemy(i==0 ? ET_SNIPER : ET_REDSCARF,x,y,1,0xE5AF66);
                hunter.name=u8"赏金猎人"; hunter.hp=hunter.maxHp=i==0 ? 104 : 142;
            }
            break;
        case W_EAST_PINE:
            for (int i=0;i<5+step;i++) {
                pick_spawn_pos(i%2==0,x,y);
                put_enemy(i==0 ? ET_SNIPER : ET_REDSCARF,x,y,i==1 || (step && i==4),0xFF7C38);
            }
            break;
        case W_HOUNDS:
            for (int i = 0; i < 6 + step * 2; ++i) {
                pick_spawn_pos(i % 2 == 0, x, y);
                Enemy& h = put_enemy(ET_DEADPOOL, x, y, 3, 0xBE6CF4);
                h.name = u8"暗影猎犬"; h.hp = h.maxHp = (h.id % 3 == 0 ? 65 : 40) + step * 4;
                h.speed = 74 + 5 * step; h.dmg = 9;
            }
            break;
        case W_TUTORIAL:
            if (step == 0) {
                for (int i = 0; i < 5; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_DEADPOOL, x, y, i == 4 ? 1 : 0, 0x9A7AFF); }
            } else {
                for (int i = 0; i < 3; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_DEADPOOL, x, y, 0, 0x9A7AFF); }
                for (int i = 0; i < 2; i++) { pick_spawn_pos(false, x, y); put_enemy(ET_MUTANT, x, y, 0, 0xFF6AA8); }
                pick_spawn_pos(true, x, y); put_enemy(ET_DEADPOOL, x, y, 1, 0x9A7AFF);
                pick_spawn_pos(true, x, y); put_enemy(ET_DEADPOOL, x, y, 0, 0x9A7AFF);
            }
            break;
        case W_PROLOGUE_2:
            if (step == 0) {
                for (int i = 0; i < 6; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_DEADPOOL, x, y, i == 3 ? 1 : (i == 5 ? 2 : 0), 0xFF6A5A); }
                for (int i = 0; i < 3; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_MUTANT, x, y, 0, 0xFF5A9A); }
            } else {
                for (int i = 0; i < 6; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_DEADPOOL, x, y, i % 2, 0xFF6A5A); }
                for (int i = 0; i < 2; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_MUTANT, x, y, 0, 0xFF5A9A); }
                pick_spawn_pos(false, x, y); put_enemy(ET_DEADPOOL, x, y, 0, 0xFF6A5A);
                pick_spawn_pos(false, x, y); put_enemy(ET_DEADPOOL, x, y, 2, 0xFF6A5A);
            }
            break;
        case W_MERC_OUTER:
            if (step == 0) {
                for (int i = 0; i < 4; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_MERC, x, y, i % 2, 0xFFD45A); }
                put_enemy(ET_SNIPER, clampX(ARENA_X + 180.0f), 262.0f, 0, 0xFF5A4A);
                put_enemy(ET_SNIPER, clampX(ARENA_X + 178.0f), 320.0f, 0, 0xFF5A4A);
                pick_spawn_pos(false, x, y); put_enemy(ET_MERC, x, y, 0, 0xFFD45A);
                pick_spawn_pos(false, x, y); put_enemy(ET_MERC, x, y, 1, 0xFFD45A);
            } else {
                for (int i = 0; i < 3; i++) { pick_spawn_pos(false, x, y); put_enemy(ET_MERC, x, y, i == 2 ? 1 : 0, 0xFFD45A); }
                put_enemy(ET_SNIPER, clampX(ARENA_X + 170.0f), 270.0f, 0, 0xFF5A4A);
                pick_spawn_pos(false, x, y); put_enemy(ET_MERC, x, y, 1, 0xFFD45A);
                pick_spawn_pos(true, x, y); put_enemy(ET_MERC, x, y, 0, 0xFFD45A);
            }
            break;
        case W_HALL_HORDE:
            if (step == 0) {
                for (int i = 0; i < 10; i++) { pick_spawn_pos(i % 3 != 0, x, y); put_enemy(ET_DEADPOOL, x, y, i == 2 || i == 7 ? 1 : 0, 0xB08CFF); }
            } else if (step == 1) {
                for (int i = 0; i < 11; i++) { pick_spawn_pos(i % 4 != 0, x, y); put_enemy(ET_DEADPOOL, x, y, i % 3 == 0 ? 1 : 0, 0xB08CFF); }
                pick_spawn_pos(false, x, y); put_enemy(ET_MUTANT, x, y, 0, 0xFF6AA8);
            } else {
                for (int i = 0; i < 10; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_DEADPOOL, x, y, i % 3 == 1 ? 2 : 0, 0xB08CFF); }
                for (int i = 0; i < 2; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_MUTANT, x, y, 0, 0xFF6AA8); }
            }
            break;
        case W_HALL_TURRETS:
            if (step == 0) {
                put_enemy(ET_TURRET, ARENA_X + 140.0f, 258.0f, 0, 0xFFB050);
                put_enemy(ET_TURRET, ARENA_X + 146.0f, 292.0f, 1, 0xFFB050);
                put_enemy(ET_TURRET, ARENA_X + 140.0f, 326.0f, 0, 0xFFB050);
                for (int i = 0; i < 5; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_MERC, x, y, i % 2, 0xFFD45A); }
            } else {
                put_enemy(ET_TURRET, ARENA_X + 172.0f, 266.0f, 1, 0xFFB050);
                put_enemy(ET_TURRET, ARENA_X + 172.0f, 298.0f, 0, 0xFFB050);
                put_enemy(ET_TURRET, ARENA_X + 172.0f, 330.0f, 1, 0xFFB050);
                for (int i = 0; i < 3; i++) { pick_spawn_pos(false, x, y); put_enemy(ET_MERC, x, y, i == 1 ? 1 : 0, 0xFFD45A); }
                pick_spawn_pos(true, x, y); put_enemy(ET_MERC, x, y, 1, 0xFFD45A);
            }
            break;
        case W_HEAVY_1:
            if (step == 0) {
                for (int i = 0; i < 4; i++) { pick_spawn_pos(i != 1, x, y); put_enemy(ET_HEAVY, x, y, i == 3 ? 1 : 0, 0xFF8A5A); }
                for (int i = 0; i < 4; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_DEADPOOL, x, y, i % 2, 0xB08CFF); }
            } else {
                for (int i = 0; i < 3; i++) { pick_spawn_pos(false, x, y); put_enemy(ET_HEAVY, x, y, i == 2 ? 1 : 0, 0xFF8A5A); }
                for (int i = 0; i < 2; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_MUTANT, x, y, 0, 0xFF6AA8); }
                for (int i = 0; i < 3; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_DEADPOOL, x, y, i % 2, 0xB08CFF); }
            }
            break;
        case W_HEAVY_2:
            if (step == 0) {
                for (int i = 0; i < 5; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_HEAVY, x, y, i >= 3 ? 1 : 0, 0xFF8A5A); }
                for (int i = 0; i < 5; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_DEADPOOL, x, y, i % 2, 0xB08CFF); }
            } else {
                for (int i = 0; i < 3; i++) { pick_spawn_pos(false, x, y); put_enemy(ET_HEAVY, x, y, i == 0 ? 1 : 0, 0xFF8A5A); }
                for (int i = 0; i < 2; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_MUTANT, x, y, 0, 0xFF6AA8); }
                for (int i = 0; i < 3; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_DEADPOOL, x, y, i % 2, 0xB08CFF); }
            }
            break;
        case W_IRON_ALLEY:
            if (step == 0) {
                for (int i = 0; i < 3; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_MERC, x, y, 0, 0xFFD45A); }
                pick_spawn_pos(false, x, y); put_enemy(ET_MERC, x, y, 1, 0xFFD45A);
            } else if (step == 1) {
                for (int i = 0; i < 4; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_MERC, x, y, i % 2, 0xFFD45A); }
                put_enemy(ET_SNIPER, clampX(ARENA_X + 170.0f), 268.0f, 0, 0xFF5A4A);
            } else {
                pick_spawn_pos(false, x, y); put_enemy(ET_HEAVY, x, y, 0, 0xFF8A5A);
                for (int i = 0; i < 2; i++) { pick_spawn_pos(i == 0, x, y); put_enemy(ET_MERC, x, y, 0, 0xFFD45A); }
                put_enemy(ET_SNIPER, clampX(ARENA_X + 172.0f), 292.0f, 0, 0xFF5A4A);
            }
            break;
        case W_LIGHT_25:
            for (int i = 0; i < 5; i++) {
                pick_spawn_pos(true, x, y);
                put_enemy(ET_REDSCARF, x, y, i >= 3 ? 1 : 0, 0xFF6A7A);
            }
            break;
        case W_LIGHT_28:
            if (step == 0) {
                for (int i = 0; i < 4; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_REDSCARF, x, y, 0, 0xFF6A7A); }
            } else if (step == 1) {
                for (int i = 0; i < 4; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_REDSCARF, x, y, i == 3 ? 1 : 0, 0xFF6A7A); }
            } else {
                for (int i = 0; i < 4; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_REDSCARF, x, y, i == 3 ? 1 : 0, 0xFF6A7A); }
            }
            break;
        case W_DARK_11:
            if (step == 0) {
                for (int i = 0; i < 10; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_DEADPOOL, x, y, i % 3 == 1 ? 1 : 0, 0x9A7AFF); }
            } else if (step == 1) {
                for (int i = 0; i < 8; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_DEADPOOL, x, y, i % 3 == 1 ? 1 : 0, 0x9A7AFF); }
                for (int i = 0; i < 2; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_MUTANT, x, y, 0, 0xFF6AA8); }
            } else {
                for (int i = 0; i < 2; i++) { pick_spawn_pos(false, x, y); put_enemy(ET_HEAVY, x, y, i == 1 ? 1 : 0, 0xFF8A5A); }
                for (int i = 0; i < 4; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_DEADPOOL, x, y, i % 2 ? 2 : 0, 0x9A7AFF); }
            }
            break;
        case W_DARK_22:
            for (int i = 0; i < 3; i++) { pick_spawn_pos(i != 1, x, y); put_enemy(ET_POISON, x, y, i == 2 ? 1 : 0, 0x8AE0B0); }
            for (int i = 0; i < 2; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_MUTANT, x, y, 0, 0x8AE0B0); }
            break;
        case W_MANOR_ESCAPE:
            if (step == 0) {
                for (int i = 0; i < 4; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_REDSCARF, x, y, i == 3 ? 1 : 0, 0xFF6A7A); }
                for (int i = 0; i < 2; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_MERC, x, y, i, 0xFFD45A); }
            } else {
                for (int i = 0; i < 3; i++) { pick_spawn_pos(false, x, y); put_enemy(ET_REDSCARF, x, y, i == 2 ? 1 : 0, 0xFF6A7A); }
                for (int i = 0; i < 2; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_MERC, x, y, i, 0xFFD45A); }
                put_enemy(ET_SNIPER, clampX(ARENA_X + 170.0f), 280.0f, 0, 0xFF5A4A);
            }
            break;
        case W_HELIPAD:
            if (step == 0) {
                for (int i = 0; i < 4; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_MERC, x, y, i >= 2 ? 1 : 0, 0xFFD45A); }
                for (int i = 0; i < 2; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_SNIPER, x, y, 0, 0xFF5A4A); }
                for (int i = 0; i < 2; i++) { pick_spawn_pos(false, x, y); put_enemy(ET_REDSCARF, x, y, 0, 0xFF6A7A); }
            } else {
                for (int i = 0; i < 3; i++) { pick_spawn_pos(false, x, y); put_enemy(ET_REDSCARF, x, y, i == 2 ? 1 : 0, 0xFF6A7A); }
                for (int i = 0; i < 2; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_MERC, x, y, 0, 0xFFD45A); }
            }
            break;
        case W_GLACIER_ELITES:
            if (step == 0) {
                for (int i = 0; i < 4; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_REDSCARF, x, y, i == 3 ? 1 : 0, 0xFF6A8A); }
                put_enemy(ET_SNIPER, clampX(ARENA_X + 175.0f), 270.0f, 0, 0xFFD45A);
            } else if (step == 1) {
                for (int i = 0; i < 4; i++) { pick_spawn_pos(i % 2 == 0, x, y); put_enemy(ET_REDSCARF, x, y, i == 3 ? 1 : 0, 0xFF6A8A); }
                pick_spawn_pos(false, x, y); put_enemy(ET_MERC, x, y, 1, 0xFFD45A);
            } else {
                for (int i = 0; i < 2; i++) { pick_spawn_pos(true, x, y); put_enemy(ET_REDSCARF, x, y, 0, 0xFF6A8A); }
                put_enemy(ET_SNIPER, clampX(ARENA_X + 172.0f), 292.0f, 0, 0xFFD45A);
                pick_spawn_pos(false, x, y); put_enemy(ET_MERC, x, y, 0, 0xFFD45A);
            }
            break;
        default: break;
    }
    if(g.route.active) route_voice(waveId,step);
}
void spawn_wave_now(int waveId) {
    g.waveId = waveId; g.waveSpawned = true; g.waveStep = 0;
    spawn_wave_step(waveId, 0);
}

// ============================ Boss ============================
static void boss_orbs(float ox, float oy, int count, float baseAng, float spread, float speed, float dmg, ProjKind kind, int color) {
    if (count <= 0) return;
    count=std::max(1,int(roundf(count*ENEMY_BULLET_COUNT_MUL)));
    float radius = (kind == PK_ENEMY_FIRE) ? 10.0f : ((kind == PK_ENEMY_BULLET) ? 5.0f : ((kind == PK_ENEMY_SPEAR) ? 8.5f : 7.0f));
    for (int i = 0; i < count; i++) {
        float a;
        if (spread >= 6.0f) a = baseAng + (float)i / (float)count * 6.28318f;
        else a = baseAng + (count > 1 ? ((float)i / (float)(count - 1) - 0.5f) * spread : 0.0f);
        Projectile p; p.fromPlayer = false; p.kind = kind; p.x = ox; p.y = oy; p.z = 26.0f;
        p.vx = cosf(a) * speed; p.vy = sinf(a) * speed; p.radius = radius; p.dmg = dmg; p.ttl = 6.0f; p.color = color;
        add_projectile(p);
    }
}
static void boss_zone(ZoneKind kind, float x, float y, float radius, float ttl, float interval, float dmg, float pull, float delay, int color) {
    Zone z; z.fromPlayer = false; z.kind = kind; z.x = clampX(x); z.y = clampY(y); z.radius = radius; z.ttl = ttl; z.age = 0;
    z.interval = interval; z.tickT = interval * 0.65f; z.dmg = dmg; z.pull = pull; z.delay = delay; z.color = color; add_zone(z);
}
static int pick_boss_act(Enemy& e) {
    int idx = e.patIdx++;
    switch (e.phaseId) {
        case BOSS_WYVERN: {
            static const int pat[6] = {10, 11, 10, 12, 11, 10};
            int a = pat[idx % 6];
            if (a == 12 && e.addsCount >= 2) a = 11;
            return a;
        }
        case BOSS_ZHANG_1: { static const int pat[3] = {20, 21, 22}; return pat[idx % 3]; }
        case BOSS_ZHANG_2: { static const int pat[5] = {20, 22, 21, 20, 21}; return pat[idx % 5]; }
        case BOSS_REN_1: { static const int pat[3] = {0, 1, 2}; return pat[idx % 3]; }
        case BOSS_REN_2: { static const int pat[4] = {3, 4, 0, 5}; return pat[idx % 4]; }
        case BOSS_REN_3: { static const int pat[4] = {6, 7, 0, 8}; return pat[idx % 4]; }
        case BOSS_REN_4: { static const int pat[6] = {6, 3, 4, 7, 5, 8}; return pat[idx % 6]; }
        case BOSS_OPTIC_GUARD: { static const int pat[5] = {13, 20, 21, 22, 13}; return pat[idx % 5]; }
        case BOSS_BLIND_BEAST: { static const int pat[4] = {16, 22, 16, 20}; return pat[idx % 4]; }
        case BOSS_ZHANG_CAVE: { static const int pat[5] = {13, 20, 21, 22, 17}; return pat[idx % 5]; }
        case BOSS_ZHANG_GLACIER: { static const int pat[6] = {13, 17, 20, 22, 21, 13}; return pat[idx % 6]; }
        case BOSS_LINLI_1: { static const int pat[5] = {14, 13, 15, 14, 22}; return pat[idx % 5]; }
        case BOSS_LINLI_2: { static const int pat[6] = {14, 18, 15, 19, 16, 13}; return pat[idx % 6]; }
        default: return 0;
    }
}
static void setup_boss_act(Enemy& e, int act) {
    e.act = act; e.actStep = 0; e.actT = 0.0f; e.stateT = 0.0f;
    e.aimX = clampX(g.playerX); e.aimY = clampY(g.playerY);
    float cx = e.aimX, cy = e.aimY;
    switch (act) {
        case 0: {
            float rad = (e.phaseId == BOSS_REN_4) ? 162.0f : 146.0f;
            boss_zone(ZK_GRAVITY, cx, cy, rad, 3.3f, 0.55f, e.phaseId == BOSS_REN_4 ? 7.0f : 6.0f, 112.0f, 0.0f, 0xB88CFF);
            Fx w = makeFx(FXK_CIRCLE_WARN, cx, cy, 0.6f, 0xB88CFF, rad); w.z = 5; add_fx(w);
            break;
        }
        case 1: {
            float base = atan2f((cy - e.y) * 1.1f, cx - e.x);
            for (int i = -1; i <= 1; i++) {
                float a = base + i * 0.28f;
                fx_linewarn(e.x - 12.0f, e.y, e.x - 12.0f + cosf(a) * 260.0f, e.y + sinf(a) * 260.0f * 0.72f, 0.55f, 0xFF7A8A, 3.0f);
            }
            break;
        }
        case 2: case 22: {
            Fx w = makeFx(FXK_CIRCLE_WARN, cx, cy, act == 2 ? 0.72f : 0.72f, act == 2 ? 0xFF8A7A : 0xFF6A7A, act == 2 ? 72.0f : 60.0f);
            w.z = 5; add_fx(w); break;
        }
        case 3: {
            float sx = e.x - 20.0f, sy = e.y - 6.0f;
            float dx = cx - sx, dy = cy - sy; float dl = std::max(0.01f, sqrtf(dx * dx + dy * dy));
            e.vx = dx / dl; e.vy = dy / dl;
            fx_linewarn(sx, sy, sx + e.vx * 560.0f, sy + e.vy * 560.0f, 0.95f, 0xFFF0C0, 28.0f);
            break;
        }
        case 4: {
            for (int i = 0; i < 5; i++) {
                float zx = clampX(cx + frandRange(-95.0f, 95.0f)), zy = clampY(cy + frandRange(-30.0f, 30.0f));
                boss_zone(ZK_FIRE_RAIN, zx, zy, 30.0f, 4.0f, 0.5f, 11.0f, 0.0f, 0.9f + i * 0.08f + frandRange(0.0f, 0.2f), 0xFFB060);
                Fx w = makeFx(FXK_CIRCLE_WARN, zx, zy, 0.9f + i * 0.08f, 0xFF9A5A, 30.0f); w.z = 5; add_fx(w);
            }
            break;
        }
        case 5: case 8: {
            Fx r = makeFx(FXK_RING, e.x, e.y, 0.55f, 0xC88CFF, 85.0f); r.z = 6; add_fx(r);
            break;
        }
        case 6: {
            cx = clampX(cx); cy = clampY(cy); e.aimX = cx; e.aimY = cy;
            fx_linewarn(cx, FLOOR_MIN_Y - 40.0f, cx, FLOOR_MAX_Y + 44.0f, 0.9f, 0xFF4A5A, 4.0f);
            fx_linewarn(ARENA_X - 235.0f, cy, ARENA_X + 235.0f, cy, 0.9f, 0xFF4A5A, 4.0f);
            float ux = cosf(0.62f), uy = sinf(0.62f) * 0.62f;
            fx_linewarn(cx - ux * 300.0f, cy - uy * 300.0f, cx + ux * 300.0f, cy + uy * 300.0f, 0.9f, 0xFF4A5A, 4.0f);
            fx_linewarn(cx - ux * 300.0f, cy + uy * 300.0f, cx + ux * 300.0f, cy - uy * 300.0f, 0.9f, 0xFF4A5A, 4.0f);
            break;
        }
        case 7: {
            Fx r = makeFx(FXK_RING, e.x, e.y, 0.45f, 0xFF6A7A, 70.0f); r.z = 6; add_fx(r);
            break;
        }
        case 10: {
            Fx r = makeFx(FXK_RING, e.x - 24.0f, e.y - 6.0f, 0.5f, 0xFF9A3C, 42.0f); r.z = 10; add_fx(r);
            break;
        }
        case 11: {
            Fx w = makeFx(FXK_CIRCLE_WARN, cx, cy, 0.85f, 0xFF9A5A, 66.0f); w.z = 5; add_fx(w);
            break;
        }
        case 12: {
            Fx r = makeFx(FXK_RING, e.x, e.y, 0.5f, 0xFF6A9A, 66.0f); r.z = 6; add_fx(r);
            break;
        }
        case 20: {
            Fx w = makeFx(FXK_CIRCLE_WARN, cx, cy, 0.65f, 0xFF6A7A, 54.0f); w.z = 5; add_fx(w);
            break;
        }
        case 21: {
            Fx r = makeFx(FXK_RING, e.x, e.y, 0.4f, 0xFF6A7A, 50.0f); r.z = 6; add_fx(r);
            break;
        }
        case 13: {
            uint32_t col = (e.phaseId == BOSS_ZHANG_CAVE || e.phaseId == BOSS_ZHANG_GLACIER) ? 0xFFD87A : 0x9FE8FF;
            Fx w = makeFx(FXK_CIRCLE_WARN, cx, cy, 0.56f, col, 58.0f); w.z = 5; add_fx(w);
            break;
        }
        case 14: {
            Fx w = makeFx(FXK_CIRCLE_WARN, cx, cy, 0.72f, 0x8AE8FF, 45.0f); w.z = 5; add_fx(w);
            break;
        }
        case 15: {
            Fx r = makeFx(FXK_RING, e.x, e.y, 0.55f, 0x8AE8FF, 78.0f); r.z = 6; add_fx(r);
            break;
        }
        case 16: {
            Fx w = makeFx(FXK_CIRCLE_WARN, cx, cy, 0.85f, 0xC8B8A8, 92.0f); w.z = 5; add_fx(w);
            break;
        }
        case 17: {
            Fx w = makeFx(FXK_CIRCLE_WARN, cx, cy, 0.40f, 0xFFD87A, 56.0f); w.z = 5; add_fx(w);
            break;
        }
        case 18: {
            float sx = e.x, sy = e.y, dx = cx - sx, dy = cy - sy; float dl = std::max(0.01f, sqrtf(dx * dx + dy * dy));
            float ux = dx / dl, uy = dy / dl;
            for (int k = -1; k <= 1; k++) {
                float a = atan2f(uy, ux) + k * 0.22f;
                float lx = cosf(a), ly = sinf(a);
                fx_linewarn(sx, sy, sx + lx * 620.0f, sy + ly * 620.0f, 0.65f, 0x8AE8FF, 20.0f);
            }
            break;
        }
        case 19: {
            Fx w = makeFx(FXK_CIRCLE_WARN, cx, cy, 0.88f, 0xFFE08A, 100.0f); w.z = 5; add_fx(w);
            Fx r = makeFx(FXK_RING, e.x, e.y, 0.6f, 0xFFD070, 110.0f); r.z = 6; add_fx(r);
            break;
        }
        default: break;
    }
}
void start_boss(Enemy& e, int phaseId) {
    e.phaseId = phaseId; e.boss = true; e.act = -1; e.actStep = 0; e.actT = 0.0f;
    e.attackCd = 0.85f; e.patIdx = 0; e.state = 0; e.stateT = 0.0f; e.addsCount = 0; e.aimX = g.playerX; e.aimY = g.playerY;
    e.barrageCd = 0.5f; e.barrageCount = 0;
}
// 鸣啸锁定桥面的一条横带，第二拍改为纵向。残王重放上一次落点。
// 预警跟随敌人时间，时间零期间不会先于攻击消失。
static void update_interlude_boss(Enemy& e, float dt) {
    const bool ruler = e.phaseId == BOSS_HUO;
    const bool wounded = e.hp < e.maxHp * 0.5f;
    e.facing = g.playerX >= e.x ? 1 : -1;
    if (e.act < 0) {
        float target = ARENA_X + (ruler ? 104.0f * sinf(e.animT * 1.8f) : 55.0f);
        e.x = clampX(lerpf(e.x, target, dt * 1.65f));
        e.y = clampY(lerpf(e.y, 206 + 62 * cosf(e.animT * 1.3f), dt * 1.4f));
        e.attackCd -= .88f*dt;
        if (e.attackCd > 0) return;
        e.act = e.patIdx++ % 3;
        e.rewindX = e.aimX; e.rewindY = e.aimY;
        e.aimX = g.playerX; e.aimY = g.playerY;
        e.actT = 0;
        e.windupT = ruler ? 0.70f : 0.87f;
        audio_sfx(SFX_SKILL);
    }
    e.actT += dt;
    if (e.actT < e.windupT) return;
    if (ruler) {
        bool vertical = e.act == 1;
        float gap = vertical ? fabsf(g.playerX - e.aimX) : fabsf(g.playerY - e.aimY);
        if (gap <= 17) take_damage(16, e.x);
        if (vertical) fx_beam(e.aimX,g.arenaT,e.aimX,g.arenaB,0.22f,0xB3EFFF,7);
        else fx_beam(g.arenaL,e.aimY,g.arenaR,e.aimY,0.22f,0xB3EFFF,7);
        if (e.act == 2) enemy_ring(e.x,e.y,wounded ? 15 : 11,e.animT,175,5,8,0x9DCAFF);
        else {
            float angle = atan2f((e.aimY-e.y)/0.78f, e.aimX-e.x);
            for (int i = -2; i <= 2; ++i)
                enemy_shot(e.x,e.y,angle+i*0.23f,285,4,9,0xC8EFFF,PK_ENEMY_BULLET,3);
        }
    } else {
        auto strike = [&](float x, float y) {
            fx_pillar(x,y,0.38f,0xFF475F,36);
            fx_ring(x,y,0.28f,0xFFB872,39);
            if (dist2(g.playerX,g.playerY,x,y) <= 39) take_damage(19,x);
        };
        strike(e.aimX,e.aimY);
        if (e.patIdx > 1) strike(e.rewindX,e.rewindY);
        enemy_ring(e.x,e.y,wounded ? 16 : 12,e.patIdx * 0.29f,190,5,9,0xFF5868);
        if (e.act == 2) enemy_ring(e.aimX,e.aimY,9,0.3f,130,4,7,0xFFB772);
    }
    audio_sfx(SFX_BOOM);
    g.shake = std::max(g.shake,0.32f);
    e.act = -1;
    e.attackCd = wounded ? 0.57f : 0.94f;
}
void update_boss(Enemy& e, float edt) {
    if (e.phaseId == BOSS_HUO || e.phaseId == BOSS_REMNANT) {
        update_interlude_boss(e, edt);
        return;
    }
    auto finishAct = [&](float cd) {
        e.act = -1; e.actStep = 0; e.actT = 0.0f;
        cd *= g.stageIdx>=MANOR ? .62f : g.stageIdx>=TOWERS ? .68f : .74f;
        if (e.phaseId == BOSS_REN_4) cd *= 0.78f;
        e.attackCd = cd;
    };
    if (e.act < 0) {
        if (e.attackCd > 0.0f) e.attackCd -= edt * ENEMY_ATK_RATE;
        // 缓慢移动
        if (e.phaseId == BOSS_WYVERN || e.phaseId == BOSS_ZHANG_1 || e.phaseId == BOSS_ZHANG_2) {
            float hx = (e.phaseId == BOSS_WYVERN) ? ARENA_X + 86.0f : ARENA_X + 40.0f;
            float hy = 288.0f;
            e.x += (hx - e.x) * std::min(1.0f, edt * 0.9f);
            e.y += (hy - e.y) * std::min(1.0f, edt * 0.9f);
        } else {
            float dxp = g.playerX - e.x;
            if (fabsf(dxp) > 155.0f) e.x = clampX(e.x + (dxp > 0 ? 1.0f : -1.0f) * e.speed * 0.75f * edt);
            float dyp = g.playerY - e.y;
            if (fabsf(dyp) > 28.0f) e.y = clampY(e.y + (dyp > 0 ? 1.0f : -1.0f) * 14.0f * edt);
            e.x = clampf(e.x, ARENA_X - 90.0f, ARENA_X + 130.0f);
        }
        e.facing = g.playerX >= e.x ? 1.0f : -1.0f;
        // Boss 在招式间隙持续投放扇形 / 环形弹幕，形成真正的弹幕压力
        if (e.barrageCd > 0.0f) e.barrageCd -= edt * ENEMY_ATK_RATE;
        if (e.barrageCd <= 0.0f && g.state == GS_PLAY) {
            float base = atan2f((g.playerY - e.y) * 1.15f, g.playerX - e.x);
            int lvl = 1; int colA = 0xFFB070, colB = 0xFF6A7A;
            if (e.phaseId == BOSS_REN_4) lvl = 4; else if (e.phaseId == BOSS_REN_3) lvl = 3; else if (e.phaseId >= BOSS_REN_1) lvl = 2;
            if (e.phaseId >= BOSS_REN_1) { colA = 0xC88CFF; colB = 0xFFD070; }
            if (e.phaseId == BOSS_OPTIC_GUARD) { colA = 0x9FE8FF; colB = 0xFFFFFF; lvl = 1; }
            else if (e.phaseId == BOSS_BLIND_BEAST) { colA = 0xC8B8A8; colB = 0xFF8A5A; lvl = 1; }
            else if (e.phaseId == BOSS_ZHANG_CAVE) { colA = 0xFFD87A; colB = 0xFFF2C8; lvl = 2; }
            else if (e.phaseId == BOSS_ZHANG_GLACIER) { colA = 0xFFD87A; colB = 0x9FE8FF; lvl = 2; }
            else if (e.phaseId == BOSS_LINLI_1) { colA = 0x8AE8FF; colB = 0xD8F8FF; lvl = 2; }
            else if (e.phaseId == BOSS_LINLI_2) { colA = 0x8AE8FF; colB = 0xFFE08A; lvl = 3; }
            e.barrageCount++;
            if ((e.barrageCount & 1) == 1) {
                enemy_fan(e.x, e.y - 8.0f, base, 7 + lvl * 2, 0.96f + 0.04f * lvl, 186.0f + lvl * 7.0f, 4.8f, 4.4f + lvl * 0.25f, colA, PK_ENEMY_ORB);
            } else {
                int n = 12 + lvl * 3; float off = e.animT * 0.9f;
                enemy_ring(e.x, e.y - 8.0f, n, off, 150.0f + lvl * 7.0f, 4.5f, 4.2f + lvl * 0.25f, colB, PK_ENEMY_ORB);
                enemy_ring(e.x, e.y - 8.0f, n, off + 3.14159f / (float)n, 124.0f + lvl * 6.0f, 4.0f, 3.8f + lvl * 0.22f, colA, PK_ENEMY_BULLET);
            }
            Fx bb = makeFx(FXK_RING, e.x, e.y - 6.0f, 0.35f, colA, 70.0f); bb.z = 6.0f; add_fx(bb);
            g.shake = std::max(g.shake, 0.18f + lvl * 0.04f);
            e.barrageCd = (e.phaseId == BOSS_REN_4) ? 0.58f : 0.88f;
        }
        if(e.attackCd<=0&&g.state==GS_PLAY){
            int act=pick_boss_act(e);
#ifdef GOUZU_RAID
            if(raid::live&&e.type==ET_LINLI&&!e.gridLive()&&(act==18||act==19))act=17;
#endif
            setup_boss_act(e,act);
        }
        return;
    }
    e.actT += edt;
    float cx = clampX(e.aimX), cy = clampY(e.aimY);
    bool done = false; float cd = 1.15f;
    auto aimAng = [&](float ox, float oy) { return atan2f((cy - oy) * 1.15f, cx - ox); };
    switch (e.act) {
        case 0:
            if (e.actT >= 0.65f) { done = true; cd = 1.25f; }
            break;
        case 1:
            if (e.actT >= 0.55f && e.actStep == 0) {
                float base = aimAng(e.x - 12.0f, e.y);
                int n = (e.phaseId == BOSS_REN_4) ? 15 : 11;
                boss_orbs(e.x - 12.0f, e.y, n, base, 0.98f, 172.0f, 7.5f, PK_ENEMY_ORB, 0xC88CFF);
                Fx s = makeFx(FXK_SLASH, e.x - 16.0f, e.y, 0.35f, 0xFF8A9A, 86.0f); s.angle = base; s.arc = 1.8f; s.z = 18; add_fx(s);
                add_burst(e.x - 12.0f, e.y, 12, 0xC88CFF, 180.0f, 0.45f, 1, 20.0f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.36f) { done = true; cd = 1.1f; }
            break;
        case 2:
            if (e.actT >= 0.72f && e.actStep == 0) {
                Fx s = makeFx(FXK_STOMP_RING, cx, cy, 0.55f, 0xFF9A7A, 74.0f); s.z = 4; add_fx(s);
                fx_ring(cx, cy, 0.4f, 0xFFB07A, 72.0f);
                add_burst(cx, cy, 18, 0xFFB07A, 220.0f, 0.55f, 1, 60.0f);
                each_target([&]{if (dist2(g.playerX, g.playerY, cx, cy) < 78.0f) take_damage(e.phaseId == BOSS_REN_4 ? 18.0f : 16.0f, cx);});
                boss_orbs(cx, cy, 18, 0.0f, 6.28318f, 158.0f, 7.2f, PK_ENEMY_ORB, 0xFFB07A);
                boss_orbs(cx, cy, 12, 0.26f, 6.28318f, 190.0f, 6.5f, PK_ENEMY_BULLET, 0xFFD0A0);
                g.shake = std::max(g.shake, 0.5f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.32f) { done = true; cd = 1.15f; }
            break;
        case 3: {
            if (e.actT >= 0.95f && e.actStep == 0) {
                float sx = e.x - 20.0f, sy = e.y - 6.0f; float dx = e.vx, dy = e.vy;
                float ex = sx + dx * 560.0f, ey = sy + dy * 560.0f;
                each_target([&]{if (segment_dist(g.playerX, g.playerY, sx, sy, ex, ey) < 32.0f) take_damage(20.0f, sx);});
                fx_beam(sx, sy, ex, ey, 0.55f, 0xFFF6D8, 40.0f);
                fx_beam(sx, sy, ex, ey, 0.42f, 0xFFC070, 20.0f);
                Fx b = makeFx(FXK_BURST, sx, sy, 0.45f, 0xFFF6D8, 80.0f); b.z = 24; add_fx(b);
                for (int i = 1; i <= 5; i++) {
                    float t = (float)i / 5.5f;
                    boss_zone(ZK_BURNING_GROUND, sx + dx * 560.0f * t, sy + dy * 560.0f * t, 30.0f, 3.0f, 0.5f, 5.0f, 0.0f, 0.0f, 0xFFE0A0);
                }
                add_burst(sx + dx * 120.0f, sy + dy * 120.0f, 22, 0xFFF0D0, 260.0f, 0.65f, 1, 20.0f);
                g.shake = std::max(g.shake, 0.65f); g.flashWhite = std::max(g.flashWhite, 0.24f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.55f) { done = true; cd = 1.3f; }
            break;
        }
        case 4:
            if (e.actT >= 0.55f) { done = true; cd = 1.15f; }
            break;
        case 5:
            if (e.actT >= 0.35f && e.actStep == 0) {
                boss_orbs(e.x, e.y, 12, 0.0f, 6.28318f, 146.0f, 7.2f, PK_ENEMY_ORB, 0xC88CFF);
                boss_orbs(e.x, e.y, 12, 0.26f, 6.28318f, 178.0f, 7.2f, PK_ENEMY_ORB, 0xD8A0FF);
                boss_orbs(e.x, e.y, 8, 0.52f, 6.28318f, 205.0f, 6.5f, PK_ENEMY_BULLET, 0xFFE0A0);
                fx_ring(e.x, e.y, 0.45f, 0xC88CFF, 96.0f);
                g.shake = std::max(g.shake, 0.35f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.4f) { done = true; cd = 1.0f; }
            break;
        case 6:
            if (e.actT >= 0.9f && e.actStep == 0) {
                float ux = cosf(0.62f), uy = sinf(0.62f) * 0.62f;
                each_target([&]{
                bool hit = false;
                if (fabsf(g.playerX - e.aimX) < 18.0f) hit = true;
                if (fabsf(g.playerY - e.aimY) < 17.0f) hit = true;
                if (segment_dist(g.playerX, g.playerY, e.aimX - ux * 300.0f, e.aimY - uy * 300.0f, e.aimX + ux * 300.0f, e.aimY + uy * 300.0f) < 18.0f) hit = true;
                if (segment_dist(g.playerX, g.playerY, e.aimX - ux * 300.0f, e.aimY + uy * 300.0f, e.aimX + ux * 300.0f, e.aimY - uy * 300.0f) < 18.0f) hit = true;
                if (hit) take_damage(17.0f, e.aimX);
                });
                fx_beam(e.aimX, FLOOR_MIN_Y - 40.0f, e.aimX, FLOOR_MAX_Y + 44.0f, 0.38f, 0xFF5A6A, 6.5f);
                fx_beam(ARENA_X - 235.0f, e.aimY, ARENA_X + 235.0f, e.aimY, 0.38f, 0xFF5A6A, 6.5f);
                fx_beam(e.aimX - ux * 300.0f, e.aimY - uy * 300.0f, e.aimX + ux * 300.0f, e.aimY + uy * 300.0f, 0.38f, 0xFF5A6A, 6.5f);
                fx_beam(e.aimX - ux * 300.0f, e.aimY + uy * 300.0f, e.aimX + ux * 300.0f, e.aimY - uy * 300.0f, 0.38f, 0xFF5A6A, 6.5f);
                fx_ring(e.aimX, e.aimY, 0.45f, 0xFF6A7A, 86.0f);
                add_burst(e.aimX, e.aimY, 24, 0xFF7A8A, 260.0f, 0.55f, 1, 0.0f);
                fx_text((float)ARENA_X, 254.0f, u8"完全版 · 审判", 0xFF9AAA, 22.0f, 1.1f);
                g.shake = std::max(g.shake, 0.7f); g.flashWhite = std::max(g.flashWhite, 0.22f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.45f) { done = true; cd = 1.1f; }
            break;
        case 7:
            if (e.actT >= 0.4f && e.actStep == 0) {
                float ox = e.x - 16.0f, oy = e.y; float dx = cx - ox, dy = cy - oy; float dl = std::max(0.01f, sqrtf(dx * dx + dy * dy));
                for (int i = 0; i < 3; i++) {
                    Projectile p; p.fromPlayer = false; p.kind = PK_ENEMY_SPEAR; p.x = ox; p.y = oy; p.z = 24.0f;
                    p.vx = dx / dl * 430.0f; p.vy = dy / dl * 430.0f; p.radius = 8.5f; p.dmg = 12.0f; p.ttl = 4.5f; p.homing = 1.25f; p.color = 0xFF6A7A; p.delay = i * 0.14f;
                    add_projectile(p);
                }
                boss_orbs(ox, oy, 4, aimAng(ox, oy), 0.65f, 190.0f, 9.0f, PK_ENEMY_BULLET, 0xFFB07A);
                fx_ring(ox, oy, 0.35f, 0xFF6A7A, 56.0f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.45f) { done = true; cd = 1.15f; }
            break;
        case 8:
            if (e.actT >= 0.3f && e.actStep == 0) {
                for (int i = 0; i < 16; i++) {
                    float a = (float)i / 16.0f * 6.28318f + 0.12f * ((e.patIdx % 3));
                    float sp = (i % 2 == 0) ? 150.0f : 192.0f;
                    Projectile p; p.fromPlayer = false; p.kind = PK_ENEMY_ORB; p.x = e.x; p.y = e.y; p.z = 26.0f;
                    p.vx = cosf(a) * sp; p.vy = sinf(a) * sp; p.radius = 7.0f; p.dmg = 9.0f; p.ttl = 6.0f; p.color = (i % 2 == 0) ? 0xC88CFF : 0xFF8A9A;
                    add_projectile(p);
                }
                fx_ring(e.x, e.y, 0.5f, 0xC88CFF, 110.0f);
                g.shake = std::max(g.shake, 0.35f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.55f) { done = true; cd = 1.0f; }
            break;
        case 10:
            if (e.actT >= 0.25f && e.actStep == 0) {
                float ox = e.x - 26.0f, oy = e.y - 6.0f;
                int n = e.hp < e.maxHp * 0.5f ? 7 : 5;
                boss_orbs(ox, oy, n, aimAng(ox, oy), 1.18f, 172.0f, 10.0f, PK_ENEMY_FIRE, 0xFF9A3C);
                boss_zone(ZK_FIRE_RAIN, cx, cy, 34.0f, 4.0f, 0.5f, 11.0f, 0.0f, 0.85f, 0xFFB060);
                Fx w = makeFx(FXK_CIRCLE_WARN, cx, cy, 0.85f, 0xFF9A5A, 34.0f); w.z = 5; add_fx(w);
                Fx b = makeFx(FXK_BURST, ox, oy, 0.35f, 0xFF9A3C, 36.0f); b.z = 24; add_fx(b);
                add_burst(ox, oy, 12, 0xFFA040, 170.0f, 0.45f, 1, 20.0f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.45f) { done = true; cd = 1.3f; }
            break;
        case 11:
            if (e.actT >= 0.85f && e.actStep == 0) {
                e.x = clampX(cx); e.y = clampY(cy);
                Fx s = makeFx(FXK_SLASH, cx, cy, 0.38f, 0xFF9A5A, 76.0f); s.angle = 1.2f; s.arc = 2.4f; s.z = 18; add_fx(s);
                Fx s2 = makeFx(FXK_SLASH, cx, cy, 0.42f, 0xFFD070, 70.0f); s2.angle = -1.4f; s2.arc = 2.2f; s2.z = 18; add_fx(s2);
                Fx st = makeFx(FXK_STOMP_RING, cx, cy, 0.55f, 0xFF9A5A, 82.0f); st.z = 4; add_fx(st);
                fx_ring(cx, cy, 0.45f, 0xFFB07A, 82.0f);
                add_burst(cx, cy, 24, 0xFFA050, 250.0f, 0.55f, 1, 50.0f);
                if (dist2(g.playerX, g.playerY, cx, cy) < 74.0f) take_damage(15.0f, cx);
                boss_orbs(cx, cy, 10, 0.0f, 6.28318f, 152.0f, 9.0f, PK_ENEMY_ORB, 0xFFB07A);
                g.shake = std::max(g.shake, 0.7f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.45f) { done = true; cd = 1.25f; }
            break;
        case 12:
            if (e.actT >= 0.2f && e.actStep == 0) {
                int count = (e.hp < e.maxHp * 0.5f) ? 3 : 2;
                e.addsCount++; e.actStep = 1; e.actT = 0.0f;
                float bx = e.x, by = e.y;
                for (int i = 0; i < count; i++) {
                    float sx = clampX(bx + (i % 2 == 0 ? -1.0f : 1.0f) * (46.0f + i * 20.0f));
                    float sy = clampY(by + frandRange(-26.0f, 26.0f));
                    put_enemy(i == count - 1 && count == 3 ? ET_MUTANT : ET_DEADPOOL, sx, sy, i == count - 1 && count == 3 ? 0 : 1, 0xFF6A9A);
                }
                return; // e 引用可能因 vector 扩容失效，本帧到此为止
            } else if (e.actStep == 1 && e.actT > 0.4f) { done = true; cd = 1.35f; }
            break;
        case 20:
            if (e.actT >= 0.65f && e.actStep == 0) {
                e.x = clampX(g.playerX + (g.playerX < ARENA_X ? 36.0f : -36.0f)); e.y = clampY(g.playerY);
                Fx s = makeFx(FXK_SLASH, e.x, e.y, 0.3f, 0xFF6A7A, 62.0f); s.angle = 1.2f; s.arc = 2.2f; s.z = 16; add_fx(s);
                each_target([&]{if (dist2(g.playerX, g.playerY, e.x, e.y) < 66.0f) take_damage(15.0f, e.x);});
                add_burst(e.x, e.y, 12, 0xFF7A8A, 180.0f, 0.45f, 1, 20.0f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.4f) { done = true; cd = 0.9f; }
            break;
        case 21:
            if (e.actT >= 0.32f && e.actStep == 0) {
                boss_orbs(e.x, e.y, 5, aimAng(e.x, e.y), 0.72f, 195.0f, 9.0f, PK_ENEMY_BULLET, 0xFFD45A);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.45f) { done = true; cd = 0.95f; }
            break;
        case 22:
            if (e.actT >= 0.72f && e.actStep == 0) {
                e.x = clampX(cx); e.y = clampY(cy);
                Fx st = makeFx(FXK_STOMP_RING, cx, cy, 0.5f, 0xFF6A7A, 66.0f); st.z = 4; add_fx(st);
                each_target([&]{if (dist2(g.playerX, g.playerY, cx, cy) < 66.0f) take_damage(15.0f, cx);});
                boss_orbs(cx, cy, 8, 0.0f, 6.28318f, 162.0f, 9.0f, PK_ENEMY_ORB, 0xFF8A7A);
                add_burst(cx, cy, 16, 0xFF8A7A, 210.0f, 0.5f, 1, 40.0f);
                g.shake = std::max(g.shake, 0.5f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.45f) { done = true; cd = 1.0f; }
            break;
        case 13:
            if (e.actT >= 0.56f && e.actStep == 0) {
                bool zhang = (e.phaseId == BOSS_ZHANG_CAVE || e.phaseId == BOSS_ZHANG_GLACIER);
                uint32_t col = zhang ? 0xFFD87A : 0x9FE8FF;
                e.x = clampX(cx + (e.x < cx ? -26.0f : 26.0f)); e.y = clampY(cy);
                Fx s = makeFx(FXK_SLASH, cx, cy, 0.34f, col, 72.0f); s.angle = (e.x < cx ? 0.0f : 3.14159f); s.arc = 2.2f; s.z = 18; add_fx(s);
                Fx s2 = makeFx(FXK_SLASH, cx, cy, 0.38f, 0xFFFFFF, 62.0f); s2.angle = (e.x < cx ? 0.4f : 2.74f); s2.arc = 1.8f; s2.z = 18; add_fx(s2);
                each_target([&]{if (dist2(g.playerX, g.playerY, cx, cy) < 72.0f) take_damage(e.phaseId >= BOSS_ZHANG_CAVE ? 16.0f : 14.0f, cx);});
                boss_orbs(cx, cy, 8, 0.0f, 6.28318f, 176.0f, e.phaseId >= BOSS_ZHANG_CAVE ? 8.0f : 7.0f, PK_ENEMY_BULLET, col);
                add_burst(cx, cy, 18, col, 220.0f, 0.45f, 1, 20.0f);
                g.shake = std::max(g.shake, 0.38f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.34f) { done = true; cd = 1.15f; }
            break;
        case 14:
            if (e.actT >= 0.72f && e.actStep == 0) {
                Fx l = makeFx(FXK_LIGHTNING, cx, 46.0f, 0.34f, 0x8AE8FF, 16.0f); l.x2 = cx; l.y2 = cy; add_fx(l);
                fx_beam(cx, 50.0f, cx, cy, 0.28f, 0x8AE8FF, 11.0f);
                fx_beam(cx, 50.0f, cx, cy, 0.22f, 0xFFFFFF, 3.5f);
                fx_ring(cx, cy, 0.38f, 0x8AE8FF, 56.0f);
                each_target([&]{if (dist2(g.playerX, g.playerY, cx, cy) < 46.0f) take_damage(e.phaseId == BOSS_LINLI_2 ? 19.0f : 17.0f, cx);});
                boss_orbs(cx, cy, 10, 0.0f, 6.28318f, 158.0f, e.phaseId == BOSS_LINLI_2 ? 8.0f : 7.0f, PK_ENEMY_ORB, 0x8AE8FF);
                add_burst(cx, cy, 22, 0xB8F4FF, 240.0f, 0.5f, 1, 15.0f);
                g.shake = std::max(g.shake, 0.55f); g.flashWhite = std::max(g.flashWhite, 0.22f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.42f) { done = true; cd = 1.28f; }
            break;
        case 15:
            if (e.actT >= 0.48f && e.actStep == 0) {
                enemy_ring(e.x, e.y - 8.0f, 16, e.animT, 168.0f, 5.0f, 7.8f, 0x8AE8FF, PK_ENEMY_ORB);
                enemy_ring(e.x, e.y - 8.0f, 10, e.animT + 0.3f, 142.0f, 4.6f, 6.8f, 0xFFFFFF, PK_ENEMY_BULLET);
                fx_ring(e.x, e.y, 0.45f, 0x8AE8FF, 100.0f);
                add_burst(e.x, e.y, 18, 0x8AE8FF, 230.0f, 0.45f, 1, 0.0f);
                g.shake = std::max(g.shake, 0.36f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.42f) { done = true; cd = 1.18f; }
            break;
        case 16:
            if (e.actT >= 0.85f && e.actStep == 0) {
                e.x = clampX(cx + (e.phaseId == BOSS_BLIND_BEAST ? 20.0f : 0.0f)); e.y = clampY(cy);
                Fx st = makeFx(FXK_STOMP_RING, cx, cy, 0.55f, 0xFFB07A, 96.0f); st.z = 4; add_fx(st);
                fx_ring(cx, cy, 0.5f, 0xFFB07A, 96.0f);
                each_target([&]{if (dist2(g.playerX, g.playerY, cx, cy) < 94.0f) take_damage(21.0f, cx);
                else if(e.type==ET_BLIND_BEAST) e.openingT=1.75f;});
                boss_orbs(cx, cy, 14, 0.0f, 6.28318f, 154.0f, 8.5f, PK_ENEMY_ORB, 0xFFB07A);
                add_burst(cx, cy, 28, 0xFFB07A, 270.0f, 0.6f, 1, 70.0f);
                g.shake = std::max(g.shake, 0.78f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.5f) { done = true; cd = 1.45f; }
            break;
        case 17:
            if (e.actT >= 0.42f && e.actStep == 0) {
                e.x = clampX(cx + (g.playerX < ARENA_X ? 34.0f : -34.0f)); e.y = clampY(cy);
                Fx s = makeFx(FXK_SLASH, e.x, e.y, 0.32f, 0xFFD87A, 64.0f); s.angle = (e.x < g.playerX ? 0.0f : 3.14159f); s.arc = 2.3f; s.z = 18; add_fx(s);
                each_target([&]{if (dist2(g.playerX, g.playerY, e.x, e.y) < 64.0f) take_damage(16.0f, e.x);});
                boss_orbs(e.x, e.y, 5, aimAng(e.x, e.y), 0.74f, 205.0f, 8.5f, PK_ENEMY_BULLET, 0xFFD87A);
                add_burst(e.x, e.y, 14, 0xFFD87A, 200.0f, 0.42f, 1, 20.0f);
                g.shake = std::max(g.shake, 0.36f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.34f) { done = true; cd = 1.08f; }
            break;
        case 18: {
            if (e.actT >= 0.65f && e.actStep == 0) {
                float sx = e.x, sy = e.y, dx = cx - sx, dy = cy - sy; float dl = std::max(0.01f, sqrtf(dx * dx + dy * dy));
                float base = atan2f(dy, dx);

                for (int k = -1; k <= 1; k++) {
                    float a = base + k * 0.22f; float lx = cosf(a), ly = sinf(a);
                    float ex = sx + lx * 620.0f, ey = sy + ly * 620.0f;
                    each_target([&]{if(segment_dist(g.playerX,g.playerY,sx,sy,ex,ey)<20)take_damage(18,sx);});
                    fx_beam(sx, sy, ex, ey, 0.32f, 0x8AE8FF, 12.0f);
                    fx_beam(sx, sy, ex, ey, 0.26f, 0xFFFFFF, 3.2f);
                }

                fx_ring(sx, sy, 0.4f, 0x8AE8FF, 70.0f);
                add_burst(sx, sy, 22, 0x8AE8FF, 250.0f, 0.5f, 1, 10.0f);
                g.shake = std::max(g.shake, 0.56f); g.flashWhite = std::max(g.flashWhite, 0.18f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.40f) { done = true; cd = 1.32f; }
            break;
        }
        case 19:
            if (e.actT >= 0.88f && e.actStep == 0) {
                fx_ring(cx, cy, 0.55f, 0xFFE08A, 102.0f);
                Fx st = makeFx(FXK_STOMP_RING, cx, cy, 0.6f, 0xFFE08A, 102.0f); st.z = 4; add_fx(st);
                each_target([&]{if (dist2(g.playerX, g.playerY, cx, cy) < 100.0f) take_damage(22.0f, cx);});
                boss_orbs(cx, cy, 20, e.animT, 6.28318f, 170.0f, 8.5f, PK_ENEMY_ORB, 0xFFE08A);
                boss_orbs(cx, cy, 12, e.animT + 0.2f, 6.28318f, 140.0f, 7.8f, PK_ENEMY_BULLET, 0x8AE8FF);
                for (int k = 0; k < 3; k++) {
                    float tx = clampX(cx + frandRange(-90.0f, 90.0f)), ty = clampY(cy + frandRange(-45.0f, 45.0f));
                    fx_beam(tx, 40.0f, tx, ty, 0.34f, 0x8AE8FF, 10.0f);
                    each_target([&]{if(dist2(g.playerX,g.playerY,tx,ty)<42)take_damage(16,tx);});
                }
                add_burst(cx, cy, 36, 0xFFE08A, 300.0f, 0.7f, 1, 60.0f);
                g.shake = std::max(g.shake, 0.85f); g.flashWhite = std::max(g.flashWhite, 0.25f);
                e.actStep = 1; e.actT = 0.0f;
            } else if (e.actStep == 1 && e.actT > 0.55f) { done = true; cd = 1.40f; }
            break;
        default: done = true; cd = 1.0f; break;
    }
    if (done) finishAct(cd);
}
void spawn_boss_phase(int bossId) {
    if (!g.enemies.empty()) g.enemies.clear();
    g.projs.clear(); g.zones.clear();
    EnemyType type = ET_REN;
    if (bossId == BOSS_HUO) type = ET_ZHANG;
    else if (bossId == BOSS_WYVERN) type = ET_WYVERN;
    else if (bossId == BOSS_ZHANG_1 || bossId == BOSS_ZHANG_2) type = ET_ZHANG;
    else if (bossId == BOSS_OPTIC_GUARD) type = ET_OPTIC_GUARD;
    else if (bossId == BOSS_BLIND_BEAST) type = ET_BLIND_BEAST;
    else if (bossId == BOSS_ZHANG_CAVE || bossId == BOSS_ZHANG_GLACIER) type = ET_ZHANG_MIRROR;
    else if (bossId == BOSS_LINLI_1 || bossId == BOSS_LINLI_2) type = ET_LINLI;
    Enemy& e = spawn_enemy(type, ARENA_X + 82.0f, 288.0f, 0, true);
    e.spawnT = 1.05f; e.facing = -1.0f; e.addsCount = 0;
    switch (bossId) {
        case BOSS_HUO:
            e.name = u8"霍燃 · 铁尺鸣啸"; e.hp = e.maxHp = 825; e.radius = 15; e.defense = 0.07f; break;
        case BOSS_REMNANT:
            e.name = u8"任禹翰 · 残王之哮"; e.hp = e.maxHp = 1050; e.radius = 28; e.defense = 0.09f; break;
        case BOSS_WYVERN:
            e.name = u8"纯血亚龙"; e.maxHp = e.hp = 270.0f; e.radius = 36.0f; e.speed = 24.0f; e.dmg = 12.0f; e.defense = 0.06f; break;
        case BOSS_ZHANG_1:
            e.name = u8"张子牧"; e.maxHp = e.hp = 300.0f; e.radius = 16.0f; e.speed = 70.0f; e.dmg = 14.0f; e.defense = 0.06f; break;
        case BOSS_ZHANG_2:
            e.name = u8"张子牧 · 困兽"; e.maxHp = e.hp = 340.0f; e.radius = 16.0f; e.speed = 80.0f; e.dmg = 15.0f; e.defense = 0.08f; break;
        case BOSS_REN_1:
            e.name = u8"任禹翰 · 王权"; e.maxHp = e.hp = 430.0f; e.radius = 42.0f; e.speed = 30.0f; e.dmg = 14.0f; e.defense = 0.12f; break;
        case BOSS_REN_2:
            e.name = u8"任禹翰 · 烛龙"; e.maxHp = e.hp = 470.0f; e.radius = 42.0f; e.speed = 28.0f; e.dmg = 16.0f; e.defense = 0.12f; break;
        case BOSS_REN_3:
            e.name = u8"任禹翰 · 完全版审判"; e.maxHp = e.hp = 500.0f; e.radius = 42.0f; e.speed = 30.0f; e.dmg = 16.0f; e.defense = 0.14f; break;
        case BOSS_REN_4:
            e.name = u8"任禹翰 · 王座崩塌"; e.maxHp = e.hp = 520.0f; e.radius = 42.0f; e.speed = 38.0f; e.dmg = 18.0f; e.defense = 0.09f; break;
        case BOSS_OPTIC_GUARD:
            e.name = u8"光之塔守门队长"; e.maxHp = e.hp = 640.0f; e.radius = 15.0f; e.speed = 74.0f; e.dmg = 15.0f; e.defense = 0.08f; break;
        case BOSS_BLIND_BEAST:
            e.name = u8"盲眼重甲死侍"; e.maxHp = e.hp = 780.0f; e.radius = 28.0f; e.speed = 34.0f; e.dmg = 21.0f; e.defense = 0.18f; break;
        case BOSS_ZHANG_CAVE:
            e.name = u8"张子牧 · 镜瞳"; e.maxHp = e.hp = 820.0f; e.radius = 16.0f; e.speed = 78.0f; e.dmg = 16.0f; e.defense = 0.07f; break;
        case BOSS_ZHANG_GLACIER:
            e.name = u8"张子牧 · 冰川镜瞳"; e.maxHp = e.hp = 1020.0f; e.radius = 16.0f; e.speed = 86.0f; e.dmg = 18.0f; e.defense = 0.08f; break;
        case BOSS_LINLI_1:
            e.name = u8"林力 · 因陀罗"; e.maxHp = e.hp = 1120.0f; e.radius = 24.0f; e.speed = 42.0f; e.dmg = 20.0f; e.defense = 0.14f; break;
        case BOSS_LINLI_2:
            e.name = u8"林力 · 雷海斩线"; e.maxHp = e.hp = 1320.0f; e.radius = 28.0f; e.speed = 54.0f; e.dmg = 23.0f; e.defense = 0.10f; break;
        default: break;
    }
    start_boss(e, bossId);
    if(bossId==BOSS_ZHANG_2){ Zone z;z.fromPlayer=true;z.kind=ZK_WIND_EYE;z.x=e.x;z.y=e.y;z.radius=72;z.ttl=7;z.interval=.5f;add_zone(z); }
    g.bossId = e.id; g.bossPtr = &e; g.bossActive = true; g.bossPhaseId = bossId;
    int col = 0xFF8A6A;
    if (bossId == BOSS_WYVERN) col = 0xFF9A3C;
    else if (bossId == BOSS_ZHANG_1 || bossId == BOSS_ZHANG_2) col = 0xFF6A7A;
    else if (bossId == BOSS_REN_2) col = 0xFFF0C0;
    else if (bossId == BOSS_REN_3 || bossId == BOSS_REN_4) col = 0xFF4A5A;
    else if (bossId == BOSS_OPTIC_GUARD) col = 0x9FE8FF;
    else if (bossId == BOSS_BLIND_BEAST) col = 0xC8A080;
    else if (bossId == BOSS_ZHANG_CAVE || bossId == BOSS_ZHANG_GLACIER) col = 0xFFD87A;
    else if (bossId == BOSS_LINLI_1 || bossId == BOSS_LINLI_2) col = 0x8AE8FF;
    fx_ring(e.x, e.y, 0.9f, col, 170.0f, 0, 6.0f);
    fx_ring(e.x, e.y, 1.3f, col, 120.0f, 0, 6.0f);
    add_burst(e.x, e.y, 36, col, 320.0f, 0.9f, 1, 10.0f);

    g.shake = std::max(g.shake, 0.75f); g.flashWhite = std::max(g.flashWhite, 0.22f);
}

// ============================ 自动演出 / 主循环 ============================
static const float FX_DURATIONS[FX_COUNT] = { 9.0f, 8.5f, 7.0f, 9.5f, 7.0f, 10.0f, 11.0f, 10.0f, 8.5f };
static void resolve_fx_end(int id) {
    if (id == FX_LEIYIN) {
        g.lyzEverUsed = true;
        if (g.active == H_LYZ) { for (int i = 0; i < g.rosterCount; i++) if (g.roster[i] == H_QYD) { g.activeSlot = i; g.active = H_QYD; break; } }
        sync_shared_hp();
    } else if (id == FX_GUNGNIR) {
        g.liuFallen = true; g.liuSummonT = 0.0f; g.liuHp = 0.0f;
        if (g.active == H_LHX) { for (int i = 0; i < g.rosterCount; i++) if (g.roster[i] == H_QYD) { g.activeSlot = i; g.active = H_QYD; break; } }
        sync_shared_hp();
    } else if (id == FX_DAWN) {
        g.sharedHp = g.sharedMaxHp; sync_shared_hp(); g.hurtInvuln = 1.0f;
    }
}
void start_fx(int id) {
    g.state = GS_FX; g.fxId = id; g.fxT = 0.0f; g.fxEvent = 0; g.fxSkipped = false;
    g.fxDur = FX_DURATIONS[std::max(0, std::min((int)FX_COUNT - 1, id))];
    g.enemies.clear(); g.projs.clear(); g.zones.clear(); g.fxs.clear(); g.ghosts.clear(); g.texts.clear();
    g.shake = 0.0f; g.flashWhite = 0.0f; g.flashRed = 0.0f; g.sceneT = 0.0f; g.rosterOpen = false; g.comboSelecting = false; g.comboAnimating = false; g.comboAnimT = 0.0f; g.comboAnimA = g.comboAnimB = -1; g.comboHandoffT = 0.0f; g.comboHandoffFrom = g.comboHandoffTo = -1; g.liuSummonT = 0.0f; g.liuHp = 0.0f; g.heroLocked = false;
    g.redQteActive = false; g.redQteT = 0.0f; g.redQteEnemyId = -1; g.slowmoT = 0.0f; g.redQteFxT = 0.0f; g.redQteFxKind = 0;
    g.timeZeroT = 0.0f; g.barrierT = 0.0f; g.bronzeT = 0.0f; g.overclockT = 0.0f;
}
void update_fx(float dt) {
    if (g.fxId < 0 || g.fxId >= FX_COUNT) { next_beat(); return; }
    float rate = g.testMode ? 9.0f : 1.0f;
    g.fxT += dt * rate; g.beatT += dt;
    if ((g.keyPressed[K_CONFIRM] || g.keyPressed[K_CANCEL]) && g.fxT > 0.6f) g.fxT = g.fxDur;
    if (g.autoBot && g.testMode && g.fxT > 0.8f) g.fxT = std::max(g.fxT, g.fxDur - 0.4f);
    if (g.fxT >= g.fxDur) {
        if (g.fxEvent == 0) { g.fxEvent = 1; resolve_fx_end(g.fxId); }
        g.fxId = -1; g.fxT = 0.0f;
        next_beat();
    }
}

// ============================ 红光必杀闪避 QTE ============================
static Enemy* red_qte_target() {
    for (auto& e : g.enemies) if (e.id == g.redQteEnemyId) return &e;
    return nullptr;
}
static void red_qte_schedule_next() {
    g.redQteCd = 5.0f + frandRange(0.0f, 4.0f); // 下一次至少 5 秒后，敌人随机
}
static void start_red_qte() {
    Enemy* pick = nullptr; int count = 0;
    for (auto& e : g.enemies) {
        if (!e.alive || e.spawnT > 0.35f) continue;
        count++;
        if (irand(0, count - 1) == 0) pick = &e;
    }
    if (!pick) return;
    g.redQteActive = true; g.redQteEnemyId = pick->id; g.redQteT = 0.8f + talent_qte_window(); g.redQteChargeT = 0.0f;
    g.stamina=std::max(DODGE_COST,g.stamina); g.dodging = false; g.dodgeT = 0.0f; g.dodgeVX = g.dodgeVY = 0.0f; // 保证玩家有一次可用的闪避
    g.shake = std::max(g.shake, 0.24f);
    add_text(pick->x, pick->y - (pick->boss ? 86.0f : 42.0f), u8"红光必杀 · 闪避！", 0xFF5A5A, 17.0f, true);
}
static bool cast_free_skill() {
    int id = g.active; if (g.heroes[id].hp <= 0.0f) return false;
    int slot = 2;
    bool prev = g.ignoreSkillCost; g.ignoreSkillCost = true;
    int ok = cast_skill_hero(id, slot);
    if (!ok) { slot = 0; ok = cast_skill_hero(id, slot); }
    g.ignoreSkillCost = prev;
    if (ok) {
        audio_sfx(SFX_SKILL);
        g.heroes[id].cd[slot] = HEROES[id].skills[slot].cd;
        g.heroes[id].cdMax[slot] = HEROES[id].skills[slot].cd;
        g.pressFx[1 + slot] = 1.0f;
        g.castFxT = 0.36f + slot * 0.04f; g.castFxHero = id; g.castFxSlot = slot;
        if(slot==2){g.story.ultimateHero=g.castFxHero;g.story.ultimateT=1.65f;}
        g.flashWhite = std::max(g.flashWhite, 0.22f);
    }
    return ok != 0;
}
static void resolve_red_qte_success() {
    if (!g.redQteActive) return;
    g.redQteActive = false; g.redQteT = 0.0f; g.redQteFxT = 0.55f; g.redQteFxKind = 1;
    g.redQteEnemyId = -1; red_qte_schedule_next();
    g.slowmoT = PERFECT_DODGE_SLOWMO; // 仅完美闪避触发慢放：0.5 秒慢动作
    g.flashWhite = std::max(g.flashWhite, 0.38f); g.shake = std::max(g.shake, 0.42f);
    g.tutPerfect=true; g.dodgeIFrames = std::max(g.dodgeIFrames, 0.55f); g.hurtInvuln = std::max(g.hurtInvuln, 0.55f);
    // 前期保留原回复，双塔、黑松之后调低连次完美闪避的续航。
    {
        float beforeHeal = g.sharedHp;
        g.sharedHp = std::min(g.sharedMaxHp, g.sharedHp + g.sharedMaxHp * (g.stageIdx>=PART_THREE ? .04f : g.stageIdx>=TOWERS ? .055f : g.stageIdx>0 ? .08f : PERFECT_DODGE_HEAL));
        sync_shared_hp();
        if (g.sharedHp - beforeHeal > 0.5f) {
            combat_number(g.playerX,g.playerY-55,-1-g.active,g.sharedHp-beforeHeal,N_HEAL);
            add_burst(g.playerX, g.playerY - 8.0f, 12, 0x7DFFA0, 130.0f, 0.55f, 1, 36.0f);
        }
    }
    // 沿闪避方向留下高亮残影，慢放中清楚看到闪避轨迹
    float dl = std::max(1.0f, sqrtf(g.dodgeVX * g.dodgeVX + g.dodgeVY * g.dodgeVY));
    for (int i = 1; i <= 6; i++) add_ghost(g.playerX - g.dodgeVX / dl * i * 15.0f, g.playerY - g.dodgeVY / dl * i * 10.0f, g.active, 0.45f + i * 0.05f, 0.55f - i * 0.05f, g.playerFacing);
    for (int i = 0; i < 12; i++) { float a = atan2f(g.dodgeVY, g.dodgeVX) + (i - 5.5f) * 0.16f; add_particle(g.playerX, g.playerY - 12.0f, frandRange(8, 34), cosf(a) * 260.0f, sinf(a) * 150.0f, 0, 0.34f, 2.2f, i % 2 ? 0x9FF4FF : 0xFFFFFF, 2, 0); }
    add_text(g.playerX, g.playerY - 60.0f, u8"完美闪避", 0x9FF4FF, 20.0f, true);
    if(wearing(ACC_H145))g.sonarT=std::max(g.sonarT,1.6f);
    if(talent_lv(TAL_DODGE_IFRAME)>=2)g.story.echoT=1.8f;
    if(wearing(ACC_MIRROR))g.story.echoT=3;
    if (wearing(ACC_BELL)) {
        combo_clear_bullets(g.playerX, g.playerY, 72.0f);
        fx_ring(g.playerX, g.playerY, 0.42f, 0xFFD890, 72.0f);
        fx_ring(g.playerX, g.playerY, 0.58f, 0xF69170, 60.0f);
    }
    cast_free_skill(); // 无条件释放角色技能
}
static void resolve_red_qte_fail(Enemy* e) {
    g.redQteActive = false; g.redQteT = 0.0f; g.redQteFxT = 0.65f; g.redQteFxKind = 2;
    float ex = e ? e->x : g.playerX + g.playerFacing * 90.0f, ey = e ? e->y : g.playerY;
    g.redQteEnemyId = -1; red_qte_schedule_next();
    float dmg = g.sharedMaxHp * 0.36f + 12.0f; // 必中红光裁决：高伤害已下调（原 48%+18），无视无敌/护盾/吸收
    g.haste = 0; g.hasteT = 0;
    if(bronze_rescue(dmg))return;
    float lost=std::min(dmg,g.sharedHp);
    g.sharedHp -= dmg; if (g.sharedHp < 0.0f) g.sharedHp = 0.0f; sync_shared_hp();
    g.flashRed = std::max(g.flashRed, 0.95f); g.shake = std::max(g.shake, 1.45f);
    g.hurtInvuln = std::max(g.hurtInvuln, 0.35f);
    // 红色轰击：自敌人贯穿玩家的红色光柱 + 斩线，不做圆圈提示
    fx_beam(ex, ey - 12.0f, g.playerX, g.playerY - 12.0f, 0.48f, 0xFF2020, 14.0f);
    fx_beam(ex, ey - 12.0f, g.playerX, g.playerY - 12.0f, 0.42f, 0xFFFFFF, 3.2f);
    fx_beam(g.playerX - 150.0f, g.playerY - 76.0f, g.playerX + 150.0f, g.playerY + 50.0f, 0.4f, 0xFF3A3A, 6.0f);
    fx_beam(g.playerX + 150.0f, g.playerY - 76.0f, g.playerX - 150.0f, g.playerY + 50.0f, 0.4f, 0xFFB0B0, 3.0f, 0.03f);
    add_burst(g.playerX, g.playerY - 12.0f, 34, 0xFF2A2A, 320.0f, 0.6f, 1, 40.0f);
    combat_number(g.playerX,g.playerY-55,-1-g.active,lost,N_HURT);
    g.stageDamage += dmg; g.totalHitsTaken++; g.comboCount = 0; g.comboT = 0.0f;
    if (g.sharedHp <= 0.01f) {
        g.sharedHp = 0.0f; sync_shared_hp(); g.stageDeaths++;
#ifdef GOUZU_RAID
        if(raid::live)return; // only this target falls, allies can revive them
#endif
        g.state = GS_GAMEOVER; g.pauseIdx = 0; g.titleT = 0; g.rosterOpen = false; g.comboSelecting = false; g.comboAnimating = false;
        audio_sfx(SFX_GAMEOVER);
    }
}
static bool coached(){
    return !g.tutorialDone && !g.autoBot && g.curBeat && g.curBeat->kind==BEAT_WAVE &&
           g.curBeat->waveId==W_TUTORIAL;
}
static void update_red_qte(float dt) {
    if (g.redQteFxT > 0.0f) g.redQteFxT = std::max(0.0f, g.redQteFxT - dt);
    if (g.redQteActive) {
        Enemy* e = red_qte_target();
        if (!e || !e->alive) { g.redQteActive = false; g.redQteT = 0.0f; g.redQteEnemyId = -1; red_qte_schedule_next(); return; }
        g.redQteT -= dt; g.redQteChargeT += dt;
        if(g.redQteT<=0 && coached()){
            g.redQteActive=false;g.redQteEnemyId=-1;g.redQteCd=.75f;
            g.flashRed=.24f;
        }else if (g.redQteT <= 0.0f) resolve_red_qte_fail(e);
        return;
    }
    if(coached() && (g.tutorialStep!=4 || g.tutPerfect))return;
    if (g.redQteCd > 0.0f) g.redQteCd -= dt;
    if (g.redQteCd <= 0.0f && g.state == GS_PLAY && !g.beatClearPending && g.sharedHp > 0.0f) {
        bool any = false;
        for (auto& e : g.enemies) if (e.alive && e.spawnT <= 0.35f) { any = true; break; }
        if (any){start_red_qte(); if(coached())g.redQteT=1.4f;}
    }
}

static const char* pickup_name(int kind) {
    switch (kind) { case 0: return u8"能量饮料"; case 1: return u8"烤腰子"; default: return u8"冰红茶"; }
}
static float pickup_heal(int kind) {
    switch (kind) { case 0: return g.sharedMaxHp * 0.20f + 8.0f; case 1: return g.sharedMaxHp * 0.26f + 10.0f; default: return g.sharedMaxHp * 0.16f + 6.0f; }
}
static void trigger_manual_exit() {
    if (!g.beatClearPending || !g.exitGateActive || !g.exitGateOpen) return;
    g.beatClearPending = false; g.exitGateActive = false; g.exitGateOpen = false; g.exitGateT = 0.0f;
    add_burst(g.exitGateX, g.exitGateY - 8.0f, 16, 0x9FE8FF, 190.0f, 0.45f, 1, 20.0f);
    next_beat();
}
static void try_player_interact() {
    if (g.state != GS_PLAY) return;
    if (g.interactPromptKind == 1) {
        g.consoleUsed = true; g.exitGateOpen = true; g.interactPrompt = false; g.interactPromptKind = 0;
        add_burst(g.playerX, g.playerY - 12.0f, 14, 0x7AD8FF, 180.0f, 0.45f, 1, 10.0f);
        add_text(g.playerX, g.playerY - 56.0f, u8"机关启动 · 通道解锁", 0x9FE8FF, 17.0f, true);
        g.flashWhite = std::max(g.flashWhite, 0.16f); g.shake = std::max(g.shake, 0.16f);
        audio_sfx(SFX_UI);
    } else if (g.interactPromptKind == 2) {
        trigger_manual_exit();
    }
}
static void update_arena_items(float dt) {
    g.interactPrompt = false; g.interactPromptKind = 0; g.interactPromptT = 0.0f; g.nearConsoleId = -1;
    // 回血补给：靠近自动拾取，本次战斗内不刷新
    for (auto& pk : g.pickups) {
        pk.age += dt;
        if (pk.taken) continue;
        float dx = g.playerX - pk.x, dy = (g.playerY - pk.y) * 1.15f;
        if (dx * dx + dy * dy < 19.0f * 19.0f) {
            if(g.sharedHp>=g.sharedMaxHp || pk.x>g.arenaR) continue;
            float before = g.sharedHp;
            g.sharedHp = std::min(g.sharedMaxHp, g.sharedHp + pickup_heal(pk.kind)*.55f);
            sync_shared_hp();
            float healed = g.sharedHp - before;
            pk.taken = true;
            combat_number(g.playerX,g.playerY-55,-1-g.active,healed,N_HEAL);
            add_burst(pk.x, pk.y - 8.0f, 14, 0x7DFFB4, 150.0f, 0.45f, 1, -40.0f);
            audio_sfx(SFX_UI);
        }
    }
    if (g.beatClearPending) {
        if (g.exitMode == 2 && !g.consoleUsed && g.exitGateActive) {
            for (auto& pr : g.props) {
                if (pr.kind != 9) continue;
                float cx = pr.x + pr.w * 0.5f, cy = pr.y + pr.h * 0.5f;
                if (dist2(g.playerX, g.playerY, cx, cy) < 48.0f) {
                    g.interactPrompt = true; g.interactPromptKind = 1; g.interactPromptT += dt; g.nearConsoleId = pr.id;
                    break;
                }
            }
        }
        if (g.exitGateActive && g.exitGateOpen) {
            if (dist2(g.playerX, g.playerY, g.exitGateX, g.exitGateY) < 66.0f) {
                g.interactPrompt = true;
                if (g.interactPromptKind == 0) g.interactPromptKind = 2;
                g.interactPromptT += dt;
            }
            // 走到撤离点自动进入下一节拍
            if (dist2(g.playerX, g.playerY, g.exitGateX, g.exitGateY) < 27.0f) trigger_manual_exit();
        } else if (g.exitGateActive && g.exitMode == 2 && g.nearConsoleId < 0 && g.interactPromptKind == 0) {
            for (auto& pr : g.props) if (pr.kind == 9) { g.interactPrompt = true; g.interactPromptKind = 0; break; }
        }
    }
    if (g.pickupNoticeT > 0.0f) g.pickupNoticeT -= dt;
}

// 场景攻击只在战斗中更新。瞄准、读条和命中都使用同一个受时间零影响的时钟。
StoryThreat story_threat() {
    switch (g.sceneId) {
        case SC_FACTORY: case SC_FURNACE: return ST_HEAT;
        case SC_TOWER_LIGHT_32:
            for(const auto& e:g.enemies)if(e.boss&&e.duel.broken)return ST_NONE;
            return ST_LIGHT;
        case SC_TOWER_LIGHT_25: case SC_TOWER_LIGHT_28: return ST_LIGHT;
        case SC_TOWER_DARK_22: return ST_FOG;
        case SC_IRON_ALLEY: case SC_SPILLWAY: case SC_EAST_PINE: case SC_PINE_HELIPAD: return ST_RIFLE;
        case SC_GLACIER_GATE: return g.bossPhaseId==BOSS_LINLI_2 ? ST_GRID : ST_NONE;
        default: return ST_NONE;
    }
}
void story_line(float& x1,float& y1,float& x2,float& y2) {
    const auto& c=g.story;
    const float slope=(c.sweepStep%2 ? 1.f : -1.f)*(story_threat()==ST_RIFLE ? .24f : .42f);
    x1=g.arenaL; x2=g.arenaR;
    y1=c.sweepY+(x1-c.sweepX)*slope; y2=c.sweepY+(x2-c.sweepX)*slope;
}
static void update_story_combat(float dt) {
    auto& c=g.story;
    c.recastT=std::max(0.f,c.recastT-dt);
    g.route.voiceT=std::max(0.f,g.route.voiceT-dt);
    c.bloodT=std::max(0.f,c.bloodT-dt);
    c.catchT=std::max(0.f,c.catchT-dt);
    c.pureT=std::max(0.f,c.pureT-dt);
    for(float* t:{&g.quickCd,&c.ultimateT,&c.echoT,&c.guardT,&c.counterT,&c.counterCd,&c.arcCd,&c.impactT,&c.attackT})
        *t=std::max(0.f,*t-dt);
    if(g.quickCd<.00001f) g.quickCd=0;
    if(c.caught && (c.pureT<=0||c.deflections<=0)){
        auto* target=nearest_enemy(g.playerX,g.playerY);
        float ang=target?atan2f(target->y-g.playerY,target->x-g.playerX):g.playerFacing<0?3.14159f:0;
        for(int i=0;i<c.caught;++i){
            float r=ang+(i-(c.caught-1)*.5f)*.14f;
            Projectile p;p.fromPlayer=true;p.hero=H_LPY;p.x=g.playerX;p.y=g.playerY;p.z=16;
            p.vx=460*cosf(r);p.vy=460*sinf(r);p.ttl=1.18f;p.dmg=9;p.homing=4;p.color=0x8ffffa;
            add_projectile(p);
        }
        c.caught=0;audio_sfx(SFX_ATTACK);
    }
    if(c.bladeT>0) {
        // 村雨在 0.32 秒时折返，回程随玩家位置弯转，可穿过第二排敌人。
        float x=c.bladeX,y=c.bladeY;
        if(c.bladeT<=.32f&&c.bladeHold>0)c.bladeHold=std::max(0.f,c.bladeHold-dt);
        else c.bladeT=std::max(c.bladeHold>0?.32f:0.f,c.bladeT-dt);
        float t=1-c.bladeT/.64f;
        float k=std::sin(t*3.14159265f);
        c.bladeX=lerpf(g.playerX,c.bladeFromX,k);
        c.bladeY=lerpf(g.playerY,c.bladeFromY,k)+std::sin(t*6.283185f)*16;
        if(c.recalling){
            c.bladeX=lerpf(g.playerX,c.recallX,c.bladeT/.32f);
            c.bladeY=lerpf(g.playerY,c.recallY,c.bladeT/.32f);
        }
        if(c.bladeT<=0){
            c.catchT=1.75f;
            fx_ring(g.playerX,g.playerY,.25f,0xacffff,36);
            g.heroes[H_LJZ].atkCd=0;
        }
        c.bladeReturning=t>=.5f && c.bladeHold<=0;
        if(c.bladeReturning)sever_bullets(x,y,c.bladeX,c.bladeY,c.bladeParries,0xFFD890);
        int pass=c.bladeReturning ? 2 : 1;
        for(auto& e:g.enemies) {
            if(!e.alive || e.spawnT>.35f || e.bladePass==pass) continue;
            if(segment_dist(e.x,e.y,x,y,c.bladeX,c.bladeY)>e.radius+9) continue;
            e.bladePass=pass;
            apply_damage(e,(pass==1 ? 6.f : c.recalling?(wearing(ACC_SHEATH)?23.f:15.f):10.f)*talent_skill_mul(),false,0xA7EEFF,true,true,H_LJZ,0,0,false);
            if(e.alive && pass==2 && g.timeZeroT>0) e.timeCuts=std::min(3,e.timeCuts+1);
        }
    }
    StoryThreat kind=story_threat();
    if(kind==ST_NONE || g.beatClearPending || all_enemies_dead()) {c.sweepT=0;return;}
    const Enemy* boss=g.bossActive ? enemy_by_id(g.bossId) : nullptr;
    if(kind==ST_GRID && (!boss || !boss->gridLive())) {c.sweepT=0;return;}
    float elapsed=dt*enemy_speed_scale();
    if(c.sweepT<=0) {
        c.sweepT-=elapsed;
        if(c.sweepT<=-1.9f) {
            c.sweepT=STORY_WARN; c.sweepX=g.playerX; c.sweepY=g.playerY;
            ++c.sweepStep;
            audio_sfx(SFX_BLIP);
        }
        return;
    }
    c.sweepT-=elapsed;
    if(c.sweepT>0) return;
    float x=c.sweepX,y=c.sweepY;
    if(kind==ST_HEAT || kind==ST_FOG) {
        float r=kind==ST_HEAT ? 35 : 63;
        int tint=kind==ST_HEAT ? 0xFF7936 : 0x94F59D;
        fx_ring(x,y,.28f,tint,r);
        add_burst(x,y,17,tint,130,.4f,1,0);
        if(dist2(x,y,g.playerX,g.playerY)<r && (kind!=ST_FOG || c.pureT<=0))
            take_damage(kind==ST_HEAT ? 10 : 13,x);
    } else {
        float x1,y1,x2,y2; story_line(x1,y1,x2,y2);
        int tint=kind==ST_GRID ? 0xB592FF : kind==ST_RIFLE ? 0xFFAA50 : 0xFF335C;
        fx_beam(x1,y1,x2,y2,.2f,tint,9);
        fx_beam(x1,y1,x2,y2,.13f,0xFFFFFF,3);
        bool safe=c.pureT>0 && (kind==ST_RIFLE || kind==ST_GRID);
        if(!safe && segment_dist(g.playerX,g.playerY,x1,y1,x2,y2)<12)
            take_damage(kind==ST_GRID ? 18 : 13,x);
    }
    audio_sfx(SFX_ATTACK);
    c.sweepT=kind==ST_GRID ? -.55f : 0;
}

float combo_landing_x(){return clampX(g.comboHandoffX+g.comboHandoffDir*42.f);}
static void update_combat_timers(float dt){
    if (g.hasteT > 0) {
        g.hasteT = std::max(0.0f,g.hasteT-dt);
        if (g.hasteT == 0) g.haste = 0;
    }
    g.riposteT = std::max(0.0f, g.riposteT - dt);
    if (g.timeZeroT > 0) {
        g.timeZeroT = std::max(0.0f, g.timeZeroT - dt);
        if (g.timeZeroT == 0) for (auto& e : g.enemies) {
            if (!e.alive || !e.timeCuts) continue;
            fx_beam(e.x-30,e.y+6,e.x+30,e.y-34,0.22f,0xBFEAFF,4);
            apply_damage(e, 4.0f * e.timeCuts, false, 0xBFEAFF, true, false, H_LJZ, 0, 0, false);
            e.timeCuts = 0;
        }
    }
    if (g.barrierT > 0.0f) { g.barrierT -= dt; if (g.barrierT < 0.0f) g.barrierT = 0.0f; }
    if (g.bronzeT > 0.0f) { g.bronzeT -= dt; if (g.bronzeT < 0.0f) g.bronzeT = 0.0f; }
    if (g.overclockT > 0.0f) { g.overclockT -= dt; if (g.overclockT < 0.0f) g.overclockT = 0.0f; }
    if (g.sonarT > 0.0f) { g.sonarT -= dt; if (g.sonarT < 0.0f) g.sonarT = 0.0f; }
    if (g.gravitySlowT > 0.0f) g.gravitySlowT -= dt;
    if(!g.dodging)g.stamina=std::min(MAX_STAMINA,g.stamina+dt*stamina_rate());
    if (g.dodgeIFrames > 0.0f) g.dodgeIFrames -= dt;
    for (int i = 0; i < HERO_COUNT; i++) {
        HeroState& h = g.heroes[i];
        if (h.hp <= 0.0f && !(i == H_LYZ && g.stageIdx == 0)) { /* 可仍有冷却流逝 */ }
        h.touch.age=std::min(1.f,h.touch.age+dt);
        for(float* t:{&h.strikeT,&h.crystalCd,&h.returnCd,&h.scaleCd,&h.iceCd})
            *t=std::max(0.f,*t-dt);
        h.atkCd = std::max(0.0f, h.atkCd - dt);
        h.invuln = std::max(0.0f, h.invuln - dt);
        h.hitFlash = std::max(0.0f, h.hitFlash - dt);
        if (h.shieldT > 0.0f) { h.shieldT -= dt; if (h.shieldT <= 0.0f) h.shield = 0.0f; }
        h.buffT = std::max(0.0f, h.buffT - dt);
        float cdRate = (i == H_FZX && (i == g.active
#ifdef GOUZU_RAID
            || (raid::live&&raid::live->view->detailed)
#endif
            ) && g.overclockT > 0.0f) ? 1.65f : 1.0f;
        for (int j = 0; j < 3; j++) {
            if (h.cd[j] > 0.0f) { h.cd[j] -= dt * cdRate; if (h.cd[j] < 0.0f) h.cd[j] = 0.0f; }
        }
    }
}
static void move_fighter(float dt){
    // 移动输入
    float ix = ((g.keyDown[K_RIGHT] ? 1.0f : 0.0f) - (g.keyDown[K_LEFT] ? 1.0f : 0.0f)) + g.joyX+pad_move_x();
    float iy = ((g.keyDown[K_DOWN] ? 1.0f : 0.0f) - (g.keyDown[K_UP] ? 1.0f : 0.0f)) + g.joyY+pad_move_y();
    ix = clampf(ix, -1.0f, 1.0f); iy = clampf(iy, -1.0f, 1.0f);
    float ilen = sqrtf(ix * ix + iy * iy);
    if (ilen > 1.0f) { ix /= ilen; iy /= ilen; ilen = 1.0f; }
    float speed = HEROES[g.active].speed * equip_speed_mul();
    if (g.active == H_CSJ) speed *= 1 + 0.04f*g.haste;
    g.playerMoving = false;
    if (g.bronzeT > 0.0f) {
        float step = 560.0f * dt;
        float pnx = clampX(g.playerX + g.playerFacing * step);
        if (!collides_props(pnx, g.playerY, 10.0f)) g.playerX = pnx;
        add_ghost(g.playerX - g.playerFacing * 10.0f, g.playerY, g.active, 0.30f, 0.62f, g.playerFacing);
        add_ghost(g.playerX - g.playerFacing * 22.0f, g.playerY, g.active, 0.24f, 0.38f, g.playerFacing);
        g.bronzeHitT -= dt;
        if (g.bronzeHitT <= 0.0f) {
            g.bronzeHitT = 0.11f;
            damage_all_in_radius(g.playerX, g.playerY, 44.0f, 20.0f, 0xFFD38A, false, false, H_LHX);
            add_burst(g.playerX, g.playerY, 6, 0xFFE0A0, 150.0f, 0.35f, 1, 30.0f);
            g.shake = std::max(g.shake, 0.25f);
        }
        g.playerMoving = true; g.playerAnimT += dt;
    } else if (g.dodging) {
        float dnx = clampX(g.playerX + g.dodgeVX * dt);
        float dny = clampY(g.playerY + g.dodgeVY * dt);
        if (!collides_props(dnx, g.playerY, 9.0f)) g.playerX = dnx;
        if (!collides_props(g.playerX, dny, 9.0f)) g.playerY = dny;
        g.dodgeT -= dt;
        {
            float dl = std::max(1.0f, sqrtf(g.dodgeVX * g.dodgeVX + g.dodgeVY * g.dodgeVY));
            for (int ti = 1; ti <= 2; ti++) add_ghost(g.playerX - g.dodgeVX / dl * ti * 10.0f, g.playerY - g.dodgeVY / dl * ti * 6.5f, g.active, 0.26f + ti * 0.05f, 0.62f - ti * 0.14f, g.playerFacing);
            if (frand() < dt * 40.0f) add_particle(g.playerX, g.playerY - 10.0f, 16.0f, -g.dodgeVX * 0.10f + frandRange(-20, 20), -g.dodgeVY * 0.06f + frandRange(-12, 12), 12.0f, 0.26f, 2.0f, HEROES[g.active].color2, 2, 0.0f);
        }
        if (g.dodgeT <= 0.0f) { g.dodging = false; g.dodgeT = 0.0f; }
    } else {
        if (ilen > 0.05f) {
            float oldPX = g.playerX, oldPY = g.playerY;
            float pmx = clampX(g.playerX + ix * speed * dt);
            float pmy = clampY(g.playerY + iy * speed * 0.76f * dt);
            if (!collides_props(pmx, g.playerY, 9.0f)) g.playerX = pmx;
            if (!collides_props(g.playerX, pmy, 9.0f)) g.playerY = pmy;
            g.playerAnimT += dt; g.playerMoving = (g.playerX != oldPX || g.playerY != oldPY);
            if (fabsf(ix) > 0.3f) g.playerFacing = ix > 0 ? 1 : -1;
            // 常驻移动拖尾：每几帧留下淡色残影
            if (frand() < dt * 26.0f) add_ghost(oldPX, oldPY, g.active, 0.22f, 0.34f, g.playerFacing);
        }
        if (g.state == GS_PLAY) {
            // Strafe independently. Movement and auto-facing must not undo
            // the direction used by a manually aimed swing this frame.
            float aimX,aimY;
            if (device_aim(aimX,aimY)) {
                if (fabsf(aimX)>.15f) g.playerFacing=aimX>0?1:-1;
            } else if (!g.playerMoving) {
                Enemy* t = nearest_enemy(g.playerX, g.playerY, 400.0f);
                if (t && fabsf(t->x - g.playerX) > 4.0f) g.playerFacing = t->x >= g.playerX ? 1 : -1;
            }
        }
    }
}
#ifdef GOUZU_RAID
#include "../raid/story_session.h"
#endif
void update_play(float dt) {
    if (!g.curBeat) return;
    // 关闭命中停顿：普攻/技能命中不再冻结逻辑时间，只保留震屏与闪光
    g.hitstop = 0.0f;
    if(!g.rosterOpen)g.relayLanding=std::max(0.f,g.relayLanding-dt);
    // 连携换人短时停（0.3 秒）：展示第一人出手 → 第二人接上，随后控制权交给搭档
    if (g.comboHandoffT > 0.0f) {
        g.playerMoving = false;
        g.comboHandoffT -= dt;
        if (g.comboHandoffT <= 0.0f) {
            g.comboHandoffT = 0.0f;
            g.relayLanding = .22f;
            g.playerX = combo_landing_x();
            g.playerY = clampY(g.comboHandoffY);
        }
        return;
    }
    // 换人弹窗按需弹出，打开时暂停战斗逻辑，关闭后无缝继续
    if (g.rosterOpen) {
        g.playerMoving = false;
        if (g.keyPressed[K_CANCEL] || g.keyPressed[K_TAB]) g.rosterOpen = false;
        return;
    }
    g.beatT += dt; g.sceneT += dt; g.stageClock += dt;
    if (g.rosterCount == 2 && g.active == H_WMQ) printf("[up2] clock=%.3f\n", (double)g.stageClock);
    if (g.hurtInvuln > 0.0f) g.hurtInvuln = std::max(0.0f, g.hurtInvuln - dt);
    if (g.liuSummonCd > 0.0f) g.liuSummonCd = std::max(0.0f, g.liuSummonCd - dt);
    if (g.liuSummonT > 0.0f) {
        g.liuSummonT -= dt;
        if (g.liuSummonT <= 0.0f) {
            g.liuSummonT = 0.0f; g.liuHp = 0.0f;
            add_burst(g.liuX, g.liuY - 14.0f, 16, 0xFFD38A, 190.0f, 0.5f, 1, 30.0f);
            fx_text(g.liuX, g.liuY - 66.0f, u8"青铜守护 · 结束", 0xFFE3A6, 15.0f, 0.9f);
        }
    }
    g.switchCd = std::max(0.0f, g.switchCd - dt); g.switchFlash = std::max(0.0f, g.switchFlash - dt);
    if (g.comboT > 0.0f) { g.comboT -= dt; if (g.comboT <= 0.0f) g.comboCount = 0; }
    update_combat_timers(dt);
    // 按键
    if (g.keyPressed[K_CANCEL]) { trigger_action(HA_PAUSE); g.keyPressed[K_CANCEL] = false; return; }
    if (g.keyPressed[K_TOGGLE_BTN]) { trigger_action(HA_TOGGLE_BTN); }
    if (g.keyPressed[K_TAB] || g.keyPressed[K_QUICK_SWAP]) trigger_action(HA_NEXT_HERO);
    for (int i = 0; i < 9; i++) if (g.keyPressed[K_SLOT1 + i]) { switch_hero(i); break; }
    if(g.route.walkIn){
        g.route.voiceT=std::max(0.f,g.route.voiceT-dt);
        g.quickCd=std::max(0.f,g.quickCd-dt);
        float x=float(g.keyDown[K_RIGHT])-float(g.keyDown[K_LEFT])+g.joyX+pad_move_x();
        float y=float(g.keyDown[K_DOWN])-float(g.keyDown[K_UP])+g.joyY+pad_move_y();
        if(g.autoBot){x=1;y=0;}
        float speed=HEROES[g.active].speed*dt/std::max(1.f,hypotf(x,y));
        g.playerX=clampX(g.playerX+x*speed);
        g.playerY=clampY(g.playerY+.76f*y*speed);
        g.camX=clampf(g.playerX-196,360,g.route.finish-420);
        g.playerMoving=hypotf(x,y)>.05f;
        if(g.playerMoving)g.playerAnimT+=dt;
        if(fabsf(x)>.1f)g.playerFacing=x>0?1:-1;
        if(g.playerX>=g.route.next){
            g.route.walkIn=g.route.passage=false;
            g.joyHeld=false;g.joyX=g.joyY=0;
            audio_sfx(SFX_BLIP);
            start_dialogue(g.curBeat->dialogueId);
            if(g.dlgId==DLG_TUNNEL_DESCEND) g.dlgLine=1;
            game_save_checkpoint();
        }
        return;
    }
    if (g.keyPressed[K_DODGE]) do_dodge();
    if (g.keyPressed[K_S1]) cast_skill(0);
    if (g.keyPressed[K_S2]) cast_skill(1);
    if (g.keyPressed[K_S3]) cast_skill(2);
    if (g.keyPressed[K_SUMMON]) trigger_action(HA_SUMMON_LIU);
    if (g.keyPressed[K_INTERACT]) try_player_interact();
    if (g.keyPressed[K_ATTACK]) basic_attack();
    // 自动测试
    // 瞬移、连携和击退可能落在掩体内。沿最近的可通行方向挤出，避免卡住。
    if(collides_props(g.playerX,g.playerY,9)) {
        for(int r=1;r<=96;++r){
            bool free=false;
            for(int side=0;side<4;++side){
                float x=clampX(g.playerX+(side==2?r:side==3?-r:0));
                float y=clampY(g.playerY+(side==0?r:side==1?-r:0));
                if(!collides_props(x,y,9)){g.playerX=x;g.playerY=y;free=true;break;}
            }
            if(free)break;
        }
    }
    if (g.autoBot) run_auto_bot(dt);
    if ((g.keyDown[K_ATTACK] || g.input.padAttack || g.input.mouseAttack) && cur_hero().atkCd <= 0.0f) basic_attack();
    update_tutorial_step(dt);
    move_fighter(dt);
    if(g.route.active) {
        float focus=clampf(g.playerX-202.f,360.f,g.route.finish-428.f);
        g.camX=clampf(lerpf(g.camX,focus,1-expf(-9*dt)),g.playerX-402,g.playerX-50);
    } else g.camX=360;
    int previousBeat=g.beatIdx;
    update_arena_items(dt);
    if (g.state != GS_PLAY || g.beatIdx!=previousBeat) return;

    // 波次 / Boss 调度
    if (g.curBeat->kind == BEAT_WAVE) {
        if (!g.waveSpawned) {
            g.closeDelay -= dt;
            if (g.closeDelay <= 0.0f) spawn_wave_now(g.curBeat->waveId);
        } else if (!g.beatClearPending) {
            int survivors=0; bool anchored=false;
            for(auto& e:g.enemies) if(e.alive) {
                ++survivors;
                if(e.type==ET_TURRET || e.type==ET_SNIPER) anchored=true;
            }
            int steps=wave_step_count(g.curBeat->waveId);
            if(g.route.active && g.waveStep+1<steps){
                // 远程火力点必须先压下，最多带两名追兵推进。下一段只由玩家位置触发。
                g.route.passage=survivors<=2 && !anchored;
                if(g.route.passage && g.playerX>=g.route.next){
                    ++g.waveStep;
                    g.arenaR+=LEG; g.route.next+=LEG; g.route.passage=false;
                    spawn_wave_step(g.curBeat->waveId,g.waveStep);
                }
            } else if (survivors==0) {
                if(g.curBeat->waveId==W_TUTORIAL && !g.autoBot && !g.tutorialDone &&
                   g.waveStep==steps-1 && !g.tutSpared && g.tutorialStep<=4 && !g.tutPerfect){
                    // Always leave a live sparring target for the red flash.
                    auto& spar=spawn_enemy(ET_DEADPOOL,clampX(g.playerX+(g.playerX<ARENA_X?115:-115)),206);
                    spar.spawnT=.3f;g.tutSpared=true;
                }else if (g.waveStep < steps - 1) {
                    g.waveStep++;
                    spawn_wave_step(g.curBeat->waveId, g.waveStep);
                    fx_text((float)ARENA_X, 252.0f, u8"敌袭", 0xFFB0A0, 17.0f, 0.8f);
                } else {
                    g.beatClearPending = true; g.beatClearT = g.route.active?.24f:1.05f;

                    add_burst(g.playerX, g.playerY, 14, 0xBCE9FF, 190.0f, 0.6f, 1, -30.0f);
                }
            }
        }
    } else if (g.curBeat->kind == BEAT_BOSS) {
        if (g.closeDelay > 0.0f) {
            g.closeDelay -= dt;
            if (g.closeDelay <= 0.0f) spawn_boss_phase(g.curBeat->bossId);
        } else if (g.bossActive) {
            Enemy* b = enemy_by_id(g.bossId);
            if (!b || !b->alive) {
                g.bossActive = false; g.beatClearPending = true;
                g.beatClearT = (g.bossPhaseId == BOSS_REN_4 || g.bossPhaseId == BOSS_WYVERN) ? 2.1f : 1.7f;
            }
        }
    }

    update_story_combat(dt);
    if (g.state != GS_PLAY) return;
#ifdef GOUZU_P2P
    coop::movePartner(dt);
#endif
    update_enemies(dt);
    if (g.state != GS_PLAY) return;
    update_projectiles(dt);
    update_zones(dt);
    update_red_qte(dt);
    if (g.state != GS_PLAY) return;
    if (g.closeDelay <= 0.0f) {
        Enemy* b = g.bossActive ? enemy_by_id(g.bossId) : nullptr; g.bossPtr = b;
        if (g.bossActive && !b) { g.bossActive = false; g.beatClearPending = true; g.beatClearT = 1.5f; }
    }

    if (g.state != GS_PLAY) return;
    if (g.beatClearPending) {
        if (g.exitGateActive) {
            g.exitGateT += dt;
            if (g.exitGateOpen && dist2(g.playerX, g.playerY, g.exitGateX, g.exitGateY) < 27.0f) trigger_manual_exit();
        } else {
            g.beatClearT -= dt;
            if (g.beatClearT <= 0.0f) {
                if (g.exitMode > 0) {
                    g.exitGateActive = true; g.exitGateOpen = (g.exitMode == 1); g.exitGateT = 0.0f;
                    g.consoleUsed = (g.exitMode != 2);

                    audio_sfx(SFX_UI);
                } else { g.beatClearPending = false; next_beat(); return; }
            }
        }
    }
}

void run_auto_bot(float dt) {
    (void)dt;
    HeroState& h = cur_hero();
    if (h.hp <= 0.0f) return;
    if (g.redQteActive && !g.dodging && g.stamina>=DODGE_COST) { do_dodge(); return; }
    // 回归脚本通过正常移动、切换与技能破解首领。不能直接写入首领进度。
    for(const auto& e:g.enemies)if(e.alive&&e.boss&&!e.duel.broken&&e.phaseId>=0){
        auto cue=boss_cue(e);
        float x=e.x,y=e.y;
        bool box=e.phaseId==BOSS_OPTIC_GUARD&&e.duel.step;
        if(box||e.phaseId==BOSS_REN_2){x=g.arenaL+45;y=206;}
        if(e.phaseId==BOSS_REN_1&&g.liuSummonT>0){x=g.liuX;y=g.liuY;}
        float r=std::max(1.f,dist2(x,y,g.playerX,g.playerY));
        float near=box||cue.input=='>'?20.f:e.radius+27.f;
        g.joyX=r>near?(x-g.playerX)/r:0;
        g.joyY=r>near?(y-g.playerY)/r:0;
        if(e.spawnT>.34f)return;
        if(cue.input=='L'){if(g.liuSummonT<=0)trigger_action(HA_SUMMON_LIU);return;}
        if(cue.input=='>')return;
        if(cue.hero>=0&&cue.hero!=g.active){
            if(g.quickBot){trigger_action(HA_NEXT_HERO);return;}
            for(int i=0;i<g.rosterCount;i++)if(g.roster[i]==cue.hero){switch_hero(i,true);break;}
            return;
        }
        // Wait for the handoff before starting a shorter time-zero window.
        if(g.quickBot && cue.hero==H_LJZ && cue.input=='U' && g.quickCd>.1f &&
            (e.phaseId==BOSS_ZHANG_GLACIER||e.phaseId==BOSS_REMNANT))return;
        if(r<near+22 || (!box&&(cue.hero==H_LPY||cue.hero==H_HZX))){
            if(cue.input=='U'||cue.input=='O')cast_skill(cue.input=='U'?0:2);
            if(cue.input=='J'||e.phaseId==BOSS_OPTIC_GUARD)basic_attack();
        }
        return;
    }
    // 先沿障碍的外沿绕行至中央通道，再向当前实际目标移动。
    if ((g.route.active && g.route.passage && all_enemies_dead()) ||
        (g.beatClearPending && g.exitGateActive)) {
        float tx = g.exitGateActive ? g.exitGateX : g.route.next+20;
        float ty = g.exitGateActive ? g.exitGateY : 206;
        if (g.exitGateActive && !g.exitGateOpen && g.exitMode==2) {
            for(auto& p:g.props) if(p.kind==9){tx=p.x+p.w/2;ty=p.y+p.h/2;break;}
            if(g.interactPromptKind==1){try_player_interact();return;}
        }
        float dx=tx-g.playerX,dy=ty-g.playerY;
        if(fabsf(g.playerY-206)>12 && (fabsf(dx)>32 || fabsf(ty-206)<1)){
            dx=0;dy=206-g.playerY;
            for(const auto& p:g.props)if(p.solid &&
                    g.playerX>p.x-9 && g.playerX<p.x+p.w+9 &&
                    ((dy>0 && p.y>g.playerY && p.y<206)||
                     (dy<0 && p.y+p.h<g.playerY && p.y+p.h>206))){
                dx=(g.playerX<p.x+p.w/2 && p.x>g.arenaL+24) || p.x+p.w>g.arenaR-24 ? -1 : 1;
                float around=dx>0?p.x+p.w+10:p.x-10;
                if(collides_props(around,g.playerY,9))dx=-dx;
                dy=0;break;
            }
        }
        float dl=std::max(1.f,hypotf(dx,dy));
        g.joyX=dx/dl;g.joyY=dy/dl;
        return;
    }
    Enemy* target = nearest_enemy(g.playerX, g.playerY, 1200.0f);
    float ix = 0.0f, iy = 0.0f;
    float dangerX = 0.0f, dangerY = 0.0f; int nearBullets = 0; bool immediateDanger = false;
    // 弹幕规避
    for (auto& p : g.projs) {
        if (p.fromPlayer || p.dead) continue;
        float dx = g.playerX - p.x, dy = g.playerY - p.y; float d = sqrtf(dx * dx + dy * dy);
        float pvx = p.vx * (p.fromPlayer ? 1.0f : enemy_speed_scale()), pvy = p.vy * 0.78f * (p.fromPlayer ? 1.0f : enemy_speed_scale());
        float spd = sqrtf(pvx * pvx + pvy * pvy);
        float threat = (spd > 1.0f) ? std::max(0.0f, -(dx * pvx + dy * pvy) / spd) : 0.0f; // 速度朝向我方的威胁时间
        if (d < 152.0f) {
            float w = (152.0f - d) / 152.0f;
            float dir = (dx * pvx + dy * pvy) > 0.0f ? 1.0f : 0.45f;
            dangerX += dx / (d + 14.0f) * (1.4f + w * 2.6f) * dir;
            dangerY += dy / (d + 14.0f) * (1.4f + w * 2.6f) * dir;
            nearBullets++;
            if (d < 48.0f && threat < 0.34f) immediateDanger = true;
        }
    }
    // 区域与预警规避
    for (auto& z : g.zones) {
        if (z.fromPlayer || z.dead) continue;
        if (z.kind == ZK_FIRE_RAIN && z.delay < 0.55f) {
            float d = dist2(g.playerX, g.playerY, z.x, z.y);
            if (d < z.radius + 24.0f) {
                float dx = g.playerX - z.x, dy = g.playerY - z.y; float dl = std::max(1.0f, sqrtf(dx * dx + dy * dy));
                dangerX += dx / dl * 2.0f; dangerY += dy / dl * 1.3f; if (d < z.radius) immediateDanger = true;
            }
        }
        if (z.kind == ZK_BURNING_GROUND && z.ttl > 0.2f) {
            float d = dist2(g.playerX, g.playerY, z.x, z.y);
            if (d < z.radius + 12.0f) {
                float dx = g.playerX - z.x, dy = g.playerY - z.y; float dl = std::max(1.0f, sqrtf(dx * dx + dy * dy));
                dangerX += dx / dl * 1.1f; dangerY += dy / dl * 0.8f;
            }
        }
        if (z.kind == ZK_GRAVITY) {
            // 向重力场外移动
            float d = dist2(g.playerX, g.playerY, z.x, z.y);
            if (d < z.radius * 1.35f) {
                float dx = g.playerX - z.x, dy = g.playerY - z.y; float dl = std::max(1.0f, sqrtf(dx * dx + dy * dy));
                float w = (d < z.radius) ? 2.2f : 1.0f;
                dangerX += dx / dl * w; dangerY += dy / dl * w * 0.8f;
            }
        }
    }
    for (auto& f : g.fxs) {
        if (f.kind == FXK_CIRCLE_WARN && f.t < f.life * 0.96f) {
            float d = dist2(g.playerX, g.playerY, f.x, f.y);
            if (d < f.radius + 20.0f) {
                float dx = g.playerX - f.x, dy = g.playerY - f.y; float dl = std::max(1.0f, sqrtf(dx * dx + dy * dy));
                float w = d < f.radius * 0.7f ? 2.4f : 1.2f;
                dangerX += dx / dl * w; dangerY += dy / dl * w * 0.8f;
                if (d < f.radius * 0.62f && f.life - f.t < 0.35f) immediateDanger = true;
            }
        }
        if (f.kind == FXK_LINE_WARN && f.t < f.life * 0.96f) {
            float d = segment_dist(g.playerX, g.playerY, f.x, f.y, f.x2, f.y2);
            float width = f.radius + 22.0f;
            if (d < width) {
                float ax = f.x2 - f.x, ay = f.y2 - f.y; float l = std::max(1.0f, sqrtf(ax * ax + ay * ay));
                float nx = -ay / l, ny = ax / l;
                float side = ((g.playerX - f.x) * nx + (g.playerY - f.y) * ny) >= 0.0f ? 1.0f : -1.0f;
                dangerX += nx * side * 2.1f; dangerY += ny * side * 1.9f;
                if (f.life - f.t < 0.4f) immediateDanger = true;
            }
        }
    }
    bool melee = (g.active == H_QYD || g.active == H_CSJ || g.active == H_LJZ || g.active == H_LHX || g.active == H_WMQ);
    float dist = 0.0f;
    if (target) {
        float dx = target->x - g.playerX, dy = target->y - g.playerY; dist = std::max(1.0f, sqrtf(dx * dx + dy * dy));
        float desired = melee ? target->radius + 34.0f : (g.active == H_FZX ? 178.0f : 152.0f);
        if (dist > desired + 24.0f) { ix += dx / dist; iy += dy / dist * 0.8f; }
        else if (dist < desired - 30.0f && !melee) { ix -= dx / dist; iy -= dy / dist * 0.8f; }
        else if (!melee) {
            float s = sinf((float)g.time * 0.85f + (float)g.active * 1.3f) >= 0.0f ? 1.0f : -1.0f;
            ix += -dy / dist * 0.5f * s; iy += dx / dist * 0.36f * s;
        }
    }
    ix += dangerX * 2.7f; iy += dangerY * 2.05f;
    if (g.playerX < g.arenaL + 26.0f) ix += 0.8f;
    if (g.playerX > g.arenaR - 26.0f) ix -= 0.8f;
    if (g.playerY < g.arenaT + 24.0f) iy += 0.55f;
    if (g.playerY > g.arenaB - 22.0f) iy -= 0.55f;
    float len = sqrtf(ix * ix + iy * iy);
    if (len > 1.0f) { ix /= len; iy /= len; len = 1.0f; }
    g.joyX = ix; g.joyY = iy;
    // 普攻
    if (target) {
        bool inRange = melee ? (dist <= HEROES[g.active].atkRange + target->radius + 20.0f) : true;
        if (inRange && h.atkCd <= 0.0f) basic_attack();
    }
    // 技能
    int id = g.active;
    if (target) {
        for (int s = 0; s < 3; s++) {
            if (g.active != id) break;
            if (h.cd[s] > 0.0f) continue;
            bool use = true;
            if (id == H_HZX && s == 1) use = (h.hp < HEROES[id].maxHp * 0.72f || nearBullets > 0 || dist < 118.0f);
            if (id == H_LHX && s == 1) use = (h.hp < HEROES[id].maxHp * 0.78f || dist < 130.0f);
            if (id == H_CSJ && s == 1) use = (dist < 128.0f);
            if (id == H_WMQ && s == 2) use = (dist < 172.0f);
            if (id == H_QYD && s == 2) use = (dist > 30.0f && dist < 230.0f);
            if (id == H_LHX && s == 0) use = (dist > 42.0f && dist < 270.0f);
            if (id == H_WMQ && s == 1) use = (dist > 46.0f && dist < 250.0f);
            if (id == H_QYD && s == 1) use = true;
            if (id == H_LJZ && s == 0) use = ((target->boss || target->maxHp > 70.0f) && dist < 330.0f);
            if (id == H_LYZ && s == 2) use = (h.hp > HEROES[id].maxHp * 0.5f && dist < 190.0f);
            if (id == H_LYZ && s == 0) use = (h.hp < HEROES[id].maxHp * 0.88f);
            if (s == 1) use = true; // 连携攻击：停帧链式接力
            if (use) cast_skill(s);
            if (g.active != id) break;
        }
    }
    // 刘浩翔支援：压力大时替队伍扛弹
    if (can_summon_liu() && g.liuSummonCd <= 0.0f && g.liuSummonT <= 0.0f && (g.sharedHp < g.sharedMaxHp * 0.82f || nearBullets > 6 || immediateDanger)) {
        trigger_action(HA_SUMMON_LIU);
    }
    // 闪避
    if (g.stamina>=DODGE_COST && !g.dodging && (immediateDanger || (nearBullets >= 4 && g.stamina>=60))) {
        if (len > 0.15f) { float dl = std::max(0.01f, sqrtf(g.joyX * g.joyX + g.joyY * g.joyY)); g.joyX /= dl; g.joyY /= dl; }
        else { g.joyX = (float)(-g.playerFacing); g.joyY = 0.0f; }
        do_dodge();
    }
    // 切换角色（剧情指定出战节拍内不换人；共享血条下低血不再靠换人续命，只做输出循环轮换）
    // 首领入场前保留剧情指定的首发队员，避免空场轮换消耗四秒快切。
    if (!target && g.curBeat && g.curBeat->kind == BEAT_BOSS) return;
    g.autoSwitchT--;
    bool low = false;
    if (g.autoSwitchT <= 0) g.autoSwitchT = 400 + irand(0, 200);
    if (low || g.autoSwitchT <= 1) {
        int pick = -1; float bestRatio = -1.0f;
        if (low) {
            for (int step = 1; step < g.rosterCount; step++) {
                int slot = (g.activeSlot + step) % g.rosterCount; int hid = g.roster[slot];
                if (hid == g.active || !hero_usable(hid)) continue;
                float r = g.heroes[hid].hp / HEROES[hid].maxHp;
                if (r > bestRatio) { bestRatio = r; pick = slot; }
            }
        } else {
            for (int step = 1; step < g.rosterCount; step++) {
                int slot = (g.activeSlot + step) % g.rosterCount; int hid = g.roster[slot];
                if (hid != g.active && hero_usable(hid)) { pick = slot; break; }
            }
        }
        if(pick>=0){if(g.quickBot)trigger_action(HA_NEXT_HERO);else switch_hero(pick,true);}
    }
}

void update_game(float dt) {
    const auto previousState=g.state;
    device_frame(std::min(.05f,dt));
#ifdef GOUZU_RAID
    if(raid::active){raid::update(dt);return;}
#endif
    if(g.editMode){
        if(g.keyPressed[K_CANCEL])control_action(4);
        return;
    }
    float realDt = clampf(dt, 0.0f, 0.05f);
    // 暂停期间不推进台词、人物、粒子、淡入或场景时钟。
    if(g.state==GS_DIALOGUE && g.keyPressed[K_CANCEL]){trigger_action(HA_PAUSE);return;}
    if(g.state==GS_PAUSE && g.pauseFrom==GS_DIALOGUE){update_menu(realDt);return;}
    g.lastDt = realDt; g.time += realDt;
    // 唯一允许的慢放：完美闪避红光必杀后的 0.5 秒慢动作；技能与连携释放均不再停帧/慢放
    bool slow = (g.slowmoT > 0.0f && g.state == GS_PLAY && g.comboHandoffT <= 0.0f);
    if (g.slowmoT > 0.0f) g.slowmoT = std::max(0.0f, g.slowmoT - realDt);
    float simDt = slow ? realDt * 0.28f : realDt;
    if(g.state==GS_PLAY&&!g.rosterOpen){
        for(auto& e:g.enemies)if(e.boss && e.lossHp>e.hp){
            if(e.lossHold>0)e.lossHold=std::max(0.f,e.lossHold-realDt);
            else e.lossHp=std::max(e.hp,e.lossHp-realDt*(e.maxHp*.18f+(e.lossHp-e.hp)*7));
        }
    }
    switch (g.state) {
        case GS_TITLE: update_title(realDt); break;
        case GS_PLAY: update_play(simDt); break;
        case GS_DIALOGUE: update_dialogue(realDt); break;
        case GS_FX: update_fx(realDt); break;
        case GS_CG: update_cg(realDt); if(g.state==GS_CG)update_menu(0); break;
        case GS_CHEST: update_chest(realDt); if(g.state==GS_CHEST)update_menu(0); break;
        case GS_EQUIP: update_equip(realDt); update_menu(realDt); break;
        default: update_menu(realDt); break;
    }
    if(g.state!=previousState)g.hits.clear();
    if(g.state!=GS_PLAY||g.rosterOpen){
        g.input.padAttack=g.input.mouseAttack=false;
    }
    g.input.mouseAim=false;
    // 黑场淡入（连续剧情切场与开场用）
    if (g.state == GS_CLEAR) g.fadeBlack = 0.0f;
    else g.fadeBlack = std::max(0.0f, g.fadeBlack - realDt * 2.4f);
    // 通用视觉衰减（UI 时钟按真实时间，战斗慢放不影响界面响应）
    for (int pi = 0; pi < 6; pi++) g.pressFx[pi] = std::max(0.0f, g.pressFx[pi] - realDt * 4.2f);
    g.sceneT += realDt;
    if (g.state != GS_PLAY) g.beatT += 0.0f;
    g.flashWhite = std::max(0.0f, g.flashWhite - realDt * 2.8f);
    if (g.castFxT > 0.0f) g.castFxT = std::max(0.0f, g.castFxT - realDt);
    g.flashRed = std::max(0.0f, g.flashRed - realDt * 2.2f);
    g.shake = std::max(0.0f, g.shake - realDt * 2.4f);
    if (g.shake > 0.02f) { g.shakeX = frandRange(-1.0f, 1.0f) * g.shake * 5.0f; g.shakeY = frandRange(-1.0f, 1.0f) * g.shake * 4.0f; }
    else { g.shakeX = 0.0f; g.shakeY = 0.0f; }
    update_fx_entities(simDt);
    update_ghosts(simDt);
    update_texts(realDt);
    update_particles(simDt);
    add_screen_particles_ambient(simDt);
    // 清理过旧文本/粒子上限
    if (g.texts.size() > 110) g.texts.erase(g.texts.begin(), g.texts.begin() + (g.texts.size() - 110));
    if (g.parts.size() > 1150) g.parts.erase(g.parts.begin(), g.parts.begin() + (g.parts.size() - 1150));
}
