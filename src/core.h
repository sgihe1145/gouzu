// 狗族：工附晨曦 — 原生 2D 动作游戏 · 核心声明
#pragma once
#include <cairo.h>
#include <cstdint>
#include <string>
#include <vector>
#include <deque>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>

// ============================ 基础尺寸 ============================
static constexpr float VIEW_W = 480.0f, VIEW_H = 360.0f;     // 像素场景内部尺寸
static constexpr float DESIGN_W = 1280.0f, DESIGN_H = 720.0f; // 窗口设计尺寸
static constexpr float SCENE_W = 960.0f;                      // 左侧像素场景显示宽度
static constexpr float ROSTER_X = 960.0f, ROSTER_W = 320.0f;
static constexpr float BGW = 528.0f, BGH = 360.0f;            // 背景缓存（多 48px 以支持视差）
static constexpr float ARENA_X = 600.0f;                      // 所有战斗场地的世界中心
static constexpr float FLOOR_MIN_Y = 62.0f, FLOOR_MAX_Y = 350.0f; // 俯视方格战场：384×288（4:3，16×12 个 24px 方格）
static constexpr float PERFECT_DODGE_SLOWMO = 0.5f;             // 完美闪避慢放时长：0.5 秒
static constexpr float PERFECT_DODGE_HEAL = 0.12f;              // 完美闪避回复共享生命上限的 12%

// ============================ 角色 ============================
enum HeroId {
    H_QYD = 0, // 曲以达
    H_CSJ = 1, // 才盛杰
    H_LJZ = 2, // 李佳铮
    H_LPY = 3, // 李鹏宇
    H_LHX = 4, // 刘浩翔
    H_WMQ = 5, // 王明谦
    H_HZX = 6, // 黄梓轩
    H_FZX = 7, // 樊宗希
    H_LYZ = 8, // 李昀泽（通关后解锁 / 序章可用）
    HERO_COUNT = 9
};
enum SpeakerId { SP_ZHANG = 9, SP_REN = 10, SP_NARR = 11, SP_MIAO = 12, SP_LIN = 13, SP_HUO = 14, SP_COUNT = 15 };

struct SkillDef {
    std::string name;
    std::string desc;
    float cd;
};
struct HeroDef {
    int id;
    std::string name;
    std::string role;
    std::string quote;
    uint32_t color;      // 主题色
    uint32_t color2;     // 辅助色
    float maxHp;
    float defense;       // 0..0.35
    float speed;
    float atkDmg;
    float atkInterval;
    float atkRange;
    SkillDef skills[3];
};
extern HeroDef HEROES[HERO_COUNT];
void init_data();
void init_sequel_data();

// ============================ 永久成长：饰品与天赋球 ============================
// 存档的饰品位序固定。沿用四个原本没有获取途径的槽位。
enum KeepsakeId { ACC_WHISTLE=0, ACC_CRYSTAL=8, ACC_ICE=9, ACC_CREST=10, ACC_SCALE=14, ACC_OWL = 4, ACC_PURE = 6, ACC_H145 = 11, ACC_EARPIECE = 1, ACC_BRACER = 3, ACC_EMBER = 5, ACC_BELL = 7, ACC_GUARD = 2, ACC_MIRROR = 12, ACC_THUNDER = 13, ACC_FEATHER = 15, ACC_SHEATH = 16 };
struct AccessoryDef {
    int id;
    const char* name;
    const char* desc;
    int tier;            // 1..4，随剧情推进逐级变强
    uint32_t color;
    float atk;           // 伤害增幅（比例，0.04 = +4%）
    float hp;            // 共享生命增幅
    float speed;         // 移动速度增幅
    int rewardStage = -1;
    const char* effect = nullptr;
};
static constexpr int ACC_COUNT = 17;
extern AccessoryDef ACCESSORIES[ACC_COUNT];

enum TalentId { TAL_DODGE_CD = 0, TAL_DODGE_IFRAME, TAL_QTE_WINDOW, TAL_SKILL_DMG, TAL_HP, TAL_COUNT };
struct TalentDef {
    const char* name;
    const char* desc;
    const char* perLv;
    int maxLv;
    uint32_t color;
};
extern TalentDef TALENTS[TAL_COUNT];

float equip_atk_mul();
float equip_hp_mul();
float equip_speed_mul();
float talent_skill_mul();
float talent_hp_mul();
constexpr float DODGE_COST=30, MAX_STAMINA=90;
float stamina_rate();
float talent_dodge_iframe();
float talent_qte_window();
int talent_lv(int id);
bool accessory_owned(int id);
void grant_accessory(int id);
void grant_talent(int id);
void equip_accessory_slot(int slot, int accId);
void unequip_slot(int slot);
void refresh_stage_stats(bool preserveHp);
void open_chest_now();
void claim_chest_reward();
void update_cg(float dt);
void update_chest(float dt);
void update_equip(float dt);
int get_owned_accessories(int* out, int maxN);
int get_equipped_accessory(int slot);

// ============================ 场景 / 章节 ============================
enum SceneId {
    SC_PROLOGUE = 0, // 雨夜燃烧的工附庄园
    SC_CLUB,         // 私人俱乐部顶层
    SC_GARAGE,       // 地下车库 / 移动数据中心
    SC_FACTORY,      // 暴雨中的红星第七炼钢厂
    SC_TUNNEL,       // 地下二层通道（激光机关）
    SC_HALL,         // 地下中转大厅
    SC_GATE,         // 青铜大门
    SC_FURNACE,      // 废弃高炉车间
    SC_ABYSS,        // 地下三层深渊 / 龙王巢穴
    SC_DAWN,         // 雨停后的破晓废墟
    SC_CEMETERY,     // 西山墓园
    // ===== 第二部《光与尘之歌》 =====
    SC_DRAGON_BRIDGE,   // 卢布尔雅那 · 龙桥冷雾
    SC_KARST_MARKET,    // 喀斯特地底黑市 · 止水铺/拍卖厅
    SC_IRON_ALLEY,      // 铁匠巷晨雨
    SC_HALF_MOUNTAIN,   // 半山酒店 · 双子塔远眺/地下训练场
    SC_TOWER_LIGHT_25,  // 光之塔 25F 折射激光长厅
    SC_TOWER_LIGHT_28,  // 光之塔 28F 纯白中庭
    SC_TOWER_LIGHT_32,  // 光之塔 32F 旋转镜阵
    SC_TOWER_DARK_11,   // 尘之塔 11F 死黑回廊
    SC_TOWER_DARK_22,   // 尘之塔 22F 毒雾铁棺
    SC_TOWER_DARK_34,   // 尘之塔 34F 黑灰缓冲室
    SC_SKYBRIDGE,       // 双塔 35F 空中连廊 · 空保险室
    // ===== 第三部《悼亡的野心家》 =====
    SC_MANOR_CELLAR,    // 黑松庄园地下长廊 / 档案室
    SC_MANOR_CAVE,      // 黑松庄园喀斯特溶洞战备库
    SC_PINE_HELIPAD,    // 黑松林停机坪
    SC_H145_CABIN,      // H145 机舱 · 阿尔卑斯暴风雪
    SC_GLACIER_GATE,    // 勃朗峰冰川雪坪 / 冰门
    SC_GLACIER_ICE,     // 冰门内 · 隔离舱与源茧
    SC_HIGHWAY, SC_INVERTED, SC_RESONANCE, SC_THRONE, SC_MORNING, SC_SPILLWAY, SC_ROOM207, SC_EAST_PINE,
    SC_COUNT
};
enum FxId {
    FX_LEIYIN = 0,       // 言灵·莱茵
    FX_LASER_TRAP = 1,   // 炼金自毁机关 + 审判篮球
    FX_BRONZE_GATE = 2,  // 青铜御座推开巨门
    FX_WIND_FIRE = 3,    // 风王之瞳 + 君焰火龙卷
    FX_ZHANG_SLASH = 4,  // 孤刀断怨 + 黑暗中的黄金瞳
    FX_GUNGNIR = 5,      // 昆古尼尔 + 青铜挽歌
    FX_TIME_ZERO = 6,    // 时间零 + 千刃反噬
    FX_ERASE = 7,        // Something for Nothing
    FX_DAWN = 8,         // 晨曦
    FX_COUNT
};
enum DlgId {
    DLG_PROLOGUE_OPEN = 0,
    DLG_PROLOGUE_WAVE,
    DLG_PROLOGUE_LAST,
    DLG_PROLOGUE_END,
    DLG_CLUB_1,
    DLG_CLUB_2,
    DLG_GARAGE,
    DLG_FACTORY_ARRIVE,
    DLG_FACTORY_SONAR,
    DLG_TUNNEL_DESCEND,
    DLG_AFTER_TRAP,
    DLG_HALL_HORDE,
    DLG_BRONZE_DOOR,
    DLG_GATE_OPEN,
    DLG_ZHANG_TAUNT,
    DLG_WIND_PLAN,
    DLG_ZHANG_COWARD,
    DLG_BLACKOUT,
    DLG_REN_INTRO,
    DLG_REN_P1_END,
    DLG_LIU_LAST,
    DLG_TIME_INTRO,
    DLG_LJZ_RISES,
    DLG_AFTER_ERASE,
    DLG_DAWN,
    DLG_CEMETERY_1,
    DLG_CEMETERY_2,
    DLG_COUNT
};
enum BossPhaseId {
    BOSS_WYVERN = 0,
    BOSS_ZHANG_1,
    BOSS_ZHANG_2,
    BOSS_REN_1,
    BOSS_REN_2,
    BOSS_REN_3,
    BOSS_REN_4,
    BOSS_OPTIC_GUARD,
    BOSS_BLIND_BEAST,
    BOSS_ZHANG_CAVE,
    BOSS_ZHANG_GLACIER,
    BOSS_LINLI_1,
    BOSS_LINLI_2,
    BOSS_HUO, BOSS_REMNANT,
    BOSS_COUNT
};
enum WaveId {
    W_TUTORIAL = 0,
    W_PROLOGUE_2,
    W_MERC_OUTER,
    W_HALL_HORDE,
    W_HALL_TURRETS,
    W_HEAVY_1,
    W_HEAVY_2,
    W_HEAVY_3,
    W_IRON_ALLEY,
    W_LIGHT_25,
    W_LIGHT_28,
    W_DARK_11,
    W_DARK_22,
    W_MANOR_ESCAPE,
    W_HELIPAD,
    W_GLACIER_ELITES,
    W_HOUNDS, W_SPILLWAY, W_BOUNTY, W_EAST_PINE,
    WAVE_COUNT
};
enum CgId {
    CG_BRIDGE = 0, CG_CUNYU, CG_MARKET, CG_ALLEY, CG_TOWERS, CG_ATRIUM,
    CG_SKYBRIDGE_STAB, CG_MIRROR, CG_HELI, CG_GLACIER, CG_INDRA, CG_WHITE, CG_COUNT
};

// 演出跟随台词，点按翻页立即结束，不改变剧情计时。
enum class Gesture {
    Talk, Pinned, Cover, Reach, Farewell, Arms, Shoulder, Banter, Halt,
    Alarm, Duck, Photo, Glasses, Refract, Catch, Support, Carry, Hide, Recall
};
// Optional cutaways are tied to dialogue progress, including skip and pause.
enum class Shot { Wide, Close, Drop, Radio, Smoke, Tin, Watch, Bed, Map, Cellar,
    Pine, Water, Lock, Snow, Garden, White, Bridge, Blade, Dark, Light, Case,
    Wanted, Broken, Lance, Receipt, EmptyWrist, Hatch, Flare, Ricochet, Shoulder,
    Market, Bid, Vial, Raise, Vacant, Road, Pass, Door,
    Serum, Pulse, Court, Calm, Bread, Drill, Tap, Ambush,
    BlackBlade, Save, Seal, Listen, Sight, BankA, BankB, BankC,
    Valve, Breath, Glass, Short, Bandage, Ash, Grip, Recoil,
    Ridge, Static, Needle, Ledge, IceFog, Step, Conduit, Edge,
    Severed, Inject, Shatter, Relay, Buried, Lift, Carry, Retreat,
    Support, AlarmOff, Flight, Rhine, RhineEnd, Four, Radar, Rush, DoorLift,
    Eyes, Shards, After, Loop, Rescue, Parcel, Ruler };
struct DLine {
    int speaker; const char* text;
    Gesture gesture=Gesture::Talk;
    Shot shot=Shot::Wide;
    int left=-1, right=-1;
};
struct DialogueDef { std::vector<int> cast; std::vector<DLine> lines; };
extern std::vector<DialogueDef> DIALOGUES;

enum BeatKind { BEAT_DIALOGUE, BEAT_WAVE, BEAT_BOSS, BEAT_FX, BEAT_END, BEAT_CG, BEAT_CHEST };
struct Beat {
    BeatKind kind;
    int scene;
    int dialogueId;
    int fxId;
    int waveId;
    int bossId;
    std::string objective;
    // 第二/三部扩展：剧情 CG 与战后宝箱
    int cgId = -1;
    int chestKind = -1;     // 0 饰品 1 天赋球
    int chestArg = -1;      // 饰品/天赋 ID
    int chestSerial = -1;   // 唯一宝箱编号（0..63，写入永久领取掩码）
    int chestTier = 1;
};
struct StageDef {
    int id;
    std::string kicker;
    std::string title;
    std::string quote;
    bool hasCombat;
    std::vector<Beat> beats;
};
extern std::vector<StageDef> STAGES;
constexpr int INTERLUDE = 7, INTERLUDE_LENGTH = 6;
constexpr int PART_TWO = INTERLUDE + INTERLUDE_LENGTH, PART_THREE = PART_TWO + 10;
constexpr int RESCUE_LENGTH = 4, MANOR = PART_THREE + RESCUE_LENGTH;
constexpr int ALLEY = PART_TWO + 2, TOWERS = PART_TWO + 3, SNOWLINE = MANOR + 4;

// ============================ 实体 ============================
enum EnemyType {
    ET_DEADPOOL = 0,
    ET_MUTANT,
    ET_HEAVY,
    ET_MERC,
    ET_SNIPER,
    ET_TURRET,
    ET_WYVERN,
    ET_ZHANG,
    ET_REN,
    ET_REDSCARF,
    ET_POISON,
    ET_OPTIC_GUARD,
    ET_BLIND_BEAST,
    ET_ZHANG_MIRROR,
    ET_LINLI
};
enum ProjKind {
    PK_PLAYER_GENERIC = 0, // 朝目标飞行
    PK_PLAYER_HOMING,
    PK_PLAYER_BOUNCE,
    PK_WIND_CRESCENT,
    PK_SLASH_WAVE,
    PK_CLAW_ARC,
    PK_FIRE_CRESCENT,
    PK_WIND_BLADE,
    PK_DATA_BOLT,
    PK_EMBER,
    PK_BASKETBALL,
    PK_BLOOD_BLADE,
    PK_HOLO_BEAM,
    PK_ENEMY_BULLET,
    PK_ENEMY_SNIPER,
    PK_ENEMY_ORB,
    PK_ENEMY_GUNGNIR,
    PK_ENEMY_FIRE,
    PK_ENEMY_SPEAR
};
enum ZoneKind {
    ZK_NONE = 0,
    ZK_WIND_EYE,       // 风眼：牵引 + 持续伤害，可与君焰联动
    ZK_FIRESTORM,      // 火龙卷
    ZK_FIRE,           // 火焰地面（玩家或敌人）
    ZK_GRAVITY,        // 王权重力场：牵引玩家并造成伤害
    ZK_FIRE_RAIN,      // 敌方延迟火球落点
    ZK_HOLO_DRONE,     // 全息矩阵
    ZK_BRONZE_SLAM,    // 青铜震地（纯视觉/伤害在施放时结算）
    ZK_BURNING_GROUND, // 敌方烛龙吐息留下的火焰
    ZK_ELEC_FIELD      // 后续备用
};
enum FxKind {
    FXK_NONE = 0,
    FXK_SLASH,       // 近战弧光
    FXK_RING,        // 扩散圆环
    FXK_BURST,       // 爆炸闪光
    FXK_BEAM,        // 光束（x,y -> x2,y2）
    FXK_LINE_WARN,   // 线性预警（x,y -> x2,y2）
    FXK_CIRCLE_WARN, // 圆形预警
    FXK_LIGHTNING,   // 闪电折线
    FXK_AFTERIMAGE,  // 残影（aux=heroId; a=facing）
    FXK_TEXT,        // 大号艺术字（aux=颜色）
    FXK_PILLAR,      // 光柱 / 火柱
    FXK_STOMP_RING,
    FXK_SHARD_BURST,
    FXK_WIND_SLASH,
    FXK_FIRE_SLASH,
    FXK_DATA_GLYPH,
    FXK_SKULL,       // 击杀标记
    FXK_COIN,        // 无
    FXK_IMPACT,      // 命中爆闪（星芒 + 冲击环 + 碎光）
    FXK_SIGIL        // 施法法阵（旋转光环 + 符文 + 光柱）
};
#include "attack_score.h"
struct Enemy {
    AttackScore score;
    int guardHits=0;
    int stance=0,wardId=-1;
    float prep=0,recover=0,ward=0,guard=0,dirX=0,dirY=0;
    int id = 0;
    EnemyType type = ET_DEADPOOL;
    std::string name;
    float x = 0, y = 0, z = 0;
    float vx = 0, vy = 0;
    float hp = 1, maxHp = 1;
    // 仅供首领血条绘制使用，不参加生命值或伤害计算。
    float lossHp = 0, lossHold = 0;
    float radius = 14;
    float speed = 40;
    float dmg = 6;
    float defense = 0;
    int variant = 0;
    bool boss = false;
    bool alive = true;
    int phaseId = -1;
    int state = 0;
    float stateT = 0;
    float attackCd = 1.0f;
    float shootCd = 1.2f;
    float specialCd = 0;
    float facing = -1;
    float animT = 0;
    float flash = 0;
    float stunT = 0;
    float burnT = 0, burnDps = 0;
    float markT = 0;
    int packets=0;
    float scanT=0, packetT=0;
    int timeCuts = 0, bladePass = 0;
    float openingT = 0, mirrorT = 0;
    int mirrorHero = -1, mirrorCount = 0;
    int feeders = 3;
    bool gridLive() const { return feeders >= 2; }
    struct Encounter {
        int step=0;
        float age=0, window=0, charge=0, pulse=0, interruptCd=0;
        bool broken=false;
    } duel;
    bool exposed = false;
    float rewindX = 0, rewindY = 0;
    float slowT = 0;
    float knockVx = 0, knockVy = 0;
    float spawnT = 0.55f;
    float windupT = 0;
    float aimX = 0, aimY = 0;
    int act = -1;      // Boss 当前招式
    int actStep = 0;
    float actT = 0;
    int patIdx = 0;
    int mergedFrom = -1;
    float hitFlashT = 0;
    float deathT = 0;
    int addsCount = 0;
    float telegraphX = 0, telegraphY = 0;
    float hitStopT = 0;
    float spawnVariantTimer = 0;
    float invisibleT = 0;
    float barrageCd = 0.0f;       // Boss 间歇弹幕
    int barrageCount = 0;
};
struct BossCue {
    int hero;
    char input;  // J U I O L 或 > 移动，- 代表等待
    const char* tip;
};
BossCue boss_cue(const Enemy& e);
float boss_floor(const Enemy& e);
bool interrupt_window(const Enemy& e);
struct Projectile {
    int strikeClass=0;
    bool suspended=false;
    int id = 0;
    bool fromPlayer = true;
    ProjKind kind = PK_PLAYER_GENERIC;
    float x = 0, y = 0, z = 0;
    float vx = 0, vy = 0;
    float radius = 8;
    float dmg = 10;
    float ttl = 1.5f;
    float age = 0;
    int pierce = 0;
    int bounces = 0;
    int bounceMax = 0;
    int hero = 0;
    bool sonarBlade = false;
    int parries=0;
    int hitIds[24];
    int hitCount = 0;
    bool dead = false;
    float spin = 0;
    float homing = 0;
    float explodeR = 0;
    float explodeDmg = 0;
    float trailT = 0;
    float angle = 0;
    int color = 0;
    int hitsDone = 0;
    float delay = 0;
    float a = 0, b = 0; // 备用参数
};
struct Zone {
    int strikeClass=0;
    int id = 0;
    bool fromPlayer = false;
    ZoneKind kind = ZK_NONE;
    float x = 0, y = 0;
    float radius = 40;
    float ttl = 3.0f, age = 0;
    float tickT = 0, interval = 0.4f, dmg = 5;
    float pull = 0;
    float vx = 0, vy = 0;
    int hero = 0;
    int color = 0;
    int state = 0;
    float a = 0, b = 0;
    bool dead = false;
    float delay = 0;
    float tickCount = 0;
    int linked = -1;
    float angle = 0;
    float radius2 = 0;
};
struct Fx {
    FxKind kind = FXK_NONE;
    float x = 0, y = 0, x2 = 0, y2 = 0;
    float radius = 20, radius2 = 0;
    float angle = 0, arc = 0;
    float t = 0, life = 0.25f;
    int color = 0;
    int hero = 0;
    int aux = 0;
    float a = 0, b = 0;
    float z = 0;
    bool dead = false;
    int shots = 0;
    float delay = 0;
    std::string text;
};
enum NumberKind { N_TEXT, N_HIT, N_HEAVY, N_CRIT, N_BREAK, N_HURT, N_HEAL };
struct FloatText {
    int kind=N_TEXT,target=0,lane=0;
    float amount=0;
    float x = 0, y = 0, vy = -38;
    float life = 0.75f, maxLife = 0.75f;
    std::string text;
    int color = 0xFFFFFF;
    float size = 16;
    bool crit = false;
};
struct Particle {
    float x = 0, y = 0, z = 0;
    float vx = 0, vy = 0, vz = 0;
    float life = 0.5f, maxLife = 0.5f;
    float size = 2;
    float grav = 0;
    float drag = 0;
    int color = 0xFFFFFF;
    int kind = 0; // 0 普通方块, 1 加色发光, 2 火花线, 3 雨, 4 叶, 5 灰烬
    float a = 0;
};
struct Ghost {
    float x = 0, y = 0;
    int hero = 0;
    float life = 0.25f, maxLife = 0.25f;
    int facing = 1;
    float alpha = 0.5f;
    int mode = 0; // 0 英雄, 1 特定颜色剪影
    int color = 0xFFFFFF;
};

// ============================ 英雄状态 ============================
struct Contact {
    float age=1,x=0,y=0;
    int weight=0,face=1,serial=0,target=-1;
    float length()const{return .13f+.036f*weight;}
    float kick()const{return age<.095f?(1-age/.095f)*(.15f+.21f*weight):0;}
};
struct HeroState {
    Contact touch;
    float strikeT=0,crystalCd=0,returnCd=0,scaleCd=0,iceCd=0;
    float hp = 100;
    float shield = 0;
    float shieldT = 0;
    float cd[3] = {0, 0, 0};
    float cdMax[3] = {1, 1, 1};
    float invuln = 0;
    float hitFlash = 0;
    float atkCd = 0;
    int comboStep = 0;
    float comboT = 0;
    float buffT = 0; // 通用
    bool hasLyzWatch = false;
};

// ============================ 游戏全局 ============================
enum GameState {
    GS_TITLE = 0,
    GS_PLAY,
    GS_DIALOGUE,
    GS_FX,
    GS_PAUSE,
    GS_CLEAR,
    GS_GAMEOVER,
    GS_CHAPTERS,
    GS_HELP,
    GS_ENDING,
    GS_CREDITS,
    GS_CG,
    GS_CHEST,
    GS_EQUIP
};
enum GKey {
    K_LEFT = 0, K_RIGHT, K_UP, K_DOWN,
    K_ATTACK, K_S1, K_S2, K_S3, K_DODGE, K_CONFIRM, K_CANCEL, K_TOGGLE_BTN,
    K_SLOT1, K_SLOT2, K_SLOT3, K_SLOT4, K_SLOT5, K_SLOT6, K_SLOT7, K_SLOT8, K_SLOT9,
    K_TAB, K_SUMMON, K_INTERACT, K_BACKSPACE, K_QUICK_SWAP, K_COUNT
};
enum HitAction {
    HA_NONE = 0, HA_SWITCH, HA_SKILL, HA_BASIC, HA_DODGE,
    HA_MENU_START, HA_MENU_CONTINUE, HA_MENU_CHAPTERS, HA_MENU_HELP, HA_MENU_QUIT,
    HA_CHAPTER_PAGE, HA_CHAPTER, HA_BACK_TITLE, HA_RESUME, HA_RESTART_BEAT, HA_CONTINUE, HA_DIALOGUE_ADVANCE,
    HA_PAUSE, HA_RETRY_BEAT, HA_CREDITS_BACK, HA_TOGGLE_BTN, HA_SHAKE,
    HA_ROSTER_OPEN, HA_ROSTER_PICK, HA_ROSTER_CLOSE, HA_SUMMON_LIU,
    HA_COMBO_PICK, HA_COMBO_CANCEL, HA_INTERACT,
    HA_MENU_EQUIP, HA_TRAIN, HA_INVEST, HA_EQUIP_SLOT, HA_EQUIP_ITEM, HA_EQUIP_UNEQUIP, HA_EQUIP_CLOSE, HA_EQUIP_BACK,
    HA_CHEST_OPEN, HA_CHEST_TAKE, HA_CHEST_SLOT, HA_CG_NEXT, HA_NEXT_HERO, HA_TUTOR_SKIP, HA_BIND, HA_RAID, HA_UPDATE
};
struct UIHit {
    float x, y, w, h;
    HitAction action;
    int arg;
    bool circle;
};
#include "control_config.h"
struct SaveData {
    Controls controls;
    int version = 6;
    int unlockedStage = 0;
    bool cleared = false;
    bool lyzUnlocked = false;
    int camera=2;
    float shakeScale()const{return camera==2?1.f:camera==1?.38f:0.f;}
    bool screenButtons = true;
    // 永久成长：饰品三槽 / 已收集饰品 / 天赋球等级 / 已领取宝箱位掩码
    int equipSlots[3] = { -1, -1, -1 };
    uint32_t accOwned = 0;
    int orbs[HERO_COUNT]{},orbPath[HERO_COUNT]{},crests[HERO_COUNT]{};
    int bestStage=0;
    int trained[TAL_COUNT]{};
    int budget()const{
        int balls=0;
        for(int n:orbs)balls+=std::clamp(n,0,12);
        return std::min(15,1+std::clamp(std::max(bestStage,unlockedStage),0,42)/3+std::min(4,balls/3));
    }
    int unspent()const{
        int left=budget();
        for(int x:trained)left-=x;
        return left;
    }
    int talentLv[5] = { 0, 0, 0, 0, 0 };
    uint64_t claimedChests = 0;
    // 连续剧情：精确记录退出时所在的剧情节拍，继续游戏时无缝接上
    int resumeStage = 0;
    int resumeBeat = 0;
    int resumeDlgLine = 0;
    bool arrived = false;
    bool hasResume = false;
};

struct ArenaProp {
    int kind = 0;      // 0 管道 1 木箱 2 立柱 3 酒桌/沙发 4 墓碑 5 紫晶 6 机柜 7 桶/罐 8 火盆 9 控制台 10 断墙
    float x = 0, y = 0, w = 28, h = 28;
    bool solid = true;
    int id = 0;
    float anim = 0;
};
struct ArenaPickup {
    int kind = 0;      // 0 能量饮料 1 烤腰子 2 冰红茶
    float x = 0, y = 0;
    bool taken = false;
    float age = 0;
};

struct Game {
    DeviceState input;
    Controls draft;
    int editMode=0,binding=-1;
    bool padError=false;
    // 基础
    double time = 0.0;
    double sceneTime = 0.0;
    GameState state = GS_TITLE;
    GameState pauseFrom = GS_PLAY;
    SaveData save;
    bool quitRequested = false;
    bool autoBot = false;         // 自测 / 演示用
    bool testMode = false;
    bool quickBot = false; // Test driver must use the same Q action as touch.
    uint64_t rngState = 0x9E3779B97F4A7C15ULL;

    // 菜单
    int menuIdx = 0;
    int chapterIdx = 0;
    int pauseIdx = 0;
    float relayLanding = 0;
    int helpFrom = 0;
    int chapterScroll = 0;
    int equipFrom = 0;          // 0 标题 / 1 暂停返回
    bool training=false;
    int track=0;
    int equipSlot = 0;          // 当前选择槽位 0..2
    int equipSel = 0;           // 当前键盘选中饰品
    int newKeepsake = -1;
    float riposteT = 0;
    int haste = 0;
    float hasteT = 0;
    float equipMsgT = 0.0f;
    std::string equipMsg;
    // 宝箱 / 天赋与 CG 运行态
    int chestBeat = -1;
    int chestOpened = 0;
    int chestRewardKind = 0;
    int chestRewardId = -1;
    int chestT = 0;
    int chestEquippedSlot = -1;
    int cgId = -1;
    float cgT = 0.0f;
    bool rosterOpen = false;   // 换人弹窗：只按需弹出，不常驻侧栏
    // 触屏手感：动态摇杆 + 按键按压反馈
    bool joyHeld = false;
    float joyOriginX = 150.0f, joyOriginY = 600.0f;
    float pressFx[7] = { 0, 0, 0, 0, 0, 0, 0 }; // 0 普攻 1-3 技能 4 闪避 5 换人/暂停 6 刘浩翔支援
    // 共享生命（全队共用一条血条，显示在操作角色头顶；归零即失败）
    float sharedHp = 200.0f, sharedMaxHp = 200.0f;
    float hurtInvuln = 0.0f;      // 受击后的短无敌，防止被密集弹幕瞬间连击致死
    float snapSharedHp = 200.0f;
    // 剧情指定出战角色（该战斗节拍内锁定，不能自由换人）
    bool heroLocked = false;
    int forcedHero = -1;
    // 刘浩翔独立支援技能（不切换当前角色）：在指定范围扛伤，有冷却；剧情不在场时不可用
    float liuSummonCd = 0.0f, liuSummonT = 0.0f;
    float liuHp = 0.0f, liuMaxHp = 220.0f;
    float liuX = 0.0f, liuY = 300.0f;
    float liuGuardR = 132.0f;
    // 专属连携：每位角色只与固定搭档连携（最多 2 人）；一次释放只换一次人，不套娃，双方进入 15 秒冷却
    bool comboSelecting = false;   // 保留字段，连携已改为瞬发，不再进入选择停帧
    bool comboAnimating = false;
    float comboAnimT = 0.0f, comboAnimDur = 0.0f;
    int comboAnimA = -1, comboAnimB = -1;
    bool comboUsed[HERO_COUNT] = { false, false, false, false, false, false, false, false, false };
    std::vector<int> comboChain;
    float comboUIT = 0.0f, comboAutoT = 0.0f;
    // 连携换人演出：唯一允许的短时停（0.3 秒），清晰展示第一人出手 → 第二人接上
    float comboHandoffT = 0.0f, comboHandoffDur = 0.30f;
    int comboHandoffFrom = -1, comboHandoffTo = -1;
    float comboHandoffX = 0.0f, comboHandoffY = 0.0f;
    int comboHandoffDir = 1;
    // 红光必杀闪避 QTE：随机敌人蓄力 0.8 秒，成功闪避触发慢放并无条件释放角色技能
    float redQteCd = 6.0f;
    bool redQteActive = false;
    float redQteT = 0.0f;
    int redQteEnemyId = -1;
    float redQteChargeT = 0.0f;
    float redQteFxT = 0.0f;
    int redQteFxKind = 0;         // 1 完美闪避，2 命中
    float slowmoT = 0.0f;         // 仅完美闪避时触发的慢放
    // 技能伤害倍率作用域：只在技能释放当帧/弹道生成时生效
    int strikeClass=0;
    bool castingSkill = false;
    bool ignoreSkillCost = false;
    // 技能释放爽感：全屏切入、速度线、斜切刀光与技能名横幅
    float castFxT = 0.0f;
    int castFxHero = 0, castFxSlot = 0;
    // 开场战斗教学
    int tutorialStep = 0;
    float tutorialT = 0.0f;
    bool tutorialDone = true;
    bool tutSpared=false, tutSkill=false, tutPerfect=false, tutUltimate=false, tutMoved=false;
    bool tutAttacked = false, tutDodged = false, tutCombo = false;
    int titleT = 0;

    // 章节 / 节拍
    int stageIdx = 0;
    int beatIdx = 0;
    const Beat* curBeat = nullptr;
    float beatT = 0;
    float beatClearT = 0;
    bool beatClearPending = false;
    bool stageFromFree = false;
    int stageStartBeat = 0;
    float fade = 0;
    float flashWhite = 0;
    float flashRed = 0;
    float fadeBlack = 0;
    float stageStartTime = 0;
    double stageClock = 0;

    // 对话
    int dlgId = -1;
    int dlgLine = 0;
    float dlgChars = 0;
    bool dlgLineDone = false;

    // 演出
    int fxId = -1;
    float fxT = 0;
    float fxDur = 7.0f;
    bool fxSkipped = false;
    int fxEvent = 0;

    // 队伍
    int roster[9];
    int rosterCount = 0;
    int activeSlot = 0;
    int active = 0;
    HeroState heroes[HERO_COUNT];
    float switchCd = 0, quickCd = 0;
    float switchFlash = 0;
    bool liuFallen = false;
    bool lyzEverUsed = false;
    float lyzWatch = 4;

    // 场景 / 战斗世界
    int sceneId = SC_CEMETERY;
    float sceneT = 0;
    struct Route {
        bool active=false, passage=false, walkIn=false;
        const char* goal=nullptr;
        float start=0, finish=0, next=0;
        int stretches=1, speaker=-1;
        static constexpr float leg=312;
        float voiceT=0;
        const char* line="";
    } route;
    float camX = 360.0f;
    // 动态战场：每章不同尺寸（24px 方格组成）与场景内障碍/掩体/补给/互动
    float arenaL = 408.0f, arenaR = 792.0f, arenaT = 62.0f, arenaB = 350.0f;
    int arenaCols = 16, arenaRows = 12;
    std::vector<ArenaProp> props;
    std::vector<ArenaPickup> pickups;
    int exitMode = 0;            // 0 清怪自动推进，1 清怪后自行走到出口，2 清怪后启动控制台再走到出口
    bool exitGateActive = false;
    bool exitGateOpen = false;
    float exitGateX = 0, exitGateY = 0, exitGateT = 0;
    bool consoleUsed = false;
    bool interactPrompt = false;
    float interactPromptT = 0;
    int interactPromptKind = 0;  // 1 启动控制台 2 进入出口
    int nearConsoleId = -1;
    float pickupNoticeT = 0;
    float shake = 0;
    float shakeX = 0, shakeY = 0;
    float hitstop = 0;
    float timeZeroT = 0;
    float timeZeroMax = 0;
    float playerX = 520, playerY = 300;
    float playerVX = 0, playerVY = 0;
    int playerFacing = 1;
    float playerAnimT = 0;
    bool playerMoving = false;
    float stamina = 90, dodgeIFrames = 0, dodgeT = 0;
    float dodgeVX = 0, dodgeVY = 0;
    bool dodging = false;
    float barrierT = 0;
    float bronzeT = 0;
    float bronzeHitT = 0;
    float overclockT = 0;
    float sonarT = 0;
    struct StoryCombat {
        float pureT = 0, bladeT = 0, bladeX = 0, bladeY = 0, bladeFromX = 0, bladeFromY = 0;
        int deflections = 0, bladeParries = 0;
        int caught=0, frozen=0;
        int wind=0, pressure=0;
        float catchT=0;
        bool saved=false, recalling=false;
        float bladeHold=0, recallX=0, recallY=0;
        float ultimateT=0;
        int ultimateHero=-1;
        float echoT=0, counterCd=0, counterT=0, guardT=0, arcCd=0;
        float arcX=0,arcY=0,arcEndX=0,arcEndY=0;
        float impactT=0,impactX=0,impactY=0;
        int striker=-1;
        float attackT=0, attackAngle=0;
        int attacker=-1;
        float dashX=0,dashY=0;
        float recastT = 0;
        bool recasting=false;
        bool bladeReturning = false, bloodUsed = false;
        float bloodT = 0, sweepT = 0, sweepX = 0, sweepY = 0;
        int sweepStep = 0;
    } story;
    float gravitySlowT = 0;
    int comboCount = 0, maxCombo = 0;
    float comboT = 0;
    float stageKills = 0;
    float stageDamage = 0;
    float stageStartHpSum = 0;
    int stageDeaths = 0;
    int totalHitsTaken = 0;

    // 输入
    bool keyDown[K_COUNT];
    bool keyPressed[K_COUNT];
    float joyX = 0, joyY = 0;
    bool joyActive = false;
    float mouseX = 0, mouseY = 0;
    double lastClickTime = 0;

    // 实体容器
    std::vector<Enemy> enemies;
    std::vector<Projectile> projs;
    std::vector<Zone> zones;
    std::vector<Fx> fxs;
    std::vector<FloatText> texts;
    std::vector<Particle> parts;
    std::vector<Ghost> ghosts;
    int nextEnemyId = 1, nextProjId = 1, nextZoneId = 1;

    // 战斗节奏
    int waveId = -1;
    bool waveSpawned = false;
    bool bossActive = false;
    int bossPhaseId = -1;
    int bossId = -1;
    Enemy* bossPtr = nullptr;
    int waveStep = 0;
    float closeDelay = 0;
    float beatEndDelay = 0;

    // 快照（重试当前节拍）
    float snapHp[HERO_COUNT];
    float snapCd[HERO_COUNT][3];
    int snapActive = 0, snapSlot = 0;
    float snapLyzWatch = 4;
    bool snapLiuFallen = false;

    // UI 点击热区（每帧重建）
    std::vector<UIHit> hits;

    // 自测 / 调试
    std::string debugMsg;
    bool autoUseSkill[3] = {false, false, false};
    float autoSkillT = 0;
    int autoSwitchT = 0;
    float retryCount = 0;
    bool chapterUnlockedAll = false;
    bool dumpAllUnlocked = false;
    float lastDt = 0.016f;
};

extern Game g;
void configure_scene_arena(int scene);

// ============================ 音频（audio.cpp，PulseAudio，可静音） ============================
enum SfxId {
    SFX_UI = 0, SFX_ATTACK, SFX_SKILL, SFX_DODGE, SFX_SWITCH, SFX_HURT,
    SFX_KILL, SFX_BOSS_DOWN, SFX_CLEAR, SFX_GAMEOVER, SFX_BLIP, SFX_BOOM, SFX_EDGE, SFX_THUD, SFX_GLASS, SFX_CRACK, SFX_CALL, SFX_COUNT
};
extern bool g_audioMuted;
void audio_init();
void audio_shutdown();
void audio_sync_context();
void audio_sfx(int id);
void audio_toggle_mute();
void audio_set_suspended(bool suspended);

// ============================ 通用工具 ============================
inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float easeOut(float t) { t = clampf(t, 0, 1); return 1 - (1 - t) * (1 - t); }
inline float easeIn(float t) { t = clampf(t, 0, 1); return t * t; }
inline float easeInOut(float t) { t = clampf(t, 0, 1); return t < 0.5f ? 2 * t * t : 1 - powf(-2 * t + 2, 2) / 2; }
inline float dist2(float ax, float ay, float bx, float by) { return sqrtf((ax - bx) * (ax - bx) + (ay - by) * (ay - by)); }
float frand();
float frandRange(float a, float b);
int irand(int a, int b);
uint32_t mixColor(uint32_t a, uint32_t b, float t);
uint32_t hexColor(uint32_t hex, float alpha = 1.0f);

// ============================ 逻辑（game.cpp） ============================
void load_save(SaveData& s);
void write_save(const SaveData& s);
void game_init();
void start_title();
void start_stage(int stageIdx, bool freeMode, int startBeat = 0);
void begin_beat();
void next_beat();
void finish_stage();
void trigger_action(HitAction a, int arg = 0);
void advance_dialogue();
void start_dialogue(int id);
void start_fx(int id);
void update_game(float dt);
void update_title(float dt);
void update_menu(float dt);
void update_play(float dt);
void update_dialogue(float dt);
void update_fx(float dt);
void update_enemies(float dt);
void update_enemy(Enemy& e, float dt);
enum StoryThreat { ST_NONE, ST_LIGHT, ST_FOG, ST_HEAT, ST_RIFLE, ST_GRID };
constexpr float STORY_WARN=.88f;
StoryThreat story_threat();
void story_line(float& x1,float& y1,float& x2,float& y2);
float predicted_impact(const Projectile& p);
void update_projectiles(float dt);
void update_zones(float dt);
void update_fx_entities(float dt);
void update_particles(float dt);
void update_boss(Enemy& e, float dt);
void start_boss(Enemy& e, int phaseId);
void spawn_wave_now(int waveId);
Enemy& spawn_enemy(EnemyType type, float x, float y, int variant = 0, bool boss = false);
void spawn_boss_phase(int bossId);
void cast_skill(int slot);
inline int touch_sound(int hero,int weight){
    if(weight>=3)return SFX_CRACK;
    if(hero==H_LPY||hero==H_WMQ||hero==H_LHX||hero==H_LYZ)return SFX_THUD;
    return hero==H_LJZ||hero==H_FZX?SFX_GLASS:SFX_EDGE;
}
void basic_attack();
void do_dodge();
void switch_hero(int slot, bool force = false);
float combo_landing_x();
int next_hero_slot();
void next_alive_hero();
void take_damage(float dmg, float srcX, bool ignoreIframe = false);
void heal_active(float amount);
void add_shield(float amount, float dur);
Enemy* nearest_enemy(float x, float y, float maxDist = 9999, int excludeId = -1);
std::vector<Enemy*> enemies_in_radius(float x, float y, float r);
void add_enemy(float x, float y, EnemyType type, int variant = 0);
void add_projectile(const Projectile& p);
void add_fx(const Fx& f);
void add_zone(const Zone& z);
void add_text(float x, float y, const std::string& text, int color, float size = 16, bool crit = false);
void add_particle(float x, float y, float z, float vx, float vy, float vz, float life, float size, int color, int kind = 0, float grav = 0);
void add_burst(float x, float y, int count, int color, float speed, float life, int kind = 0, float grav = 80);
void add_ghost(float x, float y, int hero, float life, float alpha = 0.5f, int facing = 1);
void damage_enemy(Enemy& e, float dmg, bool crit, float knockX = 0, float knockY = 0, int color = 0xFFFFFF, bool big = false, int sourceHero = -1);
void ignite_enemy(Enemy& e, float dur, float dps);
void damage_all_in_radius(float x, float y, float r, float dmg, int color, bool big = false, bool ignoreDefense = false, int sourceHero = -1);
float enemy_speed_scale();
bool in_arena(float x, float y, float pad = 0);
void add_screen_particles_ambient(float dt);
void run_auto_bot(float dt);
void ensure_roster();
bool hero_usable(int id);
void game_save_checkpoint();
bool stage_has_liu(int stageIdx);
bool can_summon_liu();
int combo_partner_rank(int from, int cand);
const char* combo_bond_name(int a, int b);
int combo_collect_candidates(int* outSlots, int maxN);
void touch_joystick_begin(float dx, float dy);
void touch_joystick_update(float dx, float dy);
void snapshot_beat();
void restore_snapshot();
int current_hero_id();
HeroState& cur_hero();
int cast_skill_hero(int heroId, int slot);
void trigger_fire_synergy();
void do_something_for_nothing();
void damage_enemy_ignore_iframe(Enemy& e, float dmg, int color, bool big);
bool all_enemies_dead();

// ============================ 渲染（render.cpp） ============================
void render_design(cairo_t* cr, double time);
void render_game_to_png(const char* path, int w = 1280, int h = 720);
void register_fonts();
void invalidate_bg_cache();
void build_all_bg();
void render_title_scene(cairo_t* cr);
void draw_ui_hit(float x, float y, float w, float h, HitAction action, int arg = 0);
void draw_ui_hit_circle(float cx, float cy, float r, HitAction action, int arg = 0);
bool dump_shots(const char* dir);
void render_icon_to_png(const char* dir);
extern int g_gtk_width, g_gtk_height;
extern double g_rprof[6];
