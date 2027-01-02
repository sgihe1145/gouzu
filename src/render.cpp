// 狗族：工附晨曦 — 场景、角色、演出与界面渲染（Cairo + Pango）
#include "core.h"
#include "update_ui.h"
#ifdef GOUZU_RAID
#include "../raid/control.h"
#endif
#ifdef GOUZU_P2P
#include "../p2p/arena.h"
#endif
#include <cairo.h>
#include <pango/pangocairo.h>
#include <fontconfig/fontconfig.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <time.h>

int g_gtk_width = 1280, g_gtk_height = 720;
static const char* FONT_MAIN = "HarmonyOSHans";

static cairo_surface_t* g_bg[SC_COUNT] = {nullptr};
static cairo_surface_t* g_portrait[HERO_COUNT] = {nullptr};

static cairo_surface_t* g_spPortrait[SP_COUNT-HERO_COUNT]={};
static bool g_fontsReady = false;
static cairo_surface_t* g_vigGame = nullptr;
static cairo_surface_t* g_vigMenu = nullptr;
static cairo_surface_t* g_wingSurf = nullptr;
static int g_wingScene = -1;
static cairo_surface_t* g_combatWingSurf = nullptr;
static int g_combatWingScene = -1;
static cairo_surface_t* g_arenaBg = nullptr;
static int g_arenaBgScene = -1;
static int g_arenaBgCols = -1, g_arenaBgRows = -1;
static cairo_surface_t* g_titleLeft = nullptr;
// 渲染性能剖析（毫秒，供 Android 日志读取）
double g_rprof[6] = {0,0,0,0,0,0};
#ifdef _WIN32
#include <windows.h>
static double rp_now() { LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return (double)c.QuadPart / (double)f.QuadPart; }
#else
static double rp_now() { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec + ts.tv_nsec * 1e-9; }
#endif

// ============================ 颜色 / 基础绘图 ============================
static inline double cr8(int v) { return (double)v / 255.0; }
static void col(cairo_t* cr, uint32_t c, float a = 1.0f) {
    cairo_set_source_rgba(cr, cr8((c >> 16) & 255), cr8((c >> 8) & 255), cr8(c & 255), clampf(a, 0, 1));
}
static uint32_t darker(uint32_t c, float k) { return mixColor(c, 0x000000, k); }
static uint32_t lighter(uint32_t c, float k) { return mixColor(c, 0xFFFFFF, k); }
static void rect(cairo_t* cr, float x, float y, float w, float h, uint32_t c, float a = 1.0f) {
    col(cr, c, a); cairo_rectangle(cr, x, y, w, h); cairo_fill(cr);
}
static void rect_o(cairo_t* cr, float x, float y, float w, float h, uint32_t c, float lw = 1.0f, float a = 1.0f) {
    col(cr, c, a); cairo_set_line_width(cr, lw); cairo_rectangle(cr, x, y, w, h); cairo_stroke(cr);
}
static void line(cairo_t* cr, float x1, float y1, float x2, float y2, uint32_t c, float lw = 1.0f, float a = 1.0f) {
    col(cr, c, a); cairo_set_line_width(cr, lw); cairo_move_to(cr, x1, y1); cairo_line_to(cr, x2, y2); cairo_stroke(cr);
}
static void circ(cairo_t* cr, float x, float y, float r, uint32_t c, float a = 1.0f) {
    col(cr, c, a); cairo_arc(cr, x, y, r, 0, 6.2831853f); cairo_fill(cr);
}
static void circ_o(cairo_t* cr, float x, float y, float r, uint32_t c, float lw = 1.0f, float a = 1.0f) {
    col(cr, c, a); cairo_set_line_width(cr, lw); cairo_arc(cr, x, y, r, 0, 6.2831853f); cairo_stroke(cr);
}
static void ell(cairo_t* cr, float x, float y, float rx, float ry, uint32_t c, float a = 1.0f) {
    col(cr, c, a); cairo_save(cr); cairo_translate(cr, x, y); cairo_scale(cr, rx, ry); cairo_arc(cr, 0, 0, 1, 0, 6.2831853f); cairo_restore(cr); cairo_fill(cr);
}
static void ell_o(cairo_t* cr, float x, float y, float rx, float ry, uint32_t c, float lw = 1.0f, float a = 1.0f) {
    col(cr, c, a); cairo_save(cr); cairo_translate(cr, x, y); cairo_scale(cr, rx, ry); cairo_set_line_width(cr, lw); cairo_arc(cr, 0, 0, 1, 0, 6.2831853f); cairo_restore(cr); cairo_stroke(cr);
}
static void tri(cairo_t* cr, float x1, float y1, float x2, float y2, float x3, float y3, uint32_t c, float a = 1.0f) {
    col(cr, c, a); cairo_move_to(cr, x1, y1); cairo_line_to(cr, x2, y2); cairo_line_to(cr, x3, y3); cairo_close_path(cr); cairo_fill(cr);
}
static void poly(cairo_t* cr, const float* pts, int n, uint32_t c, float a = 1.0f) {
    col(cr, c, a); cairo_move_to(cr, pts[0], pts[1]); for (int i = 1; i < n; i++) cairo_line_to(cr, pts[i * 2], pts[i * 2 + 1]); cairo_close_path(cr); cairo_fill(cr);
}
static void vbands(cairo_t* cr, float x, float y, float w, float h, uint32_t c1, uint32_t c2, int bands = 18) {
    for (int i = 0; i < bands; i++) {
        uint32_t c = mixColor(c1, c2, (float)i / (float)std::max(1, bands - 1));
        rect(cr, x, y + h * i / bands, w, h / bands + 1.0f, c);
    }
}
static void hbands(cairo_t* cr, float x, float y, float w, float h, uint32_t c1, uint32_t c2, int bands = 14) {
    for (int i = 0; i < bands; i++) {
        uint32_t c = mixColor(c1, c2, (float)i / (float)std::max(1, bands - 1));
        rect(cr, x + w * i / bands, y, w / bands + 1.0f, h, c);
    }
}
static void glow_radial(cairo_t* cr, float x, float y, float r, uint32_t c, float a) {
    cairo_pattern_t* p = cairo_pattern_create_radial(x, y, 0, x, y, r);
    double R = cr8((c >> 16) & 255), G = cr8((c >> 8) & 255), B = cr8(c & 255);
    cairo_pattern_add_color_stop_rgba(p, 0.0, R, G, B, a);
    cairo_pattern_add_color_stop_rgba(p, 0.35, R, G, B, a * 0.55);
    cairo_pattern_add_color_stop_rgba(p, 1.0, R, G, B, 0.0);
    cairo_set_source(cr, p); cairo_arc(cr, x, y, r, 0, 6.2831853f); cairo_fill(cr); cairo_pattern_destroy(p);
}
static void glow_ell(cairo_t* cr, float x, float y, float rx, float ry, uint32_t c, float a) {
    cairo_save(cr); cairo_translate(cr, x, y); cairo_scale(cr, 1.0, ry / std::max(0.01f, rx)); glow_radial(cr, 0, 0, rx, c, a); cairo_restore(cr);
}
// ============================ 全屏布局缓存（性能关键） ============================
// 预渲染暗角（1280×720）与两侧背景延展，避免每帧计算全屏径向渐变／重复绘制侧栏
static cairo_surface_t* make_vignette(bool strong) {
    cairo_surface_t* surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, (int)DESIGN_W, (int)DESIGN_H);
    cairo_t* c = cairo_create(surf);
    cairo_set_operator(c, CAIRO_OPERATOR_CLEAR); cairo_paint(c);
    cairo_set_operator(c, CAIRO_OPERATOR_OVER);
    cairo_pattern_t* vp = cairo_pattern_create_radial(640, 356, strong ? 280.0 : 300.0, 640, 356, strong ? 830.0 : 840.0);
    if (strong) {
        cairo_pattern_add_color_stop_rgba(vp, 0.0, 0, 0, 0, 0.0);
        cairo_pattern_add_color_stop_rgba(vp, 0.62, 0, 0, 0, 0.12);
        cairo_pattern_add_color_stop_rgba(vp, 1.0, 0, 0, 0, 0.62);
    } else {
        cairo_pattern_add_color_stop_rgba(vp, 0.0, 0, 0, 0, 0.0);
        cairo_pattern_add_color_stop_rgba(vp, 0.72, 0, 0, 0, 0.05);
        cairo_pattern_add_color_stop_rgba(vp, 1.0, 0, 0, 0, 0.42);
    }
    cairo_set_source(c, vp); cairo_rectangle(c, 0, 0, DESIGN_W, DESIGN_H); cairo_fill(c); cairo_pattern_destroy(vp);
    cairo_destroy(c);
    return surf;
}
static void draw_cached_vignette(cairo_t* cr, bool strong) {
    cairo_surface_t*& surf = strong ? g_vigMenu : g_vigGame;
    if (!surf) surf = make_vignette(strong);
    cairo_save(cr); cairo_set_source_surface(cr, surf, 0, 0);
    cairo_rectangle(cr, 0, 0, DESIGN_W, DESIGN_H); cairo_fill(cr); cairo_restore(cr);
}
static void ensure_wings(int scene) {
    if (scene < 0 || scene >= SC_COUNT) scene = 0;
    if (g_wingSurf && g_wingScene == scene) return;
    if (g_wingSurf) { cairo_surface_destroy(g_wingSurf); g_wingSurf = nullptr; }
    g_wingScene = scene;
    g_wingSurf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 320, 720);
    cairo_t* c = cairo_create(g_wingSurf);
    cairo_set_operator(c, CAIRO_OPERATOR_SOURCE); cairo_set_source_rgb(c, 0.02, 0.028, 0.05); cairo_paint(c);
    cairo_set_operator(c, CAIRO_OPERATOR_OVER);
    if (g_bg[scene]) {
        cairo_surface_t* bg = g_bg[scene];
        cairo_save(c); cairo_rectangle(c, 0, 0, 160, 720); cairo_clip(c);
        cairo_scale(c, 160.0 / 96.0, 2.0);
        cairo_set_source_surface(c, bg, 0, 0); cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_NEAREST);
        cairo_rectangle(c, 0, 0, 96, 360); cairo_fill(c); cairo_restore(c);
        cairo_save(c); cairo_rectangle(c, 160, 0, 160, 720); cairo_clip(c);
        cairo_translate(c, 160, 0); cairo_scale(c, 160.0 / 96.0, 2.0);
        cairo_set_source_surface(c, bg, -432, 0); cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_NEAREST);
        cairo_rectangle(c, 432, 0, 96, 360); cairo_fill(c); cairo_restore(c);
    }
    cairo_pattern_t* lp = cairo_pattern_create_linear(0, 0, 320, 0);
    cairo_pattern_add_color_stop_rgba(lp, 0.0, 0.012f, 0.018f, 0.035f, 0.78f);
    cairo_pattern_add_color_stop_rgba(lp, 0.36, 0.012f, 0.018f, 0.035f, 0.50f);
    cairo_pattern_add_color_stop_rgba(lp, 0.64, 0.012f, 0.018f, 0.035f, 0.50f);
    cairo_pattern_add_color_stop_rgba(lp, 1.0, 0.012f, 0.018f, 0.035f, 0.78f);
    cairo_set_source(c, lp); cairo_rectangle(c, 0, 0, 320, 720); cairo_fill(c); cairo_pattern_destroy(lp);
    cairo_pattern_t* tp = cairo_pattern_create_linear(0, 0, 0, 720);
    cairo_pattern_add_color_stop_rgba(tp, 0.0, 0.01f, 0.015f, 0.03f, 0.55f);
    cairo_pattern_add_color_stop_rgba(tp, 0.25, 0.01f, 0.015f, 0.03f, 0.0f);
    cairo_pattern_add_color_stop_rgba(tp, 0.72, 0.01f, 0.015f, 0.03f, 0.0f);
    cairo_pattern_add_color_stop_rgba(tp, 1.0, 0.01f, 0.015f, 0.03f, 0.60f);
    cairo_set_source(c, tp); cairo_rectangle(c, 0, 0, 320, 720); cairo_fill(c); cairo_pattern_destroy(tp);
    cairo_rectangle(c, 0, 0, 320, 720);
    for (int y = 0; y < 720; y += 4) cairo_rectangle(c, 0, y, 320, 1);
    cairo_set_source_rgba(c, 0, 0, 0, 0.07f); cairo_fill(c);
    cairo_destroy(c);
}
static void draw_wings(cairo_t* cr) {
    if (!g_wingSurf) ensure_wings(g.sceneId);
    cairo_save(cr);
    cairo_set_source_surface(cr, g_wingSurf, 0, 0);
    cairo_rectangle(cr, 0, 0, 160, 720); cairo_fill(cr);
    cairo_set_source_surface(cr, g_wingSurf, 1120 - 160, 0);
    cairo_rectangle(cr, 1120, 0, 160, 720); cairo_fill(cr);
    cairo_restore(cr);
}

// ============================ 战斗场景主题色板（俯视方格） ============================
struct ArenaPalette {
    uint32_t floorA, floorB, grout, wall, wallHi, wallLo, accent, glow, deep;
};
static ArenaPalette arena_palette(int scene) {
    ArenaPalette p;
    switch (scene) {
        case SC_PROLOGUE: p = {0x1A2436, 0x232F46, 0x0C111C, 0x141B2A, 0x2C3A55, 0x0A0E18, 0xFFB45A, 0xFF7A2A, 0x080B12 }; break;
        case SC_CLUB:     p = {0x3A2A28, 0x49332E, 0x1C1210, 0x2A1B19, 0x6A4634, 0x150D0C, 0xFFD48A, 0xFFB45A, 0x0D0807 }; break;
        case SC_GARAGE:   p = {0x232A34, 0x2B3440, 0x11161E, 0x1B222D, 0x3A4656, 0x0D1118, 0x7AD8FF, 0x4AC8FF, 0x080B10 }; break;
        case SC_FACTORY:  p = {0x2B2E34, 0x353A42, 0x14171B, 0x20242B, 0x4A525E, 0x101216, 0xFF7A4A, 0xFF5A2A, 0x090A0C }; break;
        case SC_TUNNEL:   p = {0x18222E, 0x202E3E, 0x0B1119, 0x121B25, 0x2E4258, 0x080D13, 0x7AD8FF, 0x45C8FF, 0x05080C }; break;
        case SC_HALL:     p = {0x2A303A, 0x343C48, 0x12161C, 0x1E242C, 0x505C6E, 0x0D1015, 0xF0C878, 0xFFB860, 0x080A0D }; break;
        case SC_GATE:     p = {0x242B2C, 0x2E3736, 0x101514, 0x1A2120, 0x3D4A46, 0x0B0F0E, 0xFFD48A, 0xD8A050, 0x070A09 }; break;
        case SC_FURNACE:  p = {0x2A211D, 0x332822, 0x110C0A, 0x1F1714, 0x4A372E, 0x0B0706, 0xFF9A55, 0xFF5A1A, 0x080504 }; break;
        case SC_ABYSS:    p = {0x191522, 0x221B30, 0x0B0811, 0x14101D, 0x352A48, 0x08060D, 0xC89AFF, 0x8A5AFF, 0x050308 }; break;
        case SC_DAWN:     p = {0x2A303E, 0x333B4C, 0x12161E, 0x1E2431, 0x596579, 0x0D1017, 0xFFD890, 0xFFB45A, 0x080A0F }; break;
        case SC_CEMETERY: p = {0x252A23, 0x2E342B, 0x10130E, 0x1B2019, 0x3D4536, 0x0C0E0A, 0xE8D49A, 0x9AC878, 0x070905 }; break;
        case SC_DRAGON_BRIDGE: p = {0x26384A, 0x30465A, 0x101A26, 0x1C2A3A, 0x4A627A, 0x0C141E, 0xFFC478, 0x9CC8E8, 0x070D16 }; break;
        case SC_KARST_MARKET: p = {0x263226, 0x2E3C2C, 0x10160E, 0x1C2418, 0x526046, 0x0B100A, 0xE8C878, 0x8AE0B0, 0x060906 }; break;
        case SC_IRON_ALLEY: p = {0x303E4C, 0x3A4A5A, 0x121A22, 0x202C38, 0x5A6E80, 0x0E151C, 0xFFC878, 0x9CC8E8, 0x080D12 }; break;
        case SC_HALF_MOUNTAIN: p = {0x34343E, 0x3E3E48, 0x16151C, 0x25242C, 0x62606A, 0x0E0D14, 0xFFD890, 0x9FB8F0, 0x08070C }; break;
        case SC_TOWER_LIGHT_25: p = {0xC8DCE8, 0xD8ECF8, 0x8AA4B8, 0xA8C0D4, 0xF4FAFF, 0x7A94A8, 0xFF3A5A, 0x9FE8FF, 0x4A6070 }; break;
        case SC_TOWER_LIGHT_28: p = {0xD8E8F4, 0xE8F4FC, 0x9AB4C8, 0xB8CEE0, 0xFFFFFF, 0x88A4B8, 0xFF5A7A, 0xD8F0FF, 0x587086 }; break;
        case SC_TOWER_LIGHT_32: p = {0xD0E2F0, 0xE0F0FC, 0x90A8BC, 0xB0C8DC, 0xFFFFFF, 0x7C96AA, 0x9FE8FF, 0xFFFFFF, 0x50687C }; break;
        case SC_TOWER_DARK_11: p = {0x1A1C20, 0x22252A, 0x08090C, 0x121418, 0x32363C, 0x070809, 0xFF3A3A, 0xFF6A5A, 0x040506 }; break;
        case SC_TOWER_DARK_22: p = {0x161C18, 0x1C2420, 0x070B08, 0x101612, 0x2A3630, 0x050806, 0x8AE0B0, 0x6AFFB0, 0x030504 }; break;
        case SC_TOWER_DARK_34: p = {0x24221E, 0x2C2924, 0x0C0A08, 0x181612, 0x443E36, 0x080706, 0xFFB07A, 0xFFD0A0, 0x040403 }; break;
        case SC_SKYBRIDGE: p = {0x8FA4B6, 0x9BB0C2, 0x3A4856, 0x2A3440, 0xC8D8E4, 0x1A222C, 0x9FE8FF, 0x8AE8FF, 0x121820 }; break;
        case SC_MANOR_CELLAR: p = {0x302C24, 0x3A342A, 0x12100C, 0x201C16, 0x50483A, 0x0C0A08, 0xFFC060, 0xFFD890, 0x070604 }; break;
        case SC_MANOR_CAVE: p = {0x283234, 0x303E40, 0x0E1416, 0x1A2426, 0x4A5E5E, 0x0A1012, 0xD8F0F0, 0x8AE0D8, 0x050809 }; break;
        case SC_PINE_HELIPAD: p = {0x242A32, 0x2E343C, 0x0C1014, 0x181E24, 0x4A525A, 0x080C10, 0xFFB050, 0xFF7A3A, 0x05070A }; break;
        case SC_H145_CABIN: p = {0x242A32, 0x2C333C, 0x0C1016, 0x161C24, 0x3E4854, 0x080B10, 0xFF6A5A, 0xFFB070, 0x05070A }; break;
        case SC_GLACIER_GATE: p = {0x6A98B8, 0x7CA8C8, 0x2A4A62, 0x3A6684, 0xB8DCF0, 0x1E3C54, 0x6AC8FF, 0x9FE8FF, 0x102838 }; break;
        case SC_SPILLWAY: p={0x314A5F,0x354D62,0x102235,0x20354B,0x506279,0x16273C,0xD89768,0xB7E4FF,0x091523};break;
        case SC_EAST_PINE: p={0x392334,0x352633,0x101421,0x362039,0x6D3B49,0x1B1425,0xFF8349,0xFFBB79,0x170F24};break;
        case SC_INVERTED: p = {0x272343,0x2E2D50,0x16132A,0x292348,0x574777,0x0E0B1E,0xD090FF,0x89A6F4,0x0C091B}; break;
        case SC_RESONANCE: p = {0x29303D,0x343845,0x131726,0x322838,0x73505A,0x161326,0xFFAE72,0xFE5E68,0x170D1D}; break;
        case SC_THRONE: p = {0x301D33,0x39233B,0x1D0D20,0x402438,0x82465A,0x180D20,0xFF6A65,0xF1B775,0x130716}; break;
        case SC_GLACIER_ICE: p = {0x1E4868, 0x275878, 0x0A1824, 0x16384E, 0x3A7898, 0x081420, 0xFF7A4A, 0x8AE8FF, 0x04101A }; break;
        default:          p = {0x202632, 0x2A3240, 0x0E1219, 0x1A202B, 0x3A4658, 0x0A0D13, 0xD8A860, 0x8FB4D8, 0x06080C }; break;
    }
    return p;
}
static void ensure_combat_wings(int scene) {
    if (scene < 0 || scene >= SC_COUNT) scene = 0;
    if (g_combatWingSurf && g_combatWingScene == scene) return;
    if (g_combatWingSurf) { cairo_surface_destroy(g_combatWingSurf); g_combatWingSurf = nullptr; }
    g_combatWingScene = scene;
    g_combatWingSurf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 320, 720);
    cairo_t* c = cairo_create(g_combatWingSurf);
    ArenaPalette P = arena_palette(scene);
    cairo_set_source_rgb(c, cr8((P.deep >> 16) & 255), cr8((P.deep >> 8) & 255), cr8(P.deep & 255)); cairo_paint(c);
    // 左右各 160px 的房间外墙延展：方格砖 + 主题色灯带 + 边缘装饰
    for (int side = 0; side < 2; side++) {
        float ox = side == 0 ? 0.0f : 160.0f;
        for (int row = 0; row < 10; row++) {
            for (int col = 0; col < 4; col++) {
                float tx = ox + col * 40.0f, ty = row * 72.0f;
                uint32_t tc = ((row + col) % 2 == 0) ? P.wall : P.wallLo;
                if (col == 3) tc = ((row + col) % 2 == 0) ? P.floorB : P.floorA;
                rect(c, tx, ty, 40.0f, 72.0f, tc, 0.92f);
                rect_o(c, tx + 0.5f, ty + 0.5f, 39.0f, 71.0f, P.grout, 1.4f, 0.85f);
                rect(c, tx + 2.0f, ty + 2.0f, 36.0f, 2.0f, P.wallHi, 0.20f);
                if (((row * 4 + col + side) % 5) == 0) {
                    line(c, tx + 8.0f, ty + 14.0f, tx + 32.0f, ty + 58.0f, P.grout, 2.0f, 0.55f);
                    line(c, tx + 32.0f, ty + 14.0f, tx + 15.0f, ty + 38.0f, P.grout, 1.4f, 0.4f);
                }
                if (((row * 4 + col) % 7) == 0) {
                    rect(c, tx + 17.0f, ty + 28.0f, 6.0f, 6.0f, P.accent, 0.24f);
                    rect_o(c, tx + 16.0f, ty + 27.0f, 8.0f, 8.0f, P.accent, 1.0f, 0.42f);
                }
            }
        }
        // 外侧灯带与大型装饰纹章
        float gx = side == 0 ? 14.0f : 306.0f;
        rect(c, gx, 0, 3.0f, 720, P.accent, 0.32f);
        rect(c, gx + (side == 0 ? -9.0f : 3.0f), 0, 9.0f, 720, P.deep, 0.45f);
        for (int k = 0; k < 4; k++) {
            float cy = 104.0f + k * 170.0f;
            glow_radial(c, side == 0 ? 80.0f : 240.0f, cy, 82.0f, P.glow, 0.18f);
            cairo_save(c); cairo_translate(c, side == 0 ? 80.0f : 240.0f, cy);
            for (int d = 0; d < 4; d++) {
                float ang = d * 1.5708f + 0.7854f;
                cairo_move_to(c, 0, 0); cairo_line_to(c, cosf(ang) * 26.0f, sinf(ang) * 26.0f);
            }
            col(c, P.accent, 0.26f); cairo_set_line_width(c, 2.0f); cairo_stroke(c);
            cairo_arc(c, 0, 0, 15.0f, 0, 6.28318f); col(c, P.wallHi, 0.35f); cairo_set_line_width(c, 2.4f); cairo_stroke(c);
            cairo_arc(c, 0, 0, 9.0f, 0, 6.28318f); col(c, P.accent, 0.30f); cairo_set_line_width(c, 1.4f); cairo_stroke(c);
            cairo_restore(c);
        }
    }
    // 中央场景两侧的金属包边
    for (int side = 0; side < 2; side++) {
        float ex = side == 0 ? 148.0f : 160.0f;
        rect(c, ex, 0, 12.0f, 720, P.deep, 0.88f);
        rect(c, side == 0 ? 158.0f : 160.0f, 0, 2.0f, 720, P.accent, 0.78f);
        for (int k = 0; k < 7; k++) {
            float ry = 52.0f + k * 102.0f;
            rect(c, ex + 3.0f, ry, 6.0f, 22.0f, P.accent, 0.55f);
            rect(c, ex + 5.0f, ry + 4.0f, 2.0f, 14.0f, 0xFFF2D0, 0.45f);
        }
    }
    // 上下暗角，突出中央 4:3 战场
    cairo_pattern_t* tp = cairo_pattern_create_linear(0, 0, 0, 150);
    cairo_pattern_add_color_stop_rgba(tp, 0, 0.01f, 0.012f, 0.02f, 0.86f);
    cairo_pattern_add_color_stop_rgba(tp, 1, 0.01f, 0.012f, 0.02f, 0.0f);
    cairo_set_source(c, tp); cairo_rectangle(c, 0, 0, 320, 150); cairo_fill(c); cairo_pattern_destroy(tp);
    cairo_pattern_t* bp = cairo_pattern_create_linear(0, 720, 0, 560);
    cairo_pattern_add_color_stop_rgba(bp, 0, 0.01f, 0.012f, 0.02f, 0.88f);
    cairo_pattern_add_color_stop_rgba(bp, 1, 0.01f, 0.012f, 0.02f, 0.0f);
    cairo_set_source(c, bp); cairo_rectangle(c, 0, 560, 320, 160); cairo_fill(c); cairo_pattern_destroy(bp);
    cairo_destroy(c);
}
static void draw_combat_wings(cairo_t* cr, int scene) {
    ensure_combat_wings(scene);
    cairo_save(cr);
    cairo_set_source_surface(cr, g_combatWingSurf, 0, 0);
    cairo_rectangle(cr, 0, 0, 160, 720); cairo_fill(cr);
    cairo_set_source_surface(cr, g_combatWingSurf, 1120 - 160, 0);
    cairo_rectangle(cr, 1120, 0, 160, 720); cairo_fill(cr);
    cairo_restore(cr);
}
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed ? seed : 1) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (float)(next() & 0xFFFFFF) / (float)0x1000000; }
    float r(float a, float b) { return a + (b - a) * f(); }
    int i(int a, int b) { return a + (int)(next() % (uint32_t)(b - a + 1)); }
};

// ============================ 字体 / 文字 ============================
void register_fonts() {
    if (g_fontsReady) return;
    FcConfig* cfg = FcConfigGetCurrent();
    const char* envFont = getenv("GOUZU_FONT_PATH");
    if (envFont && *envFont) {
        FILE* f = fopen(envFont, "rb");
        if (f) { fclose(f); FcConfigAppFontAddFile(cfg, (const FcChar8*)envFont); }
    }
    const char* paths[] = { "/system/fonts/DroidSansChinese.ttf", "/system/fonts/HarmonyOSHans.ttf", "/system/fonts/HarmonyOS.ttf" };
    for (const char* p : paths) {
        FILE* f = fopen(p, "rb"); if (f) { fclose(f); FcConfigAppFontAddFile(cfg, (const FcChar8*)p); }
    }
    g_fontsReady = true;
}
static PangoLayout* make_layout(cairo_t* cr, const std::string& s, float px, int weight = 400, float maxW = -1.0f, float lineH = -1.0f, int align = 0) {
    PangoLayout* l = pango_cairo_create_layout(cr);
    PangoFontDescription* d = pango_font_description_new();
    pango_font_description_set_family(d, FONT_MAIN);
    pango_font_description_set_absolute_size(d, px * PANGO_SCALE);
    pango_font_description_set_weight(d, (PangoWeight)weight);
    pango_layout_set_font_description(l, d); pango_font_description_free(d);
    if (maxW > 0.0f) { pango_layout_set_width(l, (int)(maxW * PANGO_SCALE)); pango_layout_set_wrap(l, PANGO_WRAP_WORD_CHAR); }
    if (lineH > 0.0f) pango_layout_set_spacing(l, (int)((lineH - px) * PANGO_SCALE));
    pango_layout_set_alignment(l, align == 1 ? PANGO_ALIGN_CENTER : (align == 2 ? PANGO_ALIGN_RIGHT : PANGO_ALIGN_LEFT));
    pango_layout_set_text(l, s.c_str(), -1);
    return l;
}
// align: 0 左 1 中 2 右；y 为顶部
static void draw_text(cairo_t* cr, const std::string& s, float x, float y, float px, uint32_t color, float alpha = 1.0f, int weight = 400, int align = 0, float maxW = -1.0f, float lineH = -1.0f, bool shadow = false, float shadowA = 0.75f) {
    if (s.empty()) return;
    PangoLayout* l = make_layout(cr, s, px, weight, maxW, lineH, align);
    int tw = 0, th = 0; pango_layout_get_pixel_size(l, &tw, &th);
    float dx = x; if (maxW <= 0.0f) { if (align == 1) dx -= tw * 0.5f; else if (align == 2) dx -= (float)tw; }
    if (shadow) {
        cairo_save(cr); cairo_translate(cr, dx + std::max(1.0f, px * 0.055f), y + std::max(1.5f, px * 0.075f));
        col(cr, 0x000000, alpha * shadowA); pango_cairo_show_layout(cr, l); cairo_restore(cr);
    }
    cairo_save(cr); cairo_translate(cr, dx, y); col(cr, color, alpha); pango_cairo_show_layout(cr, l); cairo_restore(cr);
    g_object_unref(l);
}
static void text_size(cairo_t* cr, const std::string& s, float px, int weight, float maxW, float lineH, int align, float& w, float& h) {
    PangoLayout* l = make_layout(cr, s, px, weight, maxW, lineH, align);
    int tw = 0, th = 0; pango_layout_get_pixel_size(l, &tw, &th); w = (float)tw; h = (float)th; g_object_unref(l);
}
static void draw_text_stroked(cairo_t* cr, const std::string& s, float x, float y, float px, uint32_t color, uint32_t strokeCol, float strokeW, float alpha, int weight, int align) {
    PangoLayout* l = make_layout(cr, s, px, weight, -1, -1, align);
    int tw = 0, th = 0; pango_layout_get_pixel_size(l, &tw, &th);
    float dx = x; if (align == 1) dx -= tw * 0.5f; else if (align == 2) dx -= (float)tw;
    cairo_save(cr); cairo_translate(cr, dx, y);
    pango_cairo_layout_path(cr, l); col(cr, strokeCol, alpha); cairo_set_line_width(cr, strokeW); cairo_stroke_preserve(cr);
    col(cr, color, alpha); cairo_fill(cr); cairo_restore(cr); g_object_unref(l);
}

// ============================ 背景绘制辅助 ============================
#include "pixel_art.h"
static void cloud_band(cairo_t* cr, Rng& rng, float x0, float x1, float y, float h, uint32_t c, float a, int blocks = 14) {
    for (int i = 0; i < blocks; i++) {
        float cx = rng.r(x0, x1), cy = y + rng.r(-h * 0.3f, h * 0.3f);
        float w = rng.r(26, 80), hh = rng.r(h * 0.35f, h);
        rect(cr, cx - w * 0.5f, cy - hh * 0.5f, w, hh, c, a);
        rect(cr, cx - w * 0.3f, cy - hh * 0.7f, w * 0.55f, hh * 0.5f, lighter(c, 0.1f), a);
        rect(cr, cx - w * 0.36f, cy + hh * 0.35f, w * 0.72f, hh * 0.3f, darker(c, 0.25f), a);
    }
}
static void stars(cairo_t* cr, Rng& rng, int count, float ymax, uint32_t c) {
    for (int i = 0; i < count; i++) {
        float x = rng.r(0, 528), y = rng.r(0, ymax); float s = rng.r(0.5f, 1.6f);
        rect(cr, x, y, s, s, rng.f() < 0.2f ? lighter(c, 0.4f) : c, rng.r(0.35f, 0.95f));
    }
}
static void fire_cluster(cairo_t* cr, Rng& rng, float x, float y, float w, float h, int flames = 5) {
    glow_radial(cr, x, y - h * 0.35f, w * 1.6f, 0xFF7A2A, 0.35f);
    for (int i = 0; i < flames; i++) {
        float fx = x + rng.r(-w * 0.45f, w * 0.45f), fh = h * rng.r(0.45f, 1.0f), fw = w * rng.r(0.16f, 0.34f);
        tri(cr, fx - fw, y, fx + fw, y, fx + rng.r(-fw * 0.4f, fw * 0.4f), y - fh, 0xD9461E, 0.92f);
        tri(cr, fx - fw * 0.65f, y, fx + fw * 0.65f, y, fx + rng.r(-fw * 0.3f, fw * 0.3f), y - fh * 0.76f, 0xFF8A2E, 0.95f);
        tri(cr, fx - fw * 0.34f, y, fx + fw * 0.34f, y, fx + rng.r(-fw * 0.2f, fw * 0.2f), y - fh * 0.5f, 0xFFD96A, 0.95f);
    }
}
static void puddle(cairo_t* cr, float x, float y, float rx, float ry, uint32_t c, uint32_t refl, float a = 0.7f) {
    ell(cr, x, y, rx, ry, c, a);
    ell(cr, x + rx * 0.1f, y - ry * 0.15f, rx * 0.55f, ry * 0.4f, refl, 0.35f);
    ell_o(cr, x, y, rx, ry, lighter(c, 0.35f), 0.6f, 0.35f);
    line(cr, x - rx * 0.6f, y - ry * 0.1f, x + rx * 0.25f, y - ry * 0.12f, lighter(c, 0.6f), 1.0f, 0.5f);
}
static void brick_wall(cairo_t* cr, Rng& rng, float x, float y, float w, float h, uint32_t base, uint32_t lineC, int bh = 7, int bw = 18) {
    rect(cr, x, y, w, h, base);
    for (int row = 0; row * bh < h; row++) {
        float yy = y + row * bh;
        line(cr, x, yy, x + w, yy, lineC, 1.0f, 0.45f);
        int off = (row % 2) * (bw / 2);
        for (int bx = -(bw / 2) + off; bx < (int)w; bx += bw) {
            float xx = x + bx;
            if (xx > x) line(cr, xx, yy, xx, std::min(y + h, yy + bh), lineC, 1.0f, 0.35f);
            if (rng.f() < 0.18f) rect(cr, xx + 1, yy + 1, bw - 2, bh - 1, rng.f() < 0.5f ? lighter(base, 0.08f) : darker(base, 0.12f), 0.7f);
        }
    }
}
static void distant_skyline(cairo_t* cr, Rng& rng, float baseY, float minH, float maxH, uint32_t c, float a, bool lit = false) {
    float x = -4;
    while (x < 532) {
        float w = rng.r(12, 34), h = rng.r(minH, maxH);
        rect(cr, x, baseY - h, w, h, c, a);
        if (rng.f() < 0.35f) rect(cr, x + w * 0.35f, baseY - h - rng.r(4, 12), w * 0.16f, rng.r(6, 14), c, a);
        if (lit) {
            for (int j = 0; j < (int)(w * h / 170); j++) {
                float wx = x + rng.r(2, w - 4), wy = baseY - h + rng.r(3, h - 5);
                rect(cr, wx, wy, 1.5f, 2.0f, rng.f() < 0.7f ? 0xFFD27A : 0x9FD8FF, 0.75f);
            }
        }
        x += w + rng.r(1, 6);
    }
}
static void rain_static(cairo_t* cr, Rng& rng, int count, uint32_t c, float a) {
    for (int i = 0; i < count; i++) {
        float x = rng.r(-10, 520), y = rng.r(0, 330), len = rng.r(6, 16);
        line(cr, x, y, x - len * 0.35f, y + len, c, 1.0f, a * rng.r(0.4f, 1.0f));
    }
}

// ============================ 场景背景 ============================
static void bg_prologue(cairo_t* cr) {
    Rng rng(0xC0FFEE);
    vbands(cr, 0, 0, 528, 236, 0x070B1C, 0x2A1628, 22);
    stars(cr, rng, 54, 110, 0xB8C8FF);
    glow_radial(cr, 398, 58, 76, 0xAFC4FF, 0.35f);
    circ(cr, 398, 58, 20, 0xD8E2FF, 0.8f);
    circ(cr, 404, 53, 17, 0x131A2E, 0.85f);
    cloud_band(cr, rng, 0, 528, 46, 34, 0x161A30, 0.85f, 16);
    cloud_band(cr, rng, 0, 528, 98, 28, 0x24203C, 0.75f, 14);
    cloud_band(cr, rng, 0, 528, 150, 26, 0x3A2030, 0.6f, 12);
    // 远处山脊与城市
    poly(cr, (const float[]){ -10, 220, 40, 170, 110, 198, 170, 164, 250, 202, 330, 172, 410, 200, 490, 168, 540, 205, 540, 236, -10, 236 }, 11, 0x0D1222);
    distant_skyline(cr, rng, 230, 12, 54, 0x0B0F1C, 0.85f, true);
    // 工附庄园主楼剪影
    rect(cr, 150, 150, 230, 86, 0x141220);
    rect(cr, 170, 124, 190, 32, 0x1A1524);
    rect(cr, 212, 96, 106, 34, 0x15111F);
    tri(cr, 150, 150, 190, 124, 150, 124, 0x1D1626);
    tri(cr, 380, 150, 340, 124, 380, 124, 0x1D1626);
    poly(cr, (const float[]){ 198, 124, 265, 78, 332, 124 }, 3, 0x1B1525);
    poly(cr, (const float[]){ 212, 96, 265, 62, 318, 96 }, 3, 0x201829);
    rect(cr, 258, 40, 14, 26, 0x221A2E); tri(cr, 254, 44, 265, 20, 276, 44, 0x2C2036);
    line(cr, 265, 20, 265, 4, 0x5A4A6A, 1.2f);
    // 钟楼/塔楼
    rect(cr, 148, 88, 22, 150, 0x12101D); tri(cr, 144, 90, 159, 52, 174, 90, 0x241A2A); line(cr, 159, 52, 159, 32, 0x6A5A80, 1.2f);
    rect(cr, 358, 102, 24, 136, 0x12101D); tri(cr, 354, 104, 370, 64, 386, 104, 0x241A2A); line(cr, 370, 64, 370, 44, 0x6A5A80, 1.2f);
    // 破口与塔窗
    rect(cr, 150, 62, 16, 20, 0x0D0C16); rect(cr, 362, 74, 16, 20, 0x0D0C16);
    // 窗（大部分熄灭，部分燃烧）
    for (int row = 0; row < 3; row++) for (int col = 0; col < 9; col++) {
        float wx = 172 + col * 22, wy = 158 + row * 23;
        bool broken = rng.f() < 0.34f;
        bool lit = rng.f() < 0.42f;
        if (broken) rect(cr, wx, wy, 10, 14, 0x090A12, 0.95f);
        else if (lit) { rect(cr, wx, wy, 10, 14, 0xFFB24A, 0.85f); rect(cr, wx + 2, wy + 2, 5, 9, 0xFFE6A0, 0.8f); glow_radial(cr, wx + 5, wy + 7, 26, 0xFF8A2A, 0.25f); }
        else rect(cr, wx, wy, 10, 14, 0x261E30, 0.9f);
        line(cr, wx + 5, wy, wx + 5, wy + 14, 0x0D0B15, 1.0f); line(cr, wx, wy + 7, wx + 10, wy + 7, 0x0D0B15, 1.0f);
    }
    // 屋顶与窗中火焰
    fire_cluster(cr, rng, 238, 126, 72, 56, 7);
    fire_cluster(cr, rng, 318, 146, 58, 46, 6);
    fire_cluster(cr, rng, 180, 168, 32, 34, 4);
    fire_cluster(cr, rng, 356, 120, 30, 32, 3);
    glow_radial(cr, 268, 168, 150, 0xFF6A2A, 0.24f);
    // 浓烟
    for (int i = 0; i < 14; i++) {
        float sx = rng.r(170, 360), sy = rng.r(20, 110), sw = rng.r(14, 34), sh = rng.r(6, 14);
        rect(cr, sx, sy, sw, sh, 0x161420, 0.42f); rect(cr, sx + 4, sy - 5, sw * 0.6f, sh * 0.7f, 0x241C2A, 0.35f);
    }
    // 两侧断墙与立柱
    brick_wall(cr, rng, 44, 118, 26, 122, 0x1A1C2A, 0x0D0E18, 8, 18);
    brick_wall(cr, rng, 82, 168, 20, 72, 0x1C1E2C, 0x0D0E18, 8, 16);
    brick_wall(cr, rng, 450, 108, 28, 132, 0x1A1C2A, 0x0D0E18, 8, 18);
    brick_wall(cr, rng, 506, 140, 22, 100, 0x171927, 0x0D0E18, 8, 16);
    rect(cr, 40, 114, 34, 6, 0x2A2C3C); rect(cr, 446, 104, 36, 6, 0x2A2C3C);
    fire_cluster(cr, rng, 56, 118, 26, 24, 3);
    // 庭院地面
    vbands(cr, 0, 236, 528, 124, 0x262B3E, 0x111420, 12);
    rect(cr, 0, 236, 528, 4, 0x3A3F52, 0.9f);
    // 透视石板缝
    for (int i = -8; i <= 16; i++) {
        float xb = 264 + i * 46;
        line(cr, 264 + i * 22, 236, xb, 360, 0x0D101C, 1.2f, 0.5f);
    }
    for (int j = 0; j < 6; j++) {
        float yy = 244 + j * j * 3.0f + j * 14.0f;
        line(cr, 0, yy, 528, yy, 0x0D101C, 1.0f, 0.42f);
        line(cr, 0, yy + 1, 528, yy + 1, 0x3A4054, 1.0f, 0.16f);
    }
    // 水洼与火光倒影
    puddle(cr, 116, 286, 42, 9, 0x141A2A, 0xFF9A4A, 0.72f);
    puddle(cr, 386, 306, 54, 11, 0x121826, 0xFF8A3A, 0.72f);
    puddle(cr, 252, 332, 46, 8, 0x101624, 0xFFB060, 0.62f);
    puddle(cr, 438, 266, 28, 6, 0x151A28, 0x9CC4FF, 0.55f);
    // 近景碎石与断柱影
    for (int i = 0; i < 26; i++) {
        float x = rng.r(30, 500), y = rng.r(252, 354), w = rng.r(2, 7), h = rng.r(1.5f, 4);
        rect(cr, x, y, w, h, rng.f() < 0.3f ? 0x3E4356 : 0x181C2A, 0.85f);
    }
    // 前景烧焦柱基/暗角
    rect(cr, 0, 330, 528, 30, 0x060810, 0.55f);
    rect(cr, 0, 0, 30, 360, 0x04060E, 0.35f); rect(cr, 498, 0, 30, 360, 0x04060E, 0.35f);
    for (int i = 0; i < 16; i++) { float x = rng.r(10, 520), y = rng.r(244, 350); rect(cr, x, y, 2, 2, 0xFF9A3C, rng.r(0.3f, 0.8f)); }
}

static void bg_club(cairo_t* cr) {
    Rng rng(0xC1B0B);
    rect(cr, 0, 0, 528, 360, 0x2A1E19);
    // 后墙胡桃木护墙板
    vbands(cr, 0, 0, 528, 236, 0x2A201B, 0x3A2B22, 10);
    for (int x = 0; x < 528; x += 26) {
        rect(cr, x, 10, 22, 210, (x / 26) % 2 == 0 ? 0x3E2C22 : 0x38271F);
        rect(cr, x, 10, 2, 210, 0x241812, 0.85f); rect(cr, x + 20, 10, 2, 210, 0x523A2C, 0.45f);
        if (rng.f() < 0.5f) { rect(cr, x + 3, 26 + rng.r(0, 30), 16, 44, 0x463126, 0.55f); rect_o(cr, x + 3, 26 + rng.r(0, 30), 16, 44, 0x5A4030, 1.0f, 0.3f); }
    }
    // 落地窗（城市天际线与午后阳光）
    rect(cr, 86, 18, 392, 196, 0x1E1713);
    rect(cr, 94, 26, 376, 180, 0x76A2C8);
    hbands(cr, 94, 26, 376, 180, 0x6D9CC8, 0xFFDFB0, 18);
    glow_radial(cr, 412, 66, 84, 0xFFE4B0, 0.8f);
    circ(cr, 412, 66, 15, 0xFFF2D0, 0.95f); glow_radial(cr, 412, 66, 50, 0xFFF0C0, 0.55f);
    cloud_band(cr, rng, 94, 470, 58, 22, 0xFFF6E6, 0.5f, 12);
    distant_skyline(cr, rng, 206, 30, 118, 0x40506A, 0.68f, true);
    distant_skyline(cr, rng, 206, 16, 62, 0x2A3852, 0.8f, true);
    // 窗格
    for (int i = 0; i <= 4; i++) rect(cr, 92 + i * 94, 20, 6, 194, 0x19130F);
    rect(cr, 90, 114, 386, 5, 0x19130F); rect(cr, 88, 214, 392, 10, 0x211813);
    // 窗帘
    for (int i = 0; i < 7; i++) { rect(cr, 66 + i * 5, 12, 4, 216, i % 2 == 0 ? 0x4A2028 : 0x3C1720, 0.95f); rect(cr, 444 + i * 5, 12, 4, 216, i % 2 == 0 ? 0x4A2028 : 0x3C1720, 0.95f); }
    rect(cr, 62, 8, 44, 8, 0x7A5A30); rect(cr, 440, 8, 52, 8, 0x7A5A30);
    // 左侧吧台与酒架
    rect(cr, 0, 86, 64, 150, 0x201713); rect(cr, 4, 92, 56, 138, 0x2B1D17);
    for (int r = 0; r < 4; r++) {
        rect(cr, 6, 100 + r * 32, 52, 3, 0x6A4A2E);
        for (int b = 0; b < 6; b++) {
            float bx = 10 + b * 8, bh = rng.r(10, 22);
            uint32_t bc = (b + r) % 3 == 0 ? 0x7A9A5A : ((b + r) % 3 == 1 ? 0xC88A4A : 0x5A8AA8);
            rect(cr, bx, 100 + r * 32 - bh, 4, bh, bc, 0.9f); rect(cr, bx + 1, 100 + r * 32 - bh - 3, 2, 4, bc, 0.9f);
            rect(cr, bx, 100 + r * 32 - bh + 3, 1.5f, bh * 0.35f, 0xFFFFFF, 0.28f);
        }
    }
    // 吊灯
    line(cr, 264, 0, 264, 14, 0x3A2A1A, 2.0f);
    rect(cr, 228, 14, 72, 5, 0xC8A050); rect(cr, 238, 19, 52, 3, 0x8A6A30);
    for (int i = 0; i < 6; i++) { float lx = 232 + i * 12.8f; line(cr, lx, 19, lx, 28, 0xE8C878, 1.0f); circ(cr, lx, 31, 3.2f, 0xFFF0B8, 0.95f); glow_radial(cr, lx, 31, 14, 0xFFE0A0, 0.35f); }
    // 后墙沙发/矮柜剪影
    rect(cr, 106, 190, 130, 46, 0x2A1A16, 0.9f); rect(cr, 108, 182, 54, 24, 0x3A2620); rect(cr, 164, 182, 70, 24, 0x35221D);
    rect(cr, 286, 196, 150, 40, 0x241714, 0.95f); rect(cr, 290, 188, 62, 24, 0x3E2A22); rect(cr, 356, 188, 76, 24, 0x38251F);
    rect(cr, 440, 190, 46, 46, 0x2E211A); rect(cr, 448, 176, 30, 20, 0x1A1410); glow_radial(cr, 463, 170, 22, 0x7DE3D8, 0.25f); rect(cr, 452, 166, 22, 10, 0x1A2E34);
    // 绿植
    rect(cr, 474, 198, 16, 38, 0x4A3020); rect(cr, 470, 194, 24, 6, 0x5C3C28);
    for (int i = 0; i < 7; i++) { float a = -1.1f + i * 0.36f; line(cr, 482, 194, 482 + cosf(a) * 28, 194 + sinf(a) * 40, 0x3E6A42, 3.0f, 0.95f); ell(cr, 482 + cosf(a) * 30, 194 + sinf(a) * 42, 9, 5, 0x4C7C4A, 0.95f); }
    // 地板与地毯
    vbands(cr, 0, 236, 528, 124, 0x3A281E, 0x1E1410, 10);
    for (int i = 0; i < 20; i++) line(cr, 0, 244 + i * 6.5f, 528, 244 + i * 6.5f, 0x1A110D, 1.0f, 0.4f);
    for (int i = -4; i < 24; i++) line(cr, i * 26, 236, i * 32 - 30, 360, 0x1A110D, 1.0f, 0.3f);
    // 波斯地毯
    rect(cr, 116, 256, 300, 86, 0x5A2026); rect(cr, 122, 260, 288, 78, 0x6A2830);
    rect_o(cr, 132, 268, 268, 62, 0xD8A860, 2.0f, 0.85f); rect_o(cr, 142, 276, 248, 46, 0x3A6A78, 1.5f, 0.8f);
    for (int i = 0; i < 9; i++) { float cx = 160 + i * 28; rect(cr, cx, 296, 10, 10, 0xD8A860, 0.8f); rect(cr, cx + 3, 299, 4, 4, 0x7A3A40, 0.9f); }
    rect(cr, 252, 288, 28, 26, 0xD8A860, 0.85f); rect(cr, 258, 292, 16, 18, 0x2A4A5A, 0.9f);
    // 阳光柱与光斑
    for (int i = 0; i < 4; i++) {
        poly(cr, (const float[]){ 120.0f + i * 86, 30, 150.0f + i * 86, 30, 86.0f + i * 70, 252, 34.0f + i * 70, 252 }, 4, 0xFFE2A8, 0.10f);
        poly(cr, (const float[]){ 100.0f + i * 96, 250, 154.0f + i * 96, 250, 122.0f + i * 96, 292, 74.0f + i * 96, 292 }, 4, 0xFFE2A8, 0.13f);
    }
    // 飘浮微尘（静态少量）
    for (int i = 0; i < 60; i++) rect(cr, rng.r(90, 500), rng.r(24, 330), 1.2f, 1.2f, 0xFFE8C0, rng.r(0.15f, 0.5f));
    // 顶部暗角与边柱
    rect(cr, 0, 0, 528, 8, 0x140E0C, 0.8f); rect(cr, 0, 0, 8, 360, 0x140E0C, 0.55f); rect(cr, 520, 0, 8, 360, 0x140E0C, 0.55f);
}

static void draw_suv(cairo_t* cr, float x, float y, float w, float h, int facing, bool headlightsOn) {
    // 车体：哑光黑 G63 风格
    uint32_t body = 0x12151C, hi = 0x262C3A, dark = 0x080A0E;
    rect(cr, x, y + h * 0.26f, w, h * 0.58f, body);
    rect(cr, x + w * 0.08f, y, w * 0.84f, h * 0.36f, body);
    rect(cr, x + w * 0.1f, y + 2, w * 0.8f, 4, hi, 0.9f);
    rect(cr, x + 3, y + h * 0.3f, w - 6, 3, hi, 0.55f);
    rect(cr, x, y + h * 0.78f, w, 4, dark);
    rect(cr, x + w * 0.12f, y + h * 0.2f, w * 0.76f, h * 0.22f, 0x0C0F16);
    // 车窗
    rect(cr, x + w * 0.16f, y + h * 0.07f, w * 0.28f, h * 0.2f, 0x1E2A3A); rect(cr, x + w * 0.48f, y + h * 0.07f, w * 0.3f, h * 0.2f, 0x1E2A3A);
    rect(cr, x + w * 0.18f, y + h * 0.08f, w * 0.1f, h * 0.05f, 0x5C7A98, 0.5f);
    line(cr, x + w * 0.46f, y + 2, x + w * 0.46f, y + h * 0.3f, 0x0A0C12, 2.0f);
    // 前脸 / 格栅
    float fx = facing > 0 ? x + w - 12 : x;
    rect(cr, fx, y + h * 0.34f, 12, h * 0.34f, 0x0B0D12);
    for (int i = 0; i < 4; i++) rect(cr, fx + 1, y + h * 0.36f + i * h * 0.08f, 10, 2, 0x3A4250);
    rect(cr, fx + 1, y + h * 0.29f, 10, 5, 0x8A9098);
    // 圆灯
    float lx1 = fx + (facing > 0 ? 2 : 8); float lx2 = fx + (facing > 0 ? 9 : 1);
    for (int i = 0; i < 2; i++) {
        float lx = i == 0 ? lx1 : lx2;
        circ(cr, lx, y + h * 0.46f, 3.0f, headlightsOn ? 0xFFF2C0 : 0x6A6E78, 1.0f);
        circ_o(cr, lx, y + h * 0.46f, 3.6f, 0x9AA0A8, 1.0f, 0.8f);
        if (headlightsOn) glow_radial(cr, lx, y + h * 0.46f, 16, 0xFFE8B0, 0.5f);
    }
    // 轮子
    for (int i = 0; i < 2; i++) {
        float wx = x + w * (i == 0 ? 0.22f : 0.78f), wy = y + h * 0.86f;
        circ(cr, wx, wy, h * 0.16f, 0x07080B); circ_o(cr, wx, wy, h * 0.16f, 0x2C3038, 1.5f, 0.85f); circ(cr, wx, wy, h * 0.07f, 0x4A505C);
    }
    // 车顶架/尾灯
    rect(cr, x + w * 0.12f, y - 3, w * 0.74f, 3, 0x2A303C);
    if (headlightsOn) { rect(cr, facing > 0 ? x + 1 : x + w - 4, y + h * 0.56f, 3, 5, 0xFF4A3A, 0.9f); glow_radial(cr, facing > 0 ? x + 2 : x + w - 3, y + h * 0.58f, 12, 0xFF3A2A, 0.35f); }
}
static bool j_hash_unused(int i) { return (i * 7 + 3) % 5 > 1; }
static void bg_garage(cairo_t* cr) {
    Rng rng(0x6A4A6E);
    rect(cr, 0, 0, 528, 360, 0x0C1018);
    // 天花板与梁
    vbands(cr, 0, 0, 528, 52, 0x10151F, 0x1A202C, 6);
    for (int i = 0; i < 4; i++) rect(cr, 0, 10 + i * 12, 528, 5, 0x1E2634);
    // 管道
    rect(cr, 0, 26, 528, 5, 0x2A3442); rect(cr, 0, 32, 528, 2, 0x0A0E14);
    for (int i = 0; i < 9; i++) rect(cr, 30 + i * 56, 23, 6, 10, 0x3C4A5A);
    // 霓虹灯带
    for (int i = 0; i < 4; i++) {
        float lx = 52 + i * 132;
        rect(cr, lx, 40, 68, 5, 0xE8F8FF, 0.95f); glow_radial(cr, lx + 34, 44, 54, 0x9FE4FF, 0.35f);
        rect(cr, lx - 4, 38, 6, 8, 0x2A3442); rect(cr, lx + 66, 38, 6, 8, 0x2A3442);
    }
    // 后墙
    brick_wall(cr, rng, 0, 52, 528, 160, 0x202733, 0x131820, 10, 30);
    for (int i = 0; i < 5; i++) { rect(cr, 28 + i * 118, 52, 12, 160, 0x2A3444); rect(cr, 26 + i * 118, 52, 16, 5, 0x3A4658); }
    // 墙面警示带
    for (int i = 0; i < 50; i++) rect(cr, i * 11, 196, 7, 8, i % 2 == 0 ? 0xD8A030 : 0x14181E, 0.85f);
    // 左侧工具架与配电箱
    rect(cr, 0, 86, 42, 110, 0x161C26); rect(cr, 4, 90, 34, 60, 0x222C3A);
    for (int i = 0; i < 5; i++) { rect(cr, 8 + i * 6, 94, 3, 14 + (i % 3) * 6, 0x8A96A6, 0.85f); }
    rect(cr, 8, 160, 26, 40, 0x2C3442); rect_o(cr, 8, 160, 26, 40, 0x4A5A6E, 1.0f, 0.8f); rect(cr, 14, 168, 4, 4, 0x5AD8FF); rect(cr, 22, 168, 4, 4, 0xFFB050);
    // 右墙折叠门
    rect(cr, 470, 66, 58, 144, 0x2A3442); for (int i = 0; i < 9; i++) { rect(cr, 472, 68 + i * 16, 54, 12, 0x222C3A); line(cr, 472, 68 + i * 16, 526, 68 + i * 16, 0x3C4A5A, 1.2f, 0.8f); }
    // 标牌
    rect(cr, 84, 74, 42, 28, 0x1A6AA8); rect_o(cr, 84, 74, 42, 28, 0x8AD0FF, 1.5f, 0.8f); draw_text(cr, "B2", 105, 76, 19, 0xF0F8FF, 1, 700, 1);
    // 停放车辆（车尾/车头，三分之四正面）
    // 左侧 G63
    draw_suv(cr, 88, 132, 138, 88, 1, false);
    // 右侧 G63
    draw_suv(cr, 326, 140, 142, 88, 1, true);
    // 中央改装黑色全顺 · 移动数据中心
    rect(cr, 224, 116, 102, 114, 0x1A1E28);
    rect(cr, 228, 108, 94, 18, 0x222836);
    rect(cr, 226, 130, 24, 70, 0x151A24);
    rect(cr, 234, 138, 14, 28, 0x1E2A3C); rect(cr, 234, 138, 4, 28, 0x5C7A98, 0.4f);
    // 打开的后门与机柜
    rect(cr, 276, 124, 48, 100, 0x0C1018);
    for (int i = 0; i < 3; i++) {
        float rx = 280 + i * 15;
        rect(cr, rx, 132, 11, 80, 0x1A222E); rect(cr, rx + 2, 136, 7, 8, 0x0A0E14);
        for (int j = 0; j < 7; j++) { rect(cr, rx + 2, 148 + j * 8, 7, 2, j % 2 == 0 ? 0x5AD8FF : 0x8A5AD8, 0.85f); }
        rect(cr, rx + 2, 153, 3, 2, 0x6AFFB0, (i == 1 || j_hash_unused(i)) ? 0.9f : 0.6f);
    }
    glow_radial(cr, 300, 178, 70, 0x5AD8FF, 0.36f);
    // 车门向外打开
    poly(cr, (const float[]){ 324, 124, 348, 136, 348, 222, 324, 224 }, 4, 0x1E2430); poly(cr, (const float[]){ 326, 130, 344, 140, 344, 180, 326, 176 }, 4, 0x0E141E);
    // 车顶天线与线缆
    line(cr, 316, 108, 322, 64, 0x3A4658, 2.0f); circ(cr, 322, 62, 2.5f, 0xFF5A4A, 0.9f); glow_radial(cr, 322, 62, 10, 0xFF4A3A, 0.5f);
    line(cr, 276, 224, 250, 246, 0x141820, 3.0f); line(cr, 260, 226, 208, 250, 0x141820, 2.0f);
    // 轮胎
    for (int i = 0; i < 3; i++) { float wx = (i == 0) ? 228.0f : (i == 1 ? 252.0f : 314.0f); circ(cr, wx, 232, 12, 0x06080B); circ_o(cr, wx, 232, 12, 0x2A303A, 1.5f, 0.9f); circ(cr, wx, 232, 5, 0x48505E); }
    // 地面
    vbands(cr, 0, 236, 528, 124, 0x1A2230, 0x0B1018, 12);
    rect(cr, 0, 236, 528, 3, 0x3A4A5A, 0.75f);
    // 环氧地坪反光与车位线
    for (int i = 0; i < 4; i++) { line(cr, 30 + i * 150, 246, 10 + i * 150, 360, 0xD8A030, 4.0f, 0.55f); }
    line(cr, 40, 270, 490, 270, 0xD8A030, 3.0f, 0.4f);
    puddle(cr, 180, 300, 40, 7, 0x0E141E, 0x5AD8FF, 0.55f);
    puddle(cr, 380, 288, 56, 9, 0x0F1520, 0x9FE4FF, 0.5f);
    puddle(cr, 270, 330, 38, 6, 0x0D121B, 0xFFD8A0, 0.5f);
    glow_ell(cr, 300, 272, 70, 22, 0x5AD8FF, 0.15f);
    for (int i = 0; i < 20; i++) line(cr, rng.r(20, 500), rng.r(244, 354), rng.r(20, 500), rng.r(244, 354), 0x0A0E16, 1.0f, 0.35f);
    rect(cr, 0, 346, 528, 14, 0x05070C, 0.45f);
}

static void bg_factory(cairo_t* cr) {
    Rng rng(0xFAC70);
    vbands(cr, 0, 0, 528, 236, 0x050914, 0x1A2A44, 20);
    stars(cr, rng, 24, 90, 0x9AB0D8);
    cloud_band(cr, rng, 0, 528, 46, 40, 0x0D1626, 0.95f, 18);
    cloud_band(cr, rng, 0, 528, 92, 34, 0x17243A, 0.85f, 16);
    cloud_band(cr, rng, 0, 528, 150, 30, 0x20304A, 0.7f, 14);
    // 闪电
    poly(cr, (const float[]){ 88, 0, 74, 34, 92, 36, 68, 78, 84, 78, 58, 128, 98, 70, 80, 68, 104, 26, 88, 24 }, 10, 0xC8DCFF, 0.85f);
    glow_radial(cr, 82, 64, 84, 0x8FB8FF, 0.35f);
    distant_skyline(cr, rng, 236, 16, 60, 0x0B1320, 0.9f, true);
    // 主厂房
    rect(cr, 74, 140, 404, 96, 0x242430);
    vbands(cr, 74, 140, 404, 96, 0x2A2A36, 0x171822, 10);
    brick_wall(cr, rng, 74, 176, 404, 60, 0x292532, 0x14121A, 6, 24);
    // 锯齿屋顶
    for (int i = 0; i < 5; i++) {
        float rx = 74 + i * 82;
        poly(cr, (const float[]){ rx, 140, rx + 66, 140, rx + 82, 116, rx + 16, 116 }, 4, 0x1C1E2A);
        poly(cr, (const float[]){ rx + 16, 116, rx + 82, 116, rx + 82, 122, rx + 16, 122 }, 4, 0x2E3242);
        rect(cr, rx + 8, 132, 54, 8, 0x10121A); for (int j = 0; j < 5; j++) rect(cr, rx + 12 + j * 10, 134, 5, 4, 0x2A3344, 0.8f);
    }
    // 高炉塔与烟囱
    rect(cr, 292, 58, 68, 104, 0x222430); vbands(cr, 292, 58, 68, 104, 0x2E3040, 0x191B26, 8);
    for (int i = 0; i < 4; i++) rect(cr, 292, 68 + i * 22, 68, 3, 0x141620);
    rect(cr, 282, 48, 88, 12, 0x333646); rect(cr, 316, 24, 16, 26, 0x2A2C38); rect(cr, 312, 22, 24, 5, 0x42465A);
    rect(cr, 128, 34, 18, 108, 0x1E202A); rect(cr, 124, 30, 26, 6, 0x343848); rect(cr, 128, 52, 18, 3, 0x8A3A2A); rect(cr, 128, 84, 18, 3, 0x8A3A2A);
    rect(cr, 454, 52, 16, 90, 0x1A1C26); rect(cr, 450, 48, 24, 6, 0x303442);
    // 烟
    for (int i = 0; i < 18; i++) { float sx = rng.r(96, 440), sy = rng.r(0, 54), sw = rng.r(16, 40), sh = rng.r(5, 12); rect(cr, sx, sy, sw, sh, 0x1A2232, 0.38f); }
    // 红色航标灯
    rect(cr, 135, 28, 4, 4, 0xFF4A3A); glow_radial(cr, 137, 30, 14, 0xFF3A2A, 0.65f); rect(cr, 460, 46, 4, 4, 0xFF4A3A); glow_radial(cr, 462, 48, 14, 0xFF3A2A, 0.65f); rect(cr, 322, 20, 4, 4, 0xFF4A3A); glow_radial(cr, 324, 22, 14, 0xFF3A2A, 0.65f);
    // 管道与钢架
    rect(cr, 74, 156, 220, 6, 0x353B4A); rect(cr, 74, 162, 220, 2, 0x0E1118);
    rect(cr, 360, 164, 118, 5, 0x353B4A);
    for (int i = 0; i < 4; i++) { rect(cr, 110 + i * 46, 148, 5, 34, 0x2A3040); line(cr, 110 + i * 46, 150, 132 + i * 46, 180, 0x2A3040, 2.0f, 0.8f); }
    // 门式吊车
    rect(cr, 34, 118, 186, 5, 0x3A4252); rect(cr, 44, 108, 5, 128, 0x2A3242); rect(cr, 202, 108, 5, 128, 0x2A3242);
    rect(cr, 62, 122, 122, 16, 0x232B3A); for (int i = 0; i < 7; i++) rect(cr, 66 + i * 16, 125, 8, 10, 0x0F141E);
    line(cr, 126, 138, 126, 170, 0x6A7284, 1.2f); rect(cr, 120, 170, 12, 5, 0x8A5A2A);
    // 发光炉窗与厂房窗
    for (int row = 0; row < 2; row++) for (int col = 0; col < 10; col++) {
        float wx = 92 + col * 29, wy = 186 + row * 20;
        bool lit = ((col * 7 + row * 3) % 5) < 2;
        rect(cr, wx, wy, 15, 11, lit ? 0xFF9A3C : 0x10131C, lit ? 0.9f : 0.85f);
        if (lit) { rect(cr, wx + 2, wy + 2, 6, 5, 0xFFE0A0, 0.8f); glow_radial(cr, wx + 7, wy + 5, 18, 0xFF7A2A, 0.22f); }
        line(cr, wx + 7, wy, wx + 7, wy + 11, 0x0A0C12, 1.0f); line(cr, wx, wy + 5, wx + 15, wy + 5, 0x0A0C12, 1.0f);
    }
    // 高炉塔观察口
    rect(cr, 300, 74, 52, 12, 0xFF8A3A, 0.85f); rect(cr, 310, 78, 10, 4, 0xFFE2A0, 0.9f); rect(cr, 336, 78, 8, 4, 0xFFE2A0, 0.9f);
    glow_radial(cr, 326, 82, 42, 0xFF8A3A, 0.3f);
    rect(cr, 304, 114, 44, 34, 0x12141E); rect(cr, 308, 118, 36, 26, 0xFF7A2A, 0.35f); for (int i = 0; i < 5; i++) rect(cr, 310 + i * 7, 120, 3, 22, 0xFFB050, 0.55f);
    // 厂牌
    rect(cr, 168, 158, 124, 24, 0x341C1A); rect_o(cr, 168, 158, 124, 24, 0x8A5A3A, 1.5f, 0.9f);
    draw_text(cr, u8"红星第七炼钢厂", 230, 160, 15, 0xE8B890, 0.9f, 700, 1);
    // 探照灯
    for (int i = 0; i < 2; i++) { float px = i == 0 ? 62 : 476; rect(cr, px, 150, 4, 90, 0x1C2230); rect(cr, px - 8, 146, 20, 7, 0x303A4C); rect(cr, px - 6, 150, 16, 3, 0xDFF0FF, 0.9f); glow_radial(cr, px + 2, 152, 26, 0xBFE0FF, 0.35f); }
    // 地面
    vbands(cr, 0, 236, 528, 124, 0x1A2232, 0x0B101A, 12);
    rect(cr, 0, 236, 528, 3, 0x3C4A60, 0.8f);
    rect(cr, 0, 236, 528, 10, 0x080C14, 0.55f);
    // 栅栏
    for (int i = 0; i < 16; i++) line(cr, 60 + i * 28, 210, 60 + i * 28, 244, 0x0C111A, 2.0f, 0.8f);
    line(cr, 56, 214, 490, 214, 0x121A26, 1.6f, 0.8f); line(cr, 56, 230, 490, 230, 0x121A26, 1.4f, 0.7f);
    // 水洼
    puddle(cr, 148, 292, 52, 10, 0x101826, 0xFF8A3A, 0.65f);
    puddle(cr, 392, 312, 60, 11, 0x0E1522, 0xFF9A4A, 0.6f);
    puddle(cr, 276, 332, 40, 8, 0x0D1420, 0x9CC4FF, 0.55f);
    // 地面标线与杂物
    line(cr, 30, 336, 498, 330, 0xB8902A, 3.0f, 0.35f);
    for (int i = 0; i < 24; i++) { float x = rng.r(20, 508), y = rng.r(248, 352); rect(cr, x, y, rng.r(2, 6), rng.r(1.5f, 4), rng.f() < 0.5f ? 0x2A3446 : 0x121824, 0.85f); }
    rain_static(cr, rng, 70, 0x9CC4F0, 0.4f);
    rect(cr, 0, 0, 24, 360, 0x03060C, 0.35f); rect(cr, 504, 0, 24, 360, 0x03060C, 0.35f);
}

static void bg_tunnel(cairo_t* cr) {
    Rng rng(0x7E11E1);
    rect(cr, 0, 0, 528, 360, 0x0A0E16);
    // 尽头墙体
    vbands(cr, 196, 84, 136, 156, 0x1E2634, 0x121824, 8);
    // 远端门洞/深处红色光
    rect(cr, 228, 124, 72, 114, 0x090C14); rect(cr, 236, 140, 56, 96, 0x150E14);
    rect(cr, 254, 160, 20, 76, 0x2A1418); glow_radial(cr, 264, 198, 54, 0xFF3A2A, 0.22f);
    rect(cr, 260, 146, 8, 4, 0xFF5A4A, 0.9f); glow_radial(cr, 264, 148, 24, 0xFF3A2A, 0.6f);
    // 天花与侧墙
    poly(cr, (const float[]){ 0, 0, 528, 0, 332, 84, 196, 84 }, 4, 0x151C28);
    poly(cr, (const float[]){ 0, 0, 196, 84, 196, 236, 0, 360 }, 4, 0x1B2331);
    poly(cr, (const float[]){ 528, 0, 332, 84, 332, 236, 528, 360 }, 4, 0x19212E);
    // 透视板块线（侧墙）
    for (int i = 0; i <= 9; i++) {
        float t = (float)i / 9.0f; float t2 = (float)(i + 1) / 10.0f;
        // 左墙水平缝
        float yl = 84 + (236 - 84) * t;
        line(cr, 196 - 196 * (1 - t), 84 + 0 * t, 196, yl, 0x0C111A, 1.6f, 0.55f);
        line(cr, 196 - 196 * (1 - t), yl, 196, yl, 0x2A3648, 1.0f, 0.35f);
        line(cr, 332 + 196 * (1 - t), 84 + (236 - 84) * t, 332, 84 + (236 - 84) * t, 0x0C111A, 1.6f, 0.55f);
        // 垂直分割（墙面）
        float xl = 196 * t; float yt = 84 * (1 - t), yb = 236 * (1 - t) + 360 * t;
        line(cr, xl, yt, xl, yb, 0x0C111A, 1.6f, 0.45f);
        float xr = 528 - 196 * t;
        line(cr, xr, yt, xr, yb, 0x0C111A, 1.6f, 0.45f);
        (void)t2; (void)yl;
    }
    // 顶板接缝
    for (int i = 1; i < 6; i++) { float yy = 84 * i / 6.0f; float xl = 196 * (yy / 84.0f), xr = 528 - 196 * (yy / 84.0f); line(cr, xl, 84 - yy, xr, 84 - yy, 0x0B1018, 1.4f, 0.5f); }
    // 管线（沿左/右墙透视）
    for (int k = 0; k < 3; k++) {
        float off = 10 + k * 9;
        line(cr, 0, 150 + k * 44, 196, 148 + k * 12, 0x3A4A5E, 4.0f - k * 0.6f, 0.9f);
        line(cr, 0, 152 + k * 44, 196, 150 + k * 12, 0x0A0F18, 1.2f, 0.8f);
        line(cr, 528, 150 + k * 44, 332, 148 + k * 12, 0x3A4A5E, 4.0f - k * 0.6f, 0.9f);
        line(cr, 528, 152 + k * 44, 332, 150 + k * 12, 0x0A0F18, 1.2f, 0.8f);
        for (int j = 0; j < 5; j++) {
            float t = (float)j / 5.0f; float px = 196 * t; float py = lerpf(150 + k * 44, 148 + k * 12, t);
            rect(cr, px - 2, py - 5, 4, 10, 0x50627A, 0.9f);
            float qx = 528 - 196 * t; rect(cr, qx - 2, py - 5, 4, 10, 0x506278, 0.9f);
        }
        (void)off;
    }
    // 天花主梁与应急红灯
    for (int j = 0; j < 4; j++) {
        float t = (float)j / 4.5f; float y = 84 * t; float xl = 196 * t, xr = 528 - 196 * t;
        rect(cr, xl, y, xr - xl, 5, 0x222C3C, 0.95f); rect(cr, xl, y + 5, xr - xl, 2, 0x0A0F16, 0.85f);
    }
    for (int j = 0; j < 3; j++) {
        float t = (j + 0.6f) / 3.0f; float y = 30 + 44 * t; float x = 264; 
        rect(cr, x - 9, y - 5, 18, 7, 0x2A1A1E); rect(cr, x - 7, y - 2, 14, 4, 0xFF4A3A, 0.95f);
        glow_radial(cr, x, y + 2, 26 + 18 * (1 - t), 0xFF3A2A, 0.35f);
        rect(cr, x - 3, y + 2, 6, 14, 0xFF4A3A, 0.12f);
    }
    // 两侧炼金激光发射器
    for (int side = 0; side < 2; side++) for (int k = 0; k < 3; k++) {
        float t = 0.36f + k * 0.2f;
        float wx = side == 0 ? lerpf(0, 196, t) + 14 : lerpf(528, 332, t) - 14;
        float wy = lerpf(118, 108, t) + k * 26;
        rect(cr, wx - 13, wy - 9, 26, 18, 0x222A38); rect_o(cr, wx - 13, wy - 9, 26, 18, 0x4A5A70, 1.4f, 0.9f);
        rect(cr, wx - 6, wy - 4, 12, 8, 0x0A0D14);
        circ(cr, wx + (side == 0 ? 6 : -6), wy, 3.5f, 0xFF4A3A); glow_radial(cr, wx + (side == 0 ? 6 : -6), wy, 16, 0xFF3A2A, 0.65f);
        rect(cr, wx - 10, wy - 12, 20, 2, 0xD8A030, 0.5f);
    }
    // 左侧大通风扇
    circ_o(cr, 78, 132, 30, 0x2A3446, 3.0f, 0.9f); circ(cr, 78, 132, 25, 0x0B1018);
    for (int i = 0; i < 5; i++) { float a = i * 1.256f; poly(cr, (const float[]){ 78.0f, 132.0f, 78.0f + cosf(a) * 23, 132.0f + sinf(a) * 23, 78.0f + cosf(a + 0.7f) * 23, 132.0f + sinf(a + 0.7f) * 23 }, 3, 0x2B3748, 0.95f); }
    circ(cr, 78, 132, 5, 0x4A5A70);
    // 警示牌
    rect(cr, 356, 106, 26, 30, 0x1A2230); rect_o(cr, 356, 106, 26, 30, 0xD8A030, 1.6f, 0.85f); tri(cr, 369, 112, 361, 128, 377, 128, 0xD8A030, 0.9f); rect(cr, 367, 117, 4, 7, 0x1A2230); circ(cr, 369, 126, 1.6f, 0x1A2230);
    rect(cr, 340, 146, 46, 3, 0x4A5A70, 0.7f); // 管线
    // 地面
    vbands(cr, 0, 236, 528, 124, 0x1A2230, 0x090D15, 12);
    poly(cr, (const float[]){ 196, 236, 332, 236, 528, 360, 0, 360 }, 4, 0x151D2A, 0.55f);
    // 地砖透视
    for (int i = -6; i <= 14; i++) line(cr, 264 + i * 14, 236, 264 + i * 64, 360, 0x0A0F18, 1.6f, 0.6f);
    for (int j = 0; j < 7; j++) { float yy = 240 + j * j * 1.6f + j * 11.0f; line(cr, 0, yy, 528, yy, 0x0A0F18, 1.4f, 0.55f); line(cr, 0, yy + 1, 528, yy + 1, 0x39485E, 1.0f, 0.2f); }
    // 中央排水沟
    poly(cr, (const float[]){ 252, 236, 276, 236, 320, 360, 208, 360 }, 4, 0x0A0E16, 0.9f);
    for (int j = 0; j < 8; j++) { float yy = 246 + j * 15; float w = 6 + j * 2.2f; rect(cr, 264 - w, yy, w * 2, 2.5f, 0x2C3A4E, 0.8f); }
    // 水洼/红光
    puddle(cr, 150, 300, 40, 6, 0x0C121C, 0xFF5A4A, 0.5f);
    puddle(cr, 388, 286, 48, 7, 0x0D141E, 0xFF5A4A, 0.5f);
    glow_ell(cr, 264, 330, 110, 26, 0xFF3A2A, 0.12f);
    // 蒸汽
    for (int i = 0; i < 10; i++) ell(cr, rng.r(80, 450), rng.r(250, 340), rng.r(14, 34), rng.r(4, 9), 0x8FA0B8, 0.07f);
    rect(cr, 0, 0, 26, 360, 0x04070D, 0.45f); rect(cr, 502, 0, 26, 360, 0x04070D, 0.45f);
}

static void bg_hall(cairo_t* cr) {
    Rng rng(0x4A11F);
    vbands(cr, 0, 0, 528, 360, 0x0C111B, 0x1C2434, 10);
    // 大厅后墙
    rect(cr, 0, 58, 528, 182, 0x1A2230);
    brick_wall(cr, rng, 0, 70, 528, 166, 0x202A3A, 0x111722, 14, 44);
    // 巨大承重柱与拱
    for (int i = 0; i < 5; i++) {
        float px = 46 + i * 108;
        rect(cr, px, 62, 26, 178, 0x2A3446); rect(cr, px + 4, 62, 5, 178, 0x3C4A60, 0.75f); rect(cr, px + 18, 62, 6, 178, 0x141A24, 0.85f);
        rect(cr, px - 5, 58, 36, 9, 0x36425A); rect(cr, px - 4, 226, 34, 12, 0x323E54);
        rect(cr, px + 2, 218, 22, 8, 0xD8A030, 0.45f);
    }
    // 天花板钢桁架
    rect(cr, 0, 0, 528, 60, 0x0D121C);
    for (int i = 0; i < 4; i++) { float y = 8 + i * 13; line(cr, 0, y, 528, y, 0x263244, 2.0f, 0.9f); for (int x = 0; x < 528; x += 44) line(cr, x, y, x + 22, y + 13, 0x1E2838, 1.6f, 0.8f); }
    // 二层走道/栏杆
    rect(cr, 0, 92, 528, 10, 0x242E3E); rect(cr, 0, 102, 528, 4, 0x0C111A);
    for (int x = 12; x < 528; x += 36) { line(cr, x, 74, x, 102, 0x394860, 1.6f, 0.85f); }
    line(cr, 0, 75, 528, 75, 0x4A5A72, 2.0f, 0.8f); line(cr, 0, 88, 528, 88, 0x334154, 1.4f, 0.7f);
    // 后墙通风扇/大窗
    for (int i = 0; i < 3; i++) {
        float cx = 126 + i * 138, cy = 136;
        circ(cr, cx, cy, 24, 0x0C121C); circ_o(cr, cx, cy, 24, 0x39485E, 2.6f, 0.9f);
        for (int b = 0; b < 4; b++) { float a = b * 1.5708f + 0.4f; poly(cr, (const float[]){ cx, cy, cx + cosf(a) * 21, cy + sinf(a) * 21, cx + cosf(a + 0.8f) * 21, cy + sinf(a + 0.8f) * 21 }, 3, 0x273244, 0.9f); }
        circ(cr, cx, cy, 4.5f, 0x46566C);
    }
    // 吊灯与光锥
    for (int i = 0; i < 4; i++) {
        float lx = 88 + i * 118;
        line(cr, lx, 40, lx, 72, 0x343C4A, 2.0f); rect(cr, lx - 14, 72, 28, 6, 0x2A3240); rect(cr, lx - 10, 78, 20, 4, 0xFFD88A, 0.95f);
        glow_radial(cr, lx, 84, 44, 0xFFC870, 0.35f);
        poly(cr, (const float[]){ lx - 10, 82, lx + 10, 82, lx + 46, 238, lx - 46, 238 }, 4, 0xFFC870, 0.055f);
    }
    // 高台与沙袋（机枪阵地背景）
    rect(cr, 40, 176, 104, 60, 0x242C3A); rect(cr, 40, 170, 104, 8, 0x3A465A); rect(cr, 44, 186, 96, 6, 0xD8A030, 0.4f);
    for (int i = 0; i < 5; i++) ell(cr, 48 + i * 20, 172, 11, 6, 0x4A4A3E, 0.95f);
    rect(cr, 386, 182, 106, 54, 0x242C3A); rect(cr, 386, 176, 106, 8, 0x3A465A); rect(cr, 390, 192, 98, 5, 0xD8A030, 0.4f);
    for (int i = 0; i < 5; i++) ell(cr, 394 + i * 21, 178, 11, 6, 0x4E4E40, 0.95f);
    // 货物箱与油桶
    rect(cr, 10, 176, 38, 60, 0x2A3446); rect_o(cr, 10, 176, 38, 60, 0x44546C, 1.4f, 0.8f); line(cr, 10, 176, 48, 236, 0x44546C, 1.2f, 0.5f); line(cr, 48, 176, 10, 236, 0x44546C, 1.2f, 0.5f);
    rect(cr, 22, 208, 28, 30, 0x3E2C24); rect_o(cr, 22, 208, 28, 30, 0x6A4A36, 1.2f, 0.9f);
    for (int i = 0; i < 2; i++) { float bx = 474 + i * 22; rect(cr, bx, 204, 18, 34, 0x3A2A1E); rect(cr, bx, 212, 18, 4, 0x8A5A2A, 0.7f); rect(cr, bx + 2, 204, 3, 34, 0x5A4030, 0.6f); ell(cr, bx + 9, 204, 9, 3, 0x4A3628); }
    // 警告涂装与编号
    draw_text(cr, "03", 264, 142, 42, 0x6A7688, 0.35f, 900, 1);
    for (int i = 0; i < 12; i++) rect(cr, 430 + i * 8, 230, 5, 6, i % 2 == 0 ? 0xD8A030 : 0x141A24, 0.7f);
    // 地面
    vbands(cr, 0, 236, 528, 124, 0x222C3E, 0x0D121C, 12);
    rect(cr, 0, 236, 528, 3, 0x42526A, 0.8f);
    for (int i = -4; i <= 12; i++) line(cr, 264 + i * 30, 236, 264 + i * 58, 360, 0x0A0E16, 1.6f, 0.55f);
    for (int j = 0; j < 5; j++) { float yy = 250 + j * j * 2.4f + j * 12; line(cr, 0, yy, 528, yy, 0x0A0E16, 1.4f, 0.5f); line(cr, 0, yy + 1, 528, yy + 1, 0x465670, 1.0f, 0.18f); }
    // 地面警示圆环
    ell_o(cr, 264, 300, 150, 44, 0xD8A030, 3.0f, 0.28f); ell_o(cr, 264, 300, 128, 36, 0xD8A030, 1.6f, 0.22f);
    // 血迹与污渍
    ell(cr, 150, 316, 28, 8, 0x3A1620, 0.55f); ell(cr, 372, 286, 22, 6, 0x3A1620, 0.45f); ell(cr, 300, 336, 34, 8, 0x2A1420, 0.4f);
    puddle(cr, 112, 284, 34, 6, 0x101824, 0xFFD080, 0.45f); puddle(cr, 432, 318, 40, 7, 0x0E1520, 0xFFD080, 0.45f);
    // 漂白暗角
    rect(cr, 0, 0, 24, 360, 0x03060C, 0.42f); rect(cr, 504, 0, 24, 360, 0x03060C, 0.42f);
}

static void bg_gate(cairo_t* cr) {
    Rng rng(0x6A7E66);
    brick_wall(cr, rng, 0, 0, 528, 250, 0x2A2E3A, 0x13161E, 16, 34);
    // 顶部阴影
    vbands(cr, 0, 0, 528, 34, 0x080A12, 0x181C28, 5);
    rect(cr, 0, 0, 528, 60, 0x05070D, 0.35f);
    // 巨型青铜门框
    rect(cr, 146, 34, 236, 212, 0x3A3E4A); rect_o(cr, 146, 34, 236, 212, 0x5A6070, 3.0f, 0.8f);
    rect(cr, 158, 46, 212, 196, 0x241A16);
    // 双扇门主体
    for (int side = 0; side < 2; side++) {
        float dx = side == 0 ? 172 : 266, dw = 90;
        vbands(cr, dx, 56, dw, 182, 0xB07A44, 0x6A4224, 14);
        rect_o(cr, dx, 56, dw, 182, 0x3A2414, 2.2f, 0.95f);
        rect(cr, dx + 4, 60, 4, 174, 0xE2B278, 0.45f); rect(cr, dx + dw - 6, 60, 4, 174, 0x3A2414, 0.6f);
        // 铆钉
        for (int r = 0; r < 9; r++) for (int c2 = 0; c2 < 5; c2++) {
            float rx = dx + 12 + c2 * 16.5f, ry = 70 + r * 19.0f;
            circ(cr, rx, ry, 2.3f, rng.f() < 0.5f ? 0x5A381E : 0xD8A45E, 0.85f);
        }
        // 盘龙浮雕（曲线）
        for (int s = 0; s < 3; s++) {
            cairo_save(cr); cairo_set_line_width(cr, 3.4f); col(cr, 0x5A341A, 0.75f);
            float bx = dx + 22 + s * 22, by = 76 + s * 12;
            cairo_move_to(cr, bx, by + 130);
            cairo_curve_to(cr, bx + 26, by + 100, bx - 18, by + 76, bx + 12, by + 52);
            cairo_curve_to(cr, bx + 34, by + 34, bx + 2, by + 18, bx + 18, by + 4);
            cairo_stroke(cr);
            cairo_set_line_width(cr, 1.2f); col(cr, 0xE8BC7A, 0.55f);
            cairo_move_to(cr, bx - 1, by + 129);
            cairo_curve_to(cr, bx + 25, by + 99, bx - 19, by + 75, bx + 11, by + 51);
            cairo_curve_to(cr, bx + 33, by + 33, bx + 1, by + 17, bx + 17, by + 3);
            cairo_stroke(cr); cairo_restore(cr);
        }
    }
    // 门缝
    rect(cr, 262, 56, 4, 182, 0x0A0808, 0.95f); rect(cr, 260, 56, 2, 182, 0xF0C888, 0.3f);
    // 圆形机关锁与符文
    circ(cr, 264, 142, 30, 0x2A1C14); circ_o(cr, 264, 142, 30, 0xD8A050, 3.0f, 0.95f); circ_o(cr, 264, 142, 22, 0x7A5028, 2.0f, 0.9f); circ(cr, 264, 142, 14, 0x3A2618);
    for (int i = 0; i < 8; i++) { float a = i * 0.7854f; float rx = 264 + cosf(a) * 25, ry = 142 + sinf(a) * 25; rect(cr, rx - 2.5f, ry - 2.5f, 5, 5, 0xE8BC70, 0.9f); }
    // 发光符文
    int runes[6][2] = { {188, 96}, {340, 96}, {188, 188}, {340, 188}, {232, 74}, {296, 74} };
    for (int i = 0; i < 6; i++) {
        float rx = (float)runes[i][0], ry = (float)runes[i][1];
        glow_radial(cr, rx, ry, 18, 0x7DE3D8, 0.55f);
        rect(cr, rx - 7, ry - 1.5f, 14, 3, 0x8FF2E6, 0.95f); rect(cr, rx - 1.5f, ry - 7, 3, 14, 0x8FF2E6, 0.95f);
        rect(cr, rx - 4, ry - 4, 3, 3, 0xFFFFFF, 0.8f); rect(cr, rx + 2, ry + 2, 3, 3, 0xFFFFFF, 0.8f);
    }
    // 两侧石柱与龙纹
    for (int side = 0; side < 2; side++) {
        float px = side == 0 ? 100 : 400;
        rect(cr, px, 20, 30, 224, 0x323846); rect(cr, px + 5, 20, 6, 224, 0x485064, 0.7f); rect(cr, px + 21, 20, 7, 224, 0x1A1E2A, 0.8f);
        rect(cr, px - 6, 14, 42, 10, 0x424A5C); rect(cr, px - 5, 234, 40, 12, 0x3A4254);
        // 柱身龙纹
        cairo_save(cr); cairo_set_line_width(cr, 2.2f); col(cr, 0x6A768E, 0.8f);
        cairo_move_to(cr, px + 8, 208); cairo_curve_to(cr, px + 28, 176, px + 2, 148, px + 20, 118); cairo_curve_to(cr, px + 34, 96, px + 8, 76, px + 18, 50); cairo_stroke(cr);
        cairo_set_line_width(cr, 1.0f); col(cr, 0x9AB0C8, 0.55f);
        cairo_move_to(cr, px + 9, 207); cairo_curve_to(cr, px + 29, 175, px + 3, 147, px + 21, 117); cairo_curve_to(cr, px + 35, 95, px + 9, 75, px + 19, 49); cairo_stroke(cr);
        cairo_restore(cr);
        // 柱基灯
        float lx = side == 0 ? px - 12 : px + 42;
        rect(cr, lx - 5, 190, 10, 18, 0x2A2E3A); rect(cr, lx - 3, 193, 6, 12, 0xFFB050, 0.9f); glow_radial(cr, lx, 199, 34, 0xFF8A3A, 0.45f);
    }
    // 顶部悬挂铁链
    for (int i = 0; i < 2; i++) { float cx = i == 0 ? 86 : 442; for (int j = 0; j < 9; j++) { circ_o(cr, cx + (j % 2 ? 3 : -3), 24 + j * 13, 4.5f, 0x3A4252, 1.8f, 0.85f); } }
    // 台阶
    rect(cr, 138, 234, 252, 8, 0x3A4254); rect(cr, 126, 242, 276, 8, 0x2E3648); rect(cr, 114, 250, 300, 8, 0x252C3C);
    rect(cr, 150, 236, 228, 2, 0x5A6880, 0.5f); rect(cr, 134, 244, 260, 2, 0x4A5870, 0.45f);
    // 地面石板
    vbands(cr, 0, 256, 528, 104, 0x252D3C, 0x0E131D, 10);
    rect(cr, 0, 256, 528, 2, 0x44506A, 0.7f);
    for (int i = -6; i <= 14; i++) line(cr, 264 + i * 28, 258, 264 + i * 62, 360, 0x0A0E16, 1.5f, 0.55f);
    for (int j = 0; j < 4; j++) line(cr, 0, 272 + j * 24 + j * j * 3, 528, 272 + j * 24 + j * j * 3, 0x0A0E16, 1.4f, 0.5f);
    // 地面符文圆环
    ell_o(cr, 264, 304, 128, 34, 0x7DE3D8, 2.2f, 0.35f); ell_o(cr, 264, 304, 96, 25, 0x7DE3D8, 1.4f, 0.25f);
    for (int i = 0; i < 8; i++) { float a = i * 0.7854f; rect(cr, 264 + cosf(a) * 112 - 2, 304 + sinf(a) * 29 - 2, 4, 4, 0x8FF2E6, 0.55f); }
    glow_ell(cr, 264, 300, 150, 50, 0x7DE3D8, 0.10f);
    rect(cr, 0, 0, 28, 360, 0x03050A, 0.42f); rect(cr, 500, 0, 28, 360, 0x03050A, 0.42f);
}

static void bg_furnace(cairo_t* cr) {
    Rng rng(0xF02ACE);
    vbands(cr, 0, 0, 528, 240, 0x120C0C, 0x2A1814, 14);
    // 远处炉体光晕
    glow_radial(cr, 360, 176, 150, 0xFF6A1E, 0.5f);
    // 洞顶钟乳/钢梁
    rect(cr, 0, 0, 528, 26, 0x0B0808);
    for (int i = 0; i < 7; i++) { float bx = 20 + i * 78; line(cr, bx, 0, bx + 26, 34, 0x2B1E1A, 4.0f, 0.9f); line(cr, bx + 60, 0, bx + 34, 34, 0x2B1E1A, 4.0f, 0.9f); }
    rect(cr, 0, 30, 528, 5, 0x2B201C); line(cr, 0, 35, 528, 35, 0x0B0808, 2.0f, 0.8f);
    // 巨大高炉主体（右侧）
    rect(cr, 292, 30, 150, 214, 0x2E211C);
    vbands(cr, 292, 30, 150, 214, 0x3A2A22, 0x1C1311, 12);
    for (int i = 0; i < 6; i++) { rect(cr, 292, 48 + i * 32, 150, 4, 0x140E0C); rect(cr, 292, 44 + i * 32, 150, 2, 0x5A4032, 0.6f); }
    for (int i = 0; i < 8; i++) for (int j = 0; j < 2; j++) circ(cr, 302 + j * 130, 56 + i * 24, 2.2f, 0x6A5040, 0.8f);
    rect(cr, 306, 122, 122, 86, 0x150D0C);
    // 炉口格栅与熔光
    for (int i = 0; i < 8; i++) { rect(cr, 312 + i * 14, 132, 8, 66, 0xFF7A24, 0.75f); rect(cr, 314 + i * 14, 140, 4, 50, 0xFFD070, 0.8f); }
    rect(cr, 306, 130, 122, 4, 0x1A110E); rect(cr, 306, 198, 122, 5, 0x1A110E);
    glow_radial(cr, 367, 170, 110, 0xFF8A2A, 0.55f); glow_ell(cr, 367, 230, 150, 44, 0xFF8A2A, 0.45f);
    // 高炉顶烟囱与管道
    rect(cr, 330, 6, 34, 30, 0x241A16); rect(cr, 326, 4, 42, 6, 0x3E2E24);
    rect(cr, 392, 62, 54, 12, 0x352720); rect(cr, 438, 30, 12, 200, 0x33251E); rect(cr, 434, 26, 20, 7, 0x4A362A);
    rect(cr, 286, 90, 16, 152, 0x3B2B22); rect(cr, 282, 86, 24, 8, 0x544034);
    // 左侧机械与储罐
    rect(cr, 8, 106, 74, 134, 0x1E1614); rect(cr, 14, 120, 46, 40, 0x2C201C); rect_o(cr, 14, 120, 46, 40, 0x4A382E, 1.4f, 0.8f);
    circ_o(cr, 37, 140, 13, 0x5A4438, 2.2f, 0.9f); circ(cr, 37, 140, 5, 0x3A2A22); line(cr, 37, 140, 46, 132, 0xD8A050, 2.0f);
    rect(cr, 18, 172, 52, 52, 0x271C18); for (int i = 0; i < 4; i++) rect(cr, 22, 178 + i * 10, 44, 4, 0x463228, 0.9f);
    rect(cr, 66, 86, 10, 150, 0x33241E); rect(cr, 62, 82, 18, 7, 0x4C362A);
    // 吊罐/钢包
    line(cr, 120, 34, 120, 110, 0x5A4A3E, 1.8f); line(cr, 180, 34, 180, 110, 0x5A4A3E, 1.8f);
    poly(cr, (const float[]){ 102, 110, 198, 110, 186, 158, 114, 158 }, 4, 0x3A2C24); rect(cr, 102, 110, 96, 6, 0x5A4436); rect(cr, 112, 152, 76, 5, 0xFF8A2A, 0.8f); glow_radial(cr, 150, 158, 44, 0xFF8A2A, 0.4f);
    // 铁桥（张子牧所在）
    rect(cr, 40, 88, 440, 9, 0x2E2620); rect(cr, 40, 97, 440, 4, 0x0E0A09);
    for (int i = 0; i < 11; i++) { float bx = 48 + i * 42; line(cr, bx, 66, bx, 90, 0x4A3E34, 2.2f, 0.9f); line(cr, bx, 68, bx + 42, 89, 0x332A22, 1.6f, 0.75f); }
    line(cr, 40, 64, 480, 64, 0x5A4C40, 3.0f, 0.9f); line(cr, 40, 78, 480, 78, 0x3A3028, 1.6f, 0.8f);
    // 铁桥下方钢架
    for (int i = 0; i < 6; i++) { float bx = 60 + i * 78; line(cr, bx, 100, bx + 36, 150, 0x231A16, 3.0f, 0.9f); line(cr, bx + 36, 100, bx, 150, 0x231A16, 2.0f, 0.8f); }
    // 右侧楼梯
    for (int i = 0; i < 9; i++) { rect(cr, 430 + i * 6, 118 + i * 15, 40 - i * 2, 4, 0x3A3028); line(cr, 448 + i * 5, 100 + i * 15, 468 + i * 3, 100 + i * 15, 0x5A4C40, 1.4f, 0.6f); }
    // 悬挂铁链与吊钩
    for (int i = 0; i < 4; i++) {
        float cx = 214 + i * 33, cy = 112 + (i % 2) * 24;
        for (int j = 0; j < 4; j++) circ_o(cr, cx + (j % 2 ? 2 : -2), cy + j * 8, 3.0f, 0x3A3632, 1.5f, 0.85f);
        if (i == 1) { line(cr, cx, cy + 30, cx, cy + 48, 0x4A4038, 2.0f); poly(cr, (const float[]){ cx - 8, cy + 48, cx + 8, cy + 48, cx + 5, cy + 62, cx - 5, cy + 62 }, 4, 0x54443A); }
    }
    // 工业吊灯
    for (int i = 0; i < 3; i++) { float lx = 106 + i * 122; line(cr, lx, 26, lx, 52, 0x38322C, 1.4f); rect(cr, lx - 9, 52, 18, 5, 0x2A2420); rect(cr, lx - 6, 57, 12, 3, 0xFFC070, 0.9f); glow_radial(cr, lx, 61, 28, 0xFFA050, 0.35f); }
    // 炉前铁水沟
    rect(cr, 96, 232, 300, 8, 0xFF8A2A, 0.5f); rect(cr, 120, 234, 240, 3, 0xFFD070, 0.65f); glow_ell(cr, 260, 236, 180, 26, 0xFF7A2A, 0.35f);
    // 地面：钢格栅平台
    vbands(cr, 0, 238, 528, 122, 0x2A201C, 0x0E0B0A, 10);
    rect(cr, 0, 238, 528, 4, 0x45362C, 0.9f);
    for (int i = 0; i < 14; i++) line(cr, 0, 250 + i * 8, 528, 250 + i * 8, 0x0A0808, 1.4f, 0.55f);
    for (int i = 0; i < 22; i++) line(cr, i * 26, 242, i * 26, 360, 0x0A0808, 1.2f, 0.45f);
    // 格栅下透出的炉火
    for (int i = 0; i < 9; i++) { float gx = 86 + i * 46, gy = 268 + (i % 3) * 22; glow_ell(cr, gx, gy, 26, 7, 0xFF7A2A, 0.25f); rect(cr, gx - 15, gy, 30, 2.5f, 0xFF9A3A, 0.5f); }
    // 警示与铁轨
    for (int i = 0; i < 46; i++) rect(cr, i * 12, 246, 7, 5, i % 2 == 0 ? 0xD8A030 : 0x16100E, 0.55f);
    line(cr, 0, 296, 528, 286, 0x2A2A2E, 5.0f, 0.85f); line(cr, 0, 306, 528, 296, 0x2A2A2E, 5.0f, 0.85f);
    for (int i = 0; i < 13; i++) rect(cr, 10 + i * 42, 294 - i * 0.8f, 9, 10, 0x3A2C22, 0.8f);
    // 散落钢锭与火星
    for (int i = 0; i < 7; i++) { float x = rng.r(30, 500), y = rng.r(254, 350); rect(cr, x, y, 18, 7, 0x3E2E24); rect(cr, x + 2, y, 10, 2, 0x6A5040, 0.7f); }
    for (int i = 0; i < 60; i++) { float x = rng.r(50, 500), y = rng.r(60, 350); rect(cr, x, y, 1.5f, 1.5f, rng.f() < 0.5f ? 0xFFB050 : 0xFF6A2A, rng.r(0.25f, 0.85f)); }
    // 暗角
    rect(cr, 0, 0, 22, 360, 0x050303, 0.45f); rect(cr, 506, 0, 22, 360, 0x050303, 0.45f); rect(cr, 0, 0, 528, 10, 0x050303, 0.5f);
}

static void bg_abyss(cairo_t* cr) {
    Rng rng(0xAB155);
    vbands(cr, 0, 0, 528, 360, 0x06050F, 0x18102B, 14);
    // 深渊尽头紫光
    glow_radial(cr, 264, 196, 170, 0x6A3AA8, 0.35f);
    glow_ell(cr, 264, 230, 160, 34, 0xA05AD8, 0.20f);
    // 远处悬浮岩柱与洞壁
    poly(cr, (const float[]){ 0, 0, 528, 0, 528, 220, 470, 178, 420, 208, 360, 160, 300, 196, 240, 156, 180, 198, 120, 164, 60, 204, 0, 176 }, 12, 0x0A0816);
    // 钟乳石
    for (int i = 0; i < 15; i++) {
        float x = rng.r(10, 510), len = rng.r(18, 56), w = rng.r(5, 15);
        poly(cr, (const float[]){ x - w, 0, x + w, 0, x + rng.r(-2, 2), len }, 3, i % 3 == 0 ? 0x1A1430 : 0x120E22);
    }
    // 两侧巨大石柱与晶簇
    for (int side = 0; side < 2; side++) {
        float px = side == 0 ? 28 : 452;
        poly(cr, (const float[]){ px, 30, px + (side == 0 ? 58 : -40), 62, px + (side == 0 ? 68 : -46), 236, px, 236 }, 4, 0x181228);
        poly(cr, (const float[]){ px, 30, px + (side == 0 ? 24 : -16), 62, px + (side == 0 ? 22 : -10), 236, px, 236 }, 4, 0x241A3A, 0.75f);
        for (int i = 0; i < 6; i++) {
            float cx = px + (side == 0 ? rng.r(6, 54) : -rng.r(6, 46)), cy = rng.r(146, 226);
            poly(cr, (const float[]){ cx, cy, cx + rng.r(-10, 10), cy - rng.r(14, 30), cx + rng.r(-14, 14), cy - 4 }, 3, 0x7A4AD8, 0.85f);
            glow_radial(cr, cx, cy - 12, 26, 0x9A5AFF, 0.38f);
        }
    }
    // 中央残破王座台基
    rect(cr, 184, 190, 160, 50, 0x141026); rect(cr, 168, 218, 192, 26, 0x1A1430); rect(cr, 150, 236, 228, 10, 0x211938);
    rect(cr, 212, 150, 104, 42, 0x1B1432);
    for (int i = 0; i < 5; i++) { float x = 186 + i * 34; rect(cr, x, 168, 10, 50, 0x2C2048); tri(cr, x - 8, 168, x + 5, 146, x + 18, 168, 0x241A3E); }
    for (int i = 0; i < 4; i++) { float x = 214 + i * 24; rect(cr, x, 120, 8, 40, 0x201838); tri(cr, x - 8, 122, x + 4, 98, x + 16, 122, 0x2A2046); }
    glow_radial(cr, 264, 176, 74, 0xB88CFF, 0.20f);
    // 王座后金色裂纹
    for (int i = 0; i < 8; i++) {
        float sx = 200 + i * 18, sy = 148 + rng.r(-10, 20);
        cairo_save(cr); col(cr, 0xFFD070, 0.5f); cairo_set_line_width(cr, 1.5f);
        cairo_move_to(cr, sx, sy); for (int k = 0; k < 4; k++) cairo_line_to(cr, sx + rng.r(-8, 8), sy - k * 9 - 7); cairo_stroke(cr); cairo_restore(cr);
    }
    // 巨大锁链
    for (int c = 0; c < 3; c++) {
        float sx = c == 0 ? 20 : (c == 1 ? 396 : 486), sy = c == 0 ? 16 : (c == 1 ? 6 : 26);
        float ex = c == 0 ? 166 : (c == 1 ? 344 : 438), ey = c == 0 ? 160 : (c == 1 ? 192 : 126);
        for (int j = 0; j < 11; j++) {
            float t = (float)j / 10.0f; float x = lerpf(sx, ex, t) + sinf(t * 6.0f) * 4, y = lerpf(sy, ey, t) + t * t * 26.0f;
            circ_o(cr, x, y, 5.0f, j % 2 == 0 ? 0x38324A : 0x2A243A, 2.2f, 0.92f);
            line(cr, x - 2, y, x + 2, y, 0x5A5470, 1.0f, 0.5f);
        }
    }
    // 骸骨与碎骨
    for (int i = 0; i < 9; i++) {
        float x = rng.r(60, 470), y = rng.r(222, 242);
        ell(cr, x, y, 7, 4, 0xC8BEAA, 0.55f); circ(cr, x - 5, y - 2, 3.2f, 0xC8BEAA, 0.55f); rect(cr, x - 7, y - 3, 2, 2, 0x15101E); rect(cr, x + 4, y + 1, 10, 2, 0xB0A696, 0.45f);
    }
    // 背景中隐约的黄金瞳
    for (int i = 0; i < 4; i++) {
        float ex = (i < 2) ? (78 + i * 24) : (418 + (i - 2) * 24), ey = (i < 2) ? 96 : 112;
        glow_radial(cr, ex, ey, 9, 0xFFD060, 0.45f); rect(cr, ex - 3, ey - 1, 5, 2, 0xFFE080, 0.8f);
    }
    // 地面：黑曜岩与符文
    vbands(cr, 0, 240, 528, 120, 0x1A122C, 0x080611, 10);
    poly(cr, (const float[]){ 0, 240, 528, 240, 528, 254, 400, 246, 300, 258, 190, 246, 90, 258, 0, 250 }, 8, 0x120D22, 0.9f);
    // 符文法阵
    ell_o(cr, 264, 304, 132, 34, 0xB88CFF, 2.2f, 0.45f); ell_o(cr, 264, 304, 104, 26, 0xFFD070, 1.6f, 0.35f); ell_o(cr, 264, 304, 74, 18, 0xB88CFF, 1.2f, 0.3f);
    for (int i = 0; i < 12; i++) {
        float a = i * 0.5236f; float x = 264 + cosf(a) * 118, y = 304 + sinf(a) * 30;
        rect(cr, x - 2.5f, y - 2.5f, 5, 5, 0xE0B8FF, 0.6f); glow_radial(cr, x, y, 8, 0xB88CFF, 0.3f);
    }
    // 紫金地裂纹
    for (int i = 0; i < 12; i++) {
        float x = rng.r(20, 500), y = rng.r(254, 352);
        int colr = rng.f() < 0.6f ? 0x8A5AD8 : 0xD8A850;
        cairo_save(cr); col(cr, colr, 0.45f); cairo_set_line_width(cr, 1.6f); cairo_move_to(cr, x, y);
        for (int k = 0; k < 4; k++) cairo_line_to(cr, x + rng.r(-18, 18), y + rng.r(-6, 8)); cairo_stroke(cr); cairo_restore(cr);
    }
    // 岩台与雾
    for (int i = 0; i < 12; i++) {
        float x = rng.r(-10, 520), y = rng.r(252, 344), w = rng.r(18, 58), h = rng.r(3, 8);
        rect(cr, x, y, w, h, rng.f() < 0.4f ? 0x241A3C : 0x17112A, 0.7f); rect(cr, x + 3, y, w * 0.6f, 1.5f, 0x4A3A6A, 0.45f);
    }
    for (int i = 0; i < 9; i++) ell(cr, rng.r(20, 510), rng.r(238, 300), rng.r(30, 70), rng.r(6, 14), 0x6A4AB0, 0.06f);
    // 浮尘
    for (int i = 0; i < 50; i++) rect(cr, rng.r(0, 528), rng.r(40, 350), 1.4f, 1.4f, rng.f() < 0.4f ? 0xFFD070 : 0xC8A0FF, rng.r(0.2f, 0.65f));
    rect(cr, 0, 0, 26, 360, 0x030208, 0.48f); rect(cr, 502, 0, 26, 360, 0x030208, 0.48f);
}

static void bg_dawn(cairo_t* cr) {
    Rng rng(0xDA7A);
    vbands(cr, 0, 0, 528, 190, 0x243A68, 0xFFE0A8, 24);
    // 朝阳
    glow_radial(cr, 360, 116, 110, 0xFFE8B0, 0.72f); circ(cr, 360, 116, 23, 0xFFF6D8, 0.98f); glow_radial(cr, 360, 116, 50, 0xFFFFFF, 0.55f);
    // 云
    cloud_band(cr, rng, 0, 528, 46, 30, 0x3C4A76, 0.65f, 14);
    cloud_band(cr, rng, 0, 528, 92, 24, 0xC07A8A, 0.45f, 14);
    cloud_band(cr, rng, 0, 528, 142, 20, 0xFFC29A, 0.5f, 12);
    // 远山
    poly(cr, (const float[]){ -10, 210, 70, 172, 150, 200, 240, 168, 340, 204, 430, 176, 540, 202, 540, 240, -10, 240 }, 9, 0x5A5A86, 0.7f);
    poly(cr, (const float[]){ -10, 232, 90, 198, 190, 224, 290, 196, 400, 226, 540, 200, 540, 250, -10, 250 }, 8, 0x4A4A70, 0.85f);
    // 光柱
    for (int i = 0; i < 6; i++) {
        float off = -150 + i * 52;
        poly(cr, (const float[]){ 360, 116, 386, 116, 360 + off - 66, 260, 360 + off - 122, 260 }, 4, 0xFFE8B0, 0.10f);
    }
    // 废墟轮廓（左右）
    rect(cr, 0, 140, 88, 104, 0x2C2E42); rect(cr, 12, 116, 36, 30, 0x34364C);
    poly(cr, (const float[]){ 0, 140, 30, 112, 60, 140 }, 3, 0x34364C);
    for (int i = 0; i < 4; i++) { rect(cr, 12 + i * 18, 154, 9, 22, 0xFFD8A0, 0.5f); glow_radial(cr, 16 + i * 18, 165, 18, 0xFFD8A0, 0.22f); }
    rect(cr, 56, 96, 6, 130, 0x232538); line(cr, 56, 100, 84, 120, 0x2C2E42, 3.0f, 0.9f); line(cr, 84, 120, 84, 136, 0x2C2E42, 1.5f, 0.8f);
    rect(cr, 440, 128, 88, 116, 0x2C2E42); rect(cr, 470, 96, 42, 44, 0x34364C); tri(cr, 466, 98, 491, 68, 516, 98, 0x2A2C40);
    rect(cr, 448, 120, 6, 8, 0xFFAA6A, 0.6f); glow_radial(cr, 451, 124, 18, 0xFF9A5A, 0.3f);
    for (int i = 0; i < 3; i++) { rect(cr, 460 + i * 20, 154, 10, 24, 0xFFD0A0, 0.45f); glow_radial(cr, 465 + i * 20, 166, 16, 0xFFD0A0, 0.2f); }
    // 破损厂门柱
    rect(cr, 118, 150, 22, 106, 0x3E3C54); rect(cr, 114, 146, 30, 8, 0x4A4862);
    rect(cr, 388, 150, 22, 106, 0x3E3C54); rect(cr, 384, 146, 30, 8, 0x4A4862);
    line(cr, 140, 152, 210, 142, 0x4A4258, 3.0f, 0.9f); line(cr, 210, 142, 282, 158, 0x3A344A, 2.4f, 0.8f); line(cr, 282, 158, 388, 148, 0x3A344A, 2.4f, 0.8f);
    // 飞鸟
    for (int i = 0; i < 9; i++) {
        float bx = rng.r(120, 490), by = rng.r(30, 110), s = rng.r(3, 6);
        line(cr, bx - s, by, bx, by - s * 0.6f, 0x2A2E44, 1.4f, 0.75f); line(cr, bx, by - s * 0.6f, bx + s, by, 0x2A2E44, 1.4f, 0.75f);
    }
    // 地面与积水
    vbands(cr, 0, 236, 528, 124, 0x3A3850, 0x161728, 12);
    rect(cr, 0, 236, 528, 3, 0x6E6880, 0.8f);
    poly(cr, (const float[]){ 140, 236, 388, 236, 460, 360, 68, 360 }, 4, 0x2A2A40, 0.7f);
    for (int i = -5; i <= 12; i++) line(cr, 264 + i * 28, 236, 264 + i * 64, 360, 0x131424, 1.4f, 0.55f);
    for (int j = 0; j < 5; j++) { float yy = 250 + j * j * 2.6f + j * 14; line(cr, 0, yy, 528, yy, 0x131424, 1.4f, 0.5f); line(cr, 0, yy + 1, 528, yy + 1, 0x8A7E9A, 1.0f, 0.22f); }
    puddle(cr, 152, 288, 46, 9, 0x2C3350, 0xFFD8A0, 0.75f); puddle(cr, 388, 314, 58, 11, 0x2A304C, 0xFFE2B0, 0.7f); puddle(cr, 264, 334, 42, 8, 0x28304C, 0xFFD080, 0.65f);
    glow_ell(cr, 264, 290, 160, 40, 0xFFE0A0, 0.13f);
    // 蒸汽与新生草丛
    for (int i = 0; i < 8; i++) ell(cr, rng.r(80, 450), rng.r(210, 246), rng.r(16, 36), rng.r(4, 9), 0xFFE8D0, 0.07f);
    for (int i = 0; i < 16; i++) {
        float x = rng.r(20, 508), y = rng.r(248, 350);
        line(cr, x, y, x + rng.r(-4, 4), y - rng.r(4, 9), 0x6A9A5A, 1.4f, 0.75f); line(cr, x + 2, y, x + rng.r(2, 7), y - rng.r(3, 7), 0x86B070, 1.2f, 0.65f);
    }
    for (int i = 0; i < 26; i++) rect(cr, rng.r(0, 528), rng.r(60, 340), 1.4f, 1.4f, 0xFFF0C8, rng.r(0.25f, 0.7f));
    rect(cr, 0, 0, 20, 360, 0x141428, 0.22f); rect(cr, 508, 0, 20, 360, 0x141428, 0.22f);
}

static void draw_pine(cairo_t* cr, Rng& rng, float x, float baseY, float height, float width, uint32_t trunk, uint32_t leaf, uint32_t leafHi, uint32_t leafDark) {
    rect(cr, x - width * 0.05f, baseY - height, width * 0.1f, height, trunk);
    rect(cr, x - width * 0.055f, baseY - height, width * 0.025f, height, lighter(trunk, 0.18f), 0.8f);
    for (int i = 0; i < 2; i++) { line(cr, x, baseY - height * (0.58f + i * 0.1f), x - width * (0.36f - i * 0.05f), baseY - height * (0.7f + i * 0.1f), trunk, width * 0.035f); line(cr, x, baseY - height * (0.64f + i * 0.1f), x + width * (0.34f - i * 0.05f), baseY - height * (0.76f + i * 0.1f), trunk, width * 0.03f); }
    // 层叠松针团
    int layers = 7;
    for (int i = 0; i < layers; i++) {
        float t = (float)i / (float)(layers - 1);
        float ly = baseY - height * (0.42f + t * 0.54f);
        float lw = width * (1.0f - t * 0.62f);
        for (int k = 0; k < 4; k++) {
            float ox = rng.r(-lw * 0.46f, lw * 0.46f), oy = rng.r(-height * 0.045f, height * 0.045f), rr = rng.r(lw * 0.22f, lw * 0.4f);
            ell(cr, x + ox, ly + oy, rr, rr * 0.45f, leafDark, 0.96f);
            ell(cr, x + ox - rr * 0.15f, ly + oy - rr * 0.18f, rr * 0.78f, rr * 0.34f, leaf, 0.95f);
            ell(cr, x + ox - rr * 0.3f, ly + oy - rr * 0.28f, rr * 0.42f, rr * 0.2f, leafHi, 0.8f);
        }
    }
}
static void bg_cemetery(cairo_t* cr) {
    Rng rng(0xC3E7);
    // 秋日晴空
    vbands(cr, 0, 0, 528, 180, 0x6E9AC2, 0xFFEABC, 24);
    glow_radial(cr, 408, 72, 100, 0xFFF0C8, 0.75f); circ(cr, 408, 72, 20, 0xFFF8E2, 0.98f); glow_radial(cr, 408, 72, 46, 0xFFFFFF, 0.5f);
    cloud_band(cr, rng, 0, 528, 50, 22, 0xFFF8EC, 0.65f, 12);
    cloud_band(cr, rng, 0, 528, 104, 18, 0xFFE8CC, 0.55f, 12);
    // 远山
    poly(cr, (const float[]){ -10, 196, 70, 152, 150, 184, 250, 140, 360, 180, 450, 148, 540, 184, 540, 230, -10, 230 }, 9, 0x7A8A9A, 0.65f);
    poly(cr, (const float[]){ -10, 212, 100, 180, 200, 204, 300, 172, 410, 202, 540, 176, 540, 250, -10, 250 }, 8, 0x6A7A78, 0.8f);
    // 阳光光柱
    for (int i = 0; i < 5; i++) poly(cr, (const float[]){ 408.0f, 72, 432.0f, 72, 300.0f + i * 40, 300, 222.0f + i * 40, 300 }, 4, 0xFFF0C0, 0.08f);
    // 秋色山坡
    vbands(cr, 0, 190, 528, 70, 0x8A7E4E, 0x4E4A34, 12);
    poly(cr, (const float[]){ -10, 214, 110, 198, 240, 214, 370, 196, 540, 212, 540, 250, -10, 250 }, 7, 0x6A6A3E, 0.9f);
    // 远处松林剪影
    for (int i = 0; i < 14; i++) {
        float x = 20 + i * 38 + rng.r(-8, 8), h = rng.r(34, 62);
        draw_pine(cr, rng, x, 216 + rng.r(-4, 4), h, h * 0.55f, 0x4A4030, 0x3E5A48, 0x5A7658, 0x2A3E36);
    }
    // 主松树（右）与墓旁小松
    draw_pine(cr, rng, 478, 260, 232, 128, 0x4A3528, 0x3A5A44, 0x5E7E56, 0x263E32);
    draw_pine(cr, rng, 112, 252, 188, 100, 0x4A3528, 0x3E6048, 0x68865C, 0x2A4034);
    // 铜铃挂在小松枝上
    line(cr, 152, 108, 178, 120, 0x5A4632, 2.0f);
    line(cr, 178, 118, 178, 136, 0xC83A32, 1.8f);
    poly(cr, (const float[]){ 169, 148, 187, 148, 183, 136, 173, 136 }, 4, 0xC89A4A); rect(cr, 169, 147, 18, 3, 0x8A6428); circ(cr, 178, 152, 3.2f, 0x8A6428); rect(cr, 175, 132, 6, 5, 0x6A4A20);
    glow_radial(cr, 178, 144, 20, 0xFFD880, 0.45f); rect(cr, 174, 138, 3, 8, 0xFFF0B0, 0.6f);
    // 背景墓碑列
    for (int i = 0; i < 10; i++) {
        float x = 28 + i * 50 + rng.r(-10, 10); if (x > 200 && x < 330) continue;
        float h = rng.r(16, 28), w = rng.r(9, 15), y = 222 - i % 3 * 4;
        rect(cr, x, y - h, w, h + 12, 0x24262C); rect(cr, x - 2, y - h - 2, w + 4, 3, 0x33363E); rect(cr, x + 1, y - h + 2, 2, h - 4, 0x3E424C, 0.7f);
    }
    // 主墓碑：黑曜石，供着冰红茶、烤腰子、清酒
    rect(cr, 222, 172, 86, 96, 0x1C1E24); rect(cr, 218, 168, 94, 8, 0x2E323A);
    rect(cr, 224, 178, 4, 86, 0x3A404C, 0.65f); rect(cr, 300, 178, 4, 86, 0x05060A, 0.7f);
    poly(cr, (const float[]){ 226, 172, 265, 156, 304, 172 }, 3, 0x282C34);
    rect(cr, 235, 190, 4, 30, 0xC8B070, 0.6f); rect(cr, 249, 190, 4, 30, 0xC8B070, 0.6f); rect(cr, 263, 190, 4, 30, 0xC8B070, 0.6f); rect(cr, 277, 190, 4, 30, 0xC8B070, 0.6f);
    draw_text(cr, u8"刘浩翔", 265, 198, 14, 0xD8C084, 0.86f, 700, 1);
    draw_text(cr, u8"好兄弟 · 青铜不朽", 265, 220, 8, 0xA89A78, 0.8f, 400, 1);
    // 供品
    rect(cr, 204, 264, 122, 8, 0x4A4A42); rect(cr, 204, 264, 122, 2, 0x6A6A5C, 0.8f);
    // 冰红茶两罐
    rect(cr, 228, 246, 10, 18, 0xD8402E); rect(cr, 228, 246, 10, 4, 0xC8C8D0); rect(cr, 230, 250, 3, 11, 0xFFE8C0, 0.65f); rect(cr, 230, 252, 6, 2, 0xFFD060, 0.8f);
    rect(cr, 242, 246, 10, 18, 0xD8402E); rect(cr, 242, 246, 10, 4, 0xC8C8D0); rect(cr, 244, 250, 3, 11, 0xFFE8C0, 0.65f); rect(cr, 244, 252, 6, 2, 0xFFD060, 0.8f);
    // 烤腰子纸盒
    rect(cr, 258, 254, 28, 10, 0xC89A58); rect(cr, 258, 254, 28, 3, 0xE0B470);
    for (int i = 0; i < 5; i++) { rect(cr, 261 + i * 4.5f, 248, 2.5f, 10, 0x6A3A22); rect(cr, 261 + i * 4.5f, 248, 2.5f, 3, 0x9A5A34); }
    // 清酒瓶
    rect(cr, 294, 248, 9, 16, 0x3E5A46); rect(cr, 296, 242, 5, 6, 0x3E5A46); rect(cr, 297, 238, 3, 4, 0xD8C8A0); rect(cr, 294, 254, 9, 5, 0xE8DCC0, 0.9f);
    // 墓前石阶与地面
    rect(cr, 196, 272, 138, 8, 0x5A5648); rect(cr, 186, 280, 158, 8, 0x4C4A3E); rect(cr, 176, 288, 178, 8, 0x403E34);
    vbands(cr, 0, 296, 528, 64, 0x6A6440, 0x262418, 10);
    rect(cr, 0, 296, 528, 3, 0x9A8A56, 0.55f);
    // 石径
    poly(cr, (const float[]){ 198, 296, 332, 296, 388, 360, 142, 360 }, 4, 0x77705A, 0.85f);
    for (int i = 0; i < 5; i++) { float yy = 300 + i * 12; float xl = lerpf(198, 142, i / 5.0f), xr = lerpf(332, 388, i / 5.0f); line(cr, xl, yy, xr, yy, 0x38342A, 1.4f, 0.6f); line(cr, 265, yy, 265 + (i - 2) * 8, yy + 12, 0x38342A, 1.2f, 0.5f); }
    // 草丛与落叶
    for (int i = 0; i < 90; i++) {
        float x = rng.r(0, 528), y = rng.r(250, 356);
        if (x > 210 && x < 320 && y > 270 && y < 300) continue;
        uint32_t c = rng.f() < 0.4f ? 0x8A9A4A : (rng.f() < 0.5f ? 0x6A7A3E : 0xA88A3E);
        line(cr, x, y, x + rng.r(-3, 3), y - rng.r(3, 8), c, 1.3f, 0.85f);
    }
    for (int i = 0; i < 26; i++) {
        float x = rng.r(0, 528), y = rng.r(240, 354), s = rng.r(2.0f, 4.0f);
        uint32_t c = rng.f() < 0.35f ? 0xE0A040 : (rng.f() < 0.5f ? 0xC86838 : 0xD8B850);
        ell(cr, x, y, s, s * 0.5f, c, 0.9f);
    }
    // 前景草与暗角
    for (int i = 0; i < 26; i++) { float x = rng.r(0, 528); line(cr, x, 360, x + rng.r(-5, 5), 344 - rng.r(0, 8), 0x3E4A28, 1.8f, 0.8f); }
    for (int i = 0; i < 18; i++) rect(cr, rng.r(0, 528), rng.r(20, 320), 1.5f, 1.5f, 0xFFF0C0, rng.r(0.2f, 0.65f));
    rect(cr, 0, 0, 18, 360, 0x2A2618, 0.18f); rect(cr, 510, 0, 18, 360, 0x2A2618, 0.18f);
}

// ============================ 英雄像素立绘 ============================
// 初版像素风角色恢复：硬边像素块、16×22 像素网格、逐角色配色/发型/武器；无平滑矢量曲线

// ============================ 第二、三部新增场景背景 ============================
static void bg_dragon_bridge(cairo_t* cr) {
    Rng r(1201);
    vbands(cr, 0, 0, 528, 250, 0x14263C, 0x091321, 18);
    stars(cr, r, 26, 150, 0xC8D8F0);
    distant_skyline(cr, r, 196, 24, 70, 0x1B2A3E, 0.72f, true);
    // 河面与倒影
    vbands(cr, 0, 220, 528, 140, 0x0A1C2A, 0x040C14, 14);
    for (int i = 0; i < 28; i++) rect(cr, 12 + (i * 53) % 500, 232 + (i * 19) % 112, r.r(12, 42), 1.2f, i % 3 ? 0x3A6A82 : 0xD8A860, 0.16f + (i % 4) * 0.04f);
    // 远山与城堡
    for (int i = 0; i < 5; i++) tri(cr, 40 + i * 110, 206, 120 + i * 100, 100 + (i % 2) * 26, 220 + i * 90, 206, 0x1A2A3A, 0.72f);
    rect(cr, 384, 132, 54, 42, 0x1A2634, 0.92f); rect(cr, 390, 116, 12, 26, 0x243244); rect(cr, 414, 104, 14, 38, 0x243244);
    // 石桥与拱洞
    rect(cr, 0, 208, 528, 16, 0x26364A, 1.0f); rect(cr, 0, 208, 528, 3, 0x5A7088, 0.48f);
    for (int i = 0; i < 3; i++) ell(cr, 96 + i * 160, 226, 64, 52, 0x050C14, 1.0f);
    rect(cr, 0, 190, 528, 22, 0x36485C, 1.0f); rect(cr, 0, 190, 528, 3, 0x7A90A8, 0.42f);
    for (int i = 0; i < 18; i++) rect(cr, i * 32, 208, 26, 20, i % 2 ? 0x2A3A4E : 0x304054, 0.95f);
    // 青铜翼龙雕像四尊
    for (int i = 0; i < 4; i++) {
        float x = 58 + i * 136, y = 178;
        rect(cr, x - 12, y + 12, 24, 12, 0x2A3A40); tri(cr, x - 16, y + 14, x + 16, y + 14, x, y + 4, 0x3E5658);
        ell(cr, x, y - 4, 7, 10, 0x3A5A54); ell(cr, x + (i % 2 ? 4 : -4), y - 14, 5, 6, 0x46685E);
        tri(cr, x - 6, y - 16, x - 30, y - 30, x - 12, y - 6, 0x2E5048, 0.95f);
        tri(cr, x + 6, y - 16, x + 32, y - 30, x + 12, y - 6, 0x2E5048, 0.95f);
        circ(cr, x + (i % 2 ? 3 : -3), y - 15, 1.6f, 0xFFD870, 0.9f);
    }
    // 暖色路灯
    glow_radial(cr, 264, 152, 44, 0xFFC478, 0.36f); rect(cr, 262, 158, 4, 46, 0x151C22); rect(cr, 254, 150, 20, 10, 0xFFE8A8, 0.92f);
    for (int i = 0; i < 4; i++) glow_radial(cr, 120 + i * 102, 176, 28, 0xFFB868, 0.24f);
    rain_static(cr, r, 110, 0xB8D4F0, 0.18f);
    // 桥面两个人影：高挑黑风衣与少年
    rect(cr, 328, 152, 18, 54, 0x080C16, 0.96f); rect(cr, 334, 150, 7, 10, 0x0C111E); rect(cr, 330, 148, 15, 6, 0x0A0E18);
    rect(cr, 318, 164, 14, 40, 0x0A1020, 0.93f); rect(cr, 322, 158, 7, 8, 0xD8B294);
    glow_ell(cr, 260, 244, 160, 22, 0x7AA8C8, 0.08f);
}
static void bg_karst_market(cairo_t* cr) {
    Rng r(1202);
    vbands(cr, 0, 0, 528, 360, 0x0D1820, 0x04080C, 16);
    // 溶洞穹顶与钟乳石
    for (int i = 0; i < 22; i++) { float x = 10 + i * 24 + r.r(-7, 7), h = r.r(24, 90); tri(cr, x - 8, 0, x + 8, 0, x + r.r(-5, 5), h, i % 3 ? 0x1A2A2A : 0x243A36, 0.95f); }
    for (int i = 0; i < 8; i++) { float x = 40 + i * 62; rect(cr, x, 88, 10, 250, 0x20302E, 0.62f); ell(cr, x + 5, 88, 22, 9, 0x2A403A, 0.7f); }
    // 顶部洞壁
    poly(cr, (const float[]){ 0, 0, 528, 0, 528, 54, 400, 70, 300, 48, 180, 76, 70, 52, 0, 68 }, 8, 0x0B1418, 0.95f);
    // 三级露台
    for (int t = 0; t < 3; t++) { float y = 168 + t * 54; rect(cr, 20 + t * 26, y, 488 - t * 52, 12, 0x2A302C, 1.0f); rect(cr, 20 + t * 26, y, 488 - t * 52, 2, 0x6A7A5A, 0.35f); rect(cr, 20 + t * 26, y + 12, 488 - t * 52, 50, 0x0B1112, 0.78f); }
    // 暗河与铁船
    vbands(cr, 0, 290, 528, 70, 0x0C2028, 0x061016, 12);
    poly(cr, (const float[]){ 206, 310, 322, 310, 302, 326, 226, 326 }, 4, 0x141C20); rect(cr, 252, 296, 8, 16, 0x263238);
    // 摊位与炼金瓦斯灯
    for (int i = 0; i < 12; i++) {
        float x = 34 + i * 40, y = 154 + (i % 3) * 46;
        rect(cr, x, y, 26, 28, i % 2 ? 0x1E2224 : 0x33261E, 0.95f);
        tri(cr, x - 5, y, x + 13, y - 12, x + 31, y, i % 3 == 0 ? 0x3A2E20 : 0x232828, 1.0f);
        glow_radial(cr, x + 13, y + 4, 24, i % 3 == 0 ? 0xFFC060 : 0x8AE0B0, 0.30f);
        rect(cr, x + 11, y + 3, 4, 5, i % 3 == 0 ? 0xFFE0A0 : 0xB8FFE0, 0.95f);
    }
    // 中央主钟乳殿与拍卖高台
    rect(cr, 190, 86, 148, 38, 0x1E2A28, 0.96f); rect(cr, 190, 86, 148, 4, 0x7A8A6A, 0.45f);
    for (int i = 0; i < 5; i++) rect(cr, 200 + i * 27, 96, 8, 24, 0x34443C);
    glow_radial(cr, 264, 116, 96, 0xD8C878, 0.22f);
    // 二层验资/止水铺暖灯
    glow_radial(cr, 76, 224, 38, 0xFFC878, 0.38f); rect(cr, 58, 226, 36, 34, 0x2A201A, 0.96f); rect(cr, 66, 232, 20, 4, 0xFFE0A0, 0.8f);
    rain_static(cr, r, 16, 0x8AD8C8, 0.06f);
}
static void bg_iron_alley(cairo_t* cr) {
    Rng r(1203);
    vbands(cr, 0, 0, 528, 360, 0x263444, 0x0E151E, 14);
    // 斜向窄巷两侧灰石建筑
    poly(cr, (const float[]){ 0, 28, 168, 86, 168, 360, 0, 360 }, 4, 0x1C2734, 1.0f);
    poly(cr, (const float[]){ 528, 30, 350, 88, 350, 360, 528, 360 }, 4, 0x161F2A, 1.0f);
    for (int i = 0; i < 6; i++) { float y = 62 + i * 46; line(cr, 10, y, 160, 96 + i * 42, 0x0E131A, 1.4f, 0.55f); line(cr, 514, y + 8, 356, 98 + i * 42, 0x0A0F15, 1.4f, 0.55f); }
    // 巷口尽头的天光
    poly(cr, (const float[]){ 190, 104, 320, 104, 296, 236, 224, 236 }, 4, 0x5A7A98, 0.32f);
    glow_radial(cr, 260, 150, 110, 0x9CC8E8, 0.25f);
    // 鹅卵石地面与水洼
    vbands(cr, 0, 236, 528, 124, 0x202A32, 0x0A0E14, 12);
    for (int i = 0; i < 40; i++) ell(cr, r.r(30, 500), r.r(246, 344), r.r(4, 12), r.r(1.5, 3.0f), i % 4 ? 0x3A4652 : 0x141C24, 0.48f);
    for (int i = 0; i < 5; i++) { ell(cr, 80 + i * 86, 286 + (i % 2) * 28, 32, 7, 0x425A6C, 0.35f); ell(cr, 84 + i * 86, 284 + (i % 2) * 28, 20, 3, 0x9CC8E8, 0.22f); }
    // 面包房暖窗
    rect(cr, 446, 158, 58, 48, 0x2A1E16, 1.0f); rect(cr, 452, 164, 46, 36, 0xFFC878, 0.78f); glow_radial(cr, 475, 182, 46, 0xFFB060, 0.34f);
    rect(cr, 472, 164, 3, 36, 0x3A2A1E); rect(cr, 452, 180, 46, 3, 0x3A2A1E);
    // 两盏悬灯
    for (int i = 0; i < 2; i++) { line(cr, 180 + i * 170, 68, 190 + i * 160, 120, 0x0E131A, 2.0f); glow_radial(cr, 190 + i * 160, 128, 28, 0xFFD08A, 0.36f); rect(cr, 185 + i * 160, 120, 10, 14, 0xFFE0A8, 0.9f); }
    rain_static(cr, r, 100, 0xB8D4F0, 0.22f);
}
static void bg_half_mountain(cairo_t* cr) {
    Rng r(1204);
    vbands(cr, 0, 0, 528, 232, 0x121C30, 0x080D18, 16);
    stars(cr, r, 34, 150, 0xC8D8F0);
    for (int i = 0; i < 5; i++) tri(cr, 20 + i * 114, 206, 96 + i * 104, 120 + (i % 2) * 24, 190 + i * 94, 206, 0x1A2638, 0.72f);
    // 远处金融新区与双子塔
    rect(cr, 0, 200, 528, 30, 0x0E1622, 1.0f);
    for (int i = 0; i < 14; i++) rect(cr, 26 + i * 36, 174 - (i % 4) * 9, 24, 34 + (i % 4) * 9, 0x172234, 0.95f);
    // 白塔
    rect(cr, 292, 70, 34, 138, 0xE8F2FC, 0.96f); rect(cr, 298, 56, 22, 16, 0xF8FCFF, 0.98f); rect(cr, 308, 36, 3, 22, 0xE8F2FC, 0.95f);
    for (int i = 0; i < 9; i++) rect(cr, 294, 82 + i * 13, 30, 2, 0x9CC8E8, 0.55f);
    glow_radial(cr, 309, 120, 78, 0x9FD8FF, 0.28f);
    // 黑塔
    rect(cr, 344, 74, 34, 134, 0x080C12, 0.99f); rect(cr, 350, 62, 22, 12, 0x0A0E14, 0.98f); rect(cr, 358, 42, 3, 20, 0x141A22, 0.95f);
    for (int i = 0; i < 7; i++) rect(cr, 348, 86 + i * 16, 5, 2, 0xFF5A5A, 0.5f + 0.2f * sinf(i * 1.7f));
    glow_radial(cr, 361, 120, 54, 0x8A5AFF, 0.12f);
    // 高空连廊
    rect(cr, 326, 112, 18, 8, 0x4A5A70, 0.96f); rect(cr, 326, 112, 18, 2, 0xD8E8F8, 0.32f);
    // 观景台板岩与栏杆
    rect(cr, 0, 238, 528, 122, 0x2A303A, 1.0f);
    for (int i = 0; i < 9; i++) line(cr, 20 + i * 64, 238, 10 + i * 64, 360, 0x1A2028, 1.0f, 0.5f);
    for (int i = 0; i < 6; i++) { rect(cr, 30 + i * 92, 226, 5, 28, 0x4A5664, 1.0f); rect(cr, 30 + i * 92, 222, 8, 6, 0x6A7888, 0.85f); }
    line(cr, 0, 236, 528, 236, 0x7A8A9A, 3.0f, 0.85f); line(cr, 0, 240, 528, 240, 0x151C24, 2.0f, 0.8f);
    glow_radial(cr, 420, 286, 64, 0xFFD08A, 0.14f);
}
static void bg_tower_light_25(cairo_t* cr) {
    Rng r(1205);
    vbands(cr, 0, 0, 528, 360, 0xDCE8F4, 0x9AB4C8, 16);
    // 透视白色长厅
    poly(cr, (const float[]){ 0, 0, 528, 0, 388, 112, 140, 112 }, 4, 0xF4FAFF, 0.96f);
    poly(cr, (const float[]){ 0, 360, 528, 360, 388, 236, 140, 236 }, 4, 0xC8DCE8, 0.96f);
    poly(cr, (const float[]){ 0, 0, 140, 112, 140, 236, 0, 360 }, 4, 0xA8C0D4, 0.9f);
    poly(cr, (const float[]){ 528, 0, 388, 112, 388, 236, 528, 360 }, 4, 0x8AA8C0, 0.9f);
    // 镜面地砖线
    for (int i = 0; i < 10; i++) { float t = (float)i / 10.0f; line(cr, 140 - t * 140, 236 - t * 12, 388 + t * 140, 236 - t * 12, 0x8AA8C0, 1.0f, 0.28f); }
    line(cr, 264, 112, 264, 238, 0x8AA8C0, 1.2f, 0.30f);
    // 两侧多棱水晶柱
    for (int i = 0; i < 4; i++) {
        float t = i / 3.0f; float xl = 40 + t * 126, xr = 488 - t * 126; float h = 168 - t * 54;
        for (int s = 0; s < 2; s++) { float x = s == 0 ? xl : xr; rect(cr, x - 6, 120, 12, h, 0xD8EEFF, 0.92f); rect(cr, x - 2, 120, 4, h, 0xFFFFFF, 0.86f); glow_radial(cr, x, 120 + h * 0.45f, 28, 0x8AD8FF, 0.22f); }
    }
    // 猩红/幽紫激光网
    for (int i = 0; i < 16; i++) {
        uint32_t lc = i % 2 ? 0xFF3A5A : 0xA85AFF;
        float y1 = 122 + (i * 23) % 106, y2 = 122 + ((i * 41) + 66) % 106;
        line(cr, 140 + (i * 19) % 140, y1, 388 - (i * 23) % 140, y2, lc, 1.4f, 0.62f);
    }
    for (int i = 0; i < 8; i++) line(cr, 148, 120 + i * 14, 380, 236 - i * 12, i % 2 ? 0xFF3A5A : 0xA85AFF, 1.2f, 0.48f);
    // 尽头银色电梯门与红巾四人剪影
    rect(cr, 246, 144, 36, 80, 0xB8CCDC, 1.0f); rect(cr, 262, 144, 4, 80, 0x506878, 0.85f); rect(cr, 250, 150, 28, 6, 0xFFFFFF, 0.55f);
    for (int i = 0; i < 4; i++) { float x = 228 + i * 23; rect(cr, x, 190, 11, 40, 0x0B1018, 0.94f); rect(cr, x, 186, 11, 8, 0x0B1018, 0.94f); rect(cr, x + 1, 192, 9, 4, 0xD82A3A, 0.92f); line(cr, x + (i % 2 ? 2 : 9), 210, x + (i % 2 ? 1 : 14), 228, 0x1C222A, 2.0f); }
    // 前景白色大柱
    rect(cr, 0, 0, 44, 360, 0xE8F2FA, 0.95f); rect(cr, 484, 0, 44, 360, 0xD8E8F4, 0.95f);
    glow_radial(cr, 264, 60, 150, 0xFFFFFF, 0.32f);
}
static void bg_tower_light_28(cairo_t* cr) {
    Rng r(1206);
    vbands(cr, 0, 0, 528, 360, 0xE8F2FC, 0xB8D0E0, 16);
    // 玻璃穹顶外的夜空与冷雾
    cairo_save(cr); cairo_rectangle(cr, 40, 0, 448, 118); cairo_clip(cr);
    vbands(cr, 40, 0, 448, 118, 0x1A324C, 0x4A6A8A, 12); stars(cr, r, 24, 90, 0xD8E8FF);
    for (int i = 0; i < 6; i++) ell(cr, 60 + i * 86 + sinf(i * 2.1f) * 14, 42 + (i % 3) * 22, 64, 12, 0xC8DCE8, 0.22f);
    cairo_restore(cr);
    // 穹顶玻璃骨架
    for (int i = 0; i <= 8; i++) { line(cr, 40 + i * 56, 0, 264 + (i - 4) * 28, 118, 0x8A9AA8, 2.0f, 0.7f); }
    for (int i = 0; i < 3; i++) ell_o(cr, 264, 112, 210 - i * 10, 54 - i * 10, 0x8A9AA8, 1.4f, 0.5f);
    // 纯白八角中庭墙与环形回廊
    rect(cr, 0, 116, 528, 244, 0xDCE8F2, 1.0f);
    for (int t = 0; t < 2; t++) { float y = 144 + t * 54; rect(cr, 10 + t * 24, y, 508 - t * 48, 9, 0xC4D8E8, 0.96f); rect(cr, 10 + t * 24, y + 9, 508 - t * 48, 24, 0xA8C0D6, 0.55f); for (int i = 0; i < 8; i++) rect(cr, 34 + t * 24 + i * 56, y - 28, 8, 28, 0xEEF6FC, 0.95f); for (int i = 0; i < 8; i++) line(cr, 34 + t * 24 + i * 56, y + 12, 34 + t * 24 + i * 56 + 42, y + 12, 0x7088A0, 1.2f, 0.45f); }
    // 汉白玉广场透视线
    for (int i = 0; i < 12; i++) { float x1 = 20 + i * 48; line(cr, x1, 268, 264 + (x1 - 264) * 0.42f, 225, 0x8AA4BA, 1.0f, 0.28f); }
    for (int i = 0; i < 5; i++) line(cr, 0, 268 + i * 18, 528, 268 + i * 18, 0x8AA4BA, 1.0f, 0.24f);
    // 二层回廊上的红巾人影
    for (int i = 0; i < 6; i++) { float x = 58 + i * 82, y = 154 + (i % 2) * 54; rect(cr, x, y - 34, 12, 36, 0x0A1018, 0.92f); rect(cr, x + 1, y - 28, 10, 5, 0xD82A3A, 0.9f); }
    // 中央无影灯与白色光柱
    glow_radial(cr, 264, 112, 120, 0xFFFFFF, 0.48f);
    poly(cr, (const float[]){ 244, 116, 284, 116, 340, 286, 188, 286 }, 4, 0xFFFFFF, 0.14f);
    for (int i = 0; i < 5; i++) rect(cr, 110 + i * 76, 312, 34, 26, 0xC8DCE8, 0.55f);
}
static void bg_tower_light_32(cairo_t* cr) {
    Rng r(1207);
    vbands(cr, 0, 0, 528, 360, 0xC8DCE8, 0x587086, 16);
    // 圆形大厅透视
    ell(cr, 264, 206, 248, 168, 0xCFE0EC, 0.95f); ell_o(cr, 264, 206, 248, 168, 0xFFFFFF, 4.0f, 0.75f);
    ell(cr, 264, 206, 170, 112, 0xE8F4FC, 0.55f); ell_o(cr, 264, 206, 170, 112, 0x9AB4C8, 2.0f, 0.55f);
    // 24面旋转镜墙
    for (int i = 0; i < 24; i++) {
        float a = (float)i / 24.0f * 6.28318f; float inner = (i % 2 == 0) ? 110.0f : 170.0f; float outer = inner + 26.0f;
        float x1 = 264 + cosf(a) * inner * 1.38f, y1 = 206 + sinf(a) * inner * 0.86f, x2 = 264 + cosf(a + 0.07f) * outer * 1.38f, y2 = 206 + sinf(a + 0.07f) * outer * 0.86f;
        line(cr, x1, y1, x2, y2, 0xFFFFFF, 8.0f, 0.86f); line(cr, x1, y1, x2, y2, 0x7A98B0, 2.0f, 0.55f);
        if (i % 3 == 0) line(cr, 150, 60 + (i * 13) % 80, x1, y1, 0xFFFFFF, 2.2f, 0.38f);
    }
    // 穹顶光束
    for (int i = 0; i < 12; i++) { float x = 60 + i * 38; line(cr, 264, 8, 180 + i * 16, 310, 0xFFFFFF, 1.6f, 0.34f); }
    glow_radial(cr, 264, 160, 150, 0xFFFFFF, 0.34f);
    // 守门队长与碎镜高光
    rect(cr, 252, 186, 18, 64, 0x0A1018, 0.96f); rect(cr, 255, 174, 12, 14, 0x0C121A, 0.96f); rect(cr, 256, 188, 10, 5, 0x6A1A28, 0.95f);
    line(cr, 266, 208, 300, 170, 0x10161C, 3.0f, 0.96f); line(cr, 268, 207, 300, 171, 0xFFFFFF, 1.0f, 0.5f);
    for (int i = 0; i < 16; i++) { float x = r.r(60, 470), y = r.r(230, 330); tri(cr, x, y, x + r.r(4, 10), y + r.r(-4, 4), x + r.r(2, 8), y + r.r(3, 9), i % 3 ? 0xE8F4FC : 0x8AD8FF, 0.55f); }
    for (int i = 0; i < 4; i++) glow_radial(cr, 80 + i * 122, 270 + (i % 2) * 30, 40, 0x9FE8FF, 0.18f);
}
static void bg_tower_dark_11(cairo_t* cr) {
    Rng r(1208);
    vbands(cr, 0, 0, 528, 360, 0x0A0C10, 0x020304, 12);
    // 黑色走廊透视
    poly(cr, (const float[]){ 0, 0, 528, 0, 390, 118, 138, 118 }, 4, 0x14181E, 1.0f);
    poly(cr, (const float[]){ 0, 360, 528, 360, 390, 234, 138, 234 }, 4, 0x0C1015, 1.0f);
    poly(cr, (const float[]){ 0, 0, 138, 118, 138, 234, 0, 360 }, 4, 0x1A2028, 0.96f);
    poly(cr, (const float[]){ 528, 0, 390, 118, 390, 234, 528, 360 }, 4, 0x141A22, 0.96f);
    // 吸光黑钢墙板与低矮管道
    for (int i = 0; i < 7; i++) { float x = 18 + i * 76; rect(cr, x, 0, 5, 360, 0x06080C, 0.9f); rect(cr, x + 5, 0, 1.4f, 360, 0x4A525E, 0.25f); }
    for (int i = 0; i < 3; i++) { float y = 34 + i * 26; line(cr, 0, y, 528, y + 18, 0x2A3038, 6.0f, 0.72f); line(cr, 0, y - 2, 528, y + 16, 0x5A6470, 1.2f, 0.35f); }
    for (int i = 0; i < 8; i++) { float x = 30 + i * 62, y = 90 + (i % 3) * 72; rect(cr, x, y, 26, 38, 0x10141A, 0.92f); line(cr, x + 4, y + 18, x + 22, y + 12, 0x080A0E, 2.0f, 0.9f); }
    // 应急红灯
    for (int i = 0; i < 4; i++) { float x = 70 + i * 126, y = 58 + (i % 2) * 14; glow_radial(cr, x, y, 36, 0xFF2A2A, 0.38f); rect(cr, x - 5, y - 4, 10, 8, 0xFF5A5A, 0.92f); tri(cr, x, y, x + 96, y - 22, x + 96, y + 66, 0xFF2A2A, 0.06f); }
    // 尽头破损防火门
    rect(cr, 236, 140, 56, 94, 0x20262E, 0.9f); rect(cr, 240, 146, 22, 88, 0x080A0E, 0.95f); poly(cr, (const float[]){ 244, 150, 260, 166, 248, 188, 262, 214, 246, 232, 242, 190 }, 6, 0x0A0C10, 0.9f);
    // 地面污迹与荧光棒
    for (int i = 0; i < 9; i++) ell(cr, r.r(100, 430), 256 + (i % 3) * 24, r.r(18, 46), 4, 0x1A1E24, 0.65f);
    glow_radial(cr, 150, 292, 30, 0x6AFFB0, 0.26f); rect(cr, 146, 289, 12, 4, 0x8AFFC0, 0.85f); rect(cr, 360, 268, 10, 4, 0x8AFFC0, 0.7f);
    for (int i = 0; i < 26; i++) rect(cr, r.r(60, 470), r.r(60, 330), 1.4f, 1.4f, 0xFF9A8A, 0.15f + (i % 3) * 0.07f);
}
static void bg_tower_dark_22(cairo_t* cr) {
    Rng r(1209);
    vbands(cr, 0, 0, 528, 360, 0x0A0E12, 0x030506, 12);
    // 铁棺长廊：前后封门
    rect(cr, 0, 0, 528, 360, 0x080B0F, 1.0f);
    poly(cr, (const float[]){ 0, 0, 528, 0, 410, 112, 118, 112 }, 4, 0x11161C, 1.0f);
    poly(cr, (const float[]){ 0, 360, 528, 360, 410, 246, 118, 246 }, 4, 0x0B0F14, 1.0f);
    poly(cr, (const float[]){ 0, 0, 118, 112, 118, 246, 0, 360 }, 4, 0x1A2028, 0.95f);
    poly(cr, (const float[]){ 528, 0, 410, 112, 410, 246, 528, 360 }, 4, 0x151B22, 0.95f);
    // 前后重型防火闸
    rect(cr, 0, 0, 52, 360, 0x151A20, 0.98f); rect(cr, 526, 0, 52, 360, 0x151A20, 0.98f); rect(cr, 48, 0, 6, 360, 0x3A424A, 0.55f); rect(cr, 474, 0, 6, 360, 0x3A424A, 0.55f);
    for (int i = 0; i < 7; i++) { line(cr, 12, 24 + i * 48, 46, 24 + i * 48, 0x090C10, 2.0f, 0.85f); line(cr, 482, 24 + i * 48, 516, 24 + i * 48, 0x090C10, 2.0f, 0.85f); }
    // 低矮管道
    for (int i = 0; i < 4; i++) { float y = 22 + i * 15; line(cr, 52, y, 476, y + 8, 0x2A323A, 5.0f, 0.82f); line(cr, 52, y - 1.5f, 476, y + 6.5f, 0x5A6672, 1.0f, 0.32f); }
    // 通风百叶与毒雾
    for (int i = 0; i < 6; i++) { float x = 92 + i * 68; rect(cr, x, 62 + (i % 2) * 8, 30, 14, 0x0A0D11, 0.95f); for (int k = 0; k < 3; k++) rect(cr, x + 3, 64 + k * 4 + (i % 2) * 8, 24, 1.6f, 0x4A545E, 0.55f); poly(cr, (const float[]){ x + 4, 78, x + 26, 78, x + 52 + i * 5, 322, x - 26 + i * 3, 322 }, 4, 0xB8D8C8, 0.08f); }
    for (int i = 0; i < 7; i++) ell(cr, 120 + i * 50 + sinf(i * 2.4f) * 18, 248 + (i % 3) * 22, 74, 18, 0x9AB8A8, 0.10f);
    // 地面毒液与暗红手电
    for (int i = 0; i < 12; i++) ell(cr, r.r(70, 460), r.r(266, 340), r.r(12, 32), r.r(2, 5), i % 3 ? 0x1A2620 : 0x4A5A3A, 0.38f);
    glow_radial(cr, 240, 250, 42, 0xFF3A3A, 0.26f); rect(cr, 236, 248, 8, 4, 0xFF6A5A, 0.85f);
    for (int i = 0; i < 22; i++) ell(cr, r.r(80, 450), r.r(80, 320), 4, 4, 0x8AFFC0, 0.14f + (i % 3) * 0.06f);
}
static void bg_tower_dark_34(cairo_t* cr) {
    Rng r(1210);
    vbands(cr, 0, 0, 528, 360, 0x14171A, 0x040607, 14);
    // 高棚工业缓冲室
    rect(cr, 0, 0, 528, 62, 0x1A1E22, 1.0f); for (int i = 0; i < 8; i++) { line(cr, i * 74, 0, i * 74, 62, 0x0A0C0E, 2.0f, 0.8f); rect(cr, 16 + i * 66, 14, 36, 16, 0x3A4046, 0.55f); }
    for (int i = 0; i < 4; i++) { float x = 70 + i * 128; line(cr, x, 0, x, 58, 0x101418, 2.0f); glow_radial(cr, x, 58, 30, i == 2 ? 0xFFC878 : 0x6A7888, i == 2 ? 0.28f : 0.10f); }
    // 远处墙与排风井
    rect(cr, 0, 60, 528, 176, 0x0E1216, 1.0f);
    for (int i = 0; i < 7; i++) rect(cr, 24 + i * 72, 78, 44, 120, 0x161C22, 0.9f);
    for (int i = 0; i < 6; i++) line(cr, 0, 90 + i * 22, 528, 90 + i * 22, 0x282E36, 2.0f, 0.55f);
    // 铁链与吊钩
    for (int i = 0; i < 5; i++) { float x = 54 + i * 106, len = 70 + (i % 3) * 34; line(cr, x, 60, x, 60 + len, 0x5A6068, 2.0f, 0.72f); for (int k = 0; k < 6; k++) ell(cr, x, 68 + k * len / 6.0f, 3.4f, 4.4f, 0x3A4048, 0.85f); circ_o(cr, x, 62 + len, 5, 0x6A7078, 2.0f, 0.8f); }
    // 地面厚重黑灰堆
    vbands(cr, 0, 232, 528, 128, 0x1C1E20, 0x08090A, 12);
    for (int i = 0; i < 8; i++) ell(cr, 30 + i * 68, 270 + (i % 3) * 22, 68, 22, i % 2 ? 0x202224 : 0x151718, 0.8f);
    for (int i = 0; i < 70; i++) rect(cr, r.r(0, 528), r.r(230, 358), r.r(1, 3), 1.2f, i % 4 ? 0x0A0B0C : 0x4A4C50, 0.42f);
    // 黑灰中的巨兽轮廓
    ell(cr, 378, 212, 88, 70, 0x090B0C, 0.74f); ell(cr, 390, 160, 44, 36, 0x0A0C0D, 0.78f); tri(cr, 352, 138, 384, 92, 386, 148, 0x111416, 0.78f); tri(cr, 420, 140, 452, 98, 442, 152, 0x111416, 0.78f);
    // 散落铁桶与吊链
    for (int i = 0; i < 3; i++) { float x = 60 + i * 58, y = 296 - (i % 2) * 14; rect(cr, x, y, 28, 36, 0x1C2224, 0.95f); rect_o(cr, x, y, 28, 36, 0x080A0C, 2.0f, 0.9f); line(cr, x + 4, y + 8, x + 24, y + 8, 0x3A4448, 2.0f, 0.7f); }
    for (int i = 0; i < 18; i++) rect(cr, r.r(40, 500), r.r(240, 340), 1.6f, 1.6f, 0xC8B090, 0.12f + (i % 3) * 0.05f);
}
static void bg_skybridge(cairo_t* cr) {
    Rng r(1211);
    vbands(cr, 0, 0, 528, 360, 0x111C2C, 0x060B12, 14);
    // 窗外夜景
    cairo_save(cr); cairo_rectangle(cr, 0, 0, 528, 360); cairo_clip(cr);
    stars(cr, r, 28, 130, 0xC8D8F0);
    for (int i = 0; i < 5; i++) tri(cr, 10 + i * 112, 210, 90 + i * 100, 96 + (i % 2) * 26, 190 + i * 92, 210, 0x1A2638, 0.7f);
    for (int i = 0; i < 20; i++) rect(cr, r.r(0, 528), r.r(160, 200), r.r(2, 4), r.r(1, 3), i % 4 ? 0xFFD890 : 0xFF8A6A, 0.55f);
    cairo_restore(cr);
    // 走廊：左白右黑
    poly(cr, (const float[]){ 16, 24, 256, 84, 256, 276, 16, 336 }, 4, 0xE8F2FA, 0.96f);
    poly(cr, (const float[]){ 512, 24, 272, 84, 272, 276, 512, 336 }, 4, 0x111418, 0.98f);
    rect(cr, 256, 84, 16, 192, 0x1A2028, 0.95f);
    // 左侧冷白灯带与右侧昏黄灯
    for (int i = 0; i < 5; i++) { float y = 60 + i * 52; rect(cr, 26, y, 6, 34, 0xFFFFFF, 0.85f); glow_radial(cr, 60, y + 16, 42, 0x9FD8FF, 0.16f); }
    for (int i = 0; i < 2; i++) { float x = 340 + i * 130; glow_radial(cr, x, 54, 34, 0xFFC878, 0.28f); rect(cr, x - 4, 50, 8, 14, 0xFFE0A8, 0.85f); }
    // 地面与光影
    vbands(cr, 16, 276, 496, 60, 0xB8CCD8, 0x1A2228, 12);
    for (int i = 0; i < 8; i++) line(cr, 30 + i * 62, 276, 16 + i * 70, 336, 0x4A5A68, 1.0f, 0.35f);
    // 正中圆形保险门（齿轮与锁盘）
    glow_radial(cr, 264, 188, 96, 0x9FE8FF, 0.18f);
    ell(cr, 264, 188, 70, 88, 0x2A3038, 1.0f); ell_o(cr, 264, 188, 70, 88, 0x7A8898, 4.0f, 0.9f); ell(cr, 264, 188, 52, 66, 0x1A2028, 1.0f);
    for (int i = 0; i < 12; i++) { float a = i * 0.5236f; float x = 264 + cosf(a) * 76, y = 188 + sinf(a) * 94; rect(cr, x - 5, y - 5, 10, 10, 0x3A424C, 0.95f); }
    ell(cr, 264, 188, 20, 26, 0x4A5664, 1.0f); ell_o(cr, 264, 188, 20, 26, 0xD8E8F4, 2.0f, 0.55f); line(cr, 264, 188, 284, 188, 0x101418, 3.0f, 0.9f);
    // 两侧廊道的人影
    for (int i = 0; i < 4; i++) { rect(cr, 92 + i * 24, 210, 14, 44, 0x0C121A, 0.9f); rect(cr, 96 + i * 22, 200, 8, 12, 0x0E141C, 0.9f); }
    for (int i = 0; i < 4; i++) { rect(cr, 388 + i * 22, 210, 14, 44, 0x080C12, 0.95f); rect(cr, 392 + i * 21, 200, 8, 12, 0x080C12, 0.95f); }
}
static void bg_manor_cellar(cairo_t* cr) {
    Rng r(1212);
    vbands(cr, 0, 0, 528, 360, 0x1A1814, 0x080706, 14);
    // 水磨石长廊透视
    poly(cr, (const float[]){ 0, 0, 528, 0, 404, 108, 124, 108 }, 4, 0x24201A, 1.0f);
    poly(cr, (const float[]){ 0, 360, 528, 360, 404, 244, 124, 244 }, 4, 0x171410, 1.0f);
    poly(cr, (const float[]){ 0, 0, 124, 108, 124, 244, 0, 360 }, 4, 0x3A342A, 0.96f);
    poly(cr, (const float[]){ 528, 0, 404, 108, 404, 244, 528, 360 }, 4, 0x302A22, 0.96f);
    // 墙砖缝与潮渍
    for (int i = 0; i < 6; i++) { line(cr, 0, 64 + i * 46, 124, 112 + i * 20, 0x1A1612, 1.4f, 0.6f); line(cr, 528, 64 + i * 46, 404, 112 + i * 20, 0x14110E, 1.4f, 0.6f); }
    for (int i = 0; i < 7; i++) ell(cr, 70 + i * 62, 96 + (i % 3) * 18, 20, 52, 0x14201A, 0.22f);
    // 铁笼壁灯
    for (int i = 0; i < 4; i++) {
        float x = 92 + i * 96, y = 70 + (i % 2) * 16;
        line(cr, x, 0, x, y, 0x1A1410, 2.0f); rect(cr, x - 10, y, 20, 24, 0xFFD078, 0.86f);
        for (int k = 0; k < 3; k++) line(cr, x - 10 + k * 10, y, x - 10 + k * 10, y + 24, 0x1A140E, 2.0f, 0.92f);
        line(cr, x - 12, y + 8, x + 12, y + 8, 0x1A140E, 1.4f, 0.88f); line(cr, x - 12, y + 18, x + 12, y + 18, 0x1A140E, 1.4f, 0.88f);
        glow_radial(cr, x, y + 14, 52, 0xFFC060, 0.26f);
    }
    // 左右铁门/法拉第禁闭室
    rect(cr, 46, 140, 44, 106, 0x241A16, 0.96f); rect_o(cr, 46, 140, 44, 106, 0x0A0806, 2.0f, 0.9f); rect(cr, 52, 150, 32, 22, 0x101418, 0.95f); for (int k = 0; k < 3; k++) rect(cr, 55 + k * 9, 154, 4, 14, 0x8AE0D8, 0.55f);
    rect(cr, 436, 140, 44, 106, 0x1A1814, 0.96f); rect_o(cr, 436, 140, 44, 106, 0x0A0806, 2.0f, 0.9f); rect(cr, 500, 146, 20, 110, 0x4A3628, 0.92f);
    // 金属执勤桌
    rect(cr, 226, 176, 76, 36, 0x1E2428, 0.96f); rect(cr, 226, 176, 76, 4, 0x5A6870, 0.5f);
    for (int k = 0; k < 4; k++) { rect(cr, 232 + k * 17, 184, 13, 20, 0x0A1014, 0.95f); rect(cr, 234 + k * 17, 187, 9, 4, k == 1 ? 0xFF6A5A : 0x6AD8FF, 0.55f + 0.25f * sinf(k * 2.1f)); }
    // 地面反光与血迹
    for (int i = 0; i < 8; i++) rect(cr, 140 + (i * 41) % 250, 260 + (i * 13) % 70, 2, 26, 0xFFD088, 0.10f);
    ell(cr, 196, 306, 46, 9, 0x2A0C0E, 0.50f); ell(cr, 338, 280, 28, 6, 0x2A0C0E, 0.42f);
    // 暗处两具守卫剪影
    rect(cr, 352, 228, 52, 16, 0x0C0E10, 0.9f); ell(cr, 400, 230, 9, 8, 0x0C0E10, 0.9f); rect(cr, 126, 242, 48, 14, 0x0A0C0E, 0.9f); ell(cr, 124, 244, 8, 8, 0x0A0C0E, 0.9f);
}
static void bg_manor_cave(cairo_t* cr) {
    Rng r(1213);
    vbands(cr, 0, 0, 528, 360, 0x0E171C, 0x05090C, 16);
    // 巨大溶洞穹顶与石钟乳
    for (int i = 0; i < 24; i++) { float x = 8 + i * 23 + r.r(-6, 6), h = r.r(30, 110); tri(cr, x - 9, 0, x + 9, 0, x + r.r(-5, 5), h, i % 3 ? 0x182624 : 0x243632, 0.96f); }
    poly(cr, (const float[]){ 0, 0, 528, 0, 528, 44, 430, 68, 330, 40, 214, 72, 90, 38, 0, 64 }, 8, 0x111B1E, 0.95f);
    // 天然石柱
    for (int i = 0; i < 5; i++) { float x = 44 + i * 122; rect(cr, x - 12, 60, 24, 250, 0x1E2C2A, 0.82f); rect(cr, x - 4, 60, 8, 250, 0x344A44, 0.42f); ell(cr, x, 60, 38, 16, 0x243430, 0.82f); }
    // 高棚矿灯
    for (int i = 0; i < 4; i++) { float x = 82 + i * 122, y = 56 + (i % 2) * 12; line(cr, x, 20, x, y, 0x10181A, 2.0f); rect(cr, x - 12, y, 24, 8, 0xE8F0F0, 0.92f); glow_radial(cr, x, y + 4, 64, 0xD8F0F0, 0.28f); poly(cr, (const float[]){ x - 8, y + 8, x + 8, y + 8, x + 74, 252, x - 74, 252 }, 4, 0xD8F0F0, 0.055f); }
    // 硬化水泥地与液氮冷雾
    vbands(cr, 0, 250, 528, 110, 0x2A3032, 0x111416, 12);
    for (int i = 0; i < 6; i++) ell(cr, 46 + i * 92, 300 + (i % 2) * 18, 76, 14, 0xB8D8E0, 0.10f);
    // 三辆重型冷链卡车
    for (int i = 0; i < 3; i++) {
        float x = 36 + i * 166, y = 236;
        rect(cr, x, y - 58, 126, 62, i == 1 ? 0x444C50 : 0x3A4248, 1.0f); rect(cr, x + 4, y - 54, 118, 8, 0x8A969E, 0.35f);
        rect(cr, x + 8, y - 44, 110, 36, 0x2A3238, 0.95f); rect(cr, x + 14, y - 38, 98, 4, 0x5A6A72, 0.5f);
        rect(cr, x + 128, y - 42, 42, 46, 0x22282C, 1.0f); rect(cr, x + 134, y - 36, 26, 16, 0x10161C, 0.95f); rect(cr, x + 136, y - 34, 22, 12, i == 1 ? 0x8AD8FF : 0x4A6478, 0.55f);
        for (int w = 0; w < 3; w++) { circ(cr, x + 28 + w * 46, y + 8, 11, 0x0A0C0E, 1.0f); circ_o(cr, x + 28 + w * 46, y + 8, 11, 0x586268, 2.0f, 0.8f); circ(cr, x + 148, y + 8, 10, 0x0A0C0E, 1.0f); }
        rect(cr, x + 8, y + 8, 126, 3, 0x0A0E10, 0.8f); glow_radial(cr, x + 6, y + 2, 18, 0xFFE0A0, 0.35f);
    }
    // 液氮储罐与霜雾
    for (int i = 0; i < 7; i++) { float x = 346 + (i % 3) * 34, y = 226 + (i / 3) * 36; rect(cr, x, y, 24, 34, 0xD8E8F0, 0.9f); rect_o(cr, x, y, 24, 34, 0x8AA4B0, 2.0f, 0.5f); rect(cr, x + 4, y + 4, 5, 24, 0xFFFFFF, 0.55f); glow_radial(cr, x + 12, y + 20, 20, 0x9FE8FF, 0.20f); }
    // 高压电缆盘
    for (int i = 0; i < 3; i++) { float x = 380 + i * 42, y = 320; ell_o(cr, x, y, 18, 10, 0x101418, 4.0f, 0.9f); ell_o(cr, x, y, 11, 6, 0x2A3238, 2.0f, 0.8f); }
    // 东侧装货斜坡
    poly(cr, (const float[]){ 450, 120, 528, 148, 528, 280, 430, 262 }, 4, 0x1E2A2E, 0.92f); for (int i = 0; i < 4; i++) line(cr, 456, 140 + i * 30, 528, 166 + i * 30, 0x5A6A6C, 1.2f, 0.4f);
    for (int i = 0; i < 40; i++) rect(cr, r.r(0, 528), r.r(60, 340), 1.4f, 1.4f, 0xD8F0F0, 0.10f + (i % 3) * 0.05f);
}
static void bg_pine_helipad(cairo_t* cr) {
    Rng r(1214);
    vbands(cr, 0, 0, 528, 360, 0x0C1424, 0x05080F, 16);
    stars(cr, r, 30, 130, 0xC8D8F0);
    // 远山
    for (int i = 0; i < 5; i++) tri(cr, 0 + i * 112, 224, 90 + i * 106, 94 + (i % 2) * 28, 208 + i * 94, 224, 0x141E2C, 0.84f);
    // 黑松林轮廓
    for (int i = 0; i < 26; i++) { float x = 6 + i * 21 + r.r(-4, 4), h = r.r(52, 126); draw_pine(cr, r, x, 254 + (i % 3) * 8, h, h * 0.42f, 0x0C0E12, 0x0E1A16, 0x1A2A22, 0x070C0A); }
    // 山坡火光
    for (int i = 0; i < 5; i++) { float x = 36 + i * 26, y = 214 + (i % 2) * 12; glow_radial(cr, x, y, 42, 0xFF5A1A, 0.50f); tri(cr, x - 8, y + 10, x + 8, y + 10, x + sinf(i * 2.2f) * 5, y - 22 - (i % 3) * 8, i % 2 ? 0xFF8A2A : 0xFFB04A, 0.72f); }
    for (int i = 0; i < 40; i++) rect(cr, r.r(0, 200), 250 - r.r(0, 150), 1.8f, 1.8f, i % 2 ? 0xFF8A3A : 0xFFD070, 0.35f + (i % 3) * 0.12f);
    // 停机坪地面与标志
    vbands(cr, 0, 252, 528, 108, 0x2A3036, 0x14181C, 12);
    ell(cr, 264, 286, 150, 40, 0x1A2228, 0.9f); ell_o(cr, 264, 286, 150, 40, 0xD8C050, 2.4f, 0.55f);
    line(cr, 210, 270, 210, 302, 0xD8C050, 5.0f, 0.72f); line(cr, 318, 270, 318, 302, 0xD8C050, 5.0f, 0.72f); line(cr, 210, 286, 318, 286, 0xD8C050, 5.0f, 0.72f);
    // H145 直升机
    float hx = 250, hy = 228;
    ell(cr, hx + 54, hy, 68, 26, 0x101418, 1.0f); ell(cr, hx + 98, hy - 4, 36, 13, 0x151A20, 0.98f); tri(cr, hx + 124, hy - 8, hx + 188, hy - 22, hx + 124, hy + 6, 0x141A20, 0.96f);
    rect(cr, hx + 168, hy - 26, 24, 6, 0x1A2026, 0.95f); line(cr, hx + 178, hy - 28, hx + 200, hy - 48, 0x1A2026, 3.0f, 0.8f);
    for (int i = 0; i < 6; i++) { float a = i * 1.047f; line(cr, hx + 58, hy - 28, hx + 58 + cosf(a) * 78, hy - 28 + sinf(a) * 9, i % 2 ? 0x9AA8B8 : 0x3A4450, 3.2f, 0.55f); }
    line(cr, hx + 58, hy - 28, hx + 58, hy - 22, 0x1A2026, 5.0f);
    rect(cr, hx + 16, hy - 8, 28, 12, 0x1A2630, 0.96f); rect(cr, hx + 20, hy - 6, 20, 7, 0xFFD890, 0.55f + 0.25f * sinf(0.0f));
    line(cr, hx, hy + 22, hx + 160, hy + 22, 0x1C2228, 4.0f, 0.95f); line(cr, hx + 30, hy + 22, hx + 28, hy + 38, 0x1C2228, 3.0f, 0.9f); line(cr, hx + 130, hy + 22, hx + 132, hy + 38, 0x1C2228, 3.0f, 0.9f);
    glow_radial(cr, hx + 6, hy + 4, 34, 0xFFF0C0, 0.28f);
    // 雪粒
    for (int i = 0; i < 55; i++) rect(cr, r.r(0, 528), r.r(0, 360), r.r(1, 2.6f), r.r(1, 2.2f), 0xE8F2FF, 0.24f + (i % 4) * 0.10f);
}
static void bg_h145_cabin(cairo_t* cr) {
    Rng r(1215);
    vbands(cr, 0, 0, 528, 360, 0x0A0E14, 0x04060A, 14);
    // 机舱内饰框架
    rect(cr, 0, 0, 528, 44, 0x1E242C, 1.0f); rect(cr, 0, 316, 528, 44, 0x181E26, 1.0f);
    for (int i = 0; i < 7; i++) { rect(cr, i * 76, 0, 8, 360, 0x262C34, 0.55f); rect(cr, i * 76 + 8, 0, 1.4f, 360, 0x5A6672, 0.22f); }
    // 舷窗与窗外暴雪群山
    for (int i = 0; i < 3; i++) {
        float x = 42 + i * 164, y = 78, w = 118, h = 82;
        rect(cr, x - 4, y - 4, w + 8, h + 8, 0x06080C, 1.0f); rect(cr, x, y, w, h, 0x162A42, 1.0f);
        cairo_save(cr); cairo_rectangle(cr, x, y, w, h); cairo_clip(cr);
        for (int k = 0; k < 4; k++) tri(cr, x - 20 + k * 46, y + h, x + 12 + k * 34, y + 34 + (k % 2) * 16, x + 50 + k * 40, y + h, 0x263E5A, 0.86f);
        for (int k = 0; k < 26; k++) { float sx = x + fmodf(k * 37.0f + i * 13.0f, w), sy = y + fmodf(k * 23.0f + i * 17.0f, h); rect(cr, sx, sy, 1.5f, 1.5f, 0xE8F4FF, 0.35f + (k % 3) * 0.15f); }
        cairo_restore(cr);
        rect_o(cr, x, y, w, h, 0x3A4654, 2.2f, 0.85f); line(cr, x + w * 0.5f, y, x + w * 0.5f, y + h, 0x0C1218, 2.0f, 0.8f);
    }
    // 客舱座椅
    for (int i = 0; i < 4; i++) { float x = 26 + i * 128; rect(cr, x, 250, 92, 58, 0x1C222A, 1.0f); rect(cr, x + 8, 232, 76, 40, 0x262E38, 0.96f); rect(cr, x + 12, 238, 68, 8, 0x3A4450, 0.55f); }
    for (int i = 0; i < 4; i++) { float x = 34 + i * 128; rect(cr, x + 12, 218, 58, 22, 0x0A0E14, 0.86f); rect(cr, x + 22, 202, 18, 16, 0x0C1018, 0.9f); rect(cr, x + 20, 232, 22, 28, 0x121820, 0.92f); }
    // 驾驶舱隔板与仪表盘
    rect(cr, 432, 44, 96, 272, 0x121820, 0.96f); rect(cr, 446, 86, 72, 68, 0x081018, 0.98f);
    for (int i = 0; i < 5; i++) rect(cr, 450 + (i % 2) * 28, 94 + (i / 2) * 16, 22, 10, i == 2 ? 0xFF6A5A : 0x5AD8A8, 0.5f + 0.2f * sinf(i * 2.0f));
    line(cr, 456, 164, 486, 204, 0x3A4450, 5.0f, 0.85f); line(cr, 494, 164, 486, 204, 0x3A4450, 5.0f, 0.85f);
    // 暗红顶灯
    glow_radial(cr, 264, 24, 100, 0xFF4A4A, 0.24f); rect(cr, 224, 16, 80, 7, 0xFF6A5A, 0.86f);
    for (int i = 0; i < 35; i++) rect(cr, r.r(40, 430), r.r(56, 250), 1.2f, 1.2f, 0xFFB0B0, 0.14f + (i % 3) * 0.05f);
}
static void bg_glacier_gate(cairo_t* cr) {
    Rng r(1216);
    vbands(cr, 0, 0, 528, 230, 0x0C1628, 0x101E36, 16);
    stars(cr, r, 18, 90, 0xC8D8F0);
    // 勃朗峰雪峰与夜色
    for (int i = 0; i < 4; i++) tri(cr, -30 + i * 142, 224, 70 + i * 132, 92 + (i % 2) * 30, 196 + i * 114, 224, 0x162A42, 0.95f);
    for (int i = 0; i < 4; i++) tri(cr, 12 + i * 146, 224, 78 + i * 132, 116 + (i % 2) * 22, 162 + i * 114, 224, 0x244864, 0.45f);
    // 幽蓝冰壁与钛合金巨门
    poly(cr, (const float[]){ 0, 120, 176, 160, 352, 160, 528, 104, 528, 360, 0, 360 }, 6, 0x2C5A7E, 0.98f);
    for (int i = 0; i < 7; i++) { float y = 150 + i * 28; poly(cr, (const float[]){ 0.0f + i * 10.0f, y, 176.0f, y + 22.0f, 352.0f, y + 22.0f, 528.0f - i * 10.0f, y - 8.0f }, 4, i % 2 ? 0x3A7094 : 0x244E70, 0.30f); }
    // 钛合金巨门裂口与蓝光
    rect(cr, 196, 120, 136, 210, 0x1A2028, 1.0f); rect(cr, 210, 132, 108, 198, 0x0A121C, 1.0f);
    rect(cr, 244, 144, 40, 186, 0x081624, 0.98f); rect(cr, 254, 152, 20, 178, 0x2A6A9A, 0.55f);
    glow_radial(cr, 264, 190, 112, 0x4A9AE0, 0.36f); poly(cr, (const float[]){ 244, 144, 284, 144, 360, 360, 168, 360 }, 4, 0x6AC8FF, 0.11f);
    rect(cr, 196, 120, 136, 5, 0x8AA4B8, 0.5f); rect(cr, 196, 120, 5, 210, 0x6A8498, 0.5f); rect(cr, 327, 120, 5, 210, 0x6A8498, 0.45f);
    // 雪坪与蓝冰脊
    vbands(cr, 0, 286, 528, 74, 0x9AB8CC, 0x3A566A, 12);
    for (int i = 0; i < 6; i++) { float x = 10 + i * 96; poly(cr, (const float[]){ x, 320.0f, x + 22.0f, 276.0f - (i % 2) * 10.0f, x + 52.0f, 320.0f, x + 34.0f, 334.0f }, 4, 0x6A9AB8, 0.62f); poly(cr, (const float[]){ x + 10, 300, x + 22, 280, x + 36, 300 }, 3, 0xB8D8EC, 0.38f); }
    // 冰门前十二名死忠与张子牧剪影
    for (int i = 0; i < 12; i++) { float x = 86 + i * 31; rect(cr, x, 262, 12, 34, 0x0A1018, 0.92f); rect(cr, x + 1, 254, 10, 9, 0x0C1218, 0.94f); line(cr, x + 2, 274, x + (i % 2 ? -8 : 22), 282, 0x1A222A, 2.4f, 0.8f); }
    rect(cr, 258, 266, 15, 38, 0x6A6E74, 0.95f); rect(cr, 261, 256, 10, 11, 0xD8B494, 0.9f); rect(cr, 261, 252, 10, 5, 0x1A1A1A, 0.9f);
    // 暴雪
    for (int i = 0; i < 90; i++) { float x = r.r(0, 528), y = r.r(0, 360); line(cr, x, y, x - 7, y + 4, 0xE8F4FF, 0.24f + (i % 4) * 0.10f); }
}
// 倒流的雨、倒挂的厂房与反走的钟，共用同一片北环天际线。
static void abyssClock(cairo_t* cr, float x, float y, float r, float t, float alpha) {
    circ_o(cr,x,y,r,0xEAAB70,2,alpha);
    circ_o(cr,x,y,r*0.89f,0xE06C5F,1,alpha);
    for (int i=0; i<24; ++i) {
        float a=i*0.2618f, h=r*(i%2 ? 0.84f : 0.75f);
        line(cr,x+cosf(a)*h,y+sinf(a)*h,x+cosf(a)*r*0.88f,y+sinf(a)*r*0.88f,0xFFDDA3,i%2 ? 1 : 2,alpha);
    }
    for (int i=0; i<2; ++i) {
        float a=i ? -1.9f-t*0.15f : 0.5f-t*1.8f, len=r*(i ? 0.48f : 0.74f);
        line(cr,x,y,x+cosf(a)*len,y+sinf(a)*len,0xFFD588,i ? 3 : 1.5f,alpha);
    }
    circ(cr,x,y,3,0xFFE9AD,alpha);
}
static void ringRoad(cairo_t* cr, bool dawn) {
    Rng rng(465);
    uint32_t sky = dawn ? 0x507C9E : 0x0E152B, haze = dawn ? 0xFFCE93 : 0x526580;
    for(int y=0;y<360;y+=3) rect(cr,0,y,528,3,mixColor(sky,haze,std::min(y/182.f,1.f)));
    if (dawn) { glow_radial(cr,330,145,124,0xFFF1BE,0.72f); circ(cr,330,145,26,0xFFF5D7); }
    distant_skyline(cr,rng,202,35,89,0x24324B,0.4f);
    distant_skyline(cr,rng,206,10,52,0x10172C,0.8f,true);
    rect(cr,0,199,528,161,dawn ? 0x524554 : 0x131B2C);
    for (int side : {-1,1}) {
        line(cr,264+side*4,199,264+side*12,360,0xF4B165,3,0.74f);
        for(int k=0;k<4;k++) {
            float q=1<<k, x=264+side*(28+q*27), y=195+q*7, h=22+q*17;
            line(cr,x,y,x,y-h,0x182032,1+q*0.5f);
            line(cr,x,y-h,x-side*q*4,y-h,0x223344,2);
            rect(cr,x-side*q*4-3,y-h,6,3,0xFFF0BC);
            glow_radial(cr,x-side*q*4,y-h,10+q*4,0xFFBD66,0.65f);
            for(int j=0;j<13;j++) rect(cr,x-side*q*4+rng.r(-5,5),y+rng.r(0,10*q),rng.r(2,11),1,0xFFCA7A,0.43f);
        }
        line(cr,264+side*35,196,264+side*296,252,0x7B878E,5);
    }
    for(int i=0;i<230;i++) rect(cr,rng.r(0,528),rng.r(200,357),rng.r(4,33),1,haze,0.19f);
    if (!dawn) {
        rect(cr,116,100,4,120,0x182638); rect(cr,84,92,99,32,0x93CADF); rect(cr,86,94,95,28,0x15446B);
        draw_text(cr,u8"红星路  3 km",133,98,13,0xDEF2FF,1,700,1);
    }
}
static void drownedCity(cairo_t* cr, int scene) {
    Rng rng(771);
    bool bridge = scene == SC_RESONANCE;
    rect(cr,0,0,528,360,0x0E1021);
    glow_radial(cr,264,140,255,scene == SC_INVERTED ? 0x6989BA : 0x9B304D,0.88f);
    cairo_save(cr); cairo_translate(cr,0,188); cairo_scale(cr,1,-1);
    distant_skyline(cr,rng,190,28,126,0x080F20,0.94f,true);
    cairo_restore(cr);
    for (int side : {-1,1}) {
        for(int k=0;k<4;++k) {
            float x=264+side*(100+39*k), y=78+rng.i(0,86);
            rect(cr,x,y,21,195,0x14172B); rect(cr,x+4,y,3,182,0x33405A);
            rect(cr,x-6,y-10,33,13,0x232C43); rect(cr,x-9,y-12,39,3,0x58668C);
        }
        for(int i=0;i<9;i++) {
            float x=264+side*(24+i*32);
            line(cr,264,187,x,0,0x111425,2,0.58f);
            if (bridge) line(cr,x,235,x+side*80,0,0x060A13,3);
        }
    }
    rect(cr,0,226,528,134,0x141727);
    for(int i=0;i<14;i++){
        float x=264+(i-7)*19;
        line(cr,x,226,264+(i-7)*65,360,0x604250,2);
        rect(cr,i*40,223,37,5,0xAA6850);
    }
    for(int i=0;i<110;i++) rect(cr,rng.i(0,526),rng.i(52,288),2,2,0xFFBE85,0.5f);
}
static void upwardRain(cairo_t* cr,float t) {
    for (int i=0;i<68;++i) {
        float x=(i*173)%480, y=360-fmodf(i*83+t*(44+i%5*19),370);
        line(cr,x,y,x+1,y-5-i%7,0xBBDDFB,1,0.28f);
    }
}

static void bg_glacier_ice(cairo_t* cr) {
    Rng r(1217);
    vbands(cr, 0, 0, 528, 360, 0x0C2238, 0x050E18, 16);
    // 冰壁拱顶与钢结构
    for (int i = 0; i < 7; i++) { float x = 16 + i * 82; tri(cr, x - 14, 0, x + 14, 0, x + (i % 2 ? 8 : -8), 84, i % 2 ? 0x2A5A7E : 0x1C4868, 0.92f); }
    rect(cr, 0, 84, 528, 8, 0x0A121A, 0.95f); for (int i = 0; i < 9; i++) rect(cr, i * 62, 58, 4, 28, 0x3A4A56, 0.55f);
    // 冰井与蓝冰柱
    ell(cr, 264, 324, 164, 48, 0x04101C, 1.0f); ell_o(cr, 264, 324, 164, 48, 0x4A9AE0, 3.0f, 0.55f);
    vbands(cr, 0, 330, 528, 30, 0x163A58, 0x081A2C, 10);
    for (int i = 0; i < 8; i++) { float x = 30 + i * 68, h = 70 + (i % 3) * 36; poly(cr, (const float[]){ x, 330, x + 14, 330 - h, x + 30, 330 }, 3, i % 2 ? 0x2A6A9A : 0x1A4A72, 0.62f); poly(cr, (const float[]){ x + 6, 330, x + 14, 330 - h, x + 18, 330 }, 3, 0x6AC8FF, 0.26f); }
    // 冰井下巨茧轮廓
    ell(cr, 264, 296, 86, 74, 0x061018, 0.96f); ell(cr, 264, 286, 66, 62, 0x0A1622, 0.86f); for (int i = 0; i < 5; i++) line(cr, 224 + i * 20, 234, 242 + i * 11, 340, 0x2A4258, 2.0f, 0.5f);
    // 液氮输送管与高压电缆
    for (int i = 0; i < 3; i++) { float x = 74 + i * 8; line(cr, x, 90, x + 4 + i * 2, 292, 0xD8E8F0, 5.0f, 0.7f); line(cr, x, 90, x + 4 + i * 2, 292, 0x8AA4B8, 1.4f, 0.8f); }
    for (int i = 0; i < 4; i++) { float x = 420 + i * 12; line(cr, x, 92, x - i * 5, 300, 0x1A242C, 4.0f, 0.9f); line(cr, x - 1, 92, x - i * 5 - 1, 300, 0x4A5A66, 1.0f, 0.5f); }
    // 透明隔离舱与源茧原液
    glow_radial(cr, 264, 184, 128, 0x8AE8FF, 0.28f);
    rect(cr, 204, 124, 120, 168, 0x9ACCEE, 0.16f); rect_o(cr, 204, 124, 120, 168, 0xD8F4FF, 3.0f, 0.78f);
    line(cr, 222, 126, 222, 290, 0xFFFFFF, 2.0f, 0.36f); line(cr, 306, 126, 306, 290, 0xFFFFFF, 1.4f, 0.24f);
    // 抽取支架与金红水晶管
    rect(cr, 252, 96, 24, 208, 0x2A343E, 0.96f); rect(cr, 258, 104, 12, 170, 0x1A222A, 0.95f);
    rect(cr, 260, 148, 8, 82, 0xFF6A4A, 0.96f); rect(cr, 262, 152, 3, 74, 0xFFE0A0, 0.85f); glow_radial(cr, 264, 190, 42, 0xFF7A4A, 0.42f);
    rect(cr, 248, 142, 32, 8, 0x8AA4B8, 0.92f); rect(cr, 248, 228, 32, 8, 0x8AA4B8, 0.92f);
    // 电子倒计时屏
    rect(cr, 64, 108, 92, 46, 0x18080A, 0.98f); rect_o(cr, 64, 108, 92, 46, 0xFF4A4A, 2.0f, 0.65f);
    for (int i = 0; i < 5; i++) { rect(cr, 74 + i * 15, 120, 10, 22, i == 2 ? 0xFFD870 : 0xFF3A3A, 0.72f); }
    // 地面反射与光雾
    for (int i = 0; i < 5; i++) ell(cr, 110 + i * 80, 334, 72, 16, 0x6AC8FF, 0.12f);
    for (int i = 0; i < 65; i++) { float x = r.r(0, 528), y = r.r(0, 360); rect(cr, x, y, r.r(1, 2.2f), r.r(1, 2.2f), i % 3 ? 0xD8F4FF : 0xFFB070, 0.18f + (i % 4) * 0.08f); }
}

#include "pixel_faces.h"
#include "pixel_heroes.h"
#include "pixel_strikes.h"
#include "pixel_cast.h"
static void drawZhangSprite(cairo_t* cr, const Enemy& e, float x, float y, float alpha, float flash);
static void drawRenSprite(cairo_t* cr, const Enemy& e, float x, float y, float alpha, float flash);
static void build_portraits(){
    for(int sp=0;sp<SP_COUNT;++sp){
        auto& surf=sp<HERO_COUNT?g_portrait[sp]:g_spPortrait[sp-HERO_COUNT];
        if(surf)cairo_surface_destroy(surf);
        surf=cairo_image_surface_create(CAIRO_FORMAT_RGB24,72,72);
        cairo_t* c=cairo_create(surf);cairo_set_antialias(c,CAIRO_ANTIALIAS_NONE);
        pixel::Pen p{c};pixel::face(p,sp);
        cairo_destroy(c);
    }
}
static void drawEnemyHumanoid(cairo_t* cr, const Enemy& e, float x, float y, float scale, float alpha, float flash) {
    ell(cr, x, y + 0.5f, 9.0f * scale, 3.0f * scale, 0x05060A, 0.42f * alpha);
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_scale(cr, scale * (e.facing >= 0 ? 1.0f : -1.0f), scale);
    float bob = sinf(e.animT * 7.0f) * 0.8f;
    cairo_translate(cr, 0, bob);
    auto mc = [&](uint32_t c) -> uint32_t { if (flash > 0.01f) return mixColor(c, 0xFFFFFF, clampf(flash, 0, 1)); return c; };
    auto al = [&](float a) -> float { return clampf(alpha * a, 0, 1); };
    auto R = [&](float rx, float ry, float rw, float rh, uint32_t c, float a = 1.0f) { rect(cr, rx, ry, rw, rh, mc(c), al(a)); };
    auto L = [&](float x1, float y1, float x2, float y2, uint32_t c, float lw = 1.0f, float a = 1.0f) { line(cr, x1, y1, x2, y2, mc(c), lw, al(a)); };
    auto C = [&](float cx, float cy, float r, uint32_t c, float a = 1.0f) { circ(cr, cx, cy, r, mc(c), al(a)); };
    auto E = [&](float cx, float cy, float rx, float ry, uint32_t c, float a = 1.0f) { ell(cr, cx, cy, rx, ry, mc(c), al(a)); };
    auto T = [&](float x1, float y1, float x2, float y2, float x3, float y3, uint32_t c, float a = 1.0f) { tri(cr, x1, y1, x2, y2, x3, y3, mc(c), al(a)); };
    auto P = [&](const float* p, int n, uint32_t c, float a = 1.0f) { poly(cr, p, n, mc(c), al(a)); };
    int walk = (int)(sinf(e.animT * 11.0f) * 2.2f);
    switch (e.type) {
        case ET_DEADPOOL:
        case ET_MUTANT: {
            bool mut = e.type == ET_MUTANT;
            uint32_t skin = mut ? 0x7A5A94 : (e.variant == 2 ? 0x8A6E78 : 0x868BA6);
            uint32_t skinD = darker(skin, 0.38f), skinL = lighter(skin, 0.22f);
            uint32_t rag = mut ? 0x2A1A36 : 0x282338;
            if (mut) cairo_scale(cr, 0.86f, 0.86f); else if (e.variant == 2) cairo_scale(cr, 1.15f, 1.15f);
            // 长爪手臂 & 腿
            R(-7.0f + walk * 0.4f, -11.0f, 3.2f, 10.0f, rag); R(-7.0f + walk * 0.4f, -2.5f, 4.2f, 2.8f, 0x3A2E30);
            R(3.4f - walk * 0.4f, -11.0f, 3.2f, 10.0f, darker(rag, 0.15f)); R(3.4f - walk * 0.4f, -2.5f, 4.6f, 2.8f, 0x3A2E30);
            // 佝偻躯干
            P((const float[]){ -7.0f, -10.0f, -8.6f, -20.5f, -3.0f, -24.0f, 5.0f, -23.0f, 7.6f, -13.0f, 4.0f, -10.0f }, 6, skin);
            P((const float[]){ -8.6f, -20.5f, -3.0f, -24.0f, 5.0f, -23.0f, 2.0f, -20.0f, -4.0f, -19.0f }, 5, skinL, 0.75f);
            R(-5.5f, -15.0f, 9.0f, 1.4f, skinD, 0.8f); R(-4.5f, -12.6f, 7.0f, 1.2f, skinD, 0.7f);
            T(-6.0f, -10.0f, 4.5f, -10.0f, 1.0f, -6.2f, rag); // 破布
            // 脊背骨刺
            for (int i = 0; i < 3; i++) T(-7.2f + i * 2.8f, -21.5f - i * 0.8f, -5.6f + i * 2.8f, -21.5f, -5.0f + i * 2.8f, -26.8f - i * 0.6f, 0x4A4258);
            // 前伸长臂与利爪
            R(4.0f, -21.5f, 8.0f, 2.8f, skin); R(11.5f, -20.0f, 3.0f, 6.0f, skinD); L(13.8f, -19.5f, 17.0f, -22.0f, 0xD8D4E0, 1.3f); L(14.0f, -17.5f, 17.6f, -17.2f, 0xD8D4E0, 1.3f); L(13.6f, -15.8f, 16.2f, -13.4f, 0xD8D4E0, 1.2f);
            R(2.0f, -16.5f, 7.4f, 2.4f, skinD);
            // 头与下颚、黄金瞳
            C(1.0f, -26.6f, 4.7f, skin); C(3.0f, -25.4f, 3.2f, skinL, 0.5f);
            R(-2.6f, -28.8f, 7.4f, 2.6f, darker(skin, 0.5f)); // 头顶凹陷
            R(3.2f, -25.6f, 3.6f, 3.8f, darker(skin, 0.32f)); // 下颚
            R(4.2f, -24.8f, 3.0f, 1.2f, 0x1C1018); R(4.4f, -23.2f, 2.4f, 0.8f, 0xE8E2D8); // 嘴/牙
            R(2.4f, -27.6f, 1.9f, 1.6f, 0xFFD24A); R(0.6f, -27.6f, 1.4f, 1.4f, 0xFFB83A, 0.8f);
            if (flash <= 0.01f) { glow_radial(cr, 3.0f, -26.8f, 7.0f, 0xFFC040, 0.45f * alpha); }
            L(-2.0f, -23.8f, 2.4f, -22.6f, 0x3A241E, 1.2f, 0.7f); // 颈伤口
            if (mut) {
                // 裂变死侍：更多尖刺与紫粉筋络
                for (int i = 0; i < 4; i++) T(-5.5f + i * 3.0f, -22.0f - (i % 2), -3.6f + i * 3.0f, -21.6f, -4.0f + i * 3.0f, -27.5f - i * 0.5f, 0xD86AA8);
                L(-6.0f, -18.0f, -2.5f, -14.5f, 0xFF8AC0, 1.2f, 0.8f); L(2.0f, -13.0f, 5.0f, -16.5f, 0xFF8AC0, 1.2f, 0.8f);
            }
            if (e.variant == 2) { R(-7.0f, -20.0f, 2.6f, 6.0f, 0x3A2A36); R(6.2f, -20.0f, 2.4f, 5.0f, 0x3A2A36); }
            break;
        }
        case ET_HEAVY: {
            ell(cr, 0, 0.5f, 13.0f, 4.0f, 0x05060A, 0.4f * alpha);
            // 重甲双腿
            R(-10.0f + walk * 0.4f, -15.0f, 7.0f, 14.0f, 0x231E2A); R(-11.0f + walk * 0.4f, -3.0f, 9.0f, 3.6f, 0x3A3244);
            R(2.6f - walk * 0.4f, -15.0f, 7.4f, 14.0f, 0x1A1620); R(2.0f - walk * 0.4f, -3.0f, 9.4f, 3.6f, 0x352E40);
            R(-9.2f, -13.0f, 2.0f, 9.0f, 0x4A425C, 0.7f); R(3.2f, -13.0f, 2.0f, 9.0f, 0x4A425C, 0.55f); // 腿甲
            // 厚重躯干
            P((const float[]){ -12.0f, -13.0f, -14.0f, -27.0f, -7.0f, -33.0f, 8.0f, -32.5f, 13.5f, -26.0f, 11.0f, -12.0f }, 6, 0x2E2636);
            P((const float[]){ -13.0f, -26.0f, -7.0f, -33.0f, 7.0f, -32.0f, 4.0f, -26.0f, -6.0f, -25.0f }, 5, 0x453A52, 0.85f);
            // 黑曜石鳞片与橙紫裂纹
            for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) { R(-10.0f + c * 5.2f + (r % 2) * 2.2f, -23.5f + r * 4.0f, 4.0f, 3.0f, (r + c) % 2 == 0 ? 0x3A3046 : 0x261E30, 0.9f); }
            L(-6.0f, -23.0f, -2.0f, -19.0f, 0xFF7A3C, 1.4f, 0.85f); L(-2.0f, -19.0f, 2.0f, -21.0f, 0xFF7A3C, 1.2f, 0.75f); L(3.0f, -17.0f, 7.0f, -14.0f, 0xB88CFF, 1.2f, 0.7f);
            P((const float[]){ -12.0f, -12.0f, 11.0f, -12.0f, 9.0f, -6.0f, -8.0f, -6.0f }, 4, 0x1C1624);
            R(-10.0f, -9.0f, 19.0f, 2.4f, 0x6A5A3A); R(-1.8f, -9.2f, 4.4f, 3.0f, 0xD8A050);
            // 巨大肩甲与骨刺
            E(-12.0f, -28.0f, 6.0f, 5.5f, 0x3A3148); E(-13.0f, -29.0f, 4.2f, 3.2f, 0x53466A, 0.8f);
            E(10.5f, -28.0f, 6.4f, 5.8f, 0x352C42); E(11.5f, -29.0f, 4.4f, 3.4f, 0x4C4060, 0.8f);
            for (int i = 0; i < 3; i++) { T(-16.0f + i * 3.0f, -31.0f, -13.0f + i * 3.0f, -32.0f, -15.0f + i * 3.0f, -39.0f + i * 1.2f, 0xB8A890); T(7.0f + i * 3.0f, -31.5f, 10.0f + i * 3.0f, -32.0f, 9.0f + i * 3.0f, -38.5f + i * 1.0f, 0xB0A288); }
            // 左臂与炼金战斧
            R(-17.0f, -27.0f, 4.4f, 10.0f, 0x2A2236); R(-17.2f, -18.0f, 4.0f, 4.6f, 0x5E526E); R(-16.0f, -14.5f, 3.2f, 3.0f, 0x8A7A68);
            L(-18.5f, -13.0f, -22.0f, -42.0f, 0x3A2E26, 3.2f); // 斧柄
            P((const float[]){ -22.0f, -42.0f, -33.0f, -44.0f, -34.0f, -34.0f, -24.0f, -29.0f, -20.0f, -34.0f }, 5, 0x4A4858);
            P((const float[]){ -32.4f, -43.0f, -36.5f, -40.5f, -36.8f, -34.5f, -32.0f, -32.0f }, 4, 0xC8BEC8, 0.9f);
            L(-30.0f, -38.0f, -24.0f, -36.0f, 0xFF7A3C, 1.2f, 0.7f);
            // 右臂与拳
            R(11.0f, -26.0f, 5.2f, 10.4f, 0x30283E); R(11.2f, -16.0f, 5.6f, 5.2f, 0x544868); R(11.8f, -11.6f, 4.6f, 3.0f, 0x8A7A68);
            // 头盔/兽首
            E(4.0f, -36.0f, 5.6f, 5.0f, 0x2E2638); E(5.2f, -35.4f, 3.8f, 3.4f, 0x453A52, 0.85f);
            R(4.2f, -37.2f, 3.2f, 1.7f, 0xFFD04A); R(5.0f, -39.2f, 1.5f, 3.0f, 0xB8A890); T(1.0f, -40.2f, 4.6f, -41.2f, 0.6f, -36.4f, 0xB8A890); // 角
            R(7.0f, -34.6f, 3.0f, 2.0f, 0x141018); R(7.4f, -34.0f, 2.2f, 0.9f, 0xE8DCC8);
            if (flash <= 0.01f) glow_radial(cr, 6.0f, -36.4f, 8.0f, 0xFFC040, 0.5f * alpha);
            break;
        }
        case ET_MERC:
        case ET_SNIPER:
        case ET_REDSCARF: {
            bool sniper=e.type==ET_SNIPER,red=e.type==ET_REDSCARF;
            unsigned armor=red?0x46314a:sniper?0x394d63:0x526070;
            unsigned bright=red?0xff5044:sniper?0xff3851:0xffce56;
            const unsigned k=pixel::ink;
            cairo_scale(cr,2,2);
            for(int d:{1,-1}){
                int u=2*d-2+walk*d/2;
                R(u,-4,4,4,k);R(u+1,-3,2,2,armor);
            }
            R(-4,-8,9,6,k);R(-3,-7,7,4,armor);R(-2,-5,5,1,k);
            R(-6,-15,12,7,k);R(-4,-17,8,10,k);R(-5,-15,10,4,armor);R(-4,-16,8,4,armor);
            R(-3,-15,6,1,lighter(armor,.28f));R(-6,-13,13,1,k);
            R(-2,-11,8,2,darker(bright,.45f));R(0,-11,5,1,bright);
            R(3,-11,1,1,0xfff3c0);
            if(red){
                R(-4,-9,10,2,0xb52038);R(-2,-9,8,1,bright);R(-8,-10,5,2,0xd53032);
                R(4,-7,3,3,k);R(5,-6,1,1,bright);
                for(int n=0;n<6;n++){R(6+n,-6-n,2,2,k);R(7+n,-6-n,1,1,0xffebbc);}
            }else{
                R(-3,-7,12,4,k);R(-2,-7,9,1,0x8c97a5);R(8,-7,sniper?8:4,2,k);
                R(sniper?15:11,-7,1,2,bright);R(1,-4,3,2,k);
                if(sniper){R(4,-9,5,2,k);R(8,-9,1,2,bright);}
                R(-5,-14,2,4,k);R(-5,-13,1,2,armor);
            }
            R(-5,-6,4,4,k);R(-4,-5,2,2,armor);
            // 在 1/2 格上补帽檐、搭扣、护耳和枪机。
            cairo_scale(cr,.5f,.5f);
            auto rim=lighter(armor,.53f),shade=darker(armor,.42f);
            R(-8,-32,4,1,rim);R(-10,-30,2,3,rim);R(3,-31,5,2,shade);
            R(6,-29,4,2,shade);R(-1,-32,1,6,shade);R(-6,-27,12,1,rim);
            R(-3,-23,15,1,armor);R(-3,-22,3,1,0xffe294);
            R(6,-21,2,1,0xfffbdb);R(9,-21,2,3,shade);
            R(-9,-19,2,2,rim);R(-6,-18,2,3,shade);
            R(-2,-17,3,1,rim);R(0,-16,4,1,shade);
            R(-9,-11,4,1,rim);R(-9,-10,1,3,rim);R(-7,-7,3,1,shade);
            R(-8,-8,2,1,bright);
            if(!red){
                R(1,-12,13,1,shade);R(7,-14,6,1,rim);
                R(17,-13,sniper?13:5,1,0x758294);
                R(5,-10,2,3,armor);R(3,-11,1,2,rim);
                R(12,-10,3,2,armor);R(13,-10,1,1,rim);
                if(sniper){R(10,-18,5,1,rim);R(16,-18,1,1,0xffdfb2);R(31,-14,2,1,0xffe0d4);}
            }else{
                R(-13,-20,5,1,0xff8b53);R(-9,-17,5,1,0x9e123b);
                R(10,-10,3,1,rim);R(12,-11,6,1,0xffd066);
            }
            break;
        }
        case ET_POISON: {
            // 高阶畸变死侍：灰绿细鳞、细长骨爪、死金色竖瞳
            R(-7.4f - walk * 0.4f, -11.0f, 3.0f, 10.0f, 0x1A2A24); R(-8.0f - walk * 0.4f, -2.4f, 4.6f, 2.8f, 0x101814);
            R(3.6f + walk * 0.4f, -11.0f, 3.0f, 10.0f, 0x16241F); R(3.6f + walk * 0.4f, -2.4f, 4.8f, 2.8f, 0x101814);
            P((const float[]){ -7.6f, -11.0f, -9.2f, -22.0f, -3.4f, -26.0f, 5.2f, -25.0f, 8.2f, -14.0f, 4.4f, -10.0f }, 6, 0x566E5E);
            P((const float[]){ -9.2f, -22.0f, -3.4f, -26.0f, 5.2f, -25.0f, 2.4f, -21.0f, -4.0f, -20.0f }, 5, 0x789484, 0.72f);
            // 细鳞与绿色裂纹
            for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) R(-6.0f + c * 4.2f + (r % 2) * 1.8f, -23.0f + r * 3.6f, 3.2f, 2.4f, (r + c) % 2 ? 0x42584A : 0x34483C, 0.9f);
            L(-5.0f, -22.0f, -1.4f, -18.0f, 0x8AE0B0, 1.2f, 0.8f); L(-1.4f, -18.0f, 2.6f, -20.0f, 0x8AE0B0, 1.1f, 0.7f);
            T(-7.0f, -10.0f, 5.0f, -10.0f, 1.2f, -5.6f, 0x12201A);
            for (int i = 0; i < 4; i++) T(-7.6f + i * 2.8f, -23.8f - (i % 2), -5.8f + i * 2.8f, -23.4f, -6.4f + i * 2.8f, -29.4f - (i % 2), 0x263A30);
            // 前伸长臂与四指骨爪
            R(4.2f, -23.0f, 8.8f, 2.8f, 0x566E5E); R(12.0f, -21.4f, 3.2f, 6.4f, 0x3E5648);
            for (int k = 0; k < 4; k++) L(14.2f, -21.0f, 18.4f + (k % 2) * 1.2f, -25.4f + k * 2.0f, 0xD8E8D8, 1.3f, 0.92f);
            R(2.0f, -17.4f, 7.4f, 2.4f, 0x42584A);
            // 头与竖瞳
            C(1.2f, -28.4f, 4.8f, 0x4C6454); C(3.2f, -27.0f, 3.2f, 0x708C78, 0.5f);
            R(2.8f, -29.8f, 2.6f, 1.8f, 0xC8E86A, 0.96f); R(4.2f, -29.1f, 0.8f, 1.8f, 0x182410, 0.95f);
            R(4.0f, -26.6f, 3.4f, 1.2f, 0x1A241E); R(4.2f, -25.0f, 2.6f, 0.8f, 0xD8E0C8);
            if (flash <= 0.01f) glow_radial(cr, 3.6f, -28.6f, 7.0f, 0xA8E060, 0.36f * alpha);
            break;
        }
        case ET_TURRET: {
            // 重型炼金机枪：三脚架、弹箱、双联枪管
            L(0.0f, -16.0f, -14.0f, 0.0f, 0x3A4252, 2.6f); L(0.0f, -16.0f, 14.0f, 0.0f, 0x3A4252, 2.6f); L(0.0f, -16.0f, 0.0f, 2.0f, 0x2A3242, 2.6f);
            R(-9.0f, -18.0f, 18.0f, 5.0f, 0x1E2530); R(-6.0f, -26.0f, 14.0f, 10.0f, 0x3A4454); R(-5.0f, -25.0f, 12.0f, 3.0f, 0x56647A);
            // 枪管组
            R(6.0f, -25.0f, 15.0f, 2.8f, 0x1A202A); R(6.0f, -21.4f, 15.0f, 2.8f, 0x1A202A); R(20.0f, -25.6f, 3.0f, 7.4f, 0x2C3646);
            for (int i = 0; i < 4; i++) R(10.0f + i * 3.0f, -25.6f, 1.4f, 8.0f, 0x4A566A, 0.8f);
            // 弹箱与弹链
            R(-13.0f, -22.0f, 7.0f, 12.0f, 0x2A3A2A); R(-13.0f, -22.0f, 7.0f, 2.4f, 0x5A7A4A); R(-12.0f, -19.4f, 5.0f, 1.2f, 0x8A9A5A, 0.7f); R(-12.0f, -16.8f, 5.0f, 1.2f, 0x8A9A5A, 0.7f);
            for (int i = 0; i < 4; i++) R(-5.4f + i * 1.8f, -18.0f + i * 0.8f, 1.4f, 2.0f, 0xD8B050, 0.85f);
            // 散热线圈与传感器
            C(-1.0f, -28.4f, 5.0f, 0x232B38); C(-1.0f, -28.4f, 3.0f, 0xFF4A3A); C(0.0f, -29.2f, 1.2f, 0xFFD8A0, 0.9f);
            R(-4.0f, -17.4f, 8.0f, 2.0f, 0xFF9A3C, 0.85f);
            if (flash <= 0.01f) { glow_radial(cr, -1.0f, -28.4f, 11.0f, 0xFF4A3A, 0.5f * alpha); glow_radial(cr, 22.0f, -23.5f, 10.0f, 0xFFB050, 0.35f * alpha); }
            break;
        }
        default: break;
    }
    cairo_restore(cr);
}

static void drawWyvernSprite(cairo_t* cr, const Enemy& e, float x, float y, float alpha, float flash) {
    ell(cr, x, y + 1.0f, 34.0f, 10.0f, 0x04050A, 0.5f * alpha);
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_scale(cr, e.facing >= 0 ? 1.0f : -1.0f, 1.0f);
    float flap = sinf(e.animT * 2.2f) * 5.0f + sinf(e.animT * 1.1f) * 3.0f;
    float breath = sinf(e.animT * 2.0f) * 1.2f;
    auto mc = [&](uint32_t c) -> uint32_t { return flash > 0.01f ? mixColor(c, 0xFFFFFF, clampf(flash, 0, 1) * 0.85f) : c; };
    auto al = [&](float a) { return clampf(alpha * a, 0, 1); };
    auto R = [&](float rx, float ry, float rw, float rh, uint32_t c, float a = 1.0f) { rect(cr, rx, ry, rw, rh, mc(c), al(a)); };
    auto L = [&](float x1, float y1, float x2, float y2, uint32_t c, float lw = 1.0f, float a = 1.0f) { line(cr, x1, y1, x2, y2, mc(c), lw, al(a)); };
    auto C = [&](float cx, float cy, float r, uint32_t c, float a = 1.0f) { circ(cr, cx, cy, r, mc(c), al(a)); };
    auto E = [&](float cx, float cy, float rx, float ry, uint32_t c, float a = 1.0f) { ell(cr, cx, cy, rx, ry, mc(c), al(a)); };
    auto T = [&](float x1, float y1, float x2, float y2, float x3, float y3, uint32_t c, float a = 1.0f) { tri(cr, x1, y1, x2, y2, x3, y3, mc(c), al(a)); };
    auto P = [&](const float* p, int n, uint32_t c, float a = 1.0f) { poly(cr, p, n, mc(c), al(a)); };
    // 双翼（在身后展开）
    P((const float[]){ -8, -58, -34, -88 - flap, -62, -84 - flap * 0.6f, -56, -62 - flap * 0.3f, -66, -56, -52, -48, -62, -34, -40, -42, -30, -52 }, 9, 0x2A2038, 0.95f);
    P((const float[]){ -10, -58, -36, -82 - flap, -55, -70 - flap * 0.5f, -40, -54, -54, -43, -38, -46, -28, -52 }, 7, 0x4A2A4A, 0.85f);
    L(-8, -58, -36, -86 - flap, 0x8A6A9A, 2.2f, 0.8f); L(-8, -57, -58, -64 - flap * 0.3f, 0x6A5278, 1.6f, 0.75f); L(-8, -56, -58, -40, 0x6A5278, 1.4f, 0.65f);
    P((const float[]){ 6, -56, 28, -82 - flap * 0.8f, 52, -76 - flap * 0.5f, 44, -58, 52, -50, 38, -44, 48, -32, 28, -40, 16, -50 }, 9, 0x2E223C, 0.95f);
    P((const float[]){ 10, -56, 29, -76 - flap * 0.6f, 43, -64 - flap * 0.3f, 28, -52, 40, -42, 24, -46 }, 6, 0x4A2A4A, 0.8f);
    L(8, -56, 28, -80 - flap * 0.8f, 0x8A6A9A, 2.0f, 0.75f); L(8, -55, 48, -54, 0x6A5278, 1.5f, 0.7f); L(8, -54, 46, -34, 0x6A5278, 1.3f, 0.6f);
    // 尾巴
    cairo_save(cr); col(cr, mc(0x241C30), al(0.95f)); cairo_set_line_width(cr, 8.0f); cairo_move_to(cr, -12, -36);
    cairo_curve_to(cr, -40, -30, -48, -12, -62, -18); cairo_stroke(cr);
    cairo_set_line_width(cr, 3.0f); col(cr, mc(0x4A3A58), al(0.8f)); cairo_move_to(cr, -14, -38); cairo_curve_to(cr, -38, -31, -46, -15, -60, -20); cairo_stroke(cr); cairo_restore(cr);
    T(-64, -20, -52, -25, -58, -12, 0x9A8A7A); T(-62, -19, -58, -30, -50, -22, 0x8A7A6A);
    // 后肢
    P((const float[]){ -16, -32, -4, -34, -2, -10, -14, 0, -26, 0, -22, -12 }, 6, 0x2A2034);
    P((const float[]){ 10, -32, 24, -34, 30, -10, 22, 0, 8, 0, 6, -12 }, 6, 0x261C30);
    C(-21, 0, 4, 0x1A1422); C(16, 0, 4, 0x1A1422);
    for (int i = 0; i < 3; i++) { T(-26 + i * 5, -1, -22 + i * 5, -1, -28 + i * 5, 5, 0xCFC4B2); T(10 + i * 5, -1, 14 + i * 5, -1, 10 + i * 5, 5, 0xCFC4B2); }
    // 躯干与胸腹熔光
    E(2, -42 + breath, 30, 20, 0x241C30); E(6, -45 + breath, 22, 14, 0x352844, 0.85f);
    for (int i = 0; i < 5; i++) { R(-10 + i * 6, -48 + breath + (i % 2) * 2, 4, 9, 0x14101C, 0.65f); }
    glow_ell(cr, 18, -36 + breath, 14, 10, 0xFF8A3C, 0.5f * alpha);
    R(12, -39 + breath, 13, 4, 0xFF9A3C, 0.65f); R(15, -35 + breath, 8, 2.4f, 0xFFD070, 0.65f);
    // 背脊骨刺
    for (int i = 0; i < 7; i++) { float bx = -24 + i * 7.0f; T(bx - 3, -56 + (i % 2) * 1.5f + breath * 0.5f, bx + 3, -56 + breath * 0.5f, bx - 1, -68 - (i % 3) * 3.0f + breath * 0.5f, 0x6A5A7A); T(bx - 1, -62, bx + 1, -62, bx, -72 - (i % 2) * 2.0f, 0xC8BCA8, 0.85f); }
    // 颈部
    P((const float[]){ 16, -56 + breath, 34, -62 + breath * 0.6f, 44, -52 + breath * 0.4f, 36, -42 + breath * 0.6f, 20, -40 + breath }, 5, 0x2C223A);
    for (int i = 0; i < 4; i++) R(22 + i * 5, -55 + i * 1.5f + breath * 0.5f, 3, 5, 0x17121F, 0.7f);
    // 头颅（朝前）
    P((const float[]){ 32, -64 + breath, 46, -70 + breath * 0.6f, 64, -60 + breath * 0.4f, 68, -52 + breath * 0.4f, 56, -46 + breath * 0.6f, 38, -48 + breath }, 6, 0x2C223A);
    P((const float[]){ 40, -66 + breath, 50, -68 + breath, 62, -60 + breath, 52, -58 + breath }, 4, 0x3E3050, 0.8f);
    P((const float[]){ 52, -51 + breath, 68, -51 + breath, 64, -45 + breath, 54, -45 + breath }, 4, 0x1C1526);
    for (int i = 0; i < 5; i++) { T(54 + i * 2.6f, -50 + breath, 55.6f + i * 2.6f, -50 + breath, 54.8f + i * 2.6f, -46 + breath, 0xE8E0D0, 0.9f); }
    // 角
    T(40, -68 + breath, 46, -68 + breath, 26, -88 + breath, 0xC8BCA8); T(46, -68 + breath, 50, -66 + breath, 38, -86 + breath, 0xB0A490);
    T(36, -62 + breath, 40, -60 + breath, 20, -68 + breath, 0x9A8E80);
    // 眼与鼻腔
    C(48, -60 + breath, 3.0f, 0xFFD24A); if (flash <= 0.01f) glow_radial(cr, 48, -60 + breath, 12, 0xFFB030, 0.65f * alpha);
    C(50.2f, -60.6f + breath, 1.2f, 0xFFF8E0, 0.9f); R(63, -56 + breath, 2.2f, 1.4f, 0x0A0810);
    // 胸口伤口与锁链残片
    L(2, -48 + breath, 12, -40 + breath, 0xFF5A3A, 1.6f, 0.8f); L(8, -50 + breath, 0, -34 + breath, 0xFF8A4A, 1.2f, 0.7f);
    for (int i = 0; i < 4; i++) { circ_o(cr, -8 + i * 6, -28 + (i % 2) * 2, 3.2f, 0x5A5468, 1.6f, 0.7f); }
    cairo_restore(cr);
}

static void drawRenSprite(cairo_t* cr, const Enemy& e, float x, float y, float alpha, float flash) {
    ell(cr, x, y + 3.0f, 62.0f, 15.0f, 0x040308, 0.58f * alpha);
    cairo_save(cr);
    cairo_translate(cr, x, y);
    float sc = 1.48f;
    cairo_scale(cr, sc * (e.facing >= 0 ? 1.0f : -1.0f), sc);
    float br = sinf(e.animT * 1.7f) * 1.4f;
    float sway = sinf(e.animT * 1.1f) * 1.5f;
    float wing = sinf(e.animT * 1.3f) * 4.5f;
    int pid = e.phaseId;
    uint32_t eyeC = 0xFFD24A, runeC = 0xB88CFF, flameC = 0xFF8A3C;
    if (pid == BOSS_REN_2) { runeC = 0xFFF0C0; flameC = 0xFFF2D0; }
    else if (pid == BOSS_REN_3) { runeC = 0xFF5A6A; eyeC = 0xFFB040; }
    else if (pid == BOSS_REN_4) { runeC = 0xE8D0FF; flameC = 0xFFF2D0; eyeC = 0xFFE070; }
    auto mc = [&](uint32_t c) -> uint32_t { return flash > 0.01f ? mixColor(c, 0xFFFFFF, clampf(flash, 0, 1) * 0.85f) : c; };
    auto al = [&](float a) { return clampf(alpha * a, 0, 1); };
    auto R = [&](float rx, float ry, float rw, float rh, uint32_t c, float a = 1.0f) { rect(cr, rx, ry, rw, rh, mc(c), al(a)); };
    auto L = [&](float x1, float y1, float x2, float y2, uint32_t c, float lw = 1.0f, float a = 1.0f) { line(cr, x1, y1, x2, y2, mc(c), lw, al(a)); };
    auto C = [&](float cx, float cy, float r, uint32_t c, float a = 1.0f) { circ(cr, cx, cy, r, mc(c), al(a)); };
    auto E = [&](float cx, float cy, float rx, float ry, uint32_t c, float a = 1.0f) { ell(cr, cx, cy, rx, ry, mc(c), al(a)); };
    auto T = [&](float x1, float y1, float x2, float y2, float x3, float y3, uint32_t c, float a = 1.0f) { tri(cr, x1, y1, x2, y2, x3, y3, mc(c), al(a)); };
    auto P = [&](const float* p, int n, uint32_t c, float a = 1.0f) { poly(cr, p, n, mc(c), al(a)); };
    uint32_t scDark = 0x15121E, scMid = 0x241E32, scHi = 0x3B3150, scGlow = 0x54456E, bone = 0xCFC3AE;
    // ===== 背后巨翼（折翼展开） =====
    P((const float[]){ -12, -58, -40, -92 - wing, -78, -90 - wing * 0.5f, -70, -66 - wing * 0.2f, -84, -58, -64, -46, -78, -30, -50, -36, -34, -50 }, 9, scDark, 0.96f);
    P((const float[]){ -14, -58, -42, -86 - wing, -68, -74 - wing * 0.4f, -50, -54, -66, -38, -44, -43, -30, -52 }, 7, 0x3A2244, 0.88f);
    L(-12, -58, -42, -90 - wing, 0x7C6898, 2.4f, 0.8f); L(-12, -57, -80, -62 - wing * 0.2f, 0x5E4E7A, 1.8f, 0.7f); L(-12, -56, -76, -32, 0x5E4E7A, 1.6f, 0.62f);
    P((const float[]){ 8, -58, 34, -88 - wing * 0.8f, 68, -82 - wing * 0.4f, 58, -62, 72, -52, 54, -42, 66, -28, 42, -36, 26, -50 }, 9, scDark, 0.96f);
    P((const float[]){ 12, -58, 36, -80 - wing * 0.6f, 58, -68 - wing * 0.3f, 42, -52, 56, -38, 34, -43, 20, -52 }, 7, 0x3A2244, 0.86f);
    L(10, -58, 34, -86 - wing * 0.8f, 0x7C6898, 2.2f, 0.75f); L(10, -56, 66, -54, 0x5E4E7A, 1.7f, 0.68f); L(10, -55, 60, -32, 0x5E4E7A, 1.5f, 0.6f);
    // The same shoulder hinge drives both the wing membrane and its ribs.
    for(int d:{-1,1}){
        float elbow=d<0?-40:34, h=-89-wing*(d<0?1:.8f);
        for(int n=0;n<4;n++){
            float end=d*(d<0?74:63)-d*n*6, v=-77+13*n-wing*.32f;
            T(elbow,h,end,v,end-d*6,v+9,n%2?0x572645:0x462342,.8f);
            L(elbow,h,end,v,scDark,2);
            L(elbow,h+1,end,v+1,runeC,1,.45f);
        }
        T(elbow-5,h+4,elbow+d*10,h-9,elbow+5,h+4,bone);
        T(elbow-4,h+4,elbow+d*6,h-4,elbow+3,h+4,0x967c73);
    }
    // 翼膜符文裂纹
    L(-40, -76 - wing * 0.6f, -58, -56, 0xB88CFF, 1.1f, 0.6f); L(38, -72 - wing * 0.5f, 50, -54, 0xB88CFF, 1.1f, 0.55f);
    // ===== 巨尾 =====
    cairo_save(cr); col(cr, mc(scMid), al(0.97f)); cairo_set_line_width(cr, 13.0f); cairo_move_to(cr, -20, -32);
    cairo_curve_to(cr, -58, -26, -72, -4, -88 + sway, -10); cairo_stroke(cr);
    cairo_set_line_width(cr, 5.0f); col(cr, mc(scHi), al(0.85f)); cairo_move_to(cr, -22, -34); cairo_curve_to(cr, -56, -27, -70, -7, -86 + sway, -13); cairo_stroke(cr); cairo_restore(cr);
    for (int i = 0; i < 5; i++) { float tx = -74 - i * 3.2f + sway, ty = -9 - i * 0.8f; T(tx - 2, ty - 5, tx + 2, ty - 5, tx - 2, ty + 7, bone, 0.9f); }
    // 尾骨刺
    for (int i = 0; i < 5; i++) { float bx = -34 - i * 10.0f, by = -35 + i * 4.5f; T(bx - 4, by, bx + 4, by, bx - 2, by - 11 - i, bone); }
    // ===== 后肢/前肢 =====
    // 后肢（蹲伏）
    P((const float[]){ -28, -34, -10, -38, -6, -12, -18, 0, -40, 0, -36, -14 }, 6, scDark);
    P((const float[]){ -26, -34, -14, -34, -12, -14, -22, -4, -34, -6 }, 5, scMid, 0.85f);
    C(-31, -1, 6.5f, 0x0E0C16); for (int i = 0; i < 3; i++) T(-42 + i * 6, -2, -37 + i * 6, -2, -46 + i * 6, 5, bone);
    // 前肢（粗壮落地）
    P((const float[]){ 12, -36, 34, -42, 40, -12, 30, 0, 12, 0, 10, -14 }, 6, scDark);
    P((const float[]){ 16, -36, 30, -38, 32, -16, 24, -6, 14, -8 }, 5, scMid, 0.85f);
    R(14, -16, 20, 3.0f, scHi, 0.7f); R(16, -10, 19, 2.4f, scHi, 0.55f);
    C(22, -1, 7.5f, 0x0E0C16); for (int i = 0; i < 4; i++) T(10 + i * 6, -2, 16 + i * 6, -2, 8 + i * 6, 6, bone);
    for (int i = 0; i < 3; i++) T(8 + i * 4, -14, 13 + i * 4, -14, 4 + i * 4, -22, scGlow, 0.9f); // 前肢骨刃
    // ===== 躯干（宽厚胸腔） =====
    E(2, -46 + br, 40, 27, scDark);
    E(6, -49 + br, 33, 22, scMid);
    E(12, -52 + br, 22, 16, scHi, 0.55f);
    // 胸腹鳞甲
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
        float sx2 = -20 + c * 9.0f + (r % 2) * 4.5f, sy2 = -42 + r * 5.5f + br * 0.6f;
        R(sx2, sy2, 7.0f, 4.0f, (r + c) % 2 == 0 ? scHi : scMid, 0.6f);
        R(sx2 + 1, sy2 + 0.6f, 4.0f, 1.0f, scGlow, 0.35f);
    }
    // 胸骨与发光龙纹
    glow_ell(cr, 14, -46 + br, 20, 16, runeC, 0.32f * alpha);
    L(4, -58 + br, 14, -46 + br, runeC, 2.2f, 0.85f); L(14, -46 + br, 8, -30 + br, runeC, 2.0f, 0.8f); L(14, -46 + br, 28, -42 + br, runeC, 1.8f, 0.75f);
    L(-10, -42 + br, 2, -34 + br, runeC, 1.4f, 0.55f); L(20, -32 + br, 30, -26 + br, runeC, 1.3f, 0.55f);
    // 背脊骨刺列
    for (int i = 0; i < 9; i++) {
        float bx = -32 + i * 7.2f, by = -62 + br + (i % 2) * 1.2f + (i > 5 ? (i - 5) * 2.0f : 0);
        T(bx - 4, by, bx + 4, by, bx - 1 + (i % 2 ? 2 : -2), by - 15 - (i % 3) * 4.0f, scHi);
        T(bx - 1.6f, by - 6, bx + 2.0f, by - 6, bx, by - 18 - (i % 3) * 5.0f, bone, 0.85f);
    }
    // ===== 巨颈与狗龙王之颅 =====
    P((const float[]){ 18, -62 + br, 36, -74 + br * 0.7f, 52, -64 + br * 0.5f, 46, -48 + br * 0.7f, 24, -40 + br }, 5, scMid);
    P((const float[]){ 22, -64 + br, 38, -70 + br * 0.7f, 46, -62 + br * 0.5f, 34, -56 + br * 0.6f, 22, -52 + br }, 5, scHi, 0.65f);
    for (int i = 0; i < 4; i++) R(26 + i * 5, -66 + i * 1.6f + br * 0.6f, 4, 7, scDark, 0.8f);
    // 鬃毛状骨刺
    for (int i = 0; i < 5; i++) T(16 + i * 5.5f, -64 + br * 0.8f, 22 + i * 5.5f, -60 + br * 0.8f, 10 + i * 5.0f, -76 - (i % 2) * 4 + br * 0.6f, bone, 0.8f);
    // 头颅轮廓：长吻，巨犬与龙
    P((const float[]){ 34, -77 + br * 0.6f, 50, -86 + br * 0.5f, 66, -78 + br * 0.4f, 86, -64 + br * 0.3f, 92, -54 + br * 0.3f, 82, -46 + br * 0.4f, 62, -48 + br * 0.5f, 40, -56 + br * 0.6f }, 8, scMid);
    P((const float[]){ 42, -80 + br * 0.5f, 56, -84 + br * 0.5f, 66, -76 + br * 0.4f, 56, -70 + br * 0.5f, 42, -68 + br * 0.6f }, 5, scHi, 0.85f);
    // 上颚鼻梁
    P((const float[]){ 62, -70 + br * 0.4f, 84, -62 + br * 0.3f, 92, -55 + br * 0.3f, 78, -54 + br * 0.3f, 60, -57 + br * 0.5f }, 5, scHi, 0.7f);
    // 下颌与獠牙（张开咆哮）
    P((const float[]){ 54, -48 + br * 0.4f, 80, -44 + br * 0.4f, 90, -38 + br * 0.3f, 74, -32 + br * 0.3f, 50, -38 + br * 0.4f }, 5, scDark);
    P((const float[]){ 60, -40 + br * 0.4f, 84, -38 + br * 0.3f, 72, -34 + br * 0.3f, 56, -36 + br * 0.4f }, 4, 0x5A2A38, 0.7f);
    for (int i = 0; i < 8; i++) {
        float tx = 60 + i * 4.0f; T(tx, -54 + br * 0.35f, tx + 3.2f, -54 + br * 0.35f, tx + 1.6f, -46 + br * 0.35f, 0xF0E8D8, 0.95f);
    }
    for (int i = 0; i < 6; i++) { float tx = 62 + i * 4.2f; T(tx, -40 + br * 0.35f, tx + 3.0f, -40 + br * 0.35f, tx + 1.6f, -46 + br * 0.35f, 0xE0D6C4, 0.92f); }
    T(78, -54 + br * 0.3f, 82, -54 + br * 0.3f, 80, -42 + br * 0.3f, 0xFFF4E0); // 巨型上獠牙
    T(68, -40 + br * 0.3f, 72, -40 + br * 0.3f, 70, -51 + br * 0.3f, 0xFFF4E0, 0.95f);
    for(int i=0;i<8;i++){
        float f=fmodf(e.animT*1.35f+i*.125f,1.f);
        float v=-57+br*.3f-f*(8+i%3*4);
        R(89+f*(12+i%4*4),v,4-2*f,2,i%2?bone:runeC,.55f*(1-f));
    }
    // 鼻腔与热息
    R(88, -58 + br * 0.3f, 3.2f, 2.4f, 0x09070E);
    // 巨角：向后弯
    P((const float[]){ 44, -82 + br * 0.5f, 52, -86 + br * 0.5f, 40, -104 + br * 0.2f, 22, -112 + br * 0.2f, 30, -98 + br * 0.3f, 36, -90 + br * 0.4f }, 6, bone);
    P((const float[]){ 58, -84 + br * 0.4f, 64, -80 + br * 0.4f, 62, -98 + br * 0.2f, 48, -108 + br * 0.2f, 52, -96 + br * 0.3f, 54, -88 + br * 0.4f }, 6, 0xB0A490);
    P((const float[]){ 36, -74 + br * 0.6f, 42, -76 + br * 0.6f, 28, -86 + br * 0.4f, 16, -86 + br * 0.4f }, 4, bone, 0.9f);
    for (int i = 0; i < 4; i++) T(44 + i * 5.0f, -80 + br * 0.4f, 48 + i * 5.0f, -82 + br * 0.4f, 40 + i * 5.0f, -92 - i * 1.4f + br * 0.3f, bone, 0.85f); // 颊刺
    // 颊侧鳞片向颈部逐层转暗，龙角腹面分出骨节。
    for(int j=0;j<4;j++){
        float u=42+j*4,v=-63+br*.5f+j*1.2f;
        T(u,v,u+7,v+2,u+2,v+6,scDark,.94f);
        L(u+1,v,u+6,v+1,j==3?runeC:scGlow,1,.91f);
        R(70+3*j,-62+br*.4f+j,2,1,scGlow,.82f);
    }
    for(int j=0;j<5;j++){
        float v=-101+j*3.4f+br*.32f,u=34+j*2.4f;
        L(u-4,v,u+5,v-3,0x8b797b,1.4f,.87f);
        L(u-3,v-1,u+3,v-4,0xffebca,1,.95f);
    }
    L(54,-74+br*.4f,69,-71+br*.4f,scDark,3);
    L(55,-76+br*.4f,69,-72+br*.4f,scGlow,1.4f);
    // 卡车头灯般的黄金瞳
    C(62, -68 + br * 0.4f, 5.2f, 0x2A1A10); C(62, -68 + br * 0.4f, 4.2f, eyeC); C(63.2f, -69.0f + br * 0.4f, 1.8f, 0xFFFBE8, 0.95f);
    C(50, -72 + br * 0.5f, 2.4f, eyeC, 0.8f);
    if (flash <= 0.01f) {
        glow_radial(cr, 62, -68 + br * 0.4f, 20, eyeC, 0.72f * alpha);
        glow_radial(cr, 50, -72 + br * 0.5f, 9, eyeC, 0.4f * alpha);
    }
    // 眉骨与鼻梁鳞片
    R(48, -76 + br * 0.5f, 16, 2.6f, scDark); T(54, -76 + br * 0.5f, 60, -75 + br * 0.5f, 56, -82 + br * 0.5f, scHi);
    // 项圈/王权符文
    R(26, -54 + br, 14, 3, 0xD8A850, 0.7f); R(30, -52 + br, 5, 5, runeC, 0.7f);
    // 胸口残刃/碎骨（前几战留下的痕迹）
    if (pid == BOSS_REN_3 || pid == BOSS_REN_4) {
        for (int i = 0; i < 6; i++) { float sx2 = -12 + i * 8.5f, sy2 = -58 + i * 4.6f + br; L(sx2, sy2, sx2 + 5, sy2 + 8, 0xFF5A6A, 1.4f, 0.75f); }
        L(-4, -50 + br, 8, -38 + br, runeC, 2.4f, 0.8f); glow_ell(cr, 2, -44 + br, 22, 14, runeC, 0.25f * alpha);
    }
    // 烛龙白焰（阶段2/4）
    if (pid == BOSS_REN_2 || pid == BOSS_REN_4) {
        for (int i = 0; i < 5; i++) {
            float fxp = 62 + i * 5.0f, fyp = -42 + (i % 2) * 2.0f;
            T(fxp - 3, fyp, fxp + 3, fyp, fxp + sinf(e.animT * 8 + i) * 2.0f, fyp - 8 - (i % 3) * 2.0f, 0xFFF6E0, 0.55f);
        }
    }
    cairo_restore(cr);
}

static void drawZhangSprite(cairo_t* cr, const Enemy& e, float x, float y, float alpha, float flash) {
    float dir=e.facing<0?-1:1;
    bool mirror=e.type==ET_ZHANG_MIRROR;
    if(mirror&&e.mirrorCount>0){
        for(int d:{-1,1}){
            float dx=17+5*sinf(e.animT*5);
            pixel::actor(cr,SP_ZHANG,x+d*dx,y-5,3,dir,e.animT,.2f*alpha);
        }
    }
    pixel::actor(cr,SP_ZHANG,x,y,3,dir,e.animT,alpha);
    cairo_save(cr);cairo_translate(cr,x,y);cairo_scale(cr,dir*3,3);
    if(alpha<1)cairo_push_group(cr);
    int up=e.act>=0&&e.actStep==0;
    pixel::sword({cr},6,-6,up?3:8,up?-12:-6,false,mirror?0x80cdeb:0xb2d2e3);
    rect(cr,-5,-5,2,3,0x17162a,alpha);
    rect(cr,-5,-4,2,1,0xc9d3c7,alpha);
    if(mirror)rect(cr,3,-11,2,1,0xffd775,alpha);
    if(alpha<1){cairo_pop_group_to_source(cr);cairo_paint_with_alpha(cr,alpha);}
    if(flash>.01f){col(cr,0xfffafa,alpha*flash);cairo_scale(cr,.5,.5);cairo_mask_surface(cr,pixel::pose(SP_ZHANG,0),-48,-58);}
    cairo_restore(cr);
}

static void drawOpticGuardSprite(cairo_t* cr, const Enemy& e, float x, float y, float alpha, float flash) {
    ell(cr, x, y + 1, 14, 4.5f, 0x05070A, 0.42f * alpha);
    cairo_save(cr); cairo_translate(cr, x, y); cairo_scale(cr, 1.35f * (e.facing >= 0 ? 1.0f : -1.0f), 1.35f);
    float bob = sinf(e.animT * 2.6f) * 0.5f; cairo_translate(cr, 0, bob);
    // 黑色长风衣与修长身形
    poly(cr, (const float[]){ -7.2f, 0, -6.2f, -24, -2.4f, -32, 4.2f, -32, 7.4f, -24, 8.6f, 0 }, 6, flash > 0.1f ? 0xFFFFFF : 0x0C1018, 0.98f * alpha);
    poly(cr, (const float[]){ -6.2f, -24, -2.4f, -32, 2.0f, -32, 0.6f, -12, -3.4f, -2 }, 5, flash > 0.1f ? 0xFFFFFF : 0x1C2634, 0.86f * alpha);
    for(int k=0;k<10;k++){
        float t=-33+roundf(sinf(e.animT*5-k*.57f)*k*.42f)+k*.65f;
        rect(cr,-5-2*k,t,3,5-k*.28f,0x80132b,alpha);
        rect(cr,-5-2*k,t,3,1,0xff4956,alpha);
    }
    for(int k=0;k<4;k++){
        rect(cr,-8+k,-30+k*3,11,3,0x263246,alpha);
        rect(cr,-8+k,-30+k*3,10,1,0x91a8bb,alpha);
        rect(cr,-6+k,-29+k*3,2,1,0xeda672,alpha);
    }
    // 腰带与红纹面巾
    rect(cr, -6.0f, -13.0f, 12.2f, 1.6f, 0x5A6472, 0.8f * alpha);
    ell(cr, 0.8f, -35.4f, 4.6f, 5.2f, flash > 0.1f ? 0xFFFFFF : 0x1A202A, 0.98f * alpha);
    rect(cr, -1.6f, -34.6f, 6.2f, 4.6f, 0x6A1624, 0.96f * alpha); rect(cr, 0.0f, -36.4f, 3.6f, 1.4f, 0xFFB0B0, 0.9f * alpha);
    // 纯黑细刃
    line(cr, 3.6f, -18.0f, 22.0f, -9.0f, 0x05070A, 3.2f, 0.96f * alpha);
    line(cr, 4.0f, -18.2f, 22.0f, -9.2f, 0x9FE8FF, 1.0f, 0.55f * alpha);
    line(cr, 2.4f, -20.2f, 6.2f, -15.4f, 0x2A3038, 2.6f, 0.9f * alpha);
    // 环绕镜片碎光
    for (int i = 0; i < 5; i++) { float a = e.animT * 1.6f + i * 1.256f; float px = cosf(a) * 18.0f, py = -20.0f + sinf(a) * 10.0f; tri(cr, px, py, px + 3.2f, py + 1.2f, px + 1.2f, py - 3.6f, i % 2 ? 0xD8F4FF : 0x7AC8F0, 0.62f * alpha); }
    if (flash <= 0.01f) glow_radial(cr, 4.0f, -35.0f, 10.0f, 0xFF3A4A, 0.38f * alpha);
    cairo_restore(cr);
}
static void drawBlindBeastSprite(cairo_t* cr, const Enemy& e, float x, float y, float alpha, float flash) {
    ell(cr, x, y + 3, 46, 13, 0x040506, 0.5f * alpha);
    cairo_save(cr); cairo_translate(cr, x, y); cairo_scale(cr, 1.55f * (e.facing >= 0 ? 1.0f : -1.0f), 1.55f);
    float bob = sinf(e.animT * 2.0f) * 0.9f; cairo_translate(cr, 0, bob);
    auto mc = [&](uint32_t c) -> uint32_t { return flash > 0.01f ? mixColor(c, 0xFFFFFF, clampf(flash, 0, 1) * 0.85f) : c; };
    auto al = [&](float a) { return clampf(alpha * a, 0, 1); };
    auto R = [&](float rx, float ry, float rw, float rh, uint32_t c, float a = 1.0f) { rect(cr, rx, ry, rw, rh, mc(c), al(a)); };
    auto L = [&](float x1, float y1, float x2, float y2, uint32_t c, float lw = 1.0f, float a = 1.0f) { line(cr, x1, y1, x2, y2, mc(c), lw, al(a)); };
    auto T = [&](float x1, float y1, float x2, float y2, float x3, float y3, uint32_t c, float a = 1.0f) { tri(cr, x1, y1, x2, y2, x3, y3, mc(c), al(a)); };
    auto P = [&](const float* p, int n, uint32_t c, float a = 1.0f) { poly(cr, p, n, mc(c), al(a)); };
    auto E = [&](float cx, float cy, float rx, float ry, uint32_t c, float a = 1.0f) { ell(cr, cx, cy, rx, ry, mc(c), al(a)); };
    uint32_t dark = flash > 0.1f ? 0xFFFFFF : 0x1A2226, mid = flash > 0.1f ? 0xFFFFFF : 0x2E3A3E, hi = flash > 0.1f ? 0xFFFFFF : 0x4A5A5E;
    // 巨兽宽厚躯干与黑鳞
    ell(cr, 0, -24, 24, 21, dark, 0.98f * alpha);
    P((const float[]){ -19, -34, -10, -44, 10, -44, 21, -34, 19, -16, 8, -8, -12, -9, -22, -20 }, 8, mid, 0.96f * alpha);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 5; c++) {
        float sx = -15.0f + c * 7.0f + (r % 2) * 3.2f, sy = -39.0f + r * 6.4f;
        P((const float[]){ sx, sy, sx + 6.0f, sy + 1.2f, sx + 4.0f, sy + 6.0f, sx - 0.8f, sy + 5.0f }, 4, (r + c) % 2 ? 0x3A4A50 : 0x273438, 0.94f * alpha);
    }
    for(int d:{-1,1})for(int n=0;n<4;n++){
        float u=d*(15-n*2),v=-39+n*5;
        T(u,v,u+d*15,v-8,u+d*7,v+6,0x151922);
        L(u,v,u+d*14,v-8,0x72828a,2);
        L(u,v+2,u+d*6,v-1,0xe2b475,1);
        R(u-1,v,2,2,0x9bafb2);
    }
    // 粗壮巨臂与骨刺
    R(-27, -34, 9, 25, dark, 0.98f * alpha); R(-29, -13, 12, 11, mid, 0.96f * alpha);
    R(18, -34, 9, 25, dark, 0.98f * alpha); R(18, -13, 12, 11, mid, 0.96f * alpha);
    for (int i = 0; i < 4; i++) { T(-27 + i * 3.4f, -32, -24 + i * 3.4f, -33, -26 + i * 3.4f, -41 - (i % 2) * 3, hi, 0.82f * alpha); T(18 + i * 2.8f, -32, 21 + i * 2.8f, -33, 20 + i * 2.8f, -40 - (i % 2) * 2, hi, 0.78f * alpha); }
    for (int k = 0; k < 4; k++) { line(cr, -27 + k * 3.0f, -5.0f, -31 + k * 4.0f, 5.0f, 0xD8D8D0, 1.8f, 0.86f * alpha); line(cr, 20 + k * 2.4f, -5.0f, 17 + k * 3.6f, 5.0f, 0xD8D8D0, 1.8f, 0.84f * alpha); }
    // 被骨板封死的双目与厚重头甲状头部
    ell(cr, 2, -45, 12, 10, dark, 0.99f * alpha);
    P((const float[]){ -10, -47, 2, -56, 14, -48, 12, -38, 0, -34, -10, -38 }, 6, mid, 0.98f * alpha);
    rect(cr, -7, -50, 18, 5, 0x151C1E, 0.95f * alpha); rect(cr, -5, -44, 14, 4, 0x101618, 0.90f * alpha);
    for (int i = 0; i < 3; i++) T(-8 + i * 6, -54, -2 + i * 6, -55, -5 + i * 6, -63 - (i % 2) * 2, hi, 0.82f * alpha);
    // 下颌与骨牙
    rect(cr, 0, -40, 10, 6, 0x1E282A, 0.95f * alpha);
    for (int i = 0; i < 3; i++) T(2 + i * 3, -36, 4 + i * 3, -36, 3 + i * 3, -31, 0xD8D4C0, 0.85f * alpha);
    // 铁链
    for (int i = 0; i < 6; i++) { ell_o(cr, -18 + i * 5.2f, -16 + i * 2.0f, 3.2f, 2.2f, 0x7A8288, 1.4f, 0.65f * alpha); }
    if (flash <= 0.01f) { glow_radial(cr, 0, -48, 18, 0xFFB070, 0.20f * alpha); }
    cairo_restore(cr);
}
static void drawZhangMirrorSprite(cairo_t* cr, const Enemy& e, float x, float y, float alpha, float flash) {
    drawZhangSprite(cr, e, x, y, alpha, flash);
    // 镜瞳：淡金镜面瞳与几何解析线
    float gx = x + (e.facing >= 0 ? 5.0f : -5.0f), gy = y - 31.0f;
    if (flash <= 0.2f) {
        glow_radial(cr, gx, gy, 13.0f, 0xFFD87A, 0.38f * alpha);
        for (int i = 0; i < 4; i++) { float a = e.animT * 0.8f + i * 1.57f; line(cr, gx, gy, gx + cosf(a) * 18.0f, gy + sinf(a) * 8.0f, 0xFFE8A8, 0.8f, 0.26f * alpha); }
        ell_o(cr, gx, gy, 9.0f, 5.0f, 0xFFE8A8, 0.9f, 0.36f * alpha);
    }
}
static void drawLinliSprite(cairo_t* cr, const Enemy& e, float x, float y, float alpha, float flash) {
    bool grid=e.phaseId==BOSS_LINLI_2;
    int dir=e.facing<0?-1:1;
    cairo_save(cr);cairo_translate(cr,x,y);cairo_scale(cr,dir,1);
    // Both encounters precede the injection. Recoil and arc span follow the live conductors.
    float power=grid?e.feeders/3.f:.78f;
    int f=e.act>=0&&e.actStep==0?8:e.act>=0?10:int(e.animT*2)&1;
    float sc=3.65f;
    for(int j=0;j<5;j++){
        float h=-22-j*7;
        float v=4*sinf(j*1.3f+e.animT*5);
        line(cr,-8,h,-31-power*9+v,h+6,0x181321,9,alpha);
        line(cr,-10,h,-32-power*9+v,h+6,0x3c3951,2,alpha);
    }
    cairo_save(cr);cairo_scale(cr,sc,sc);
    auto img=pixel::pose(SP_LIN,f);
    pixel::blit(cr,img,-24,-29,48,32,alpha);
    if(flash>.01f){col(cr,0xffffff,alpha*flash);cairo_save(cr);cairo_scale(cr,.5,.5);cairo_mask_surface(cr,img,-48,-58);cairo_restore(cr);}
    cairo_restore(cr);
    if(grid){
        for(int j=0;j<e.feeders;j++){
            float a=e.animT*3+j*2.0944f;
            float x0=cosf(a)*23,y0=-33+sinf(a)*24;
            float x1=x0*(1.2f+.38f*power),y1=y0-14;
            line(cr,x0,y0,x1,y1,0x4885ff,4,.72f*alpha);
            line(cr,x0,y0,x1,y1,0xd9ffff,1.5f,alpha);
            line(cr,x1,y1,x1-8,y1-8,0x84cdff,2,alpha);
        }
        glow_radial(cr,0,-25,58,0x397cff,power*.24f*alpha);
    }else{
        for(int j=0;j<12;j++){
            float a=j*.524f+e.animT*.8f;
            rect(cr,46*cosf(a),-28+41*sinf(a),2,3,0x9ad9fb,.65f*alpha);
        }
    }
    cairo_restore(cr);
}
// 霍燃的银尺同时作为攻击方向的提示。
static void drawHuo(cairo_t* cr, float x, float y, float scale, int dir, float tilt, float alpha) {
    cairo_save(cr); cairo_translate(cr,x,y); cairo_scale(cr,scale*dir,scale);
    pixel::actor(cr,SP_HUO,0,0,3,1,g.time,alpha);
    // Loose strips of the blindfold and a tuning scale along the weapon.
    for(int i=0;i<2;i++){
        float y0=-28+i*6;
        line(cr,-10,-31,-28,y0,0x293350,4,alpha);
        line(cr,-28,y0,-44,y0+5*sinf(g.time*6+i*2),0x61849e,2,alpha);
    }
    cairo_translate(cr,17,-14);cairo_rotate(cr,tilt);
    for(int d:{-1,1})for(int i=0;i<3;i++){
        float r=fmodf(g.sceneT*2+i*.33f,1);
        line(cr,d*(4+8*r),-34+12*r,d*(4+8*r),-6-r*9,0xbaefff,1,alpha*(1-r)*.8f);
    }
    rect(cr,-2,-36,5,48,0x7391AD,alpha); rect(cr,-2,-36,1,47,0xE9FFFF,alpha);
    for (int i=1;i<12;i++) rect(cr,-1,9-i*4,i%3 ? 1 : 3,1,0xD2F7FF,alpha);
    rect(cr,-3,-3,6,6,0xEAC6AE,alpha);
    cairo_restore(cr);
}
static void drawHound(cairo_t* cr, float x, float y, int dir, float t, float alpha, bool king, float flash) {
    cairo_save(cr); cairo_translate(cr,x,y); float k=king ? 2.55f : 0.92f;
    cairo_scale(cr,k*dir,k);
    uint32_t ink=mixColor(0x100F20,0xEED9FF,flash), edge=king ? 0xD64A57 : 0x7759AF;
    ell(cr,0,0,22,4,0x060613,alpha*0.65f);
    tri(cr,-10,-9,-28,-22,-16,-18,edge,alpha);
    for(int i=0;i<4;i++) {
        float a=(i<2 ? -11 : 9)+i%2*4;
        line(cr,a,-11,a+4*sinf(t*10+i*3.1f),-1,ink,4,alpha);
    }
    rect(cr,-14,-17,27,11,ink,alpha);
    tri(cr,-15,-16,9,-24,14,-10,ink,alpha);
    for(int i=0;i<5;i++) tri(cr,7-i*5,-18+i,1-i*5,-25+i*2,1-i*5,-16+i,edge,0.85f*alpha);
    tri(cr,8,-19,5,-31,17,-21,ink,alpha);
    rect(cr,8,-23,12,13,ink,alpha); rect(cr,16,-17,9,6,ink,alpha);
    rect(cr,14,-20,5,2,0xFFD663,alpha); rect(cr,19,-13,3,1,0xFCEACC,alpha);
    // 犬颌和脊甲。王座的残魂有三道系在胸甲上的红色束带。
    auto mark=[&](float u,float v,float w,float h,unsigned co){
        rect(cr,u,v,w,h,mixColor(co,0xfff4ec,flash),alpha);
    };
    mark(-11,-16,17,4,0x372742);mark(-8,-15,13,1,0x5c4869);
    mark(-13,-12,8,2,0x2e213f);mark(1,-14,7,5,0x4a3457);
    for(int j=0;j<3;j++){
        mark(-7+4*j,-16,1,5,0x151429);
        mark(3+j*2,-19+j*2,1,6,edge);
        mark(3+j*2,-19+j*2,1,1,0xffd2b6);
        mark(16+j*2,-14,1,1+(j==0),0xffe2c1);
    }
    mark(10,-22,7,2,0x4c3959);mark(9,-23,4,1,0x86688a);
    mark(12,-17,4,2,0x34273e);mark(16,-16,6,1,0x58405a);
    mark(18,-17,5,1,0x836277);mark(23,-17,2,1,0x9798b9);
    mark(15,-20,2,1,0xffffdc);mark(14,-21,5,1,edge);
    if(king) {
        for(int i=0;i<10;i++) {
            float a=i*0.628f+t*0.46f, u=25*cosf(a), v=-16+15*sinf(a);
            tri(cr,u,v,u+3,v-5,u+4,v+1,i%3 ? 0x70728E : edge,alpha);
        }
        glow_radial(cr,1,-14,10,0xFF203C,alpha*.62f);
        circ_o(cr,1,-14,5+0.8f*sinf(t*6),0xFFBF73,1,alpha);
        circ(cr,1,-14,2,0xFFEDCA,alpha);
    }
    cairo_restore(cr);
}

#include "attack_cues.h"
static void drawEnemyEntity(cairo_t* cr, const Enemy& e, float sx, float sy, float time) {
    (void)time;
    if (!e.alive && e.deathT > (e.boss ? 2.8f : 1.0f)) return;
    float alpha = 1.0f;
    if (!e.alive) alpha = clampf(1.0f - e.deathT / (e.boss ? 2.6f : 0.95f), 0.0f, 1.0f);
    float pop = 1.0f;
    if (e.spawnT > 0.0f) {
        float k = clampf(e.spawnT / 0.6f, 0, 1);
        alpha *= clampf(1.45f - k * 1.15f, 0.22f, 1.0f);
        // 召唤阵
        cairo_save(cr);
        float r = (e.boss ? 52.0f : e.radius * 2.2f) * k;
        col(cr, e.type == ET_TURRET ? 0xFFB050 : (e.boss ? 0xFF7A8A : 0x9A7AFF), 0.55f * (1.0f - k * 0.5f));
        cairo_set_line_width(cr, 1.6f);
        ell_o(cr, sx, sy, r + 6, (r + 6) * 0.36f, 0xFFFFFF, 1.6f, 0.55f);
        ell(cr, sx, sy, r + 3, (r + 3) * 0.34f, 0x1A1030, 0.32f);
        cairo_restore(cr);
    }
    if (e.boss && e.spawnT > 0) alpha *= clampf(1.35f - e.spawnT * 0.45f, 0.25f, 1.0f);
    float flash = clampf(std::max(e.hitFlashT * 6.0f, e.flash * 1.6f), 0.0f, 0.85f);
    if (!e.alive) flash = std::min(1.0f, e.deathT * 2.0f); // 死亡泛白
    if(e.phaseId==BOSS_HUO) {
        drawHuo(cr,sx,sy,1,e.facing,e.act==1 ? 0 : e.act==0 ? 1.57f : 0.55f,alpha);
        if(flash>0) glow_radial(cr,sx,sy-35,30,0xC4F8FF,flash);
        return;
    }
    if(e.phaseId==BOSS_REMNANT || (e.type==ET_DEADPOOL && e.variant==3)) {
        bool crouch = !e.boss && e.act==0;
        cairo_save(cr);
        cairo_translate(cr,sx,sy);
        if (crouch) cairo_scale(cr,1.1f,0.62f);
        drawHound(cr,0,0,e.facing,e.animT,alpha,e.boss,flash);
        cairo_restore(cr);
        return;
    }
    switch (e.type) {
        case ET_WYVERN: drawWyvernSprite(cr, e, sx, sy, alpha, flash); break;
        case ET_REN: drawRenSprite(cr, e, sx, sy, alpha, flash); break;
        case ET_ZHANG: drawZhangSprite(cr, e, sx, sy, alpha, flash); break;
        case ET_ZHANG_MIRROR: drawZhangMirrorSprite(cr, e, sx, sy, alpha, flash); break;
        case ET_OPTIC_GUARD: drawOpticGuardSprite(cr, e, sx, sy, alpha, flash); break;
        case ET_BLIND_BEAST: drawBlindBeastSprite(cr, e, sx, sy, alpha, flash); break;
        case ET_LINLI: drawLinliSprite(cr, e, sx, sy, alpha, flash); break;
        case ET_REDSCARF: drawEnemyHumanoid(cr, e, sx, sy, 0.96f, alpha, flash); break;
        case ET_POISON: drawEnemyHumanoid(cr, e, sx, sy, 1.06f, alpha, flash); break;
        case ET_TURRET: drawEnemyHumanoid(cr, e, sx, sy, 1.05f * pop, alpha, flash); break;
        case ET_HEAVY: drawEnemyHumanoid(cr, e, sx, sy, 1.0f, alpha, flash); break;
        default: drawEnemyHumanoid(cr, e, sx, sy, 1.0f, alpha, flash); break;
    }
    draw_attack_score(cr,e,sx,sy);
    if(e.alive&&!e.boss){
        if(e.state==1&&(e.type==ET_TURRET||e.type==ET_MERC)){
            bool gun=e.type==ET_TURRET;
            float base=gun?e.dirX:atan2f((e.aimY-e.y+6)/.78f,e.aimX-e.x);
            for(int i=0;i<(gun?e.actStep:e.variant==1?4:3);i++){
                float angle=base+(gun?.27f*(e.variant==1?1.5f-abs(3-i):3.f-i):
                    e.variant==1?(i<2?i-2:i-1)*.29f:(i-1)*.30f);
                float dx=cosf(angle),dy=sinf(angle)*.78f;
                for(int j=17;j<113;j+=10)line(cr,sx+j*dx,sy-6+j*dy,sx+(j+5)*dx,sy-6+(j+5)*dy,
                    0xffb755,gun&&i==e.actStep-1?2:1,gun&&i!=e.actStep-1?.39f:.86f);
            }
        }
        if(e.ward>0){
            for(int sign:{-1,1}){
                rect(cr,sx+sign*14-1,sy-21,2,11,0x86ebbf,.95f);
                rect(cr,sx+sign*12-1,sy-10,2,3,0xcdfcdf,.96f);
            }
        }
        if(e.stance==5){
            for(auto& a:g.enemies)if(a.id==e.wardId&&a.alive){
                for(int j=0;j<10;j++){
                    float t=fmodf(1.05f-e.prep+j*.1f,1.f);
                    rect(cr,sx+t*(a.x-e.x),sy-18+t*(a.y-e.y)-sinf(t*3.14159f)*10,3,2,0x8ffac5,.88f);
                }
            }
        }else if(e.stance==1){
            float x=sx+e.aimX-e.x,y=sy+e.aimY-e.y;
            for(int k:{-1,1}){
                float u=-e.dirY*12*k,v=e.dirX*12*k;
                line(cr,sx+u,sy+v,x+u,y+v,0xff8f6c,1,.78f);
                line(cr,x+u-e.dirX*12,y+v-e.dirY*12,x,y,0xffdf87,2,1);
            }
        }else if(e.stance>=3){
            bool shield=e.guard>0;
            float angle=atan2f(e.dirY,e.dirX),r=e.stance==7?72:shield?63:49,arc=shield?1.31f:1.07f;
            int color=e.stance==7?0xff5454:shield?0xffc867:0xff7869;
            for(int i=-12;i<=12;i++){
                float a=angle+arc*i/12;
                rect(cr,sx+roundf(r*cosf(a)),sy+roundf(r*sinf(a)),3,2,color,.85f);
                if(shield)rect(cr,sx+roundf(18*cosf(a)),sy-13+roundf(15*sinf(a)),3,6,0xa3d8ef,.97f);
            }
            float t=1-e.prep/(shield?.92f:.47f);
            line(cr,sx,sy,sx+r*e.dirX*t,sy+r*e.dirY*t,color,2,.86f);
        }
        if(e.stance&&e.stance!=2){
            rect(cr,sx-10,sy-45,20,3,0x192330,1);
            rect(cr,sx-10,sy-45,20*std::min(1.f,e.prep/.92f),2,0xffdc99,1);
        }
    }
    // 状态标识：灼烧火苗 / 眩晕星 / 标记
    if (e.alive && e.spawnT <= 0.0f) {
        if (e.burnT > 0.0f) {
            for (int i = 0; i < 2; i++) {
                float fx = sx + sinf(e.animT * 9.0f + i * 2.1f) * e.radius * 0.6f, fy = sy - 12.0f - i * 6.0f - fmodf(e.animT * 22.0f + i * 5.0f, 10.0f);
                tri(cr, fx - 2.2f, fy + 5.0f, fx + 2.2f, fy + 5.0f, fx + sinf(e.animT * 13 + i) * 1.5f, fy - 3.0f, i == 0 ? 0xFF9A3C : 0xFFD070, 0.85f);
            }
        }
        if (e.stunT > 0.0f) {
            for (int i = 0; i < 3; i++) {
                float a = e.animT * 5.0f + i * 2.094f; float sxp = sx + cosf(a) * 12.0f, syp = sy - (e.boss ? 80.0f : e.radius + 24.0f) + sinf(a) * 3.0f;
                rect(cr, sxp - 1.6f, syp - 1.6f, 3.2f, 3.2f, 0xFFE27A, 0.9f);
            }
        }
    }
}

// ============================ 背景合成 / 场景氛围 ============================
static float playBgOffset() { return -(clampf(g.camX, 336.0f, 384.0f) - 336.0f); }
static void paintBg(cairo_t* cr, int scene, float offset) {
    if (scene < 0 || scene >= SC_COUNT || !g_bg[scene]) return;
    cairo_save(cr);
    cairo_set_source_surface(cr, g_bg[scene], floorf(offset), 0);
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST);
    cairo_paint(cr); cairo_restore(cr);
}
static void drawRainLines(cairo_t* cr, float t, int count, float speed, float alpha) {
    for (int i = 0; i < count; i++) {
        float seed = (float)i * 37.71f;
        float x = fmodf(seed * 1.31f - t * speed * 0.24f + 2000.0f, 540.0f) - 30.0f;
        float y = fmodf(seed * 2.17f + t * speed + 2000.0f, 400.0f) - 24.0f;
        float len = 8.0f + (i % 4) * 2.6f;
        line(cr, x, y, x - len * 0.34f, y + len, (i % 5 == 0) ? 0xD8ECFF : 0x9CC4F0, 1.0f, alpha * (0.45f + (i % 3) * 0.2f));
    }
}
static void ell_arc(cairo_t* cr, float cx, float cy, float rx, float ry, float a0, float a1, uint32_t c, float lw, float alpha) {
    cairo_save(cr); cairo_translate(cr, cx, cy); cairo_scale(cr, rx, ry);
    col(cr, c, alpha); cairo_set_line_width(cr, lw / std::max(1.0f, std::min(rx, ry)));
    cairo_arc(cr, 0, 0, 1, a0, a1); cairo_restore(cr); cairo_stroke(cr);
}
static void drawSceneAtmosphere(cairo_t* cr, int scene, float t, float off, bool play) {
    (void)play;
    switch (scene) {
        case SC_PROLOGUE: {
            float f1 = 0.26f + 0.10f * sinf(t * 7.1f), f2 = 0.22f + 0.10f * sinf(t * 9.3f + 1.7f);
            glow_ell(cr, 238 + off, 118, 74, 48, 0xFF7A2A, f1); glow_ell(cr, 318 + off, 142, 58, 42, 0xFF8A2A, f2); glow_ell(cr, 266 + off, 166, 130, 55, 0xFF6A2A, 0.13f + 0.04f * sinf(t * 5.2f));
            for (int i = 0; i < 7; i++) { float fx = 238 + off + (i - 3) * 13.0f + sinf(t * 8.0f + i) * 3.0f; float fh = 18 + (i % 3) * 10 + sinf(t * 11.0f + i * 1.7f) * 5.0f; tri(cr, fx - 5, 122, fx + 5, 122, fx + sinf(t * 9.0f + i) * 4.0f, 122 - fh, i % 2 == 0 ? 0xFF8A2E : 0xFFB04A, 0.55f); }
            float lt = fmodf(t + 1.2f, 8.7f);
            if (lt < 0.24f) {
                float a = 1.0f - lt / 0.24f;
                rect(cr, 0, 0, 480, 360, 0xC8D8FF, 0.20f * a);
                col(cr, 0xE8F0FF, 0.8f * a); cairo_set_line_width(cr, 2.0f);
                cairo_move_to(cr, 116 + off, 0); cairo_line_to(cr, 104 + off, 30); cairo_line_to(cr, 122 + off, 36); cairo_line_to(cr, 98 + off, 74); cairo_line_to(cr, 112 + off, 78); cairo_line_to(cr, 86 + off, 124); cairo_stroke(cr);
            }
            drawRainLines(cr, t, 34, 470.0f, 0.40f);
            for (int i = 0; i < 10; i++) { float ex = fmodf(i * 61.3f + t * (8 + i % 3 * 5), 480.0f); float ey = 140.0f - fmodf(t * (16 + i % 4 * 7) + i * 33.0f, 150.0f); rect(cr, ex, ey, 1.6f, 1.6f, 0xFFB050, 0.5f + 0.3f * sinf(t * 6 + i)); }
            break;
        }
        case SC_CLUB: {
            float s = 0.09f + 0.035f * sinf(t * 0.8f);
            for (int i = 0; i < 4; i++) poly(cr, (const float[]){ 120 + i * 86 + off, 30, 150 + i * 86 + off, 30, 86 + i * 70 + off, 252, 34 + i * 70 + off, 252 }, 4, 0xFFE2A8, s);
            glow_radial(cr, 412 + off, 66, 58, 0xFFF2D0, 0.45f + 0.08f * sinf(t * 0.9f));
            for (int i = 0; i < 18; i++) { float dx = fmodf(i * 79.1f + t * (4 + i % 3), 400.0f) + 70 + off; float dy = 50 + fmodf(i * 53.3f + t * (2 + (i % 3)), 240.0f); rect(cr, dx, dy, 1.4f, 1.4f, 0xFFE8C0, 0.28f + 0.22f * sinf(t * 1.3f + i)); }
            break;
        }
        case SC_GARAGE: {
            float flick = sinf(t * 33.0f) > 0.93f ? 0.35f : 1.0f;
            for (int i = 0; i < 4; i++) { float lx = 86 + i * 132 + off; glow_radial(cr, lx, 44, 60, 0x9FE4FF, 0.20f * flick); rect(cr, lx - 30, 41, 60, 2, 0xE8F8FF, 0.5f * flick); }
            glow_radial(cr, 300 + off, 178, 70, 0x5AD8FF, 0.25f + 0.08f * sinf(t * 3.0f));
            for (int i = 0; i < 4; i++) rect(cr, 281 + i * 15 + off, 148 + (int)(fmodf(t * 24 + i * 3, 7)) * 8, 7, 1.4f, 0x6FE8FF, 0.55f);
            break;
        }
        case SC_FACTORY: {
            float lt = fmodf(t + 2.6f, 7.8f);
            if (lt < 0.22f) {
                float a = 1.0f - lt / 0.22f; rect(cr, 0, 0, 480, 360, 0xC8DCFF, 0.22f * a);
                col(cr, 0xE8F0FF, 0.85f * a); cairo_set_line_width(cr, 2.2f);
                cairo_move_to(cr, 88 + off, 0); cairo_line_to(cr, 74 + off, 34); cairo_line_to(cr, 92 + off, 36); cairo_line_to(cr, 68 + off, 78); cairo_line_to(cr, 84 + off, 78); cairo_line_to(cr, 58 + off, 128); cairo_stroke(cr);
            }
            float pulse = 0.55f + 0.4f * sinf(t * 2.4f);
            glow_radial(cr, 137 + off, 30, 16, 0xFF3A2A, 0.55f * pulse); glow_radial(cr, 462 + off, 48, 16, 0xFF3A2A, 0.55f * pulse); glow_radial(cr, 324 + off, 22, 16, 0xFF3A2A, 0.5f * pulse);
            glow_radial(cr, 326 + off, 82, 46, 0xFF8A3A, 0.22f + 0.10f * sinf(t * 5.0f));
            glow_ell(cr, 264 + off, 236, 180, 36, 0xFF7A2A, 0.10f + 0.03f * sinf(t * 4.0f));
            drawRainLines(cr, t, 40, 520.0f, 0.45f);
            break;
        }
        case SC_TUNNEL: {
            float pulse = 0.45f + 0.35f * sinf(t * 3.6f);
            for (int j = 0; j < 3; j++) { float y = 44 + j * 22; glow_radial(cr, 264 + off - 34 + j * 14, y + 16, 34, 0xFF3A2A, 0.32f * pulse); }
            rect(cr, 258 + off, 238, 12, 3, 0xFF4A3A, 0.35f * pulse);
            for (int s = 0; s < 2; s++) for (int k = 0; k < 3; k++) {
                float ex = (s == 0 ? 88 : 392) + (k - 1) * (s == 0 ? -6 : 6) + off, ey = 118 + k * 26;
                float bl = 0.5f + 0.5f * sinf(t * 5.0f + k * 1.7f + s);
                glow_radial(cr, ex, ey, 12, 0xFF3A2A, 0.25f + 0.35f * bl);
            }
            for (int i = 0; i < 8; i++) { float hx = fmodf(i * 67.0f + off + 200, 480.0f); ell(cr, hx, 270 + (i % 3) * 22, 24, 5, 0x9AA8C0, 0.035f + 0.02f * sinf(t + i)); }
            break;
        }
        case SC_HALL: {
            for (int i = 0; i < 4; i++) { float lx = 88 + i * 118 + off; float fl = (i == 2 && sinf(t * 21.0f) > 0.82f) ? 0.45f : 1.0f; glow_radial(cr, lx, 86, 48, 0xFFC870, 0.24f * fl); poly(cr, (const float[]){ lx - 10, 82, lx + 10, 82, lx + 46, 238, lx - 46, 238 }, 4, 0xFFC870, 0.04f * fl); }
            for (int i = 0; i < 14; i++) { float dx = fmodf(i * 71.0f + t * 7.0f, 460.0f) + 10 + off; float dy = 100 + fmodf(i * 43.0f + t * 5.0f, 220.0f); rect(cr, dx, dy, 1.4f, 1.4f, 0xFFE0A8, 0.2f + 0.15f * sinf(t * 1.5f + i)); }
            break;
        }
        case SC_GATE: {
            float pul = 0.55f + 0.3f * sinf(t * 2.6f);
            int runes[6][2] = { {188, 96}, {340, 96}, {188, 188}, {340, 188}, {232, 74}, {296, 74} };
            for (int i = 0; i < 6; i++) { float rx = runes[i][0] + off, ry = (float)runes[i][1]; glow_radial(cr, rx, ry, 22, 0x7DE3D8, 0.38f * pul); rect(cr, rx - 4, ry - 4, 8, 8, 0xD8FFF8, 0.25f * pul); }
            glow_radial(cr, 264 + off, 142, 42, 0x7DE3D8, 0.25f * pul);
            glow_ell(cr, 264 + off, 304, 140, 38, 0x7DE3D8, 0.07f * pul);
            for (int i = 0; i < 8; i++) { float a = i * 0.7854f + t * 0.25f; float rx = 264 + off + cosf(a) * 116, ry = 304 + sinf(a) * 32; rect(cr, rx - 1.4f, ry - 1.4f, 2.8f, 2.8f, 0xB8FFF4, 0.35f + 0.3f * pul); }
            break;
        }
        case SC_FURNACE: {
            float fl = 0.42f + 0.12f * sinf(t * 6.5f) + 0.05f * sinf(t * 15.0f);
            glow_radial(cr, 367 + off, 170, 120, 0xFF7A24, fl * 0.65f);
            glow_ell(cr, 300 + off, 234, 190, 36, 0xFF8A2A, fl * 0.6f);
            for (int i = 0; i < 5; i++) { float lx = 106 + i * 61.0f + off; float fh = 12 + 8 * sinf(t * 7 + i * 1.3f); tri(cr, lx - 5, 200, lx + 5, 200, lx + sinf(t * 9 + i) * 2, 200 - fh, i % 2 ? 0xFFB050 : 0xFF7A2A, 0.5f); }
            for (int i = 0; i < 26; i++) { float ex = fmodf(i * 47.1f + sinf(t * 1.3f + i) * 18.0f + 600, 480.0f); float ey = 250.0f - fmodf(t * (22 + i % 5 * 12) + i * 29.0f, 240.0f); rect(cr, ex, ey, 1.6f + (i % 2) * 0.8f, 1.6f + (i % 2) * 0.8f, i % 3 == 0 ? 0xFFE08A : 0xFF8A3C, 0.5f + 0.3f * sinf(t * 8 + i)); }
            break;
        }
        case SC_ABYSS: {
            float pul = 0.5f + 0.3f * sinf(t * 1.9f);
            for (int s = 0; s < 2; s++) for (int i = 0; i < 4; i++) {
                float cx = (s == 0 ? 38 + i * 12 : 490 - i * 11) + off, cy = 160 + (i % 3) * 22;
                glow_radial(cr, cx, cy, 24, s == 0 ? 0x9A5AFF : 0x7A4AD8, 0.26f * pul);
            }
            glow_radial(cr, 264 + off, 178, 80, 0xB88CFF, 0.16f + 0.08f * sinf(t * 2.2f));
            for (int i = 0; i < 4; i++) {
                float ex = ((i < 2) ? (78 + i * 24) : (418 + (i - 2) * 24)) + off, ey = (i < 2) ? 96 : 112;
                float bl = powf(std::max(0.0f, sinf(t * 0.7f + i * 1.9f)), 6.0f);
                glow_radial(cr, ex, ey, 12, 0xFFD060, 0.25f + 0.55f * bl); rect(cr, ex - 2, ey - 1, 4, 2, 0xFFE890, 0.25f + 0.65f * bl);
            }
            for (int i = 0; i < 9; i++) { float fx = fmodf(t * (5 + i % 3 * 3) + i * 70.0f, 560.0f) - 40 + off; ell(cr, fx, 250 + (i % 4) * 20, 50 + (i % 3) * 16, 9 + (i % 2) * 4, 0x6A4AB0, 0.045f); }
            for (int i = 0; i < 16; i++) { float px = fmodf(i * 83.0f + sinf(t * 0.8f + i) * 26.0f, 480.0f); float py = 330.0f - fmodf(t * (8 + i % 4 * 5) + i * 41.0f, 280.0f); rect(cr, px, py, 1.5f, 1.5f, i % 3 == 0 ? 0xFFD070 : 0xB890FF, 0.3f + 0.3f * sinf(t * 2 + i)); }
            break;
        }
        case SC_DAWN: {
            float pul = 0.5f + 0.1f * sinf(t * 0.9f);
            glow_radial(cr, 360 + off, 116, 120, 0xFFE8B0, pul * 0.7f);
            for (int i = 0; i < 6; i++) { float off2 = -150 + i * 52 + sinf(t * 0.4f + i) * 12.0f; poly(cr, (const float[]){ 360 + off, 116, 386 + off, 116, 360 + off + off2 - 66, 260, 360 + off + off2 - 122, 260 }, 4, 0xFFE8B0, 0.08f + 0.03f * sinf(t * 1.2f + i)); }
            for (int i = 0; i < 12; i++) { float sx = fmodf(i * 59.0f + t * 6, 460.0f) + 10; float sy = 180.0f - fmodf(t * 5.0f + i * 19.0f, 100.0f); rect(cr, sx, sy, 1.5f, 1.5f, 0xFFF6D8, 0.35f + 0.3f * sinf(t * 2 + i)); }
            glow_ell(cr, 388 + off, 314, 56, 8, 0xFFF0C8, 0.25f + 0.08f * sinf(t * 3.1f)); glow_ell(cr, 152 + off, 288, 46, 7, 0xFFE2B0, 0.22f + 0.07f * sinf(t * 2.6f + 1));
            break;
        }
        case SC_CEMETERY: {
            glow_radial(cr, 408 + off, 72, 92, 0xFFF0C8, 0.42f + 0.08f * sinf(t * 0.8f));
            for (int i = 0; i < 5; i++) { float drift = sinf(t * 0.35f + i) * 10.0f; poly(cr, (const float[]){ 408 + off, 72, 432 + off, 72, 300 + i * 40 + off + drift, 300, 222 + i * 40 + off + drift, 300 }, 4, 0xFFF0C0, 0.055f + 0.02f * sinf(t * 0.9f + i)); }
            float gl = powf(std::max(0.0f, sinf(t * 2.2f)), 4.0f);
            glow_radial(cr, 178 + off, 144, 18, 0xFFE0A0, 0.22f + 0.45f * gl);
            for (int i = 0; i < 5; i++) { float lx = fmodf(t * (14 + i * 4) + i * 70.0f, 560.0f) - 40 + off; float ly = 80 + fmodf(t * (12 + i * 5) + i * 33.0f, 260.0f); ell(cr, lx, ly, 3.5f, 1.8f, i % 2 ? 0xE8A840 : 0xD0703A, 0.55f); ell_o(cr, lx, ly, 3.5f, 1.8f, 0x8A4A20, 0.7f, 0.35f); }
            break;
        }
        case SC_DRAGON_BRIDGE:
        case SC_IRON_ALLEY: {
            for (int i = 0; i < 42; i++) {
                float x = fmodf(i * 53.7f - t * 120.0f + 4000.0f, 560.0f) - 20.0f;
                float y = fmodf(i * 37.1f + t * 380.0f + 4000.0f, 420.0f) - 20.0f;
                line(cr, x, y, x - 5.0f, y + 14.0f, 0xB8D4F0, 1.0f, 0.16f + 0.06f * (i % 3));
            }
            glow_radial(cr, 264 + off, 152, 40, 0xFFC478, 0.16f + 0.04f * sinf(t * 2.2f));
            break;
        }
        case SC_KARST_MARKET: {
            for (int i = 0; i < 18; i++) glow_radial(cr, 40 + i * 27 + off, 160 + (i % 4) * 26, 20, i % 3 == 0 ? 0xFFC060 : 0x8AE0B0, 0.10f + 0.05f * sinf(t * 2.0f + i));
            for (int i = 0; i < 14; i++) { float x = fmodf(i * 67.0f + t * 5.0f, 500.0f) + off, y = 100 + fmodf(i * 43.0f + t * 3.0f, 210.0f); rect(cr, x, y, 1.4f, 1.4f, 0xD8FFE0, 0.16f + 0.1f * sinf(t * 1.5f + i)); }
            break;
        }
        case SC_HALF_MOUNTAIN: {
            glow_radial(cr, 309 + off, 120, 66, 0x9FD8FF, 0.16f + 0.04f * sinf(t * 1.3f));
            glow_radial(cr, 361 + off, 130, 42, 0xFF5A6A, 0.10f + 0.03f * sinf(t * 1.7f + 1));
            for (int i = 0; i < 16; i++) { float x = 20 + fmodf(i * 71.0f + t * 4.0f, 480.0f) + off; float y = 40 + fmodf(i * 37.0f + t * 3.0f, 170.0f); rect(cr, x, y, 1.5f, 1.5f, 0xE8F2FF, 0.25f + 0.18f * sinf(t * 1.6f + i)); }
            break;
        }
        case SC_TOWER_LIGHT_25: {
            glow_radial(cr, 264 + off, 70, 150, 0xFFFFFF, 0.20f + 0.04f * sinf(t * 1.2f));
            for (int i = 0; i < 8; i++) {
                float a = 0.5f + sinf(t * 1.7f + i * 1.1f) * 0.22f;
                float x1 = 150 + (i * 19) % 100 + off, y1 = 122 + (i * 13) % 104;
                float x2 = 388 - (i * 23) % 100 + off, y2 = 124 + ((i * 37) + 52) % 104;
                line(cr, x1, y1, x2, y2, i % 2 ? 0xFF3A5A : 0xA85AFF, 1.1f, 0.16f + 0.18f * (0.5f + 0.5f * sinf(t * 2.1f + i)));
            }
            break;
        }
        case SC_TOWER_LIGHT_28:
        case SC_TOWER_LIGHT_32: {
            glow_radial(cr, 264 + off, 116, 160, 0xFFFFFF, 0.18f + 0.05f * sinf(t * 0.9f));
            for (int i = 0; i < 12; i++) {
                float x = 50 + fmodf(i * 77.0f + t * 14.0f, 420.0f) + off, y = 90 + (i * 37) % 200;
                rect(cr, x, y, 1.6f, 1.6f, i % 3 ? 0xFFFFFF : 0x9FE8FF, 0.25f + 0.20f * sinf(t * 2.4f + i));
            }
            if (scene == SC_TOWER_LIGHT_32) {
                for (int i = 0; i < 6; i++) { float a = i * 1.047f + t * 0.35f; line(cr, 264 + off, 180, 264 + off + cosf(a) * 220, 180 + sinf(a) * 130, 0xFFFFFF, 1.2f, 0.10f + 0.08f * sinf(t * 1.6f + i)); }
            }
            break;
        }
        case SC_TOWER_DARK_11:
        case SC_TOWER_DARK_22:
        case SC_TOWER_DARK_34: {
            for (int i = 0; i < 4; i++) glow_radial(cr, 70 + i * 126 + off, 62 + (i % 2) * 12, 34, 0xFF3A2A, 0.16f + 0.10f * powf(std::max(0.0f, sinf(t * 1.8f + i * 1.6f)), 3.0f));
            for (int i = 0; i < 22; i++) { float x = fmodf(i * 59.0f + t * (6.0f + i % 3 * 3.0f), 480.0f) + off, y = 90 + fmodf(i * 41.0f + t * 5.0f, 230.0f); rect(cr, x, y, 1.5f, 1.5f, scene == SC_TOWER_DARK_22 ? 0x8AFFC0 : 0xFF9A8A, 0.10f + 0.12f * sinf(t * 1.7f + i)); }
            if (scene == SC_TOWER_DARK_22) for (int i = 0; i < 5; i++) ell(cr, 80 + i * 86 + off + sinf(t * 0.4f + i) * 12, 255 + (i % 2) * 22, 76, 18, 0x9AB8A8, 0.045f + 0.02f * sinf(t * 1.1f + i));
            break;
        }
        case SC_SKYBRIDGE: {
            float pul = 0.5f + 0.3f * sinf(t * 1.5f);
            glow_radial(cr, 110 + off, 170, 110, 0x9FE8FF, 0.10f * pul);
            glow_radial(cr, 430 + off, 170, 110, 0x2A3440, 0.18f * pul);
            glow_radial(cr, 264 + off, 188, 70, 0x9FE8FF, 0.10f + 0.06f * sinf(t * 2.0f));
            for (int i = 0; i < 14; i++) { float x = 160 + fmodf(i * 71.0f + t * 9.0f, 280.0f) + off, y = 150 + (i * 29) % 120; rect(cr, x, y, 1.4f, 1.4f, 0xD8F4FF, 0.15f + 0.12f * sinf(t * 2.2f + i)); }
            break;
        }
        case SC_MANOR_CELLAR: {
            for (int i = 0; i < 4; i++) glow_radial(cr, 92 + i * 96 + off, 84 + (i % 2) * 14, 34, 0xFFC060, 0.15f + 0.06f * sinf(t * 3.1f + i) + 0.04f * sinf(t * 17.0f + i * 2.3f));
            for (int i = 0; i < 12; i++) { float x = fmodf(i * 83.0f + t * 3.0f, 470.0f) + off, y = 100 + (i * 47) % 210; rect(cr, x, y, 1.4f, 1.4f, 0xFFE0A0, 0.14f + 0.1f * sinf(t * 1.3f + i)); }
            break;
        }
        case SC_MANOR_CAVE: {
            for (int i = 0; i < 4; i++) glow_radial(cr, 82 + i * 122 + off, 62 + (i % 2) * 12, 62, 0xD8F0F0, 0.16f + 0.04f * sinf(t * 2.2f + i * 1.4f));
            for (int i = 0; i < 5; i++) ell(cr, 46 + i * 92 + off + sinf(t * 0.35f + i) * 14, 300 + (i % 2) * 18, 76, 14, 0xB8D8E0, 0.06f + 0.025f * sinf(t * 1.0f + i));
            break;
        }
        case SC_PINE_HELIPAD: {
            for (int i = 0; i < 5; i++) glow_radial(cr, 36 + i * 26 + off, 218 + (i % 2) * 12, 44, 0xFF5A1A, 0.22f + 0.10f * sinf(t * 6.5f + i));
            glow_radial(cr, 250 + off, 226, 70, 0xFFF0C0, 0.12f + 0.05f * sinf(t * 4.0f));
            for (int i = 0; i < 32; i++) { float x = fmodf(i * 59.7f - t * 44.0f + 4000.0f, 548.0f) - 10 + off, y = fmodf(i * 37.3f + t * 42.0f + 4000.0f, 380.0f) - 10; rect(cr, x, y, 1.8f, 1.6f, i % 3 ? 0xE8F2FF : 0xFFB070, 0.18f + 0.12f * sinf(t * 1.7f + i)); }
            break;
        }
        case SC_H145_CABIN: {
            glow_radial(cr, 264 + off, 26, 100, 0xFF4A4A, 0.10f + 0.03f * sinf(t * 2.0f));
            for (int i = 0; i < 3; i++) { float x = 42 + i * 164; for (int k = 0; k < 8; k++) { float sx = x + 6 + fmodf(k * 19.0f + t * 26.0f, 106.0f), sy = 78 + 4 + fmodf(k * 13.0f + t * 17.0f, 74.0f); rect(cr, sx + off, sy, 1.5f, 1.5f, 0xE8F4FF, 0.22f + 0.14f * sinf(t * 2.5f + k)); } }
            break;
        }
        case SC_GLACIER_GATE: {
            glow_radial(cr, 264 + off, 190, 110, 0x4A9AE0, 0.16f + 0.05f * sinf(t * 1.4f));
            for (int i = 0; i < 46; i++) { float x = fmodf(i * 59.1f - t * 86.0f + 4000.0f, 560.0f) - 20 + off; float y = fmodf(i * 41.7f + t * 70.0f + 4000.0f, 390.0f) - 10; line(cr, x, y, x - 7.0f, y + 4.0f, 0xE8F4FF, 1.0f, 0.17f + 0.08f * (i % 3)); }
            if (sinf(t * 0.9f) > 0.93f) glow_radial(cr, 264 + off, 100, 180, 0xB8F4FF, 0.18f);
            break;
        }
        case SC_GLACIER_ICE: {
            float pul = 0.5f + 0.25f * sinf(t * 1.9f);
            glow_radial(cr, 264 + off, 190, 70, 0xFF7A4A, 0.22f * pul + 0.10f);
            glow_radial(cr, 264 + off, 310, 130, 0x4A9AE0, 0.12f + 0.05f * pul);
            for (int i = 0; i < 24; i++) { float x = 20 + fmodf(i * 67.0f + t * 8.0f, 470.0f) + off, y = 80 + fmodf(i * 43.0f + t * 6.0f, 240.0f); rect(cr, x, y, 1.5f, 1.5f, i % 3 ? 0xD8F4FF : 0xFFB070, 0.16f + 0.12f * sinf(t * 2.0f + i)); }
            break;
        }
        default: break;
    }
    (void)play;
}

// ============================ 地面区域 / 领域 ============================
static void flame_tongue(cairo_t* cr, float x, float y, float w, float h, uint32_t outer, uint32_t inner, float seed) {
    float sway = sinf(g.time * 8.0f + seed) * w * 0.35f;
    tri(cr, x - w, y, x + w, y, x + sway, y - h, outer, 0.75f);
    tri(cr, x - w * 0.58f, y, x + w * 0.58f, y, x + sway * 0.6f, y - h * 0.64f, inner, 0.85f);
    tri(cr, x - w * 0.25f, y, x + w * 0.25f, y, x + sway * 0.25f, y - h * 0.34f, 0xFFFBE8, 0.7f);
}
static void drawZonesFloor(cairo_t* cr, float camX, float time,const std::vector<Zone>& zones=g.zones) {
    for (auto& z : zones) {
        if (z.dead || z.kind == ZK_HOLO_DRONE) continue;
        float sx = z.x - camX, sy = z.y;
        float fade = clampf(std::min(z.age * 3.5f, (z.kind == ZK_FIRE_RAIN) ? 1.0f : z.ttl * 2.2f), 0.0f, 1.0f);
        if (z.kind == ZK_WIND_EYE || z.kind == ZK_FIRESTORM) {
            bool fire = z.kind == ZK_FIRESTORM;
            float rx = z.radius, ry = z.radius * 0.44f;
            glow_ell(cr, sx, sy, rx * 1.05f, ry * 1.05f, fire ? 0xFF7A2A : 0x7DE3D8, (fire ? 0.30f : 0.20f) * fade);
            if (fire) glow_ell(cr, sx, sy, rx * 0.65f, ry * 0.65f, 0xFFE0A0, 0.22f * fade);
            ell_arc(cr,sx,sy,rx,ry,0,6.283f,fire?0xffaf60:pixel::cyan,1.8f,.61f*fade);
            pixel::vortex(cr,sx,sy,rx,time,fade,fire);
        } else if (z.kind == ZK_FIRE) {
            float rx = z.radius, ry = z.radius * 0.42f;
            glow_ell(cr, sx, sy, rx * 1.05f, ry * 1.1f, 0xFF7A2A, 0.26f * fade);
            ell_o(cr, sx, sy, rx * 0.92f, ry * 0.92f, 0xFFB050, 1.4f, 0.35f * fade);
            int n = std::max(3, (int)(z.radius / 16.0f));
            for (int k = 0; k < n; k++) { float a = k * 6.28318f / n + 0.4f * sinf(time * 1.2f + k); float fxp = sx + cosf(a) * rx * 0.66f, fyp = sy + sinf(a) * ry * 0.66f + 2; flame_tongue(cr, fxp, fyp, 5 + (k % 3) * 2, 14 + 9 * fabsf(sinf(time * 8 + k * 1.7f)) + (k % 3) * 4, 0xFF7A2A, 0xFFD060, k + 2); }
            for (int k = 0; k < 4; k++) { float a = k * 1.57f + time * 2.3f; float fx2 = sx + cosf(a) * rx * 0.34f, fy2 = sy + sinf(a) * ry * 0.34f; rect(cr, fx2, fy2, 2.0f, 2.0f, 0xFFE08A, 0.6f * fade); }
        } else if (z.kind == ZK_GRAVITY) {
            float rx = z.radius, ry = z.radius * 0.44f;
            glow_ell(cr, sx, sy, rx * 1.1f, ry * 1.15f, 0xB88CFF, 0.18f * fade);
            ell(cr, sx, sy, rx * 0.7f, ry * 0.7f, 0x1A0E2E, 0.38f * fade);
            for (int k = 0; k < 4; k++) {
                float ph = fmodf(time * 0.75f + k * 0.25f, 1.0f);
                float rr = rx * (1.0f - ph * 0.72f);
                ell_arc(cr, sx, sy, rr, rr * 0.44f, 0, 6.283f, k % 2 ? 0xD8B8FF : 0x9A6AFF, 2.2f, (0.25f + 0.5f * (1.0f - ph)) * fade);
            }
            for (int k = 0; k < 8; k++) { float a = k * 0.7854f + time * 0.3f; float x1 = sx + cosf(a) * rx * 0.94f, y1 = sy + sinf(a) * ry * 0.94f, x2 = sx + cosf(a) * rx * 0.62f, y2 = sy + sinf(a) * ry * 0.62f; line(cr, x1, y1, x2, y2, 0xD8B8FF, 1.3f, 0.35f * fade); rect(cr, x2 - 1.8f, y2 - 1.8f, 3.6f, 3.6f, 0xFFE0A0, 0.65f * fade); }
            for (int k = 0; k < 4; k++) { float a = time * 0.9f + k * 1.57f; float px = sx + cosf(a) * rx * 0.5f, py = sy + sinf(a) * ry * 0.5f; rect(cr, px, py - 4, 2.2f, 2.2f, 0xFFFFFF, 0.45f * fade); }
        } else if (z.kind == ZK_FIRE_RAIN) {
            float rx = z.radius, ry = z.radius * 0.43f;
            float urgency = clampf(1.0f - z.delay / 1.1f, 0.0f, 1.0f);
            float pul = 0.55f + 0.45f * sinf(time * (9.0f + urgency * 13.0f));
            ell(cr, sx, sy, rx, ry, 0xFF5A2A, 0.10f + 0.14f * urgency);
            ell_arc(cr, sx, sy, rx, ry, 0, 6.283f, 0xFF7A4A, 2.4f, (0.45f + 0.4f * pul) * fade);
            ell_arc(cr, sx, sy, rx * 0.68f, ry * 0.68f, 0, 6.283f, 0xFFB060, 1.4f, (0.3f + 0.3f * pul) * fade);
            float shrink = rx * (0.25f + 0.7f * (1.0f - urgency));
            ell_arc(cr, sx, sy, shrink, shrink * 0.43f, -time * 4.0f, -time * 4.0f + 4.4f, 0xFFE0A0, 1.8f, 0.65f * fade);
            line(cr, sx - rx, sy, sx - rx + 10, sy, 0xFF9A6A, 1.8f, 0.7f * fade); line(cr, sx + rx, sy, sx + rx - 10, sy, 0xFF9A6A, 1.8f, 0.7f * fade);
            line(cr, sx, sy - ry, sx, sy - ry + 6, 0xFF9A6A, 1.8f, 0.7f * fade); line(cr, sx, sy + ry, sx, sy + ry - 6, 0xFF9A6A, 1.8f, 0.7f * fade);
            // 下落火球前兆
            float fallY = sy - 130.0f + 130.0f * urgency;
            glow_radial(cr, sx, fallY + 10, 16, 0xFF9A4A, 0.5f * urgency * fade);
            circ(cr, sx, fallY + 10, 3.0f + 2.0f * urgency, 0xFFE0A0, 0.8f * fade);
        } else if (z.kind == ZK_BURNING_GROUND) {
            float rx = z.radius, ry = z.radius * 0.42f;
            glow_ell(cr, sx, sy, rx, ry, 0xFFF0D0, 0.18f * fade);
            ell_arc(cr, sx, sy, rx * 0.9f, ry * 0.9f, 0, 6.283f, 0xFFE0A0, 1.4f, 0.35f * fade);
            for (int k = 0; k < 7; k++) { float px = sx + sinf(k * 2.0f + z.id) * rx * 0.6f; float fh = 10 + 10 * fabsf(sinf(time * 8.0f + k * 1.3f + z.id)); flame_tongue(cr, px, sy + (k % 3 - 1) * 4.0f, 4 + (k % 2) * 2, fh, 0xFFD890, 0xFFF8E8, k + z.id); }
        } else if (z.kind == ZK_BRONZE_SLAM) {
            ell_arc(cr, sx, sy, z.radius, z.radius * 0.42f, 0, 6.283f, 0xFFD38A, 2.4f, 0.5f * fade);
        }
    }
}
static void drawZonesAir(cairo_t* cr, float camX, float time,const std::vector<Zone>& zones=g.zones) {
    for (auto& z : zones) {
        if (z.dead || z.kind != ZK_HOLO_DRONE) continue;
        float sx = z.x - camX, sy = z.y - 46.0f + sinf(time * 3.0f + z.id) * 2.5f;
        float fade = clampf(std::min(z.age * 4.0f, z.ttl * 2.0f), 0.0f, 1.0f);
        // 悬停无人机
        glow_radial(cr, sx, sy, 20, 0x5AD8FF, 0.45f * fade);
        rect(cr, sx - 8, sy - 3, 16, 6, 0x1A2A3A); rect(cr, sx - 6, sy - 5, 12, 3, 0x2E5A78);
        rect(cr, sx - 5, sy - 1, 6, 2, 0x6FE8FF, 0.85f); rect(cr, sx + 3, sy - 1, 3, 2, 0xFFFFFF, 0.7f);
        line(cr, sx - 7, sy - 5, sx - 12, sy - 8, 0x6FE8FF, 1.2f, 0.65f * fade); line(cr, sx + 7, sy - 5, sx + 12, sy - 8, 0x6FE8FF, 1.2f, 0.65f * fade);
        circ(cr, sx, sy + 3, 2.0f, 0x6FE8FF, 0.85f * fade); glow_radial(cr, sx, sy + 3, 8, 0x6FE8FF, 0.5f * fade);
        // 投影
        ell(cr, sx, z.y, 10, 3.2f, 0x05060A, 0.3f * fade);
        // 数据环
        ell_arc(cr, sx, sy, 13, 5, time * 5.0f, time * 5.0f + 3.6f, 0x6FE8FF, 1.2f, 0.4f * fade);
    }
}

// ============================ 弹幕 ============================
// 直线飞行的风刃/火光/数据刃（沿速度方向拉长的楔形刀片，不做圆弧）
static void drawStraightBladeShot(cairo_t* cr, float sx, float sy, float ang, float len, float wide, uint32_t color, uint32_t hi, bool fire, bool wind, bool data, float p_spin, float time) {
    float beat=.33f+.07f*sinf(p_spin+time*23);
    if(fire||wind){
        float r=.68f*len;
        pixel::sweep(cr,fire?pixel::Cinder:pixel::Gale,sx-(r-6)*cosf(ang),sy-(r-6)*sinf(ang),r,ang,1,beat,1.12f);
        return;
    }
    cairo_save(cr);cairo_translate(cr,sx,sy);cairo_rotate(cr,ang);
    pixel::shard(cr,-len*.52f,0,len*.84f,0,wide*.72f,0x0f1c41);
    pixel::shard(cr,-len*.49f,0,len*.75f,0,wide*.51f,color);
    pixel::shard(cr,-len*.39f,0,len*.6f,0,wide*.23f,hi);
    if(data)for(int i=-1;i<=1;i++){
        float offset=-len*(.54f+fmodf(15*beat+i+2.f,1.5f)*.19f);
        rect(cr,offset,i*5,6,2,i?hi:color,.93f);
    }
    cairo_restore(cr);
}

static void drawProjectilePixel(cairo_t* cr, const Projectile& p, float camX, float time) {
    if (p.dead) return;
    if (p.delay > 0.0f) {
        float sx = p.x - camX, sy = p.y;
        glow_radial(cr, sx, sy, 26, 0xFF6A7A, 0.35f); ell_arc(cr, sx, sy, 26, 12, 0, 6.283f, 0xFF7A8A, 2.0f, 0.55f);
        for (int i = 0; i < 3; i++) { float a = time * 6.0f + i * 2.094f; rect(cr, sx + cosf(a) * 18 - 1.5f, sy + sinf(a) * 8 - 1.5f, 3, 3, 0xFFE0A0, 0.8f); }
        return;
    }
    float sx = p.x - camX, sy = p.y - 15.0f;
    if(p.suspended){
        for(int i=-1;i<=1;i+=2) {
            pixel::shard(cr,sx-4*i,sy,8*i,13*i,3,0x69ebff,.88f);
            rect(cr,sx+i*11,sy-6,2,12,0xc8fbff);
        }
    }
    float ang = atan2f(p.vy, p.vx); if (p.angle != 0.0f && p.angle != ang) ang = p.angle; else ang = atan2f(p.vy, p.vx);
    float alpha = 1.0f;
    switch (p.kind) {
        case PK_WIND_CRESCENT: {
            if(p.sonarBlade) circ_o(cr,sx,sy,13+3*sinf(time*18),0xADF5FF,1.6f,0.85f);
            drawStraightBladeShot(cr, sx, sy, ang, 44.0f, 10.0f, 0x6FD8F4, 0xC8F8FF, false, true, false, p.spin, time);
            break;
        }
        case PK_SLASH_WAVE: case PK_CLAW_ARC: {
            drawStraightBladeShot(cr, sx, sy, ang, 38.0f, 8.0f, (uint32_t)p.color, lighter(p.color, 0.55f), false, false, false, p.spin, time);
            break;
        }
        case PK_FIRE_CRESCENT: {
            drawStraightBladeShot(cr, sx, sy, ang, 52.0f, 14.0f, 0xFF7A24, 0xFFE08A, true, false, false, p.spin, time);
            break;
        }
        case PK_BASKETBALL: {
            bool pure = g.stageIdx>=ALLEY && p.hero==H_LPY;
            bool gold = !pure && (p.color == 0xFFD36B || p.color == 0);
            uint32_t main = (p.color == 0xC08AFF) ? 0x9A6AFF : 0xD8903C;
            uint32_t lineC = (p.color == 0xC08AFF) ? 0xFFD36B : 0x2A1A12;
            if(pure) { main=0x11192C; lineC=0x96E0F0; }
            glow_radial(cr, sx, sy, p.radius * 2.6f, pure ? 0xA7FFFF : (p.color == 0xC08AFF) ? 0xB88CFF : 0xFFD36B, 0.45f);
            circ(cr, sx, sy, p.radius + 0.5f, 0x1A1410); circ(cr, sx, sy, p.radius - 1.2f, main);
            circ(cr, sx - 2, sy - 2, p.radius * 0.45f, pure ? 0x3D576C : (p.color == 0xC08AFF) ? 0xC8A8FF : 0xFFB860, 0.75f);
            cairo_save(cr); cairo_translate(cr, sx, sy); cairo_rotate(cr, p.spin);
            col(cr, lineC, 0.9f); cairo_set_line_width(cr, 1.3f); cairo_move_to(cr, -(p.radius - 1), 0); cairo_line_to(cr, p.radius - 1, 0); cairo_move_to(cr, 0, -(p.radius - 1)); cairo_line_to(cr, 0, p.radius - 1); cairo_stroke(cr);
            cairo_arc(cr, -(p.radius + 3), 0, p.radius * 0.9f, -0.85f, 0.85f); cairo_stroke(cr); cairo_arc(cr, p.radius + 3, 0, p.radius * 0.9f, 3.14f - 0.85f, 3.14f + 0.85f); cairo_stroke(cr);
            if (gold) cairo_arc(cr, 0, 0, p.radius * 0.55f, 0, 6.283f), cairo_stroke(cr);
            cairo_restore(cr);
            line(cr, sx - cosf(ang) * (p.radius + 18), sy - sinf(ang) * (p.radius + 18), sx - cosf(ang) * (p.radius + 5), sy - sinf(ang) * (p.radius + 5), p.color, 2.0f, 0.35f);
            cairo_save(cr); cairo_translate(cr, sx, sy); cairo_rotate(cr, ang);
            col(cr, p.color, 0.30f); cairo_set_line_width(cr, 7.0f); cairo_arc(cr, -p.radius - 4, 0, p.radius + 4, -1.0f, 1.0f); cairo_stroke(cr);
            col(cr, lighter(p.color, 0.45f), 0.92f); cairo_set_line_width(cr, 3.0f); cairo_arc(cr, -p.radius - 4, 0, p.radius + 4, -0.9f, 0.9f); cairo_stroke(cr);
            col(cr, 0xFFFFFF, 0.78f); cairo_set_line_width(cr, 1.3f); cairo_arc(cr, -p.radius - 4, 0, p.radius + 4, -0.62f, 0.62f); cairo_stroke(cr);
            cairo_restore(cr);
            break;
        }
        case PK_WIND_BLADE: {
            drawStraightBladeShot(cr, sx, sy, ang + p.spin * 0.15f, 38.0f, 9.0f, 0x5AC8E8, 0xC8FFF6, false, true, false, p.spin, time);
            break;
        }
        case PK_DATA_BOLT: {
            drawStraightBladeShot(cr, sx, sy, ang, 36.0f, 7.0f, 0x3AA8FF, 0xF0FFFF, false, false, true, p.spin, time);
            break;
        }
        case PK_EMBER: {
            drawStraightBladeShot(cr, sx, sy, ang, 40.0f, 9.5f, 0xFF7A2E, 0xFFE08A, true, false, false, p.spin, time);
            break;
        }
        case PK_PLAYER_HOMING: {
            // 审判棱晶：菱形晶体 + 折射光线，不再是圆球
            glow_radial(cr, sx, sy, 24, (uint32_t)p.color, 0.45f);
            cairo_save(cr); cairo_translate(cr, sx, sy); cairo_rotate(cr, time * 4.5f + p.id * 0.7f);
            float rr2 = p.radius + 2.0f;
            poly(cr, (const float[]){ 0, -rr2 * 1.35f, rr2 * 0.82f, 0, 0, rr2 * 1.35f, -rr2 * 0.82f, 0 }, 4, (uint32_t)p.color, 0.92f);
            poly(cr, (const float[]){ 0, -rr2 * 0.85f, rr2 * 0.48f, 0, 0, rr2 * 0.85f, -rr2 * 0.48f, 0 }, 4, 0xFFF8E0, 0.92f);
            line(cr, 0, -rr2 * 1.7f, 0, rr2 * 1.7f, 0xFFFFFF, 1.3f, 0.45f);
            line(cr, -rr2 * 1.1f, 0, rr2 * 1.1f, 0, (uint32_t)p.color, 1.1f, 0.55f);
            cairo_restore(cr);
            break;
        }
        case PK_BLOOD_BLADE: {
            glow_radial(cr, sx, sy, 16, 0xFF5A6A, 0.5f);
            cairo_save(cr); cairo_translate(cr, sx, sy); cairo_rotate(cr, p.spin * 2.2f);
            poly(cr, (const float[]){ -11, 0, -2, -4.0f, 10, 0, -2, 4.0f }, 4, 0x2A0E18); poly(cr, (const float[]){ -8, -0.8f, -1, -2.6f, 8, -0.4f, -1, 0.8f }, 4, 0xFF5A6A, 0.95f);
            line(cr, 2, -0.6f, 8.5f, -0.2f, 0xFFFFFF, 1.1f, 0.9f); line(cr, -10, 0, -19, sinf(p.spin * 3) * 2.4f, 0xFF5A6A, 1.6f, 0.45f);
            cairo_restore(cr); break;
        }
        case PK_HOLO_BEAM: {
            glow_radial(cr, sx, sy, 18, 0x6FE8FF, 0.45f);
            line(cr, sx - cosf(ang) * 16, sy - sinf(ang) * 16, sx + cosf(ang) * 4, sy + sinf(ang) * 4, 0x6FE8FF, 3.5f, 0.65f);
            line(cr, sx - cosf(ang) * 10, sy - sinf(ang) * 10, sx + cosf(ang) * 3, sy + sinf(ang) * 3, 0xFFFFFF, 1.6f, 0.95f);
            rect(cr, sx - 2, sy - 2, 4, 4, 0xE8FFFF, 0.95f); break;
        }
        case PK_ENEMY_ORB: {
            circ(cr, sx, sy, p.radius * 1.9f, (uint32_t)p.color, 0.18f);
            circ(cr, sx, sy, p.radius + 1.2f, lighter(p.color, 0.35f), 0.72f); circ(cr, sx, sy, p.radius, (uint32_t)p.color, 1.0f); circ(cr, sx, sy, p.radius * 0.58f, 0xFFFFFF, 0.92f);
            circ(cr, sx - 1.2f, sy - 1.2f, p.radius * 0.28f, 0xFFFFFF, 0.95f);
            break;
        }
        case PK_ENEMY_FIRE: {
            glow_radial(cr, sx, sy, p.radius * 3.0f, 0xFF7A2A, 0.5f);
            for (int i = 0; i < 4; i++) { float a = ang + 3.14159f + (i - 1.5f) * 0.35f; float bx = sx + cosf(a) * (p.radius + 4 + (i % 2) * 4), by = sy + sinf(a) * (p.radius + 4 + (i % 2) * 4); tri(cr, sx, sy - 2, sx, sy + 2, bx, by, 0xFF7A2A, 0.5f); }
            circ(cr, sx, sy, p.radius, 0xFF6A2A); circ(cr, sx, sy, p.radius * 0.72f, 0xFFA040); circ(cr, sx, sy, p.radius * 0.38f, 0xFFF6C8, 0.95f);
            break;
        }
        case PK_ENEMY_BULLET: {
            circ(cr, sx, sy, p.radius * 1.75f, (uint32_t)p.color, 0.20f);
            line(cr, sx - cosf(ang) * 11, sy - sinf(ang) * 11, sx + cosf(ang) * 4, sy + sinf(ang) * 4, (uint32_t)p.color, 2.0f, 0.65f);
            circ(cr, sx, sy, p.radius, 0xFFF8D8); circ(cr, sx, sy, p.radius * 0.55f, 0xFFFFFF);
            break;
        }
        case PK_ENEMY_SNIPER: {
            float len = 36.0f;
            line(cr, sx - cosf(ang) * len, sy - sinf(ang) * len, sx + cosf(ang) * 8, sy + sinf(ang) * 8, 0xFF4A4A, 2.6f, 0.45f);
            line(cr, sx - cosf(ang) * len, sy - sinf(ang) * len, sx + cosf(ang) * 8, sy + sinf(ang) * 8, 0xFFD0C0, 1.3f, 0.95f);
            glow_radial(cr, sx, sy, 12, 0xFF5A4A, 0.6f); circ(cr, sx, sy, 2.4f, 0xFFFFFF);
            break;
        }
        case PK_ENEMY_SPEAR: {
            glow_radial(cr, sx, sy, 18, 0xFF4A5A, 0.45f);
            cairo_save(cr); cairo_translate(cr, sx, sy); cairo_rotate(cr, ang);
            line(cr, -30, 0, -6, 0, 0xFF4A6A, 2.0f, 0.45f);
            poly(cr, (const float[]){ 16, 0, 2, -4.2f, -12, -1.4f, -12, 1.4f, 2, 4.2f }, 5, 0x2A1020);
            poly(cr, (const float[]){ 16, 0, 4, -2.6f, -6, -0.8f, -6, 0.8f, 4, 2.6f }, 5, 0xFF5A6A, 0.95f);
            line(cr, 2, 0, 14, 0, 0xFFFFFF, 1.2f, 0.9f); line(cr, 0, -3.4f, -8, -5.8f, 0xFFB07A, 1.4f, 0.7f); line(cr, 0, 3.4f, -8, 5.8f, 0xFFB07A, 1.4f, 0.7f);
            cairo_restore(cr); break;
        }
        case PK_ENEMY_GUNGNIR: {
            glow_radial(cr, sx, sy, 30, 0xFFD070, 0.55f);
            cairo_save(cr); cairo_translate(cr, sx, sy); cairo_rotate(cr, ang);
            line(cr, -44, 0, -10, 0, 0xB88CFF, 3.0f, 0.5f);
            poly(cr, (const float[]){ 24, 0, 4, -5.5f, -16, -2, -16, 2, 4, 5.5f }, 5, 0x3A2050);
            poly(cr, (const float[]){ 24, 0, 6, -3.2f, -8, -1.2f, -8, 1.2f, 6, 3.2f }, 5, 0xFFD070, 0.95f);
            line(cr, 4, 0, 22, 0, 0xFFFFFF, 1.6f, 0.95f);
            cairo_restore(cr); break;
        }
        default: {
            glow_radial(cr, sx, sy, p.radius * 2.4f, (uint32_t)p.color, 0.5f);
            circ(cr, sx, sy, p.radius, (uint32_t)p.color); circ(cr, sx, sy, p.radius * 0.5f, 0xFFFFFF, 0.9f);
            break;
        }
    }
    (void)alpha;
}

// ============================ 游戏内特效实体 ============================
// 直线刀光：沿技能方向挥出的楔形剑刃轨迹与速度线，彻底替代以角色为中心的圆弧/圆圈
static void drawSlashArc(cairo_t* cr, float x, float y, float radius, float angle, float arc, int dir, float p, uint32_t color, bool fire, bool wind, float scale = 1.0f) {
    pixel::sweep(cr,fire?pixel::Cinder:wind?pixel::Gale:pixel::Steel,x,y,radius*scale,angle,dir,p,clampf(arc*.4f,.46f,1.1f));
}
static void drawFxEntityPixel(cairo_t* cr, const Fx& f, float camX, float time) {
    if (f.kind == FXK_NONE || f.kind == FXK_AFTERIMAGE) return;
    float p = clampf(f.t / std::max(0.01f, f.life), 0.0f, 1.0f);
    float sx = f.x - camX;
    auto groundArc = [&](float cx, float cy, float rx, float lw, uint32_t c, float a) { ell_arc(cr, cx, cy, std::max(0.5f, rx), std::max(0.2f, rx * 0.42f), 0, 6.28318f, c, lw, a); };
    switch (f.kind) {
        case FXK_SLASH: case FXK_WIND_SLASH: case FXK_FIRE_SLASH: {
            auto blade=f.kind==FXK_FIRE_SLASH?pixel::Cinder:f.hero==H_CSJ?pixel::Claw:
                f.hero==H_HZX?pixel::Tide:f.kind==FXK_WIND_SLASH?pixel::Gale:pixel::Steel;
            pixel::sweep(cr,blade,sx,f.y-16,f.radius,f.angle,f.a<0?-1:1,p,clampf(f.arc*.4f,.5f,1.f));
            break;
        }
        case FXK_RING: {
            float e = easeOut(p);
            float rx = std::max(6.0f, f.radius * (0.2f + 0.8f * e));
            float fade = powf(1.0f - p, 1.1f);
            glow_ell(cr, sx, f.y, rx, rx * 0.44f, f.color, 0.15f * fade);
            groundArc(sx, f.y, rx, 4.0f, f.color, 0.32f * fade);
            groundArc(sx, f.y, rx, 2.0f, lighter(f.color, 0.45f), 0.85f * fade);
            groundArc(sx, f.y, rx * 0.92f, 1.0f, 0xFFFFFF, 0.7f * fade);
            break;
        }
        case FXK_STOMP_RING: {
            float e = easeOut(p);
            float rx = f.radius * (0.25f + 0.75f * e);
            float fade = powf(1.0f - p, 1.0f);
            glow_ell(cr, sx, f.y, rx, rx * 0.44f, f.color, 0.28f * fade);
            groundArc(sx, f.y, rx, 6.0f, f.color, 0.65f * fade); groundArc(sx, f.y, rx, 2.0f, 0xFFFFFF, 0.85f * fade);
            groundArc(sx, f.y, rx * 0.7f, 3.0f, f.color, 0.4f * fade);
            for (int i = 0; i < 12; i++) { float a = i * 0.5236f + 0.2f; float r0 = rx * 0.55f, r1 = rx * (0.9f + 0.15f * sinf(i * 2.3f)); line(cr, sx + cosf(a) * r0, f.y + sinf(a) * r0 * 0.44f, sx + cosf(a) * r1, f.y + sinf(a) * r1 * 0.44f, i % 2 ? 0xFFE0A0 : f.color, 1.6f, 0.7f * fade); }
            for (int i = 0; i < 10; i++) { float a = i * 0.628f + 0.4f; float rr = rx * (0.5f + p * 0.6f); float dx = sx + cosf(a) * rr, dy = f.y + sinf(a) * rr * 0.42f - 10 * p; rect(cr, dx, dy, 2.5f, 2.5f, f.color, 0.55f * fade); }
            break;
        }
        case FXK_BURST: {
            float cy = f.y - (f.z > 0 ? f.z * 0.5f : 10.0f);
            float fade = powf(1.0f - p, 1.3f);
            float r = f.radius * (0.35f + 0.75f * easeOut(p));
            glow_radial(cr, sx, cy, r * 1.25f, f.color, 0.55f * fade);
            glow_radial(cr, sx, cy, r * 0.6f, 0xFFFFFF, 0.55f * fade);
            circ(cr, sx, cy, std::max(1.0f, r * 0.2f * (1 - p)), 0xFFFFFF, 0.85f * fade);
            for (int i = 0; i < 12; i++) {
                float a = i * 0.5236f + (i % 2) * 0.2f + f.x * 0.01f; float len = r * (0.85f + 0.35f * sinf(i * 2.7f + 1.0f));
                line(cr, sx + cosf(a) * r * 0.15f, cy + sinf(a) * r * 0.15f, sx + cosf(a) * len, cy + sinf(a) * len, i % 3 == 0 ? 0xFFFFFF : lighter(f.color, 0.35f), i % 2 ? 2.4f : 1.5f, 0.7f * fade);
            }
            if (f.radius > 60.0f) { groundArc(sx, f.y, f.radius * (0.4f + 0.7f * easeOut(p)), 3.0f, f.color, 0.5f * fade); }
            break;
        }
        case FXK_BEAM: {
            float x1 = sx, y1 = f.y - 10.0f, x2 = f.x2 - camX, y2 = f.y2 - 10.0f;
            float fade = powf(1.0f - p, 0.75f);
            float w = f.radius * (0.9f + 0.2f * sinf(time * 27.0f + f.x));
            line(cr, x1, y1, x2, y2, f.color, w * 1.9f, 0.18f * fade);
            line(cr, x1, y1, x2, y2, f.color, w, 0.85f * fade);
            line(cr, x1, y1, x2, y2, lighter(f.color, 0.65f), w * 0.46f, 0.95f * fade);
            line(cr, x1, y1, x2, y2, 0xFFFFFF, std::max(1.2f, w * 0.18f), 0.95f * fade);
            float dx = x2 - x1, dy = y2 - y1; float len = std::max(1.0f, sqrtf(dx * dx + dy * dy)); float ux = dx / len, uy = dy / len;
            for (int i = 0; i < 4; i++) { float t = fmodf(p * 1.6f + i * 0.27f, 1.0f); float px = x1 + dx * t, py = y1 + dy * t; glow_radial(cr, px, py, w * 1.1f, 0xFFFFFF, 0.35f * fade); circ(cr, px, py, std::max(1.0f, w * 0.12f), 0xFFFFFF, 0.7f * fade); }
            if (w > 8.0f) { for (int i = 0; i < 6; i++) { float t = (i + 0.5f) / 6.0f; float j1 = sinf(i * 2.3f + t * 31.0f + f.x), j2 = cosf(i * 1.7f + t * 27.0f + f.y); float px = x1 + dx * t + uy * j1 * 12.0f, py = y1 + dy * t - ux * j2 * 12.0f; line(cr, px, py, px + ux * 18, py + uy * 18, f.color, 1.4f, 0.5f * fade); } }
            break;
        }
        case FXK_LINE_WARN: {
            float x1 = sx, y1 = f.y - 8.0f, x2 = f.x2 - camX, y2 = f.y2 - 8.0f;
            float pul = 0.55f + 0.45f * sinf(time * 16.0f);
            float intens = 0.25f + 0.55f * p;
            float dx = x2 - x1, dy = y2 - y1; float len = std::max(1.0f, sqrtf(dx * dx + dy * dy)); float ux = dx / len, uy = dy / len; float nx = -uy, ny = ux;
            float w = std::max(2.0f, f.radius);
            tri(cr, x1 + nx * w * 0.5f, y1 + ny * w * 0.5f, x1 - nx * w * 0.5f, y1 - ny * w * 0.5f, x2, y2, f.color, 0.07f + 0.13f * intens);
            line(cr, x1 + nx * w * 0.5f, y1 + ny * w * 0.5f, x2 + nx * w * 0.5f, y2 + ny * w * 0.5f, f.color, 1.2f, 0.35f + 0.35f * pul);
            line(cr, x1 - nx * w * 0.5f, y1 - ny * w * 0.5f, x2 - nx * w * 0.5f, y2 - ny * w * 0.5f, f.color, 1.2f, 0.35f + 0.35f * pul);
            // 流动警示虚线
            float dash = 14.0f; float off = fmodf(time * 60.0f, dash * 2.0f);
            col(cr, f.color, 0.45f + 0.45f * pul); cairo_set_line_width(cr, 2.2f); cairo_set_dash(cr, (const double[]){ 9.0, 7.0 }, 2, off);
            cairo_move_to(cr, x1, y1); cairo_line_to(cr, x2, y2); cairo_stroke(cr); cairo_set_dash(cr, nullptr, 0, 0);
            // 中点警示角标
            float mx = (x1 + x2) * 0.5f, my = (y1 + y2) * 0.5f;
            tri(cr, mx - ux * 7, my - uy * 7, mx + nx * 5, my + ny * 5, mx - nx * 5, my - ny * 5, lighter(f.color, 0.4f), 0.75f);
            break;
        }
        case FXK_CIRCLE_WARN: {
            float rx = f.radius, ry = f.radius * 0.43f;
            float pul = 0.5f + 0.5f * sinf(time * 14.0f);
            ell(cr, sx, f.y, rx, ry, f.color, 0.07f + 0.11f * p);
            ell_arc(cr, sx, f.y, rx, ry, 0, 6.28318f, f.color, 2.4f, 0.45f + 0.45f * pul);
            ell_arc(cr, sx, f.y, rx * 0.93f, ry * 0.93f, 0, 6.28318f, lighter(f.color, 0.35f), 1.2f, 0.35f + 0.3f * p);
            for (int i = 0; i < 4; i++) { float a = time * 1.3f + i * 1.5708f; float px = sx + cosf(a) * rx, py = f.y + sinf(a) * ry; line(cr, px - 4, py, px + 4, py, 0xFFFFFF, 1.4f, 0.7f); line(cr, px, py - 3, px, py + 3, 0xFFFFFF, 1.4f, 0.7f); }
            ell_arc(cr, sx, f.y, rx * (0.22f + 0.55f * (1 - p)), ry * (0.22f + 0.55f * (1 - p)), 0, 6.28318f, f.color, 1.6f, 0.55f);
            break;
        }
        case FXK_LIGHTNING: {
            float fade = 1.0f - p;
            float x1 = sx, y1 = f.y - 10, x2 = f.x2 - camX, y2 = f.y2 - 10;
            for (int pass = 0; pass < 2; pass++) {
                float ox = pass == 0 ? 0.0f : sinf(time * 41.0f + f.x) * 4.0f;
                cairo_save(cr); cairo_move_to(cr, x1, y1);
                for (int i = 1; i < 8; i++) { float t = (float)i / 8.0f; float nx = 0; if (i < 7) nx = sinf(i * 2.7f + f.x + time * 31.0f) * 11.0f * (pass == 0 ? 1.0f : 0.6f) + ox; cairo_line_to(cr, lerpf(x1, x2, t) + nx, lerpf(y1, y2, t) + cosf(i * 1.9f + time * 23.0f) * 7.0f); }
                cairo_line_to(cr, x2, y2);
                col(cr, f.color, (pass == 0 ? 0.35f : 0.95f) * fade); cairo_set_line_width(cr, pass == 0 ? 5.0f : 1.8f); cairo_stroke(cr);
                if (pass == 1) { col(cr, 0xFFFFFF, 0.9f * fade); cairo_set_line_width(cr, 0.9f); cairo_stroke(cr); }
                cairo_restore(cr);
            }
            glow_radial(cr, x1, y1, 20, f.color, 0.45f * fade); glow_radial(cr, x2, y2, 20, f.color, 0.45f * fade);
            break;
        }
        case FXK_TEXT: {
            float fade = powf(clampf(1.0f - p, 0.0f, 1.0f), 0.6f);
            if (p < 0.08f) fade *= p / 0.08f;
            float rise = easeOut(p) * 20.0f;
            float sz = clampf(f.radius, 12.0f, 30.0f);
            float tw = 0, th = 0; text_size(cr, f.text, sz, 800, -1, -1, 1, tw, th);
            float tx = sx - tw * 0.5f, ty = f.y - 40.0f - sz - rise + (1.0f - easeOut(std::min(1.0f, p * 5.0f))) * 10.0f;
            draw_text_stroked(cr, f.text, sx, ty, sz, f.color, 0x060812, 3.2f, fade * 0.92f, 800, 1);
            (void)tx; (void)th;
            break;
        }
        case FXK_PILLAR: {
            float fade = powf(1.0f - p, 0.8f);
            float w = f.radius * (0.85f + 0.2f * sinf(time * 21.0f));
            float topY = f.y - 230.0f - 30.0f * p;
            glow_radial(cr, sx, f.y - 30.0f, f.radius * 1.25f, f.color, 0.5f * fade);
            rect(cr, sx - w * 0.9f, topY, w * 1.8f, f.y - topY, f.color, 0.16f * fade);
            rect(cr, sx - w * 0.55f, topY, w * 1.1f, f.y - topY, f.color, 0.45f * fade);
            rect(cr, sx - w * 0.24f, topY, w * 0.48f, f.y - topY, lighter(f.color, 0.65f), 0.78f * fade);
            rect(cr, sx - w * 0.08f, topY, w * 0.16f, f.y - topY, 0xFFFFFF, 0.85f * fade);
            glow_ell(cr, sx, f.y, f.radius * 1.4f, f.radius * 0.5f, f.color, 0.4f * fade);
            for (int i = 0; i < 8; i++) { float t = fmodf(p + i * 0.13f, 1.0f); float px = sx + sinf(i * 2.4f + time * 3) * w * 0.8f; float py = lerpf(f.y, topY, t); rect(cr, px - 1.5f, py - 3, 3.0f, 7.0f, 0xFFF8E8, 0.6f * fade); }
            break;
        }
        case FXK_DATA_GLYPH: {
            float fade = 1.0f - p;
            float rx = f.radius * (0.35f + 0.65f * easeOut(p));
            glow_ell(cr, sx, f.y, rx, rx * 0.42f, 0x5AD8FF, 0.22f * fade);
            ell_arc(cr, sx, f.y, rx, rx * 0.42f, 0, 6.28318f, 0x5AD8FF, 2.2f, 0.65f * fade);
            ell_arc(cr, sx, f.y, rx * 0.75f, rx * 0.31f, 0, 6.28318f, 0xB8F4FF, 1.4f, 0.55f * fade);
            ell_arc(cr, sx, f.y - 20, rx * 0.9f, rx * 0.38f, 0, 6.28318f, 0x5AD8FF, 1.4f, 0.5f * fade);
            for (int i = 0; i < 16; i++) {
                float a = i * 0.3927f + time * 0.8f; float rr = rx * (0.55f + 0.35f * sinf(i * 1.7f + time * 3));
                float px = sx + cosf(a) * rr, py = f.y - 20 + sinf(a) * rr * 0.42f - 10 * sinf(p * 6 + i);
                float hh = 6.0f + (i % 4) * 3.0f; rect(cr, px - 1.5f, py - hh, 3.0f, hh, i % 3 == 0 ? 0xFFFFFF : 0x6FE8FF, (0.35f + 0.4f * sinf(i + time * 6)) * fade);
            }
            for (int k = 0; k < 4; k++) { float px = sx + (k - 1.5f) * 28.0f; rect(cr, px, f.y - 120 - 20 * k, 2.0f, 24 + k * 8, 0x6FE8FF, 0.28f * fade); }
            break;
        }
        case FXK_SHARD_BURST: {
            float fade = 1.0f - p; float cy = f.y - 12;
            for (int i = 0; i < 10; i++) { float a = i * 0.628f + f.x; float r0 = f.radius * (0.2f + p * 0.5f), r1 = f.radius * (0.4f + p * 0.75f); line(cr, sx + cosf(a) * r0, cy + sinf(a) * r0 * 0.6f, sx + cosf(a + 0.35f) * r1, cy + sinf(a + 0.35f) * r1 * 0.6f, f.color, 2.2f, 0.7f * fade); }
            break;
        }
        case FXK_IMPACT: {
            pixel::fracture(cr,sx,f.y-14,p,clampf(f.radius/40.f,.47f,1.35f),f.angle,f.color);
            break;
        }
        case FXK_SIGIL: {
            // 施法法阵：地面双环 + 旋转弧段 + 符印刻度 + 中心光柱
            float fadeIn = clampf(p / 0.10f, 0.0f, 1.0f);
            float fade = fadeIn * powf(clampf(1.0f - p, 0.0f, 1.0f), 0.62f);
            float rx = f.radius * (0.70f + 0.34f * easeOut(p)), ry = rx * 0.44f;
            int c2 = f.aux ? f.aux : 0xFFFFFF;
            // 中心光柱
            float beamH = f.radius * 1.55f * easeOut(clampf(p * 2.2f, 0.0f, 1.0f));
            if (beamH > 2.0f) {
                rect(cr, sx - rx * 0.12f, f.y - beamH, rx * 0.24f, beamH, f.color, 0.16f * fade);
                rect(cr, sx - rx * 0.055f, f.y - beamH, rx * 0.11f, beamH, 0xFFFFFF, 0.55f * fade);
                glow_radial(cr, sx, f.y - 8.0f, rx * 0.9f, f.color, 0.40f * fade);
            }
            glow_ell(cr, sx, f.y, rx * 1.18f, ry * 1.18f, f.color, 0.28f * fade);
            ell_arc(cr, sx, f.y, rx, ry, 0, 6.28318f, f.color, 2.6f, 0.88f * fade);
            ell_arc(cr, sx, f.y, rx * 0.78f, ry * 0.78f, 0, 6.28318f, c2, 1.7f, 0.82f * fade);
            ell_arc(cr, sx, f.y, rx * 0.56f, ry * 0.56f, 0, 6.28318f, 0xFFFFFF, 1.2f, 0.58f * fade);
            for (int k = 0; k < 4; k++) {
                float rot = f.a + time * (k % 2 ? -1.6f : 1.9f) + k * 1.5708f;
                ell_arc(cr, sx, f.y, rx * 1.14f, ry * 1.14f, rot, rot + 0.85f, c2, 3.2f, 0.88f * fade);
            }
            for (int i = 0; i < 12; i++) {
                float a = f.a + time * 0.9f + i * 0.5236f;
                float rr = rx * ((i % 2 == 0) ? 0.88f : 0.66f);
                float px = sx + cosf(a) * rr, py = f.y + sinf(a) * rr * 0.44f;
                rect(cr, px - 1.6f, py - 1.6f, 3.2f, 3.2f, (i % 3 == 0) ? 0xFFFFFF : c2, 0.85f * fade);
                line(cr, sx + cosf(a) * rx * 0.82f, f.y + sinf(a) * rx * 0.82f * 0.44f, sx + cosf(a) * rx * 0.98f, f.y + sinf(a) * rx * 0.98f * 0.44f, c2, 1.4f, 0.65f * fade);
            }
            // 中心符文菱形
            cairo_save(cr); cairo_translate(cr, sx, f.y - 1.0f); cairo_rotate(cr, time * 1.2f + f.a);
            for (int k = 0; k < 4; k++) { cairo_save(cr); cairo_rotate(cr, k * 1.5708f); poly(cr, (const float[]){ 0, -rx * 0.22f, rx * 0.075f, 0, 0, rx * 0.22f, -rx * 0.075f, 0 }, 4, 0xFFFFFF, 0.65f * fade); cairo_restore(cr); }
            cairo_restore(cr);
            break;
        }
        default: break;
    }
    (void)time;
}

// ============================ 粒子 / 飘字 ============================
static void drawParticlePixel(cairo_t* cr, const Particle& p, float camX) {
    float t = clampf(p.life / std::max(0.01f, p.maxLife), 0.0f, 1.0f);
    if (p.kind >= 3) {
        float x = p.x, y = p.y;
        if (p.kind == 3) {
            col(cr, (uint32_t)p.color, 0.5f * t); cairo_set_line_width(cr, 1.2f);
            cairo_move_to(cr, x, y); cairo_line_to(cr, x + p.vx * 0.024f, y + std::max(7.0f, p.size)); cairo_stroke(cr);
        } else if (p.kind == 4) {
            cairo_save(cr); cairo_translate(cr, x, y); cairo_rotate(cr, p.a);
            ell(cr, 0, 0, p.size, p.size * 0.48f, (uint32_t)p.color, 0.85f * std::min(1.0f, t * 2.0f));
            line(cr, -p.size, 0, p.size, 0, darker((uint32_t)p.color, 0.35f), 0.7f, 0.7f * t);
            cairo_restore(cr);
        } else if (p.kind == 5) {
            float a = 0.65f * std::min(1.0f, t * 1.8f) * (0.65f + 0.35f * sinf(p.life * 11.0f + p.a));
            if (p.size > 2.0f) glow_radial(cr, x, y, p.size * 3.4f, (uint32_t)p.color, a * 0.55f);
            rect(cr, x - p.size * 0.5f, y - p.size * 0.5f, p.size, p.size, (uint32_t)p.color, a);
        } else if (p.kind == 6) {
            ell(cr, x, y, p.size, p.size * 0.45f, (uint32_t)p.color, 0.10f * t);
        }
        return;
    }
    float sx = p.x - camX, sy = p.y - p.z;
    if (sx < -30 || sx > 510 || sy < -30 || sy > 390) return;
    if (p.kind == 1) {
        float a = t;
        glow_radial(cr, sx, sy, p.size * 3.2f, (uint32_t)p.color, 0.42f * a);
        rect(cr, sx - p.size * 0.5f, sy - p.size * 0.5f, p.size, p.size, lighter((uint32_t)p.color, 0.3f), 0.9f * a);
    } else if (p.kind == 2) {
        float sp = sqrtf(p.vx * p.vx + p.vy * p.vy); float ux = sp > 1 ? p.vx / sp : 1, uy = sp > 1 ? p.vy / sp : 0;
        line(cr, sx, sy, sx - ux * p.size * 2.6f, sy - uy * p.size * 1.8f - p.vz * 0.02f, (uint32_t)p.color, 1.4f, 0.8f * t);
    } else {
        rect(cr, sx - p.size * 0.5f, sy - p.size * 0.5f, p.size, p.size, (uint32_t)p.color, 0.85f * t);
    }
}
#include "contacts.h"
#include "pixel_numbers.h"
static void drawWorldTextsPixel(cairo_t* cr, float camX) {
    for (auto& t : g.texts) {
        if(t.kind){drawNumber(cr,t,camX);continue;}
        float a = clampf(t.life / std::max(0.01f, t.maxLife), 0.0f, 1.0f);
        float sz = clampf(t.size * 0.72f, 8.0f, 20.0f);
        float alpha = a > 0.55f ? 1.0f : a / 0.55f;
        if (t.crit && a > 0.75f) { float k = (a - 0.75f) / 0.25f; sz *= 1.0f + 0.25f * k; }
        float tx = t.x - camX, ty = t.y - 22.0f;
        float tw = 0, th = 0; text_size(cr, t.text, sz, 700, -1, -1, 1, tw, th);
        draw_text_stroked(cr, t.text, tx, ty - th * 0.5f, sz, (uint32_t)t.color, 0x05060C, 2.4f, alpha, 700, 1);
    }
}

// ============================ 场景内：战斗世界 / 对话 ============================
static cairo_surface_t* g_pixVig = nullptr;
static void drawVignettePixels(cairo_t* cr, float strength = 0.5f) {
    if (!g_pixVig) {
        g_pixVig = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 480, 360);
        cairo_t* vc = cairo_create(g_pixVig);
        cairo_set_operator(vc, CAIRO_OPERATOR_CLEAR); cairo_paint(vc);
        cairo_set_operator(vc, CAIRO_OPERATOR_OVER);
        cairo_pattern_t* p = cairo_pattern_create_radial(240, 178, 120, 240, 178, 310);
        cairo_pattern_add_color_stop_rgba(p, 0.0, 0, 0, 0, 0);
        cairo_pattern_add_color_stop_rgba(p, 0.62, 0, 0, 0, 0.08f);
        cairo_pattern_add_color_stop_rgba(p, 1.0, 0, 0, 0, 0.62f);
        cairo_set_source(vc, p); cairo_rectangle(vc, 0, 0, 480, 360); cairo_fill(vc); cairo_pattern_destroy(p);
        rect(vc, 0, 0, 480, 8, 0x000000, 0.22f); rect(vc, 0, 352, 480, 8, 0x000000, 0.25f);
        cairo_destroy(vc);
    }
    cairo_save(cr); cairo_set_source_surface(cr, g_pixVig, 0, 0);
    cairo_paint_with_alpha(cr, clampf(strength, 0.0f, 1.0f)); cairo_restore(cr);
}
static void drawPlayerPixel(cairo_t* cr) {
    float sx = g.playerX - g.camX, sy = g.playerY;
    int id = g.active; HeroState& h = cur_hero();
    float sc = 1.38f; // 原画一格对应战斗层一个像素
    if (id == H_LHX) sc = 1.50f; else if (id == H_CSJ) sc = 1.28f; else if (id == H_LYZ) sc = 1.32f; else if (id == H_LPY) sc = 1.44f;
    // 青铜冲撞光效 / 光环
    if (g.bronzeT > 0.0f) {
        glow_ell(cr, sx, sy, 30, 10, 0xFFC060, 0.5f);
        for (int i = 0; i < 5; i++) { float yy = sy - 8 - i * 6; line(cr, sx - g.playerFacing * (22 + i * 7), yy, sx + g.playerFacing * (12 + i * 4), yy, 0xFFE0A0, 1.4f, 0.45f); }
        glow_radial(cr, sx, sy - 18, 30, 0xD99755, 0.35f);
    }
    if (g.barrierT > 0.0f) {
        glow_ell(cr, sx, sy, 30, 11, 0x7DE3D8, 0.28f);
        ell_arc(cr, sx, sy, 30, 12, 0, 6.28318f, 0x7DE3D8, 2.0f, 0.55f);
    }
    // ===== 动态拖尾：移动 / 闪避 / 青铜冲撞 / 技能起手 =====
    uint32_t trC1 = HEROES[id].color, trC2 = HEROES[id].color2;
    float mvx = 0.0f, mvy = 0.0f, mvStr = 0.0f;
    if (g.dodging) { mvx = g.dodgeVX; mvy = g.dodgeVY * 0.72f; mvStr = 1.0f; }
    else if (g.bronzeT > 0.0f) { mvx = (float)g.playerFacing * 560.0f; mvy = 0.0f; mvStr = 1.0f; }
    else if (g.playerMoving) { mvx = (float)g.playerFacing; mvy = 0.0f; mvStr = 0.5f; }
    if (mvStr > 0.0f) {
        float ml = std::max(1.0f, sqrtf(mvx * mvx + mvy * mvy));
        float ux = mvx / ml, uy = mvy / ml;
        float nx = -uy, ny = ux;
        int cnt = g.dodging ? 9 : (g.bronzeT > 0.0f ? 7 : 4);
        float baseSpan = g.dodging ? 46.0f : (g.bronzeT > 0.0f ? 38.0f : 18.0f);
        // 贴地流光带
        line(cr, sx - ux * 8.0f, sy - 4.0f, sx - ux * (baseSpan + 42.0f), sy - 4.0f - uy * 12.0f, trC1, g.dodging ? 5.0f : 3.0f, 0.28f * mvStr);
        line(cr, sx - ux * 8.0f, sy - 4.0f, sx - ux * (baseSpan + 26.0f), sy - 4.0f - uy * 8.0f, 0xFFFFFF, 1.4f, 0.34f * mvStr);
        for (int i = 0; i < cnt; i++) {
            float off = ((float)i - (float)(cnt - 1) * 0.5f) * 3.2f;
            float bx = sx - ux * (14.0f + fabsf(off) * 0.35f) + nx * off;
            float by = sy - 15.0f - uy * 8.0f + ny * off * 0.65f;
            float ln = (g.dodging ? 38.0f : (g.bronzeT > 0.0f ? 30.0f : 15.0f)) + (float)(i % 3) * 9.0f + 5.0f * sinf((float)g.time * 11.0f + i * 1.3f);
            float ex = bx - ux * ln, ey = by - uy * ln;
            uint32_t lc = (i % 3 == 0) ? 0xFFFFFF : ((i & 1) ? trC1 : trC2);
            float la = (0.62f - 0.055f * fabsf((float)i - (float)(cnt - 1) * 0.5f)) * mvStr;
            line(cr, bx, by, ex, ey, lc, (i == cnt / 2) ? 2.8f : 1.6f, la);
        }
        if (g.dodging) {
            for (int i = 0; i < 3; i++) {
                float k = 1.0f + i * 0.65f;
                line(cr, sx - ux * 26.0f * k + nx * (i - 1) * 9.0f, sy - 22.0f - uy * 18.0f * k + ny * (i - 1) * 5.0f,
                     sx - ux * (58.0f + i * 16.0f) + nx * (i - 1) * 14.0f, sy - 24.0f - uy * (34.0f + i * 8.0f) + ny * (i - 1) * 6.0f,
                     i == 1 ? 0xFFFFFF : trC2, i == 1 ? 3.4f : 2.2f, 0.42f);
            }
        }
    }
    float alpha = g.dodging ? 0.58f : 1.0f;
    drawHeroSprite(cr, id, sx, sy, g.playerFacing, g.playerMoving ? g.playerAnimT * 1.15f : (float)g.time + id * 1.7f, g.playerMoving, sc, alpha, false, 0, clampf(h.hitFlash * 3.2f, 0.0f, 1.0f));
    // 护盾 / 青铜壁垒
    if (h.shield > 0.01f) {
        float pul = 0.6f + 0.3f * sinf((float)g.time * 5.0f);
        ell_arc(cr, sx, sy - 16, 19, 21, 0, 6.28318f, 0xFFD38A, 2.0f, 0.55f * pul);
        ell_arc(cr, sx, sy - 16, 23, 25, (float)g.time * 2.0f, (float)g.time * 2.0f + 2.4f, 0xFFF0C0, 1.4f, 0.6f);
    }
    // 气旋屏障泡
    if (g.barrierT > 0.0f) {
        float pul = 0.65f + 0.35f * sinf((float)g.time * 6.0f);
        int a = g.barrierT < 1.0f ? (int)(g.barrierT * 14.0f) % 2 : 0;
        if (a == 0) {
            glow_radial(cr, sx, sy - 17, 34, 0x7DE3D8, 0.20f * pul);
            ell_arc(cr, sx, sy - 16, 27, 29, 0, 6.28318f, 0x7DE3D8, 2.0f, 0.55f * pul);
            for (int i = 0; i < 4; i++) { float a0 = (float)g.time * 3.0f + i * 1.5708f; ell_arc(cr, sx, sy - 16, 27, 29, a0, a0 + 0.8f, 0xD8FFF8, 1.6f, 0.75f * pul); }
            for (int i = 0; i < 5; i++) { float ang = (float)g.time * 2.0f + i * 1.256f; float px = sx + cosf(ang) * 27, py = sy - 16 + sinf(ang) * 29; rect(cr, px - 1.2f, py - 1.2f, 2.4f, 2.4f, 0xE8FFF8, 0.65f); }
        }
    }
    // 天演超频：竖直数据条与侧向括号高光（不用圆圈）
    if (g.overclockT > 0.0f && id == H_FZX) {
        glow_ell(cr, sx, sy, 22, 8, 0x5AD8FF, 0.26f);
        for (int i = 0; i < 4; i++) {
            float px = sx - 21.0f + i * 14.0f; float hh = 16.0f + 7.0f * sinf((float)g.time * 9.0f + i * 1.7f);
            rect(cr, px - 1.2f, sy - hh, 2.4f, hh, i % 2 ? 0x8FF2FF : 0x5AD8FF, 0.72f);
        }
        for (int k = 0; k < 2; k++) { float bx = sx + (k == 0 ? -26.0f : 26.0f); line(cr, bx, sy - 42.0f, bx + (k == 0 ? 7.0f : -7.0f), sy - 42.0f, 0x6FE8FF, 2.0f, 0.7f); line(cr, bx, sy - 42.0f, bx, sy - 30.0f, 0x6FE8FF, 2.0f, 0.7f); }
        for (int i = 0; i < 3; i++) { float a = (float)g.time * 7.0f + i * 2.1f; float px = sx + cosf(a) * 17, py = sy - 18 + sinf(a) * 19; rect(cr, px - 1.4f, py - 2.5f, 2.8f, 5.0f, 0x8FF2FF, 0.65f + 0.25f * sinf((float)g.time * 13 + i)); }
    }
    // 声呐标记：以角色为起点的三道扇形扫描线（圆弧改为直线扫描，不再画圈）
    if (g.sonarT > 0.0f) {
        float a = clampf(g.sonarT / 1.5f, 0, 1) * 0.45f;
        for (int k = -1; k <= 1; k++) {
            float ang = (g.playerFacing >= 0 ? 0.0f : 3.14159f) + k * 0.42f + sinf((float)g.time * 3.0f) * 0.12f;
            line(cr, sx, sy - 14.0f, sx + cosf(ang) * (58.0f + k * 8.0f), sy - 14.0f + sinf(ang) * 22.0f, 0x8FE6FF, 1.4f, a);
        }
    }
    // 完美闪避慢放：冷青高光与方向拖线，让闪避动作成为焦点
    if (g.slowmoT > 0.0f) {
        float a = clampf(g.slowmoT / PERFECT_DODGE_SLOWMO, 0.0f, 1.0f);
        glow_radial(cr, sx, sy - 18.0f, 46.0f, 0x9FE8FF, 0.30f * a);
        float dl = std::max(1.0f, sqrtf(g.dodgeVX * g.dodgeVX + g.dodgeVY * g.dodgeVY));
        float dx = g.dodgeVX / dl, dy = g.dodgeVY / dl * 0.72f;
        for (int i = 0; i < 5; i++) {
            float off = (i - 2.0f) * 6.0f; float yy = sy - 12.0f + off;
            line(cr, sx - dx * 44.0f - dy * off, yy - dy * 24.0f, sx - dx * 14.0f - dy * off, yy - dy * 8.0f, i % 2 ? 0xFFFFFF : 0x9FE8FF, 2.0f, 0.7f * a);
        }
        line(cr, sx - 20.0f, sy - 50.0f, sx - 28.0f, sy - 50.0f, 0xFFFFFF, 2.0f, 0.8f * a);
        line(cr, sx - 20.0f, sy - 50.0f, sx - 20.0f, sy - 42.0f, 0xFFFFFF, 2.0f, 0.8f * a);
        line(cr, sx + 20.0f, sy - 50.0f, sx + 28.0f, sy - 50.0f, 0xFFFFFF, 2.0f, 0.8f * a);
        line(cr, sx + 20.0f, sy - 50.0f, sx + 20.0f, sy - 42.0f, 0xFFFFFF, 2.0f, 0.8f * a);
    }
}
// ============================ 刘浩翔青铜守护（像素场景） ============================
static void drawLiuGuardFloor(cairo_t* cr, float camX, float time) {
    if (g.liuSummonT <= 0.0f) return;
    float sx = g.liuX - camX, sy = g.liuY, R = g.liuGuardR;
    float fade = clampf(g.liuSummonT / 0.5f, 0.0f, 1.0f);
    float hpF = g.liuMaxHp > 0.0f ? clampf(g.liuHp / g.liuMaxHp, 0.0f, 1.0f) : 0.0f;
    glow_ell(cr, sx, sy, R * 0.95f, R * 0.95f, 0xD99755, 0.16f * fade);
    ell_arc(cr, sx, sy, R, R, 0, 6.28318f, 0xD99755, 2.6f, 0.74f * fade);
    ell_arc(cr, sx, sy, R * 0.86f, R * 0.86f, 0, 6.28318f, 0xFFE3A6, 1.4f, 0.56f * fade);
    for (int k = 0; k < 4; k++) {
        float a0 = time * (k % 2 ? -0.9f : 0.9f) + k * 1.5708f;
        ell_arc(cr, sx, sy, R * 1.03f, R * 1.03f, a0, a0 + 0.72f, k % 2 ? 0xFFE3A6 : 0xFFFFFF, 3.0f, 0.82f * fade);
    }
    for (int i = 0; i < 16; i++) {
        float a = i * 0.3927f + time * 0.25f;
        bool lit = ((float)i / 16.0f) <= hpF;
        float rx = R * 0.93f, ry = R * 0.93f;
        float px = sx + cosf(a) * rx, py = sy + sinf(a) * ry;
        rect(cr, px - 1.8f, py - 1.8f, 3.6f, 3.6f, lit ? 0xFFE3A6 : 0x4A3A2A, (lit ? 0.9f : 0.55f) * fade);
        float px2 = sx + cosf(a) * R, py2 = sy + sinf(a) * R;
        line(cr, px, py, px2, py2, lit ? 0xFFD38A : 0x5A4634, 1.4f, 0.62f * fade);
    }
    if (hpF < 0.5f) {
        for (int k = 0; k < 4; k++) {
            float a = k * 1.57f + 0.4f; float rr = R * (0.52f + 0.16f * k);
            line(cr, sx + cosf(a) * rr, sy + sinf(a) * rr, sx + cosf(a + 0.3f) * (rr + 14.0f), sy + sinf(a + 0.3f) * (rr + 14.0f), 0x2A1A10, 2.0f, 0.7f * fade);
        }
    }
}
static void drawLiuGuardBody(cairo_t* cr, float camX, float time) {
    if (g.liuSummonT <= 0.0f) return;
    float sx = g.liuX - camX, sy = g.liuY, R = g.liuGuardR;
    float fade = clampf(g.liuSummonT / 0.5f, 0.0f, 1.0f);
    float hpF = g.liuMaxHp > 0.0f ? clampf(g.liuHp / g.liuMaxHp, 0.0f, 1.0f) : 0.0f;
    glow_ell(cr, sx, sy, 34.0f, 11.0f, 0xD99755, 0.34f * fade);
    drawHeroSprite(cr, H_LHX, sx, sy + sinf(time * 3.0f) * 0.5f, g.playerX >= g.liuX ? 1 : -1, time, false, 1.64f, fade, false, 0, 0.0f);
    float domeY = sy - 18.0f, Ry = R * 0.56f;
    ell_arc(cr, sx, domeY, R, Ry, 3.14159f, 6.28318f, 0xFFE3A6, 2.4f, 0.62f * fade);
    ell_arc(cr, sx, domeY, R, Ry, 0, 3.14159f, 0xD99755, 1.5f, 0.28f * fade);
    for (int k = 0; k < 3; k++) {
        float a0 = time * (k % 2 ? -1.0f : 1.0f) + k * 2.094f;
        ell_arc(cr, sx, domeY, R * 0.97f, Ry * 0.97f, a0, a0 + 0.85f, k % 2 ? 0xFFE3A6 : 0xFFFFFF, 3.2f, 0.78f * fade);
    }
    for (int i = 0; i < 9; i++) {
        float dx = ((float)i - 4.0f) * R * 0.2f;
        float hh = Ry * sqrtf(std::max(0.0f, 1.0f - (dx * dx) / (R * R)));
        line(cr, sx + dx, sy - 4.0f, sx + dx, domeY - hh, 0xFFE3A6, 1.0f, (0.14f + 0.08f * sinf(time * 5.0f + i)) * fade);
    }
    // 名牌与耐久
    draw_text(cr, u8"刘浩翔", sx, sy - 88.0f, 10.5f, 0xFFE3A6, 0.96f * fade, 700, 1, -1, -1, true, 0.75f);
    float bw = 50.0f, bh = 4.6f, bx = sx - bw * 0.5f, by = sy - 76.0f;
    rect(cr, bx - 1, by - 1, bw + 2, bh + 2, 0x05070C, 0.9f * fade);
    rect(cr, bx, by, bw * hpF, bh, hpF > 0.35f ? 0xD99755 : 0xFF6A4A, 0.95f * fade);
    rect_o(cr, bx - 1, by - 1, bw + 2, bh + 2, 0xFFE3A6, 0.9f, 0.72f * fade);
}

// 红光必杀蓄力：指定敌人闪耀耀眼红光、竖直血色光柱、折线雷光与瞄准玩家的红线（无圆圈）
static void drawRedQteWorld(cairo_t* cr, float camX, float time) {
    if (!g.redQteActive) return;
    Enemy* target = nullptr;
    for (auto& e : g.enemies) if (e.id == g.redQteEnemyId) { target = &e; break; }
    if (!target) return;
    float sx = target->x - camX, sy = target->y;
    float prog = 1.0f - clampf(g.redQteT / std::max(.01f,g.redQteT+g.redQteChargeT), 0.0f, 1.0f);
    float puls = 0.55f + 0.45f * sinf(time * 36.0f);
    float bx = sx, by = sy - 16.0f;
    glow_radial(cr, bx, by, 56.0f + 20.0f * puls, 0xFF1818, 0.55f + 0.30f * puls);
    glow_radial(cr, bx, by, 24.0f + 8.0f * puls, 0xFFE0E0, 0.65f);
    rect(cr, bx - 11.0f, sy - 330.0f, 22.0f, 326.0f, 0xFF1A1A, 0.14f + 0.16f * prog);
    rect(cr, bx - 4.0f, sy - 330.0f, 8.0f, 326.0f, 0xFF5A5A, 0.28f + 0.24f * prog);
    rect(cr, bx - 1.6f, sy - 330.0f, 3.2f, 326.0f, 0xFFFFFF, 0.50f + 0.35f * prog);
    for (int i = 0; i < 8; i++) {
        float ia = i * 0.7854f + 0.4f;
        float x0 = bx + cosf(ia) * (78.0f + 16.0f * sinf(i * 1.3f)), y0 = sy - 130.0f - 46.0f * (i % 3);
        float x1 = bx + cosf(ia) * 26.0f, y1 = sy - 42.0f;
        for (int pass = 0; pass < 2; pass++) {
            cairo_save(cr); cairo_move_to(cr, x0, y0);
            for (int k = 1; k <= 3; k++) {
                float t = k / 4.0f;
                float nx = sinf(i * 2.1f + k * 3.7f + time * 42.0f) * 10.0f * (pass == 0 ? 1.0f : 0.55f);
                cairo_line_to(cr, lerpf(x0, x1, t) + nx, lerpf(y0, y1, t) + cosf(i + k * 2.2f) * 7.0f);
            }
            cairo_line_to(cr, x1, y1);
            col(cr, pass == 0 ? 0xFF2020 : 0xFFD0D0, (pass == 0 ? 0.55f : 0.85f) * (0.55f + 0.45f * prog));
            cairo_set_line_width(cr, pass == 0 ? 4.2f : 1.3f); cairo_stroke(cr); cairo_restore(cr);
        }
    }
    for (int i = 0; i < 12; i++) {
        float a = i * 0.5236f + 0.25f;
        float r0 = 18.0f + 10.0f * prog, r1 = r0 + 16.0f + 14.0f * puls;
        float x0 = bx + cosf(a) * r0, y0 = sy + sinf(a) * r0 * 0.45f;
        float x1 = bx + cosf(a) * r1, y1 = sy + sinf(a) * r1 * 0.45f - 6.0f * prog;
        line(cr, x0, y0, x1, y1, i % 2 ? 0xFF4A4A : 0xFFD0D0, i % 2 ? 2.6f : 1.4f, 0.75f);
        tri(cr, x1, y1, x1 + cosf(a + 1.57f) * 4.5f, y1 + sinf(a + 1.57f) * 2.4f, x1 - cosf(a + 1.57f) * 4.5f, y1 - sinf(a + 1.57f) * 2.4f, 0xFF5A5A, 0.8f);
    }
    float px = g.playerX - camX, py = g.playerY - 12.0f;
    float dx = px - bx, dy = py - (sy - 12.0f); float dl = std::max(1.0f, sqrtf(dx * dx + dy * dy));
    float nx = -dy / dl, ny = dx / dl;
    for (int k = -1; k <= 1; k++) {
        float off = k * 10.0f;
        line(cr, bx + nx * off, sy - 12.0f + ny * off, px + nx * off, py + ny * off, k == 0 ? 0xFFB0B0 : 0xFF2A2A, k == 0 ? 1.8f : 1.2f, k == 0 ? 0.85f : 0.45f);
    }
    draw_text(cr, u8"红光蓄力", sx, sy - (target->boss ? 112.0f : 66.0f), 11.5f, 0xFFB8B8, 0.96f, 700, 1, -1, -1, true, 0.75f);
}

// 连携换人演出（世界层）：第一人先冲步挥出起手弧斩，第二人从同一落点接上自己的招式
// 两人共用原有的 0.30 秒。交棒点两侧同时保留完整轮廓，落地后立即恢复操控。
static void drawComboHandoffWorld(cairo_t* c,float camX){
    int a=g.comboHandoffFrom,b=g.comboHandoffTo;
    if(a<0||b<0||a>=HERO_COUNT||b>=HERO_COUNT)return;
    if(g.comboHandoffT<=0 && (g.relayLanding<=0 || b!=g.active))return;
    int dir=g.comboHandoffDir<0?-1:1;
    unsigned ca=pixel::dye[a].scarf,cb=pixel::dye[b].scarf;
    auto pose=[&](int id,int frame,float x,float y,float opacity){
        cairo_save(c);cairo_translate(c,roundf(x),roundf(y));cairo_scale(c,2*dir,2);
        pixel::blit(c,pixel::pose(id,frame),-pixel::footX,-pixel::footY,
                    pixel::spriteW,pixel::spriteH,opacity);
        cairo_restore(c);
    };
    if(g.comboHandoffT<=0){
        float k=1-g.relayLanding/.22f;
        float x=combo_landing_x()-camX,y=g.comboHandoffY;
        for(int d:{-1,1})for(int j=0;j<4;j++){
            float dx=d*(11+k*(16+j*7));
            rect(c,x+dx-3,y-2-sinf(k*3.14f)*(4+j*2),7,3,j%2?cb:pixel::paper,1-k);
        }
        for(int i=0;i<3;i++)rect(c,g.playerX-camX-6+i*2,g.playerY-51-7*k+i*2,12-i*4,2,cb,1-k);
        return;
    }
    float u=clampf(1-g.comboHandoffT/g.comboHandoffDur,0,1);
    float x0=g.comboHandoffX-camX,y=g.comboHandoffY,end=combo_landing_x()-camX;
    float p=clampf(u/.45f,0,1),q=clampf((u-.36f)/.64f,0,1);
    float retreat=clampf((u-.5f)/.38f,0,1);
    float cross=end-dir*29;
    float ax=lerpf(x0,cross,easeOut(p))-dir*retreat*36,ay=y-5*sinf(p*3.14159f)-retreat*6;
    // 第一人挥出武器后向后撤步，留给搭档一条从上方切入的路线。
    if(retreat<1){
        for(int i=0;i<4;i++)rect(c,ax-dir*(18+i*6),ay-12-i*4,10,2,ca,.75f*(1-retreat));
        pose(a,retreat>0?12:8+std::min(3,int(p*4)),ax,ay,1-retreat);
    }
    if(q<=0)return;
    bool vault=b==H_LPY||b==H_WMQ||b==H_LYZ;
    float arc=vault?37:21;
    float bx=end-dir*(1-q)*26,by=y-(1-q)*44-arc*sinf(q*3.14159f);
    if(b==H_FZX){
        bx=end;
        for(int j=0;j<5;j++)rect(c,bx-17,y-8-j*11,34,2,cb,1-q);
    }
    glow_ell(c,end,y,19,6,cb,q*.5f);
    for(int i=1;i<=4;i++)rect(c,bx-dir*i*5,by-26-i*4,6,4,i%2?cb:0xffffff,.83f);
    if(q>.39f){
        float k=(q-.39f)/.61f;
        drawSlashArc(c,bx,by-16,33+14*k,dir<0?3.14159f:0,2,dir,k,cb,vault,!vault,1);
    }
    pose(b,q<.4f?2:q<.61f?9:q<.87f?10:11,bx,by,1);
}


// ============================ 元气骑士式俯视方格战场 ============================
// 战斗层完全替换旧横版布景：480×360 逻辑画面中铺开 16×12 个 24px 方格（384×288，标准 4:3）。
// 每个主题都按原著场景布置：雨夜工附庄园、私人俱乐部、地下车库/数据中心、红星第七炼钢厂、
// 地下二层激光通道、地下中转大厅、青铜巨门、废弃高炉车间、地下三层龙王巢穴、破晓废墟、西山墓园。
static inline uint32_t ad_hash(uint32_t x, uint32_t y, uint32_t seed) {
    uint32_t h = x * 0x9E3779B1u ^ y * 0x85EBCA77u ^ seed * 0xC2B2AE3Du;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return h;
}
static void ad_star(cairo_t* cr, float cx, float cy, float ro, float ri, int n, float rot, uint32_t fill, float fa, uint32_t stroke, float lw, float sa) {
    cairo_new_path(cr);
    for (int i = 0; i < n * 2; i++) {
        float r = (i & 1) ? ri : ro;
        float a = rot + i * 3.14159265f / (float)n;
        float px = cx + cosf(a) * r, py = cy + sinf(a) * r;
        if (i == 0) cairo_move_to(cr, px, py); else cairo_line_to(cr, px, py);
    }
    cairo_close_path(cr);
    col(cr, fill, fa); cairo_fill_preserve(cr);
    if (lw > 0.0f) { col(cr, stroke, sa); cairo_set_line_width(cr, lw); cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND); cairo_stroke(cr); }
    else cairo_new_path(cr);
}
static void ad_flame(cairo_t* cr, float x, float y, float t, float sz, uint32_t cOut, uint32_t cCore) {
    float fl = sinf(t * 9.0f + x * 0.31f), fl2 = sinf(t * 14.3f + x * 0.57f + 1.2f);
    glow_radial(cr, x, y - sz * 0.6f, sz * 3.2f, cOut, 0.24f + 0.06f * fl);
    for (int k = 0; k < 3; k++) {
        float s = sz * (1.0f - k * 0.27f);
        float bx = x + fl2 * sz * 0.10f * k, by = y - sz * 0.1f * k;
        float lean = (fl * 0.28f + fl2 * 0.10f) * s;
        cairo_new_path(cr);
        cairo_move_to(cr, bx, by);
        cairo_curve_to(cr, bx - s * 0.72f, by - s * 0.15f, bx - s * 0.46f, by - s * 0.90f, bx + lean, by - s * (1.55f + 0.18f * fl));
        cairo_curve_to(cr, bx + s * 0.48f, by - s * 0.78f, bx + s * 0.70f, by - s * 0.12f, bx, by);
        cairo_close_path(cr);
        uint32_t c = k == 0 ? cOut : (k == 1 ? mixColor(cOut, cCore, 0.55f) : cCore);
        col(cr, c, k == 0 ? 0.86f : (k == 1 ? 0.92f : 0.96f)); cairo_fill(cr);
    }
    for (int i = 0; i < 3; i++) {
        float p = fmodf(t * (0.7f + i * 0.13f) + i * 0.33f, 1.0f);
        rect(cr, x + sinf(t * 5.0f + i * 2.1f) * sz * 0.5f, y - sz * 0.8f - p * sz * 2.9f, 1.3f, 1.3f, cCore, 0.8f * (1.0f - p));
    }
}
static void ad_barrel(cairo_t* cr, float x, float y, float r, uint32_t c1, uint32_t c2) {
    ell(cr, x + 1.5f, y + 2.0f, r, r * 0.45f, 0x000000, 0.34f);
    circ(cr, x, y, r, c2, 1.0f);
    circ_o(cr, x, y, r, 0x090B10, 1.8f, 0.9f);
    circ(cr, x, y - 1.0f, r * 0.78f, c1, 1.0f);
    circ_o(cr, x, y - 1.0f, r * 0.78f, darker(c1, 0.35f), 1.2f, 0.8f);
    line(cr, x - r * 0.62f, y - r * 0.42f, x + r * 0.30f, y - r * 0.68f, lighter(c1, 0.42f), 1.2f, 0.55f);
    for (int i = 0; i < 4; i++) {
        float a = i * 1.5708f + 0.78f;
        rect(cr, x + cosf(a) * r * 0.66f - 1.0f, y + sinf(a) * r * 0.52f - 1.0f, 2.2f, 2.2f, 0xF0E0B8, 0.55f);
    }
}
static void ad_crate(cairo_t* cr, float x, float y, float w, float h, uint32_t c) {
    rect(cr, x + 2.0f, y + 3.0f, w, h, 0x000000, 0.34f);
    rect(cr, x, y, w, h, c, 1.0f);
    rect_o(cr, x, y, w, h, 0x080A0E, 2.0f, 0.92f);
    rect_o(cr, x + 3.0f, y + 3.0f, w - 6.0f, h - 6.0f, lighter(c, 0.25f), 1.4f, 0.6f);
    line(cr, x + 4.0f, y + 4.0f, x + w - 4.0f, y + h - 4.0f, darker(c, 0.36f), 2.0f, 0.7f);
    line(cr, x + w - 4.0f, y + 4.0f, x + 4.0f, y + h - 4.0f, darker(c, 0.36f), 2.0f, 0.7f);
    rect(cr, x + 1.5f, y + 1.5f, w - 3.0f, 1.8f, lighter(c, 0.45f), 0.45f);
    for (int k = 0; k < 4; k++) {
        float cxk = (k & 1) ? x + w - 3.0f : x + 3.0f, cyk = (k < 2) ? y + 3.0f : y + h - 3.0f;
        circ(cr, cxk, cyk, 1.0f, 0x15171C, 0.8f);
    }
}
static void ad_pine(cairo_t* cr, float x, float y, float h, uint32_t c1, uint32_t c2) {
    rect(cr, x - 2.0f, y - h * 0.30f, 4.0f, h * 0.32f, 0x2B2018, 1.0f);
    for (int k = 0; k < 4; k++) {
        float yy = y - h * 0.22f - k * h * 0.20f;
        float ww = h * (0.34f - k * 0.055f);
        tri(cr, x - ww, yy, x + ww, yy, x, yy - h * 0.32f, k % 2 ? c1 : c2, 0.96f);
        line(cr, x - ww * 0.65f, yy - 2.0f, x, yy - h * 0.24f, lighter(c1, 0.25f), 1.0f, 0.35f);
    }
}
static void ad_lantern(cairo_t* cr, float x, float y, float t, uint32_t c, bool lit) {
    rect(cr, x - 2.0f, y - 16.0f, 4.0f, 16.0f, 0x343A3C, 1.0f);
    rect(cr, x - 6.0f, y - 23.0f, 12.0f, 3.0f, 0x272C2E, 1.0f);
    rect(cr, x - 5.0f, y - 20.0f, 10.0f, 9.0f, lit ? c : 0x4A4A44, lit ? 0.95f : 0.8f);
    rect_o(cr, x - 5.0f, y - 20.0f, 10.0f, 9.0f, 0x12181A, 1.4f, 0.9f);
    line(cr, x - 5.0f, y - 15.5f, x + 5.0f, y - 15.5f, 0x14181A, 1.0f, 0.8f);
    rect(cr, x - 7.0f, y - 11.0f, 14.0f, 2.0f, 0x2C3132, 1.0f);
    if (lit) glow_radial(cr, x, y - 15.0f, 26.0f + 2.0f * sinf(t * 5.0f + x), c, 0.30f);
}

static void drawTopDownArenaAmbient(cairo_t* cr, int scene, float time) {
    const float AY = 62.0f;
    (void)AY;
    // ---------- 主题动态氛围叠层 ----------
    cairo_save(cr); cairo_rectangle(cr, 0, 0, 480, 360); cairo_clip(cr);
    switch (scene) {
        case SC_PROLOGUE: {
            for (int i = 0; i < 44; i++) {
                float x = fmodf(i * 53.7f + (float)time * (90.0f + (i % 4) * 35.0f), 520.0f) - 20.0f;
                float y = fmodf(i * 37.1f + (float)time * (210.0f + (i % 5) * 40.0f), 400.0f) - 20.0f;
                line(cr, x, y, x - 7.0f, y + 17.0f, 0xBFD8FF, 1.0f, 0.16f + 0.06f * (i % 3));
            }
            for (int i = 0; i < 16; i++) {
                float x = 40 + fmodf(i * 61.0f + (float)time * (8.0f + (i % 3) * 5.0f), 400.0f);
                float y = 340 - fmodf(i * 41.0f + (float)time * (13.0f + (i % 4) * 6.0f), 280.0f);
                rect(cr, x, y, 1.7f, 1.7f, i % 3 ? 0xFFB45A : 0xFF7A3A, 0.25f + 0.22f * sinf((float)time * 5.0f + i));
            }
            break;
        }
        case SC_CLUB: {
            for (int i = 0; i < 26; i++) {
                float x = 70 + fmodf(i * 89.0f + (float)time * (6.0f + (i % 3) * 3.0f), 340.0f);
                float y = 68 + fmodf(i * 47.0f + (float)time * (4.0f + (i % 4) * 2.0f), 270.0f);
                ell(cr, x, y, 1.6f, 1.6f, i % 4 ? 0xFFE0A8 : 0xE8A0A8, 0.24f + 0.18f * sinf((float)time * 1.5f + i));
            }
            for (int i = 0; i < 3; i++) { float px = 120 + i * 120 + 24 * sinf((float)time * 0.5f + i); glow_ell(cr, px, 270, 52, 20, i % 2 ? 0xFFB060 : 0xE86A8A, 0.055f + 0.025f * sinf((float)time * 1.2f + i)); }
            break;
        }
        case SC_GARAGE: {
            for (int i = 0; i < 5; i++) {
                float lx = 90 + i * 78;
                glow_ell(cr, lx, 250, 44, 22, 0x4AC8FF, 0.05f + 0.02f * sinf((float)time * 2.0f + i));
                for (int k = 0; k < 4; k++) rect(cr, lx - 12 + (k % 2) * 12, 280 + fmodf((float)time * 24.0f + k * 9.0f, 28.0f), 4.0f, 1.6f, 0x7AD8FF, 0.30f);
            }
            break;
        }
        case SC_FACTORY: {
            for (int i = 0; i < 34; i++) {
                float x = fmodf(i * 47.3f + (float)time * (120.0f + (i % 4) * 30.0f), 520.0f) - 20.0f;
                float y = fmodf(i * 29.7f + (float)time * (200.0f + (i % 5) * 28.0f), 400.0f) - 20.0f;
                line(cr, x, y, x - 4.0f, y + 13.0f, 0xB8D4F0, 1.0f, 0.15f);
            }
            for (int i = 0; i < 18; i++) {
                float x = 70 + fmodf(i * 57.0f + (float)time * (12.0f + (i % 3) * 6.0f), 340.0f);
                float y = 344 - fmodf(i * 43.0f + (float)time * (20.0f + (i % 4) * 8.0f), 250.0f);
                rect(cr, x, y, 1.8f, 1.8f, i % 3 ? 0xFFB060 : 0xFF6A3A, 0.28f + 0.22f * sinf((float)time * 6.0f + i));
            }
            break;
        }
        case SC_TUNNEL: {
            for (int i = 0; i < 4; i++) {
                float ly = 96 + i * 64;
                float a = 0.30f + 0.24f * sinf((float)time * 3.0f + i);
                rect(cr, 48, ly, 384, 2.0f, 0x7AD8FF, a * 0.5f);
                glow_ell(cr, 240, ly, 170, 18, 0x45C8FF, a * 0.14f);
            }
            for (int i = 0; i < 20; i++) {
                float x = 56 + fmodf(i * 67.0f + (float)time * 14.0f, 368.0f), y = 70 + fmodf(i * 41.0f + (float)time * 9.0f, 270.0f);
                rect(cr, x, y, 1.6f, 1.6f, 0x9FE8FF, 0.20f + 0.16f * sinf((float)time * 3.0f + i));
            }
            break;
        }
        case SC_HALL: {
            for (int i = 0; i < 20; i++) {
                float x = 64 + fmodf(i * 79.0f + (float)time * (5.0f + (i % 3) * 2.0f), 352.0f);
                float y = 72 + fmodf(i * 53.0f + (float)time * (3.0f + (i % 4) * 2.0f), 264.0f);
                rect(cr, x, y, 1.5f, 1.5f, 0xFFE0A8, 0.16f + 0.14f * sinf((float)time * 1.2f + i));
            }
            glow_radial(cr, 240, 206, 120, 0xFFD48A, 0.05f + 0.02f * sinf((float)time * 1.1f));
            break;
        }
        case SC_GATE: {
            for (int i = 0; i < 22; i++) {
                float x = 60 + fmodf(i * 73.0f + (float)time * (7.0f + (i % 3) * 3.0f), 360.0f);
                float y = 350 - fmodf(i * 49.0f + (float)time * (14.0f + (i % 4) * 5.0f), 270.0f);
                rect(cr, x, y, 1.7f, 1.7f, i % 3 ? 0xFFD48A : 0xFFE8B0, 0.24f + 0.20f * sinf((float)time * 3.0f + i));
            }
            for (int side = 0; side < 2; side++) glow_radial(cr, side == 0 ? 146 : 334, 108, 70, 0xFFA04A, 0.12f + 0.04f * sinf((float)time * 6.0f + side));
            break;
        }
        case SC_FURNACE: {
            for (int i = 0; i < 36; i++) {
                float x = 54 + fmodf(i * 59.0f + (float)time * (10.0f + (i % 4) * 6.0f), 372.0f);
                float y = 344 - fmodf(i * 43.0f + (float)time * (24.0f + (i % 5) * 8.0f), 270.0f);
                rect(cr, x, y, 1.8f, 2.2f, i % 4 == 0 ? 0xFFE0A0 : 0xFF7A2A, 0.30f + 0.26f * sinf((float)time * 6.0f + i));
            }
            glow_ell(cr, 240, 344, 170, 30, 0xFF5A1A, 0.10f + 0.03f * sinf((float)time * 4.0f));
            break;
        }
        case SC_ABYSS: {
            for (int i = 0; i < 26; i++) {
                float x = 56 + fmodf(i * 61.0f + (float)time * (8.0f + (i % 3) * 4.0f), 368.0f);
                float y = 344 - fmodf(i * 47.0f + (float)time * (12.0f + (i % 4) * 5.0f), 270.0f);
                rect(cr, x, y, 2.0f, 2.0f, i % 3 ? 0xC89AFF : 0x8A5AFF, 0.22f + 0.20f * sinf((float)time * 2.4f + i));
            }
            glow_radial(cr, 240, 206, 120, 0x8A5AFF, 0.08f + 0.03f * sinf((float)time * 2.0f));
            break;
        }
        case SC_DAWN: {
            for (int i = 0; i < 24; i++) {
                float x = 60 + fmodf(i * 83.0f + (float)time * (5.0f + (i % 3) * 2.0f), 360.0f);
                float y = 74 + fmodf(i * 51.0f + (float)time * (4.0f + (i % 4) * 2.0f), 262.0f);
                rect(cr, x, y, 1.6f, 1.6f, 0xFFE8B0, 0.18f + 0.16f * sinf((float)time * 1.4f + i));
            }
            poly(cr, (const float[]){ 240, 20, 420, AY, 60, AY }, 3, 0xFFD890, 0.06f + 0.015f * sinf((float)time * 0.7f));
            break;
        }
        case SC_CEMETERY: {
            for (int i = 0; i < 5; i++) ell(cr, 90 + i * 76 + 26 * sinf((float)time * 0.25f + i), 250 + (i % 2) * 60, 90, 18, 0xC8D8D0, 0.055f + 0.02f * sinf((float)time * 0.6f + i));
            for (int i = 0; i < 12; i++) {
                float x = 54 + fmodf(i * 67.0f + (float)time * (12.0f + (i % 3) * 5.0f), 372.0f);
                float y = 330 - fmodf(i * 31.0f + (float)time * (10.0f + (i % 4) * 3.0f), 240.0f);
                ell(cr, x, y, 2.4f, 1.2f, i % 3 ? 0xD8B46A : 0xB8804A, 0.45f);
            }
            for (int i = 0; i < 10; i++) {
                float x = 60 + fmodf(i * 83.0f + (float)time * 8.0f, 360.0f), y = 340 - fmodf(i * 57.0f + (float)time * 10.0f, 260.0f);
                rect(cr, x, y, 1.6f, 1.6f, 0xE8F0D0, 0.22f + 0.16f * sinf((float)time * 2.0f + i));
            }
            break;
        }
        default: {
            if (scene == SC_DRAGON_BRIDGE) {
                for (int i = 0; i < 34; i++) { float x = fmodf(i * 53.7f - time * 110.0f + 3000.0f, 540.0f) - 20.0f, y = fmodf(i * 37.1f + time * 330.0f + 3000.0f, 400.0f) - 20.0f; line(cr, x, y, x - 5.0f, y + 15.0f, 0xB8D4F0, 1.0f, 0.14f + (i % 3) * 0.04f); }
            } else if (scene == SC_TOWER_LIGHT_25) {
                for (int i = 0; i < 8; i++) { float a = 0.16f + 0.12f * (0.5f + 0.5f * sinf(time * 1.7f + i * 1.2f)); uint32_t lc = i % 2 ? 0xFF3A5A : 0xA85AFF; line(cr, 80 + (i * 23) % 140, 86 + (i * 13) % 116, 392 - (i * 19) % 140, 94 + ((i * 37) + 44) % 112, lc, 1.1f, a * 0.7f); }
            } else if (scene == SC_TOWER_LIGHT_28 || scene == SC_TOWER_LIGHT_32) {
                glow_radial(cr, 240, 180, 190, 0xFFFFFF, 0.10f + 0.03f * sinf(time * 1.2f));
                for (int i = 0; i < 14; i++) { float x = 40 + fmodf(i * 77.0f + time * 12.0f, 400.0f), y = 70 + (i * 37) % 240; rect(cr, x, y, 1.5f, 1.5f, i % 3 ? 0xFFFFFF : 0x9FE8FF, 0.20f + 0.15f * sinf(time * 2.0f + i)); }
            } else if (scene == SC_TOWER_DARK_11 || scene == SC_TOWER_DARK_34 || scene == SC_MANOR_CELLAR) {
                for (int i = 0; i < 4; i++) { float x = 62 + i * 118, y = 74 + (i % 2) * 14; glow_radial(cr, x, y, 34, scene == SC_MANOR_CELLAR ? 0xFFC060 : 0xFF3A2A, 0.14f + 0.10f * powf(std::max(0.0f, sinf(time * 2.0f + i * 1.5f)), 3.0f)); }
                for (int i = 0; i < 18; i++) { float x = 40 + fmodf(i * 59.0f + time * 6.0f, 400.0f), y = 80 + fmodf(i * 41.0f + time * 4.0f, 240.0f); rect(cr, x, y, 1.5f, 1.5f, scene == SC_MANOR_CELLAR ? 0xFFE0A0 : 0xFF9A8A, 0.10f + 0.10f * sinf(time * 1.8f + i)); }
            } else if (scene == SC_MANOR_CAVE) {
                for (int i = 0; i < 4; i++) glow_radial(cr, 62 + i * 118, 82 + (i % 2) * 12, 42, 0xD8F0F0, 0.12f + 0.04f * sinf(time * 2.1f + i));
                for (int i = 0; i < 16; i++) { float x = 30 + fmodf(i * 67.0f + time * 5.0f, 420.0f), y = 280 + fmodf(i * 29.0f + time * 4.0f, 70.0f); rect(cr, x, y, 1.5f, 1.5f, 0xD8F4F0, 0.13f + 0.10f * sinf(time * 1.6f + i)); }
            } else if (scene == SC_PINE_HELIPAD || scene == SC_GLACIER_GATE) {
                for (int i = 0; i < 38; i++) { float x = fmodf(i * 59.7f - time * 58.0f + 3000.0f, 540.0f) - 20.0f, y = fmodf(i * 41.3f + time * 54.0f + 3000.0f, 400.0f) - 20.0f; rect(cr, x, y, 1.8f, 1.6f, i % 4 == 0 ? 0xB8DCFF : 0xE8F2FF, 0.16f + 0.10f * sinf(time * 1.6f + i)); }
            } else if (scene == SC_TOWER_DARK_22) {
                for (int i = 0; i < 6; i++) ell(cr, 70 + i * 76 + sinf(time * 0.4f + i) * 12, 250 + (i % 2) * 30, 70, 16, 0x9AB8A8, 0.05f + 0.02f * sinf(time * 1.1f + i));
            } else if (scene == SC_SKYBRIDGE) {
                glow_radial(cr, 240, 180, 100, 0x9FE8FF, 0.10f + 0.05f * sinf(time * 1.8f));
            }
            break;
        }
    }
    cairo_restore(cr);
}

static void pineCluster(cairo_t* cr,float x,float y,float h,uint32_t color) {
    rect(cr,x-2,y-h*.65f,4,h*.65f,color);
    for(int i=0;i<5;i++){
        float r=(.062f+i*.036f)*h,top=y-h+.135f*i*h;
        tri(cr,x,top,x-r,top+.36f*h,x+r,top+.36f*h,color);
    }
}
static void bg_east_pine(cairo_t* cr) {
    vbands(cr,0,0,528,360,0x08132D,0xAF513C,35);
    glow_radial(cr,378,180,164,0xFF792C,.9f);
    for(int k=0;k<3;k++)for(int i=0;i<24;i++)
        pineCluster(cr,i*24-7*k,204+k*28,60+k*22+(i*47+k*11)%79,k==0?0x48283C:k==1?0x251D33:0x0B1324);
    for(int i=0;i<18;i++){
        float x=304+i*8, y=169+(i*17)%34;
        tri(cr,x,y,x+6,y-(i*37)%66,x+15,y,0xFF7135,.83f);
        glow_radial(cr,x,y,25,0xFF9A32,.55f);
    }
    for(int i=0;i<7;i++) pineCluster(cr,i*84,276,146+i*41%126,0x080F19);
    rect(cr,0,247,528,113,0x0A1220);
    for(int i=0;i<110;i++)rect(cr,i*71%540,246+i*13%59,6+i%16,1,0xF58A47,.16f);
}
static void bg_spillway(cairo_t* cr) {
    vbands(cr,0,0,528,221,0x0E1E37,0x7F9FA1,34);
    for(int i=0;i<22;i++){
        int h=26+i*59%100, x=i*25;
        rect(cr,x,187-h,23,h,0x24364D,.71f);
        for(int j=0;j<h/9;j++)rect(cr,x+3+6*(j%3),189-h+j*9,3,2,0xFFDB9B,.55f);
    }
    rect(cr,0,116,528,17,0x111F31);
    for(int x=0;x<530;x+=16)rect(cr,x,106,2,12,0x182840);
    rect(cr,0,106,528,2,0x182840);
    for(int x:{32,225,460}) {
        rect(cr,x,128,26,101,0x1A2939); rect(cr,x-12,131,50,10,0x111F30);
        tri(cr,x,102,x+20,102,x+88,222,0xFFFACC,.22f);
        glow_radial(cr,x+10,102,35,0xFFFAB4,.48f);
        rect(cr,x,100,20,4,0xFFFFCE);
    }
    vbands(cr,0,192,528,168,0x49697C,0x0D1926,24);
    for(int i=0;i<240;i++) rect(cr,i*79%528,195+i*47%157,7+i%38,1,i%6?0x93CADC:0xFFD49A,.28f);
    for(int i=0;i<8;i++)ell(cr,i*88,166+i%3*9,112,28,0xADCACC,.11f);
    for(int x:{12,435}) { rect(cr,x,215,90,46,0x243445); rect(cr,x,215,90,5,0x57707D); }
}
static void bg_room207(cairo_t* cr) {
    vbands(cr,0,0,528,360,0x171622,0x654839,28);
    for(int i=0;i<450;i++)rect(cr,i*67%528,i*37%250,2+i%9,2+i%4,0xB49575,.09f);
    rect(cr,0,24,528,9,0x151824);rect(cr,0,24,528,2,0x594641);
    rect(cr,0,233,528,127,0x1C1820);
    rect(cr,35,55,109,178,0x160F17);
    rect(cr,39,60,100,173,0x382825);rect_o(cr,43,65,92,164,0x755648);
    rect(cr,69,86,40,19,0xC99D61);
    draw_text(cr,"207",78,88,12,0x22191A,1,800);
    rect(cr,116,148,17,3,0xA78D66);
    line(cr,258,0,258,59,0x0E0C15,2);
    tri(cr,258,50,237,72,279,72,0x10111D);
    glow_radial(cr,258,74,127,0xFFB853,.53f);rect(cr,242,71,32,4,0xFFF1BC);
    for(int i=0;i<6;i++) rect(cr,298+29*i,165,3,59,0x191723);
    rect(cr,294,159,162,8,0x211F29);rect(cr,292,173,170,27,0x7D7367);
    rect(cr,302,167,42,10,0xB4A894); rect(cr,352,169,96,32,0x34475A);
    rect(cr,450,84,3,136,0x71818E);rect(cr,419,84,41,3,0xA7A795);
    rect(cr,415,91,19,29,0xB1C4BB,.6f);rect(cr,417,103,15,14,0xB1E3E2,.7f);
    line(cr,424,120,424,148,0xC0CACA,1);line(cr,424,148,395,174,0xC0CACA,1);
    rect(cr,154,180,135,12,0x301924);rect(cr,159,180,8,53,0x251724);rect(cr,277,180,8,53,0x251724);
    rect(cr,174,127,87,52,0x0D1321);rect(cr,178,131,79,43,0x132838);
    for(int i=0;i<14;i++)rect(cr,181+i*5,150-i*23%13,2,i*23%13+10,0x72E4DF,.64f);
    glow_radial(cr,218,151,68,0x66DDE6,.27f);
}

// 在静态场地缓存里绘制建筑轮廓，动态预警单独绘制。
static void story_architecture(cairo_t* cr,int scene) {
    float l=g.arenaL-g.camX,r=g.arenaR-g.camX,t=g.arenaT,b=g.arenaB,cy=(b+t)/2;
    if(scene>=SC_TOWER_LIGHT_25 && scene<=SC_TOWER_LIGHT_32) {
        for(int i=0;i<12;i++){
            float x=40*i;
            vbands(cr,x,0,39,t-3,0x2E4B71,0xB9E7FA,14);
            tri(cr,x+1,0,x+38,t-5,x+14,t-5,0xEBFBFF,.36f);
            line(cr,x+4,0,x+4,t-4,0xFFFFFF,1,.63f);
            rect(cr,x+2,t-7,34,3,0xF4FFFF);
            rect(cr,x+16,t-2,7,2,i%2 ? 0xFF4666 : 0x19489C);
        }
        for(int side:{-1,1}) {
            float x=side<0 ? l-12 : r+12;
            for(float y=t;y<b-8;y+=24){
                rect(cr,x-7,y,14,22,0x45617F);rect(cr,x-5,y+1,10,19,0xB4ECFA);
                tri(cr,x-4,y+2,x-4,y+16,x+5,y+3,0xFFFFFF,.73f);
            }
        }
        if(scene!=SC_TOWER_LIGHT_25)for(int k=0;k<3;k++) {
            float radius=32+k*29;
            circ_o(cr,240,cy,radius,0x49718F,1.3f,.35f);
            for(int j=0;j<12;j++) {
                float a=j*.523599f;
                line(cr,240+cosf(a)*(radius-6),cy+sinf(a)*(radius-6),240+cosf(a)*radius,cy+sinf(a)*radius,0x446DA5,2,.44f);
            }
        }
    } else if((scene>=SC_TOWER_DARK_11 && scene<=SC_TOWER_DARK_34) || scene==SC_MANOR_CELLAR) {
        int light=scene==SC_TOWER_DARK_22 ? 0x8FFF9E : scene==SC_TOWER_DARK_11 ? 0xFF402D : 0xFFAD5F;
        for(int i=0;i<4;i++) {
            float y=t-14-i*14;
            rect(cr,0,y,480,11,0x090D15);rect(cr,0,y+1,480,7,0x424047);rect(cr,0,y+2,480,1,0x907162);
            for(int j=0;j<6;j++)rect(cr,17+j*84+i*8,y-1,5,12,0x191821);
        }
        for(int i=0;i<5;i++){
            float x=36+i*102;
            rect(cr,x-16,t-36,32,33,0x0E1018);rect_o(cr,x-16,t-36,32,33,0x6F6062);
            for(int k=0;k<6;k++) rect(cr,x-12,t-31+4*k,24,2,0x413B41);
            rect(cr,x-8,t-5,16,2,light);glow_radial(cr,x,t-3,47,light,.44f);
        }
        for(float x:{l+3,r-8}) for(float y=t+4;y<b-6;y+=13)line(cr,x,y+4,x+5,y,light,3,.52f);
        if(scene==SC_TOWER_DARK_34)for(int i=0;i<150;i++) rect(cr,l+i*67%(int)(r-l),t+i*71%(int)(b-t),i%4+1,2,0x06070B,.48f);
    } else if(scene==SC_SPILLWAY || scene==SC_IRON_ALLEY || scene==SC_KARST_MARKET) {
        bool river=scene==SC_SPILLWAY;
        if(river) {
            vbands(cr,0,0,480,t,0x172537,0x57849A,16);
            for(int i=0;i<20;i++)rect(cr,i*25,t-i*37%49-16,22,i*37%49+16,0x263C50);
            rect(cr,0,t-21,480,10,0x0F1B26);
            for(int x:{45,155,310,423}) {rect(cr,x,t-20,9,20,0x0C1926); glow_radial(cr,x,t-22,21,0xFFCB7F,.58f);}
        } else {
            for(int i=0;i<8;i++) {
                int x=i*61;
                rect(cr,x,t-44,58,42,0x171D29);
                rect(cr,x+5,t-42,48,26,0x7D6953);
                for(int j=0;j<4;j++)rect(cr,x+6+j*12,t-41,10,24,0xFFCE80,.43f+(i%2)*.27f);
                rect(cr,x,t-17,58,12,i%2 ? 0x762F3D : 0x236064);
                for(int j=0;j<5;j++)rect(cr,x+1+j*12,t-17,6,12,0xFFD4A5,.47f);
                glow_radial(cr,x+26,t-12,36,0xFFBE7A,.27f);
            }
        }
        for(int i=0;i<136;i++) {
            float y=t+3+i*29%(int)(b-t-6);
            rect(cr,l+i*59%(int)(r-l-16),y,3+i%12,1,i%3 ? 0xCBEEFF : 0xFFCA7C,.14f);
        }
    } else if(scene==SC_GLACIER_GATE || scene==SC_MANOR_CAVE) {
        bool ice=scene==SC_GLACIER_GATE;
        for(int i=0;i<50;i++){
            int x=i*10-8, h=16+i*41%45;
            tri(cr,x,0,x+23,0,x+6,h,ice ? 0x83BFE8 : 0x0A121E);
            tri(cr,x,0,x+8,0,x+6,h,ice ? 0xDAFBFF : 0x27415A,.89f);
        }
        rect(cr,176,0,128,t,0x102035);
        for(int side:{-1,1}){
            float x=side<0 ? 181 : 243;
            vbands(cr,x,0,56,t,0x395679,0x18293A,15);
            line(cr,240+side*58,0,240+side*8,t-10,0x8DCEE2,2,.51f);
            rect(cr,240+side*4,0,2,t,0xC9FAFF);
            glow_radial(cr,240+side*5,t-10,47,0x76D0FF,.49f);
        }
        if(ice)for(int j=0;j<10;j++) {
            float x=l+8+j*37,y=(j%2 ? b : t);
            for(int k=0;k<5;k++){
                float dx=((k+j*5)*29%36)-14,dy=(j%2?-1:1)*(6+(j*k)%11);
                line(cr,x,y,x+dx,y+dy,0x214063,2,.6f);
                line(cr,x+2,y,x+dx+2,y+dy,0xC7F6FF,1,.66f);
                x+=dx; y+=dy;
            }
        }
    } else if(scene==SC_EAST_PINE || scene==SC_PINE_HELIPAD) {
        bool fire=scene==SC_EAST_PINE;
        vbands(cr,0,0,480,t,0x131A31,fire?0xDC5425:0x6684AB);
        for(int i=0;i<29;i++)pineCluster(cr,17*i,t,22+i*41%52,0x101526);
        for(int i=0;i<10;i++)glow_radial(cr,25+i*48,t-4,20,fire?0xFF771B:0x94D7FF,.5f);
        if(!fire) {
            circ_o(cr,240,cy,80,0xF8F2C2,4,.37f);
            for(int i:{-1,1})rect(cr,235+i*24,cy-36,10,72,0xF0E9CC,.5f);
            rect(cr,221,cy-5,38,10,0xF0E9CC,.5f);
        }
    }
}

static void drawTopDownArena(cairo_t* cr, int scene, float time) {
    if (scene < 0 || scene >= SC_COUNT) scene = 0;
    ArenaPalette P = arena_palette(scene);
    // 动态房间：按章节采用不同 cols×rows 的 24px 方格，不再是固定大小
    int cols = std::max(6, g.arenaCols), rows = std::max(6, g.arenaRows);
    const float TS = 24.0f;
    const float AX = g.arenaL - g.camX, AY = g.arenaT;
    const float AW = cols * TS, AH = rows * TS;
    float RL = AX, RW = 480.0f - (AX + AW);

    // 房间底色与外围墙体（随战场尺寸变化的宽墙/深墙）
    rect(cr, 0, 0, 480, 360, P.deep, 1.0f);
    rect(cr, 0, 0, 480, AY, P.wall, 1.0f);
    rect(cr, 0, AY, RL, AH, P.wallLo, 1.0f);
    rect(cr, AX + AW, AY, RW, AH, P.wallLo, 1.0f);
    rect(cr, 0, AY + AH, 480, 360 - (AY + AH), P.wallLo, 1.0f);
    for (int i = 0; i < rows; i++) {
        float yy = AY + i * TS;
        rect(cr, 0, yy, RL, 1.0f, P.grout, 0.55f);
        rect(cr, AX + AW, yy, RW, 1.0f, P.grout, 0.55f);
        rect(cr, 0, yy + 1.0f, RL, 1.4f, P.wallHi, 0.10f);
        rect(cr, AX + AW, yy + 1.0f, RW, 1.4f, P.wallHi, 0.10f);
    }
    // 宽阔侧墙的竖向墙板分缝，避免小战场两侧空旷
    for (float gx = AX - 40.0f; gx > 2.0f; gx -= 40.0f) {
        rect(cr, gx, AY, 1.2f, AH, P.grout, 0.42f);
        rect(cr, gx + 1.2f, AY, 1.2f, AH, P.wallHi, 0.08f);
    }
    for (float gx = AX + AW + 40.0f; gx < 478.0f; gx += 40.0f) {
        rect(cr, gx, AY, 1.2f, AH, P.grout, 0.42f);
        rect(cr, gx + 1.2f, AY, 1.2f, AH, P.wallHi, 0.08f);
    }
    for (float gy = AY + AH + 22.0f; gy < 356.0f; gy += 22.0f) rect(cr, 0, gy, 480, 1.0f, P.grout, 0.35f);
    line(cr, AX - 1.0f, AY, AX - 1.0f, AY + AH, P.grout, 3.0f, 0.9f);
    line(cr, AX + AW + 1.0f, AY, AX + AW + 1.0f, AY + AH, P.grout, 3.0f, 0.9f);

    // ---------- 动态 cols×rows 俯视方格地面 ----------
    cairo_save(cr); cairo_rectangle(cr, AX, AY, AW, AH); cairo_clip(cr);
    rect(cr, AX, AY, AW, AH, P.floorA, 1.0f);
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            float x = AX + c * TS, y = AY + r * TS;
            uint32_t h = ad_hash((uint32_t)c, (uint32_t)r, (uint32_t)(scene * 131 + 17));
            uint32_t base = ((r + c) & 1) ? P.floorB : P.floorA;
            float var = (float)(h & 255) / 255.0f;
            base = mixColor(base, (h & 0x100u) ? 0xFFFFFF : 0x000000, 0.025f + var * 0.055f);
            if (scene == SC_CLUB) {
                base = ((r + c) & 1) ? 0x4A3027 : 0x3B251F;
                if (c < 2 || c > cols - 3) base = ((r + c) & 1) ? 0x32201C : 0x291A17;
                base = mixColor(base, (h & 1) ? 0x8A5A3C : 0x120A08, 0.04f + var * 0.05f);
            } else if (scene == SC_CEMETERY) {
                base = ((r + c) & 1) ? 0x343B30 : 0x2C3329;
                bool path = (c >= 4 && c <= 11 && r >= 1) || (r >= 5 && r <= 7);
                if (path) base = ((r + c) & 1) ? 0x4A4E45 : 0x3F443B;
                base = mixColor(base, (h & 1) ? 0x9AB078 : 0x0A0E08, 0.04f + var * 0.06f);
            } else if (scene == SC_GATE) {
                base = ((r + c) & 1) ? 0x2B3432 : 0x242C2B;
                base = mixColor(base, (h & 1) ? 0x6A7A70 : 0x0A0F0E, 0.035f + var * 0.055f);
            } else if (scene == SC_ABYSS) {
                base = ((r + c) & 1) ? 0x221B31 : 0x1B1528;
                base = mixColor(base, (h & 1) ? 0x6A4A98 : 0x05030A, 0.04f + var * 0.06f);
            } else if (scene == SC_DAWN) {
                base = ((r + c) & 1) ? 0x353E50 : 0x2C3444;
                if (((r * 3 + c * 5) % 11) == 0) base = 0x262D3B;
                base = mixColor(base, (h & 1) ? 0x9AB0C8 : 0x0A0D13, 0.04f + var * 0.05f);
            } else if (scene == SC_FURNACE) {
                base = ((r + c) & 1) ? 0x34271F : 0x2C201A;
                base = mixColor(base, (h & 1) ? 0x9A6A48 : 0x080504, 0.03f + var * 0.06f);
            } else if (scene == SC_TUNNEL) {
                base = ((r + c) & 1) ? 0x1E2B3A : 0x182331;
                base = mixColor(base, (h & 1) ? 0x6A9AC0 : 0x04070A, 0.035f + var * 0.05f);
            }
            rect(cr, x, y, TS, TS, base, 1.0f);
            rect(cr, x + 0.8f, y + 0.8f, TS - 1.6f, 1.3f, lighter(base, 0.26f), 0.32f);
            rect(cr, x + 0.8f, y + TS - 2.0f, TS - 1.6f, 1.1f, darker(base, 0.42f), 0.48f);
            rect(cr, x + TS - 1.9f, y + 0.8f, 1.0f, TS - 2.7f, darker(base, 0.42f), 0.36f);
            rect(cr, x, y, TS, 1.15f, P.grout, 0.66f);
            rect(cr, x, y, 1.15f, TS, P.grout, 0.66f);
            rect(cr, x + 1.15f, y + TS - 1.15f, TS - 1.15f, 1.0f, P.wallHi, 0.09f);

            switch (scene) {
                case SC_PROLOGUE: {
                    if ((h % 5) == 0) { float px = x + 7 + (h >> 8) % 9, py = y + 8 + (h >> 12) % 8; ell(cr, px, py, 8.0f, 4.2f, 0x3E5A7A, 0.42f); ell(cr, px - 1.5f, py - 1.0f, 4.0f, 1.6f, 0xA8C8E8, 0.28f); line(cr, px - 5.0f, py + 1.2f, px + 4.0f, py + 1.2f, 0xFF9A4A, 0.8f, 0.24f); }
                    if ((h % 9) == 0) { float px = x + 6 + (h >> 6) % 12, py = y + 6 + (h >> 10) % 12; tri(cr, px, py, px + 4.0f, py + 1.5f, px + 1.2f, py + 3.2f, (h & 2) ? 0xD84A3A : 0xE88A3A, 0.72f); }
                    if ((h % 13) == 0) line(cr, x + 4, y + 5, x + 11, y + 12, P.grout, 1.2f, 0.5f);
                    break;
                }
                case SC_CLUB: {
                    line(cr, x + 2.0f, y + 8.0f, x + TS - 2.0f, y + 8.0f, 0x1A0E0B, 0.9f, 0.34f);
                    line(cr, x + 2.0f, y + 16.0f, x + TS - 2.0f, y + 16.0f, 0x1A0E0B, 0.9f, 0.34f);
                    line(cr, x + 8.0f, y + 8.5f, x + 8.0f, y + 15.5f, 0x1A0E0B, 0.8f, 0.28f);
                    if ((h % 7) == 0) { float px = x + 12, py = y + 12; cairo_move_to(cr, px, py - 5); cairo_line_to(cr, px + 5, py); cairo_line_to(cr, px, py + 5); cairo_line_to(cr, px - 5, py); cairo_close_path(cr); col(cr, 0xE8C078, 0.28f); cairo_set_line_width(cr, 1.0f); cairo_stroke(cr); }
                    break;
                }
                case SC_GARAGE: {
                    if (c == 2 || c == 7 || c == 12) rect(cr, x + 1.0f, y, 2.0f, TS, 0xE8C43A, 0.30f);
                    if ((h % 6) == 0) ell(cr, x + 10 + (h >> 8) % 8, y + 12 + (h >> 12) % 6, 9.0f, 5.0f, 0x0A0C10, 0.42f);
                    if ((h % 11) == 0) { line(cr, x + 2, y + 17, x + 19, y + 9, 0x0A0C10, 1.8f, 0.34f); line(cr, x + 4, y + 21, x + 21, y + 13, 0x0A0C10, 1.2f, 0.24f); }
                    break;
                }
                case SC_FACTORY: {
                    for (int py = 0; py < 2; py++) for (int px = 0; px < 2; px++) {
                        float dx = x + 6.0f + px * 12.0f + (py ? 4.0f : 0.0f), dy = y + 6.0f + py * 12.0f;
                        line(cr, dx - 2.0f, dy, dx + 2.0f, dy, 0x0A0B0D, 1.0f, 0.28f);
                    }
                    if ((h % 7) == 0) ell(cr, x + 12, y + 12, 8.0f, 5.0f, 0x6A3A22, 0.32f);
                    if ((h % 10) == 0) ell(cr, x + 10, y + 15, 9.0f, 4.0f, 0x4A7A9A, 0.32f);
                    break;
                }
                case SC_TUNNEL: {
                    for (int k = 0; k < 4; k++) line(cr, x + 5.0f + k * 4.7f, y + 3.0f, x + 5.0f + k * 4.7f, y + TS - 3.0f, 0x0A1118, 1.4f, 0.62f);
                    line(cr, x + 3.0f, y + 7.0f, x + TS - 3.0f, y + 7.0f, P.wallHi, 0.8f, 0.22f);
                    line(cr, x + 3.0f, y + 17.0f, x + TS - 3.0f, y + 17.0f, 0x090E14, 1.2f, 0.52f);
                    if ((h % 8) == 0) rect(cr, x + 10.0f, y + 11.0f, 4.0f, 2.0f, P.accent, 0.38f);
                    break;
                }
                case SC_HALL: {
                    if ((h % 4) == 0) { line(cr, x + 4, y + 19, x + 19, y + 4, 0xBFD0E0, 0.8f, 0.16f); line(cr, x + 10, y + 19, x + 19, y + 10, 0xBFD0E0, 0.7f, 0.10f); }
                    if ((h % 9) == 0) ell(cr, x + 12, y + 12, 9.0f, 6.0f, 0x1A2028, 0.22f);
                    break;
                }
                case SC_GATE: {
                    if (c == 0 || c == cols - 1 || r == 0 || r == rows - 1) {
                        bool meander = ((c + r) & 1) == 0;
                        rect(cr, x + 4.0f, y + 4.0f, 16.0f, 16.0f, P.accent, meander ? 0.12f : 0.06f);
                        line(cr, x + 5.0f, y + 5.0f, x + 19.0f, y + 5.0f, P.accent, 1.4f, 0.45f);
                        line(cr, x + 19.0f, y + 5.0f, x + 19.0f, y + 19.0f, P.accent, 1.4f, 0.45f);
                        line(cr, x + 19.0f, y + 19.0f, x + 7.0f, y + 19.0f, P.accent, 1.4f, 0.45f);
                        line(cr, x + 7.0f, y + 19.0f, x + 7.0f, y + 9.0f, P.accent, 1.4f, 0.45f);
                    }
                    if ((h % 6) == 0) { line(cr, x + 4, y + 8, x + 12, y + 15, 0x8AB8A8, 0.9f, 0.25f); line(cr, x + 13, y + 6, x + 19, y + 13, 0x8AB8A8, 0.8f, 0.18f); }
                    break;
                }
                case SC_FURNACE: {
                    if ((h % 6) == 0) { float cx0 = x + 12, cy0 = y + 12; uint32_t h2 = (h >> 8); float a = (float)(h2 % 628u) * 0.01f; line(cr, cx0, cy0, cx0 + cosf(a) * 9.0f, cy0 + sinf(a) * 9.0f, 0x1A0E08, 1.6f, 0.6f); line(cr, cx0 + 2, cy0, cx0 + cosf(a + 1.4f) * 7.0f, cy0 + sinf(a + 1.4f) * 7.0f, 0xFF7A2A, 0.9f, 0.34f + 0.12f * sinf(time * 3.0f + c + r)); }
                    if (c == 0 || c == cols - 1 || r == rows - 1) { rect(cr, x + 2, y + 2, 20, 20, 0xFF6A2A, 0.07f + 0.04f * sinf(time * 4.0f + c + r)); line(cr, x + 4, y + 12, x + 20, y + 12, 0xFF9A4A, 1.2f, 0.28f); }
                    break;
                }
                case SC_ABYSS: {
                    if ((h % 4) == 0) { tri(cr, x + 2, y + 2, x + 14, y + 2, x + 2, y + 15, 0x9A6AD8, 0.10f); tri(cr, x + 22, y + 22, x + 10, y + 22, x + 22, y + 10, 0x05030A, 0.20f); }
                    if ((h % 6) == 0) {
                        float px = x + 12, py = y + 12;
                        line(cr, px - 5, py, px + 5, py, P.accent, 1.2f, 0.32f + 0.10f * sinf(time * 2.2f + c));
                        line(cr, px, py - 5, px, py + 5, P.accent, 1.2f, 0.32f + 0.10f * sinf(time * 2.2f + c));
                        cairo_move_to(cr, px - 4, py - 4); cairo_line_to(cr, px, py - 7); cairo_line_to(cr, px + 4, py - 4); col(cr, P.accent, 0.30f); cairo_set_line_width(cr, 1.0f); cairo_stroke(cr);
                    }
                    if ((h % 11) == 0) line(cr, x + 3, y + 20, x + 15, y + 5, 0x05030A, 1.8f, 0.62f);
                    break;
                }
                case SC_DAWN: {
                    if ((h % 5) == 0) { float px = x + 8 + (h >> 8) % 8, py = y + 12 + (h >> 12) % 5; ell(cr, px, py, 9.0f, 4.0f, 0x7A98B8, 0.35f); ell(cr, px - 2.0f, py - 0.8f, 5.0f, 1.6f, 0xFFD890, 0.32f); }
                    if ((h % 8) == 0) { line(cr, x + 4, y + 6, x + 10, y + 10, 0x11151C, 1.1f, 0.6f); line(cr, x + 10, y + 10, x + 8, y + 17, 0x11151C, 1.0f, 0.5f); line(cr, x + 18, y + 19, x + 15, y + 14, 0x3F6A3A, 1.1f, 0.5f); }
                    break;
                }
                case SC_CEMETERY: {
                    if ((h % 3) == 0) { line(cr, x + 2, y + 2, x + 7, y + 2, 0x6A8A52, 1.2f, 0.45f); line(cr, x + 2, y + 2, x + 2, y + 8, 0x6A8A52, 1.2f, 0.40f); line(cr, x + 17, y + 22, x + 22, y + 22, 0x557040, 1.2f, 0.35f); }
                    if ((h % 7) == 0) { float px = x + 8 + (h >> 8) % 9, py = y + 8 + (h >> 12) % 9; ell(cr, px, py, 3.2f, 1.6f, (h & 4) ? 0xB8804A : 0xD8B46A, 0.62f); line(cr, px - 2, py, px + 2, py, 0x5A3E20, 0.7f, 0.5f); }
                    if ((h % 11) == 0) { line(cr, x + 11, y + 5, x + 9, y + 1, 0x4A6A3A, 1.1f, 0.55f); line(cr, x + 11, y + 5, x + 14, y + 1, 0x4A6A3A, 1.1f, 0.50f); line(cr, x + 11, y + 5, x + 11, y + 0.5f, 0x4A6A3A, 1.0f, 0.45f); }
                    break;
                }
                default: break;
            }
        }
    }

    // ---------- 场景专属地面大装饰 ----------
    switch (scene) {
        case SC_PROLOGUE: {
            for (int i = 0; i < 7; i++) {
                float px = 76 + (i * 47) % 320, py = 104 + (i * 41) % 215;
                ell(cr, px, py, 20 + (i % 3) * 5, 8 + (i % 2) * 2, 0x35506E, 0.26f);
                ell(cr, px - 3, py - 1.5f, 10, 2.6f, 0xC8E0FF, 0.16f);
                line(cr, px - 12, py + 2, px + 10, py + 2, 0xFF8A3A, 1.0f, 0.18f);
            }
            for (int i = 0; i < 14; i++) { float px = 58 + (i * 53) % 360, py = 78 + (i * 37) % 260; tri(cr, px, py, px + 4.5f, py + 1.6f, px + 1.0f, py + 3.6f, i % 3 ? 0xC84438 : 0xE8903E, 0.62f); }
            break;
        }
        case SC_CLUB: {
            rect(cr, 204, AY, 72, AH, 0x5A1E22, 0.86f);
            rect(cr, 204, AY, 4, AH, 0xD8A850, 0.85f); rect(cr, 272, AY, 4, AH, 0xD8A850, 0.85f);
            rect(cr, 211, AY, 1.5f, AH, 0xFFE0A0, 0.42f); rect(cr, 267.5f, AY, 1.5f, AH, 0xFFE0A0, 0.42f);
            for (int k = 0; k < 4; k++) {
                float cy = AY + 38 + k * 72;
                cairo_save(cr); cairo_translate(cr, 240, cy);
                for (int d = 0; d < 4; d++) {
                    float a = d * 1.5708f;
                    cairo_move_to(cr, cosf(a) * 24, sinf(a) * 24); cairo_line_to(cr, cosf(a + 1.5708f) * 24, sinf(a + 1.5708f) * 24);
                }
                col(cr, 0xE8C078, 0.42f); cairo_set_line_width(cr, 1.6f); cairo_stroke(cr);
                ad_star(cr, 0, 0, 8, 4, 4, 0.0f, 0xE8C078, 0.30f, 0xFFF0C8, 1.0f, 0.6f);
                cairo_restore(cr);
            }
            for (int i = 0; i < 5; i++) { float px = 96 + i * 67 + 12 * sinf(time * 0.7f + i), py = 110 + (i * 53) % 190; glow_ell(cr, px, py, 48, 26, i % 2 ? 0xFFB060 : 0xE86A8A, 0.08f + 0.03f * sinf(time * 1.4f + i)); }
            break;
        }
        case SC_GARAGE: {
            for (int bx = 96; bx <= 384; bx += 96) line(cr, bx, 74, bx, 338, 0xE8C43A, 2.4f, 0.34f);
            line(cr, 62, 82, 418, 82, 0xE8C43A, 1.6f, 0.22f);
            rect(cr, 62, 78, 356, 8, 0x0B0F14, 0.72f);
            for (int i = 0; i < 24; i++) rect(cr, 66 + i * 14.5f, 80, 8, 4, 0x415060, 0.60f);
            for (int k = 0; k < 3; k++) glow_radial(cr, 128 + k * 112, 224, 54, 0x4AC8FF, 0.07f + 0.02f * sinf(time * 2.0f + k));
            break;
        }
        case SC_FACTORY: {
            for (int i = 0; i < 26; i++) {
                float xx = AX + i * 15.0f;
                bool odd = (i & 1) != 0;
                tri(cr, xx, AY + AH - 8, xx + 7, AY + AH - 8, xx + 11, AY + AH, odd ? 0xE8B83A : 0x15171A, 0.24f);
                tri(cr, xx, AY, xx - 4, AY + 8, xx + 7, AY + 8, odd ? 0xE8B83A : 0x15171A, 0.18f);
            }
            for (int i = 0; i < 6; i++) {
                float px = 90 + (i * 61) % 300, py = 120 + (i * 47) % 190;
                ell(cr, px, py, 18, 7, 0x4A6A82, 0.25f); ell(cr, px - 3, py - 1, 8, 2, 0xB8D0E0, 0.16f);
            }
            line(cr, 76, 190, 108, 202, 0x0C0D0F, 2.2f, 0.62f); line(cr, 108, 202, 118, 226, 0x0C0D0F, 2.0f, 0.58f);
            glow_radial(cr, 396, 294, 38, 0xFF6A3A, 0.20f + 0.07f * sinf(time * 3.4f));
            break;
        }
        case SC_TUNNEL: {
            for (int i = 0; i < 6; i++) {
                float ly = 86 + i * 44;
                rect(cr, AX + 2, ly, 4, 22, 0x7AD8FF, 0.42f + 0.14f * sinf(time * 4.0f + i));
                rect(cr, AX + AW - 6, ly, 4, 22, 0x7AD8FF, 0.42f + 0.14f * sinf(time * 4.0f + i + 1.5f));
                glow_radial(cr, AX + 4, ly + 11, 22, 0x45C8FF, 0.16f);
                glow_radial(cr, AX + AW - 4, ly + 11, 22, 0x45C8FF, 0.16f);
            }
            for (int i = 0; i < 18; i++) { float xx = AX + i * 21.5f; if (i & 1) rect(cr, xx, AY + AH - 5, 10, 5, 0xE8C43A, 0.36f); }
            glow_radial(cr, 240, 336, 70, 0xFF4A4A, 0.10f + 0.04f * sinf(time * 2.6f));
            break;
        }
        case SC_HALL: {
            float cx = 240, cy = 206;
            ell_o(cr, cx, cy, 82, 82, 0xE8C878, 2.2f, 0.42f);
            ell_o(cr, cx, cy, 72, 72, 0xE8C878, 1.0f, 0.30f);
            ell_o(cr, cx, cy, 42, 42, 0xE8C878, 1.6f, 0.45f);
            for (int k = 0; k < 8; k++) {
                float a = k * 0.7854f;
                float ro = (k & 1) ? 40.0f : 78.0f;
                cairo_move_to(cr, cx + cosf(a + 1.5708f) * 8, cy + sinf(a + 1.5708f) * 8);
                cairo_line_to(cr, cx + cosf(a) * ro, cy + sinf(a) * ro);
                cairo_line_to(cr, cx + cosf(a - 1.5708f) * 8, cy + sinf(a - 1.5708f) * 8);
                cairo_close_path(cr);
                col(cr, (k & 1) ? 0xE8C878 : 0xC84A4A, (k & 1) ? 0.20f : 0.14f); cairo_fill(cr);
            }
            ell_o(cr, cx, cy, 14, 14, 0xFFE8B0, 1.8f, 0.62f);
            ad_star(cr, cx, cy, 10, 4, 8, 0.0f, 0xFFE8B0, 0.55f, 0x5A3A20, 1.0f, 0.7f);
            for (int k = 0; k < 4; k++) {
                float px = (k & 1) ? 404 : 76, py = (k < 2) ? 90 : 322;
                cairo_save(cr); cairo_translate(cr, px, py); cairo_rotate(cr, 0.7854f);
                rect_o(cr, -13, -13, 26, 26, 0xE8C878, 1.4f, 0.30f); rect_o(cr, -8, -8, 16, 16, 0xFFE8B0, 1.0f, 0.25f); cairo_restore(cr);
            }
            break;
        }
        case SC_GATE: {
            float cx = 240, cy = 206;
            rect_o(cr, cx - 72, cy - 72, 144, 144, 0xC89848, 2.2f, 0.44f);
            rect_o(cr, cx - 62, cy - 62, 124, 124, 0xFFD890, 1.0f, 0.32f);
            rect_o(cr, cx - 30, cy - 30, 60, 60, 0xC89848, 1.6f, 0.40f);
            for (int k = 0; k < 4; k++) {
                float px = cx + ((k & 1) ? 46 : -46), py = cy + ((k < 2) ? -46 : 46);
                ad_star(cr, px, py, 10, 4.5f, 4, 0.7854f, 0x2A8A7A, 0.24f, 0xFFD890, 1.0f, 0.40f);
            }
            cairo_move_to(cr, cx - 26, cy); cairo_curve_to(cr, cx - 18, cy - 16, cx - 5, cy - 16, cx, cy - 5);
            cairo_curve_to(cr, cx + 5, cy - 16, cx + 18, cy - 16, cx + 26, cy); cairo_curve_to(cr, cx + 15, cy + 15, cx - 15, cy + 15, cx - 26, cy);
            col(cr, 0x1E5A50, 0.22f); cairo_fill_preserve(cr); col(cr, 0xFFD890, 0.42f); cairo_set_line_width(cr, 1.4f); cairo_stroke(cr);
            circ(cr, cx - 11, cy + 1, 4.2f, 0xFFD890, 0.52f); circ(cr, cx + 11, cy + 1, 4.2f, 0xFFD890, 0.52f);
            circ(cr, cx - 11, cy + 1, 1.8f, 0x1A0E0A, 0.90f); circ(cr, cx + 11, cy + 1, 1.8f, 0x1A0E0A, 0.90f);
            line(cr, cx, cy - 4, cx, cy + 16, 0xFFD890, 1.6f, 0.38f);
            line(cr, cx - 12, cy + 20, cx + 12, cy + 20, 0xFFD890, 1.4f, 0.32f);
            for (int k = 0; k < 3; k++) { line(cr, cx - 16 + k * 16, cy - 20, cx - 12 + k * 16, cy - 12, 0xFFD890, 1.2f, 0.28f); }
            ad_barrel(cr, 74, 310, 9, 0xA8823C, 0x3A5A4A);
            ad_barrel(cr, 404, 96, 10, 0xB08A42, 0x3E6050);
            break;
        }
        case SC_FURNACE: {
            for (int side = 0; side < 2; side++) {
                float gx = side == 0 ? AX + 10 : AX + AW - 18;
                for (int i = 0; i < 5; i++) {
                    float gy = AY + 18 + i * 56;
                    rect(cr, gx, gy, 8, 34, 0x1A0C08, 0.82f);
                    rect(cr, gx + 1.5f, gy + 2, 5, 30, 0xFF6A22, 0.62f + 0.20f * sinf(time * 3.0f + i + side));
                    glow_radial(cr, gx + 4, gy + 17, 26, 0xFF6A22, 0.24f);
                }
            }
            for (int i = 0; i < 9; i++) {
                float px = 98 + (i * 67) % 280, py = 112 + (i * 53) % 200;
                float ang = (float)(i % 6) * 0.52f + 0.2f;
                line(cr, px, py, px + cosf(ang) * 26, py + sinf(ang) * 13, 0xFF7A2A, 1.8f, 0.28f + 0.10f * sinf(time * 4.0f + i));
                line(cr, px, py, px + cosf(ang) * 26, py + sinf(ang) * 13, 0xFFE0A0, 0.8f, 0.42f);
            }
            break;
        }
        case SC_ABYSS: {
            float cx = 240, cy = 206;
            for (int i = 0; i < 16; i++) {
                float a = i * 0.3927f + (i % 3) * 0.11f;
                float r0 = 44 + (i % 3) * 10, r1 = 78 + (i % 4) * 18;
                line(cr, cx + cosf(a) * r0, cy + sinf(a) * r0 * 0.72f, cx + cosf(a + 0.14f) * r1, cy + sinf(a + 0.14f) * r1 * 0.72f, 0x0A0612, 2.2f, 0.55f);
                line(cr, cx + cosf(a) * r0, cy + sinf(a) * r0 * 0.72f, cx + cosf(a) * (r1 - 14), cy + sinf(a) * (r1 - 14) * 0.72f, P.accent, 1.0f, 0.20f + 0.08f * sinf(time * 2.0f + i));
            }
            cairo_new_path(cr);
            cairo_move_to(cr, cx - 60, cy); cairo_curve_to(cr, cx - 30, cy - 28, cx + 30, cy - 28, cx + 60, cy);
            cairo_curve_to(cr, cx + 30, cy + 28, cx - 30, cy + 28, cx - 60, cy); cairo_close_path(cr);
            col(cr, 0x3A2458, 0.62f); cairo_fill_preserve(cr); col(cr, P.accent, 0.55f); cairo_set_line_width(cr, 2.0f); cairo_stroke(cr);
            ell(cr, cx, cy, 22, 15, 0xD8A8FF, 0.52f + 0.10f * sinf(time * 2.4f));
            ell(cr, cx, cy, 5.2f, 14, 0x12061E, 0.96f); ell(cr, cx - 8, cy - 4, 5, 2.2f, 0xFFFFFF, 0.50f);
            for (int i = 0; i < 3; i++) ell_o(cr, cx, cy, 70 + i * 12, 44 + i * 8, P.accent, 1.0f, 0.12f);
            for (int k = 0; k < 2; k++) {
                float bx = k == 0 ? 82 : 398, by = k == 0 ? 310 : 96;
                for (int j = 0; j < 4; j++) { line(cr, bx - 14 + j * 9, by + 8, bx - 9 + j * 9, by - 8, 0xD8D0E8, 2.0f, 0.55f); }
                line(cr, bx - 18, by + 8, bx + 18, by + 8, 0xD8D0E8, 2.4f, 0.58f);
            }
            break;
        }
        case SC_DAWN: {
            for (int i = 0; i < 5; i++) {
                float x0 = 60 + i * 72;
                poly(cr, (const float[]){ x0, AY, x0 + 34, AY, x0 + 122, AY + AH, x0 + 72, AY + AH }, 4, 0xFFD890, 0.035f + 0.015f * sinf(time * 0.8f + i));
            }
            for (int i = 0; i < 6; i++) {
                float px = 86 + (i * 59) % 300, py = 100 + (i * 43) % 210;
                ell(cr, px, py, 18 + (i % 3) * 5, 7 + (i % 2) * 2, 0x6A88A8, 0.30f);
                ell(cr, px - 4, py - 1.2f, 9, 2.2f, 0xFFE0A0, 0.36f);
                ell(cr, px + 5, py + 2.0f, 5, 1.4f, 0xA8D8F0, 0.26f);
            }
            for (int i = 0; i < 16; i++) { float px = AX + (i * 71) % 360, py = AY + AH - 8 - (i * 37) % 220; line(cr, px, py, px + 9, py - 4, 0x0C0F14, 1.4f, 0.42f); }
            break;
        }
        case SC_CEMETERY: {
            rect(cr, 216, AY, 48, AH, 0x4A4E45, 0.30f);
            rect(cr, 216, AY, 2, AH, 0x151A12, 0.6f); rect(cr, 262, AY, 2, AH, 0x151A12, 0.6f);
            for (int i = 0; i < 12; i++) line(cr, 222, AY + 12 + i * 24, 258, AY + 12 + i * 24, 0x1A1E16, 1.0f, 0.38f);
            for (int i = 0; i < 18; i++) {
                float px = 64 + (i * 67) % 352, py = 86 + (i * 43) % 248;
                if (px > 210 && px < 270) continue;
                ell(cr, px, py, 3.4f, 1.8f, 0xF0E8D8, 0.58f);
                line(cr, px - 2, py, px + 2, py, 0x9A7A58, 0.8f, 0.5f);
            }
            for (int i = 0; i < 8; i++) glow_radial(cr, 100 + i * 42, 128 + (i * 47) % 180, 26, 0xFFD890, 0.06f + 0.03f * sinf(time * 2.0f + i));
            break;
        }
        default: break;
    }
    cairo_restore(cr);

    // ---------- 战场外框 ----------
    rect_o(cr, AX - 4.0f, AY - 4.0f, AW + 8.0f, AH + 8.0f, P.grout, 5.0f, 0.95f);
    rect_o(cr, AX - 1.5f, AY - 1.5f, AW + 3.0f, AH + 3.0f, P.accent, 2.0f, 0.72f);
    rect_o(cr, AX + 1.0f, AY + 1.0f, AW - 2.0f, AH - 2.0f, P.wallHi, 1.0f, 0.40f);
    for (int k = 0; k < 4; k++) {
        float cx0 = (k & 1) ? AX + AW : AX, cy0 = (k < 2) ? AY : AY + AH;
        float sx = (k & 1) ? -1.0f : 1.0f, sy = (k < 2) ? 1.0f : -1.0f;
        cairo_save(cr); cairo_translate(cr, cx0, cy0); cairo_scale(cr, sx, sy);
        rect(cr, -2, -2, 24, 24, P.wallLo, 0.95f);
        rect_o(cr, -2, -2, 24, 24, P.grout, 2.0f, 0.95f);
        ad_star(cr, 9, 9, 8.5f, 4.0f, 4, 0.0f, P.accent, 0.55f, 0xFFF0C8, 1.2f, 0.75f);
        line(cr, 2, 20, 20, 2, P.accent, 1.4f, 0.4f);
        cairo_restore(cr);
    }

    // ---------- 顶部背景墙：每章原著场景的俯视房间立面 ----------
    switch (scene) {
        case SC_PROLOGUE: {
            vbands(cr, 0, 0, 480, AY, 0x080D1A, 0x1C2940, 6);
            poly(cr, (const float[]){ 0, 38, 0, 30, 52, 30, 52, 20, 96, 20, 96, 38 }, 6, 0x0B111E, 0.95f);
            poly(cr, (const float[]){ 330, 38, 330, 22, 372, 22, 372, 12, 414, 12, 414, 38 }, 6, 0x0A101C, 0.95f);
            poly(cr, (const float[]){ 316, 26, 372, 4, 428, 26 }, 3, 0x121B2E, 0.95f);
            poly(cr, (const float[]){ 88, 24, 126, 4, 164, 24 }, 3, 0x121B2E, 0.95f);
            rect(cr, 372, 6, 8, 16, 0x0B111E, 1.0f);
            for (int i = 0; i < 5; i++) { rect(cr, 42 + i * 38, 33, 6, 8, 0xFFB45A, 0.55f + 0.20f * sinf(time * 9.0f + i * 2.0f)); }
            for (int i = 0; i < 5; i++) { rect(cr, 344 + i * 15, 26, 6, 8, 0xFFB45A, 0.48f + 0.18f * sinf(time * 7.0f + i)); }
            for (int x = 0; x <= 480; x += 12) {
                rect(cr, x, 30, 2.0f, 30, 0x070A10, 0.95f);
                tri(cr, x - 3, 30, x + 5, 30, x + 1, 23, 0x0B1018, 0.95f);
            }
            rect(cr, 0, 38, 480, 2.5f, 0x0B1018, 0.95f); rect(cr, 0, 52, 480, 2.0f, 0x0B1018, 0.90f);
            for (int side = 0; side < 2; side++) {
                float px = side == 0 ? 24 : 432;
                rect(cr, px, 12, 24, 50, 0x27324A, 1.0f); rect_o(cr, px, 12, 24, 50, 0x0A0F18, 2.0f, 0.95f);
                rect(cr, px + 3, 15, 4, 44, 0x3C4A66, 0.6f); rect(cr, px - 2, 10, 28, 4, 0x34425E, 1.0f);
                ad_flame(cr, px + 12, 30, time + side, 10.0f, 0xFF8A2A, 0xFFE0A0);
                glow_radial(cr, px + 12, 28, 34, 0xFF7A2A, 0.28f + 0.06f * sinf(time * 8.0f + side));
            }
            for (int i = 0; i < 12; i++) {
                float lx = 140 + i * 17 + (i % 3) * 4, ly = 20 + (i * 13) % 26;
                line(cr, lx, ly, lx + 9, ly + 8, 0x2A3A24, 1.4f, 0.8f);
                tri(cr, lx + 9, ly + 8, lx + 13, ly + 3, lx + 11, ly + 11, i % 2 ? 0xC84438 : 0xE8903E, 0.85f);
            }
            break;
        }
        case SC_CLUB: {
            vbands(cr, 0, 0, 480, AY, 0x281715, 0x42261E, 5);
            for (int i = 0; i < 16; i++) rect(cr, i * 30, 0, 1.5f, AY, 0x160C0A, 0.45f);
            rect(cr, 0, 44, 480, 4, 0xB88A4A, 0.75f); rect(cr, 0, 48, 480, AY - 48, 0x241411, 1.0f);
            for (int i = 0; i < 12; i++) rect(cr, i * 42 + 4, 51, 30, 1.2f, 0x6A4A30, 0.45f);
            for (int k = 0; k < 2; k++) {
                float wx = k == 0 ? 66 : 334;
                rect(cr, wx, 7, 80, 35, 0x0B1730, 1.0f);
                rect_o(cr, wx, 7, 80, 35, 0xB88A4A, 2.4f, 0.95f);
                line(cr, wx + 40, 7, wx + 40, 42, 0xB88A4A, 1.8f, 0.9f);
                line(cr, wx + 2, 25, wx + 78, 25, 0xB88A4A, 1.4f, 0.8f);
                for (int j = 0; j < 10; j++) rect(cr, wx + 6 + j * 7, 14 + (j * 11) % 18, 3.0f, 4.0f, (j & 2) ? 0xFFD48A : 0xFF9A6A, 0.55f + 0.2f * sinf(time * 1.5f + j));
                rect(cr, wx - 8, 5, 8, 40, 0x6A1E22, 0.92f); rect(cr, wx + 80, 5, 8, 40, 0x6A1E22, 0.92f);
            }
            rect(cr, 174, 10, 132, 42, 0x1A0E0C, 1.0f);
            rect_o(cr, 174, 10, 132, 42, 0xD8A850, 2.0f, 0.85f);
            for (int row = 0; row < 2; row++) {
                rect(cr, 180, 15 + row * 15, 120, 11, 0x5A341E, 0.88f);
                rect(cr, 180, 14 + row * 15, 120, 1.4f, 0xFFD890, 0.62f);
                for (int j = 0; j < 14; j++) {
                    uint32_t bc = (j + row) % 4 == 0 ? 0x7AD8A8 : ((j + row) % 4 == 1 ? 0xE8A04A : ((j + row) % 4 == 2 ? 0xC85A5A : 0x8A9AE8));
                    rect(cr, 184 + j * 8.2f, 17 + row * 15 + (j % 2) * 1.5f, 3.4f, 8.0f - (j % 2) * 1.5f, bc, 0.88f);
                    rect(cr, 184 + j * 8.2f, 16 + row * 15, 1.4f, 2.0f, 0xFFF2D0, 0.65f);
                }
            }
            glow_radial(cr, 240, 32, 66, 0xFFC878, 0.24f + 0.04f * sinf(time * 1.2f));
            line(cr, 240, 0, 240, 8, 0x3A2A1A, 1.6f, 0.9f);
            for (int k = 0; k < 5; k++) {
                float xx = 222 + k * 9;
                line(cr, 240, 8, xx, 16 + (k % 2) * 4, 0xE8C078, 1.2f, 0.85f);
                circ(cr, xx, 18 + (k % 2) * 4, 2.2f, 0xFFE8B0, 0.85f + 0.15f * sinf(time * 4.0f + k));
                glow_radial(cr, xx, 19 + (k % 2) * 4, 10, 0xFFD48A, 0.45f);
            }
            break;
        }
        case SC_GARAGE: {
            vbands(cr, 0, 0, 480, AY, 0x141922, 0x242E3C, 5);
            for (int i = 1; i < 8; i++) line(cr, i * 60, 0, i * 60, AY, 0x0C1017, 1.4f, 0.55f);
            line(cr, 0, 28, 480, 28, 0x0C1017, 1.4f, 0.5f);
            rect(cr, 164, 5, 152, 50, 0x1A222E, 1.0f);
            rect_o(cr, 164, 5, 152, 50, 0x090D13, 2.4f, 0.95f);
            for (int i = 0; i < 9; i++) {
                rect(cr, 169, 9 + i * 5.1f, 142, 3.6f, (i & 1) ? 0x2A3646 : 0x222C3A, 1.0f);
                rect(cr, 169, 9 + i * 5.1f, 142, 1.0f, 0x4A5A70, 0.40f);
            }
            rect(cr, 164, 54, 152, 5, 0xD8B83A, 0.42f);
            for (int i = 0; i < 10; i++) if (i & 1) rect(cr, 164 + i * 15.2f, 54, 8, 5, 0x13181F, 0.88f);
            rect(cr, 234, 23, 12, 5, 0xFF5A4A, 0.72f + 0.20f * sinf(time * 2.5f));
            glow_radial(cr, 240, 25, 24, 0xFF5A4A, 0.25f);
            for (int side = 0; side < 2; side++) {
                float bx = side == 0 ? 54 : 334;
                for (int k = 0; k < 3; k++) {
                    float rx = bx + k * 30;
                    rect(cr, rx, 11, 25, 48, 0x0D131C, 1.0f);
                    rect_o(cr, rx, 11, 25, 48, 0x05080C, 2.0f, 0.95f);
                    rect(cr, rx + 2, 13, 21, 44, 0x16202C, 1.0f);
                    for (int j = 0; j < 8; j++) {
                        float ly = 16 + j * 5.0f;
                        rect(cr, rx + 4, ly, 4.0f, 2.0f, (j + k + side) % 3 == 0 ? 0x5AD8FF : ((j + k) % 3 == 1 ? 0x57E39A : 0x2A5A6A), 0.55f + 0.35f * sinf(time * (4.0f + j * 0.7f) + k + side));
                    }
                    rect(cr, rx + 2, 43, 21, 2, 0x0A0E14, 0.8f);
                }
                for (int i = 0; i < 3; i++) {
                    cairo_move_to(cr, bx - 6, 4 + i * 4);
                    cairo_curve_to(cr, bx + 30, -2 + i * 7, bx + 70, 12 + i * 3, bx + 96, 4 + i * 4);
                    col(cr, i == 0 ? 0x4AC8FF : 0x3A4450, 0.55f); cairo_set_line_width(cr, 1.6f); cairo_stroke(cr);
                }
            }
            glow_radial(cr, 240, 34, 90, 0x4AC8FF, 0.10f + 0.03f * sinf(time * 2.0f));
            break;
        }
        case SC_FACTORY: {
            vbands(cr, 0, 0, 480, AY, 0x1A1D22, 0x2C3138, 5);
            for (int i = 0; i < 60; i++) rect(cr, i * 8, 0, 2.2f, 44, (i & 1) ? 0x3E454F : 0x1C2026, 0.50f);
            rect(cr, 0, 44, 480, 4, 0x3C4650, 0.9f); rect(cr, 0, 48, 480, 14, 0x191C21, 1.0f);
            ad_star(cr, 240, 24, 15, 6.5f, 5, -1.5708f, 0xC8302A, 0.92f, 0xFFD890, 1.4f, 0.7f);
            glow_radial(cr, 240, 24, 34, 0xFF3A2A, 0.22f + 0.06f * sinf(time * 2.0f));
            rect(cr, 0, 6, 186, 6, 0x2E3742, 1.0f); rect(cr, 0, 7.5f, 186, 2, 0x5A6878, 0.5f);
            rect(cr, 294, 6, 186, 6, 0x2E3742, 1.0f); rect(cr, 294, 7.5f, 186, 2, 0x5A6878, 0.5f);
            for (int k = 0; k < 4; k++) { rect(cr, 96 + k * 96, 3, 10, 12, 0x3A4450, 1.0f); rect_o(cr, 96 + k * 96, 3, 10, 12, 0x0B0D10, 1.4f, 0.8f); }
            cairo_save(cr); cairo_translate(cr, 78, 38);
            for (int k = 0; k < 10; k++) { float a = k * 0.6283f; rect(cr, cosf(a) * 17 - 3.5f, sinf(a) * 17 - 3.5f, 7, 7, 0x4A535E, 0.8f); }
            circ(cr, 0, 0, 16, 0x3A424C, 1.0f); circ_o(cr, 0, 0, 16, 0x0C0F12, 2.0f, 0.9f); circ(cr, 0, 0, 6, 0x15181C, 1.0f);
            cairo_restore(cr);
            line(cr, 354, 0, 354, 34, 0x14181E, 3.0f, 0.95f);
            cairo_arc(cr, 354, 40, 6, 3.4f, 5.9f); col(cr, 0xB8A050, 0.9f); cairo_set_line_width(cr, 2.4f); cairo_stroke(cr);
            rect(cr, 340, 50, 28, 8, 0x333A42, 1.0f); rect_o(cr, 340, 50, 28, 8, 0x0A0C0F, 1.4f, 0.9f);
            for (int k = 0; k < 2; k++) { float lx = k == 0 ? 198 : 282; rect(cr, lx - 4, 2, 8, 5, 0x3A2222, 1.0f); circ(cr, lx, 5, 2.6f, 0xFF4A3A, 0.55f + 0.40f * sinf(time * 5.0f + k * 2.0f)); glow_radial(cr, lx, 6, 18, 0xFF3A2A, 0.32f + 0.12f * sinf(time * 5.0f + k * 2.0f)); }
            break;
        }
        case SC_TUNNEL: {
            vbands(cr, 0, 0, 480, AY, 0x0A121B, 0x1C2C3E, 5);
            for (int k = 0; k < 4; k++) { float rx = 16 + k * 34; rect(cr, rx, 0, 8, AY, 0x233346, 0.95f); rect(cr, rx + 2, 0, 2, AY, 0x4A6A88, 0.45f); rect(cr, rx, 12, 8, 3, 0x0B1118, 0.7f); rect(cr, rx, 42, 8, 3, 0x0B1118, 0.7f); rect(cr, 480 - rx - 8, 0, 8, AY, 0x233346, 0.95f); }
            rect(cr, 170, 4, 140, 54, 0x131D29, 1.0f);
            rect_o(cr, 170, 4, 140, 54, 0x060B10, 2.6f, 0.96f);
            rect_o(cr, 176, 9, 128, 42, 0x3E5670, 1.6f, 0.8f);
            rect(cr, 232, 7, 16, 48, 0x0E1620, 1.0f); rect_o(cr, 232, 7, 16, 48, 0x3E5670, 1.2f, 0.6f);
            for (int side = 0; side < 2; side++) {
                float dx = side == 0 ? 197 : 251;
                rect_o(cr, dx - 12, 20, 24, 24, 0x4A627C, 2.0f, 0.8f);
                circ_o(cr, dx, 32, 9, 0x7A98B8, 2.4f, 0.8f);
                for (int k = 0; k < 3; k++) { float a = k * 2.094f + time * 0.3f * (side ? -1 : 1); line(cr, dx, 32, dx + cosf(a) * 8, 32 + sinf(a) * 8, 0x9AC0E0, 1.8f, 0.8f); }
                line(cr, dx - 18, 13, dx + 18, 13, 0x7AD8FF, 2.0f, 0.55f + 0.25f * sinf(time * 4.0f + side));
                glow_radial(cr, dx, 13, 24, 0x45C8FF, 0.30f);
            }
            for (int i = 0; i < 14; i++) if (i & 1) rect(cr, 172 + i * 10, 54, 8, 4, 0xE8C43A, 0.60f);
            for (int side = 0; side < 2; side++) {
                float vx = side == 0 ? 112 : 336;
                rect(cr, vx, 10, 32, 22, 0x0B121A, 1.0f); rect_o(cr, vx, 10, 32, 22, 0x3A4C62, 1.4f, 0.8f);
                for (int j = 0; j < 5; j++) line(cr, vx + 4, 14 + j * 4, vx + 28, 14 + j * 4, 0x2A3A4E, 1.6f, 0.8f);
                circ(cr, side == 0 ? 154 : 326, 20, 3.0f, 0xFF4A3A, 0.55f + 0.35f * sinf(time * 4.0f + side));
                glow_radial(cr, side == 0 ? 154 : 326, 20, 16, 0xFF3A2A, 0.28f);
            }
            break;
        }
        case SC_HALL: {
            vbands(cr, 0, 0, 480, AY, 0x1A2028, 0x343C48, 5);
            rect(cr, 0, 46, 480, 16, 0x171C23, 1.0f); rect(cr, 0, 46, 480, 2, 0xE8C878, 0.55f);
            for (int side = 0; side < 2; side++) {
                float px = side == 0 ? 20 : 442;
                rect(cr, px, 2, 18, 60, 0x3A4350, 1.0f); rect(cr, px + 3, 4, 3, 56, 0x6A788A, 0.45f);
                rect_o(cr, px, 2, 18, 60, 0x0A0D11, 1.8f, 0.9f);
                rect(cr, px - 3, 2, 24, 5, 0x5A6678, 1.0f); rect(cr, px - 3, 57, 24, 5, 0x5A6678, 1.0f);
            }
            for (int i = 0; i < 6; i++) { rect(cr, 170 + i * 3, 22 + i * 6.5f, 140 - i * 6, 6.0f, i & 1 ? 0x46505E : 0x333B47, 1.0f); rect(cr, 170 + i * 3, 22 + i * 6.5f, 140 - i * 6, 1.2f, 0x8A98A8, 0.40f); }
            rect(cr, 196, 4, 88, 24, 0x0C1118, 1.0f); rect_o(cr, 196, 4, 88, 24, 0xC8A050, 2.2f, 0.85f);
            circ(cr, 240, 16, 10, 0x1B222C, 1.0f); circ_o(cr, 240, 16, 10, 0xE8C878, 2.0f, 0.9f);
            line(cr, 240, 16, 240, 9, 0xFFE8B0, 1.6f, 0.9f); line(cr, 240, 16, 246, 18, 0xFFE8B0, 1.4f, 0.9f);
            for (int side = 0; side < 2; side++) {
                float bx = side == 0 ? 74 : 364;
                rect(cr, bx, 6, 42, 34, 0x7A1E26, 0.92f);
                rect(cr, bx + 2, 6, 2, 34, 0xE8C878, 0.75f); rect(cr, bx + 38, 6, 2, 34, 0xE8C878, 0.75f);
                tri(cr, bx, 40, bx + 42, 40, bx + 21, 50, 0x7A1E26, 0.92f);
                ad_star(cr, bx + 21, 22, 9, 4, 5, -1.5708f, 0xE8C878, 0.72f, 0x4A1218, 1.0f, 0.8f);
                float lx = side == 0 ? 124 : 356;
                ad_flame(cr, lx, 40, time + side * 1.3f, 7.0f, 0xFFB45A, 0xFFF0C0);
                glow_radial(cr, lx, 34, 26, 0xFFB45A, 0.28f);
            }
            break;
        }
        case SC_GATE: {
            vbands(cr, 0, 0, 480, AY, 0x1B2221, 0x323C38, 5);
            for (int i = 0; i < 24; i++) { rect(cr, i * 20 + 3, 5, 14, 3, 0x3D4A44, 0.55f); rect(cr, i * 20 + 3, 12, 3, 9, 0x3D4A44, 0.50f); }
            rect(cr, 156, 2, 168, 60, 0x1A2622, 1.0f);
            rect_o(cr, 156, 2, 168, 60, 0x080C0A, 3.0f, 0.95f);
            for (int side = 0; side < 2; side++) {
                float dx = side == 0 ? 162 : 240;
                rect(cr, dx, 7, 78, 52, side == 0 ? 0x4A5A4C : 0x45554A, 1.0f);
                rect_o(cr, dx, 7, 78, 52, 0x1A241E, 2.0f, 0.95f);
                for (int j = 0; j < 6; j++) for (int k = 0; k < 3; k++) {
                    float nx = dx + 6 + k * 33 + (j & 1) * 5, ny = 12 + j * 8.2f;
                    circ(cr, nx, ny, 1.5f, 0xA8B8A0, 0.62f); circ(cr, nx - 0.4f, ny - 0.4f, 0.7f, 0xE8E0C0, 0.65f);
                }
                for (int j = 0; j < 3; j++) ell(cr, dx + 18 + j * 22, 22 + (j % 2) * 22, 13, 5, 0x5AA890, 0.28f);
                circ_o(cr, dx + 39, 36, 12, 0x2A3A32, 3.0f, 0.9f);
                circ_o(cr, dx + 39, 36, 8, 0xFFD48A, 2.0f, 0.72f);
                circ_o(cr, dx + 39, 43, 6, 0xD8A850, 2.6f, 0.85f);
                circ(cr, dx + 34, 31, 2.5f, 0x101814, 0.9f); circ(cr, dx + 44, 31, 2.5f, 0x101814, 0.9f);
                line(cr, dx + 34, 43, dx + 44, 43, 0x1A241E, 1.6f, 0.9f);
            }
            rect(cr, 238, 7, 4, 52, 0x16201C, 1.0f); rect(cr, 239, 8, 1.4f, 50, 0xFFD48A, 0.45f);
            for (int side = 0; side < 2; side++) {
                float px = side == 0 ? 96 : 352;
                rect(cr, px, 0, 32, 62, 0x2E3835, 1.0f); rect_o(cr, px, 0, 32, 62, 0x0A100E, 2.0f, 0.95f);
                for (int j = 0; j < 5; j++) {
                    float yy = 12 + j * 9;
                    cairo_move_to(cr, px + 4, yy); cairo_curve_to(cr, px + 16, yy - 5, px + 18, yy + 6, px + 28, yy + 1);
                    col(cr, 0x6A7A6A, 0.72f); cairo_set_line_width(cr, 2.0f); cairo_stroke(cr);
                    circ(cr, px + 6 + (j % 2) * 20, yy + 2, 2.2f, 0x9AB08A, 0.7f);
                }
                float bx = side == 0 ? 146 : 334;
                rect(cr, bx - 9, 50, 18, 8, 0x3A2E1E, 1.0f); rect_o(cr, bx - 9, 50, 18, 8, 0x0D0B08, 1.4f, 0.9f);
                ad_flame(cr, bx, 46, time + side * 1.1f, 11.0f, 0xFF8A2A, 0xFFE8B0);
                glow_radial(cr, bx, 40, 36, 0xFFA04A, 0.30f + 0.06f * sinf(time * 9.0f + side));
            }
            break;
        }
        case SC_FURNACE: {
            vbands(cr, 0, 0, 480, AY, 0x140F0D, 0x30211B, 5);
            for (int r = 0; r < 6; r++) for (int c = 0; c < 24; c++) {
                float bx = c * 20 + (r & 1) * 10, by = r * 10;
                rect_o(cr, bx, by, 20, 10, 0x0B0706, 1.0f, 0.55f);
                if ((r * 7 + c) % 5 == 0) rect(cr, bx + 2, by + 2, 12, 4, 0x4A3026, 0.34f);
            }
            rect(cr, 168, 4, 144, 58, 0x171210, 1.0f);
            rect_o(cr, 168, 4, 144, 58, 0x060404, 3.0f, 0.95f);
            for (int i = 0; i < 12; i++) { rect(cr, 174 + i * 11, 10, 7, 46, 0x241B17, 1.0f); rect(cr, 174 + i * 11, 10, 2, 46, 0x3A2C24, 0.5f); }
            cairo_new_path(cr);
            cairo_move_to(cr, 192, 54); cairo_curve_to(cr, 188, 30, 214, 14, 240, 10); cairo_curve_to(cr, 266, 14, 292, 30, 288, 54); cairo_close_path(cr);
            col(cr, 0xFF6A1A, 0.72f + 0.12f * sinf(time * 6.0f)); cairo_fill(cr);
            cairo_new_path(cr);
            cairo_move_to(cr, 206, 54); cairo_curve_to(cr, 204, 36, 224, 24, 240, 20); cairo_curve_to(cr, 256, 24, 276, 36, 274, 54); cairo_close_path(cr);
            col(cr, 0xFFD060, 0.82f + 0.10f * sinf(time * 8.0f)); cairo_fill(cr);
            for (int i = 0; i < 5; i++) rect(cr, 190 + i * 23, 24, 5, 34, 0x120C0A, 0.92f);
            rect(cr, 168, 54, 144, 6, 0x2A1A14, 1.0f); rect(cr, 168, 54, 144, 1.6f, 0xFFB060, 0.40f);
            glow_radial(cr, 240, 44, 98, 0xFF6A1A, 0.40f + 0.08f * sinf(time * 5.0f));
            for (int side = 0; side < 2; side++) {
                float px = side == 0 ? 54 : 350;
                rect(cr, px, 12, 76, 8, 0x332C28, 1.0f); rect(cr, px, 14, 76, 2, 0x6A5A50, 0.45f);
                rect(cr, px + 10, 12, 8, 44, 0x2A2420, 1.0f); rect(cr, px + 12, 14, 2, 40, 0x5A4E44, 0.45f);
                rect(cr, px, 44, 76, 7, 0x2E2723, 1.0f);
                circ(cr, px + 58, 29, 7, 0x1A1614, 1.0f); circ_o(cr, px + 58, 29, 7, 0xC8A050, 1.6f, 0.75f);
                line(cr, px + 58, 29, px + 61, 25, 0xFF8A4A, 1.2f, 0.85f);
                glow_radial(cr, px + 58, 29, 12, 0xFF6A2A, 0.24f);
            }
            for (int k = 0; k < 5; k++) circ_o(cr, 160, 8 + k * 8, 3.0f, 0x4A4038, 1.4f, 0.8f);
            break;
        }
        case SC_ABYSS: {
            vbands(cr, 0, 0, 480, AY, 0x0B0812, 0x1D1630, 5);
            for (int i = 0; i < 8; i++) {
                float rx = (i < 4 ? 78 + i * 22 : 402 - (i - 4) * 22);
                cairo_new_path(cr); cairo_move_to(cr, rx, 58); cairo_curve_to(cr, rx - 10, 36, rx + 8, 16, rx + (i < 4 ? 8 : -8), 6);
                col(cr, 0x9A92A8, 0.40f); cairo_set_line_width(cr, 3.2f); cairo_stroke(cr);
                col(cr, 0xD8D0E8, 0.24f); cairo_set_line_width(cr, 1.2f); cairo_stroke(cr);
            }
            cairo_save(cr); cairo_translate(cr, 240, 30);
            cairo_new_path(cr); cairo_move_to(cr, -34, 4); cairo_curve_to(cr, -26, -18, 26, -18, 34, 4); cairo_curve_to(cr, 20, 18, -20, 18, -34, 4); cairo_close_path(cr);
            col(cr, 0x2A2434, 0.96f); cairo_fill_preserve(cr); col(cr, 0x09060E, 2.4f); cairo_stroke(cr);
            tri(cr, -28, -8, -46, -28, -14, -14, 0xA8A0B8, 0.58f); tri(cr, 28, -8, 46, -28, 14, -14, 0xA8A0B8, 0.58f);
            ell(cr, -13, 1, 6.0f, 4.2f, 0xC89AFF, 0.62f + 0.25f * sinf(time * 3.0f)); ell(cr, 13, 1, 6.0f, 4.2f, 0xC89AFF, 0.62f + 0.25f * sinf(time * 3.0f));
            ell(cr, -13, 1, 1.5f, 4.0f, 0x12061E, 0.95f); ell(cr, 13, 1, 1.5f, 4.0f, 0x12061E, 0.95f);
            for (int k = 0; k < 6; k++) tri(cr, -12 + k * 5, 12, -8 + k * 5, 12, -7 + k * 5, 19, 0xD8D0E8, 0.62f);
            glow_radial(cr, 0, 2, 44, 0x8A5AFF, 0.26f + 0.06f * sinf(time * 2.2f));
            cairo_restore(cr);
            for (int side = 0; side < 2; side++) {
                float cx0 = side == 0 ? 26 : 426;
                for (int k = 0; k < 4; k++) {
                    float bx = cx0 + k * 8 - (side ? 8 : 0), by = 58 - (k % 2) * 8;
                    float hh = 16 + k * 5;
                    poly(cr, (const float[]){ bx - 5, by, bx + 5, by, bx + (side ? -3 : 3), by - hh }, 3, k % 2 ? 0x8A5AD8 : 0x6A48B0, 0.78f);
                    line(cr, bx, by, bx + (side ? -2 : 2), by - hh + 2, 0xE0C0FF, 1.2f, 0.55f);
                }
                glow_radial(cr, cx0 + 12, 46, 38, 0x8A5AFF, 0.28f);
            }
            break;
        }
        case SC_DAWN: {
            vbands(cr, 0, 0, 480, AY, 0x1A263C, 0xE8905A, 10);
            rect(cr, 0, 30, 480, AY - 30, 0xFFC078, 0.32f);
            glow_radial(cr, 240, 38, 78, 0xFFD890, 0.62f + 0.05f * sinf(time * 0.8f));
            circ(cr, 240, 38, 13, 0xFFF2C8, 0.92f);
            for (int i = 0; i < 7; i++) {
                float a = -1.5708f + (i - 3) * 0.24f + 0.03f * sinf(time * 0.6f + i);
                line(cr, 240 + cosf(a) * 16, 38 + sinf(a) * 16, 240 + cosf(a) * 150, 38 + sinf(a) * 150, 0xFFE8B0, i == 3 ? 3.0f : 1.4f, 0.20f);
            }
            for (int side = 0; side < 2; side++) {
                for (int k = 0; k < 5; k++) {
                    float bx = side == 0 ? k * 26 : 480 - (k + 1) * 26;
                    float hh = 16 + ((k * 13 + 7) % 26);
                    rect(cr, bx, AY - hh, 24, hh, 0x0C121C, 0.95f);
                    if (k % 2 == 0) rect(cr, bx + 4, AY - hh - 5, 8, 5, 0x0C121C, 0.95f);
                    for (int j = 0; j < 3; j++) if ((k + j) % 2 == 0) rect(cr, bx + 5 + j * 6, AY - hh + 6 + (j * 5) % 10, 3, 4, 0xFFD48A, 0.35f);
                }
            }
            for (int i = 0; i < 9; i++) { float rx = 86 + i * 37; rect(cr, rx, 48, 18, 14, 0x2A3140, 0.94f); line(cr, rx + 4, 48, rx + 7, 34, 0x0C1118, 1.6f, 0.85f); line(cr, rx + 11, 48, rx + 16, 38, 0x0C1118, 1.3f, 0.75f); }
            poly(cr, (const float[]){ 240, 20, 420, AY, 60, AY }, 3, 0xFFD890, 0.09f);
            break;
        }
        case SC_CEMETERY: {
            vbands(cr, 0, 0, 480, AY, 0x1D2630, 0x556A6A, 6);
            rect(cr, 0, 34, 480, AY - 34, 0x8AA0A0, 0.18f);
            poly(cr, (const float[]){ 0, 42, 84, 20, 166, 44, 242, 28, 330, 46, 412, 20, 480, 40, 480, AY, 0, AY }, 9, 0x18231E, 0.78f);
            for (int side = 0; side < 2; side++) {
                for (int k = 0; k < 3; k++) {
                    float px = side == 0 ? 30 + k * 30 : 450 - k * 30;
                    ad_pine(cr, px, AY, 46.0f - k * 5, 0x163024, 0x1E3A2A);
                }
            }
            rect(cr, 186, 8, 108, 54, 0x303A36, 1.0f);
            rect_o(cr, 186, 8, 108, 54, 0x0A100D, 2.6f, 0.95f);
            tri(cr, 178, 10, 302, 10, 240, -2, 0x3C4842, 1.0f);
            rect_o(cr, 202, 15, 76, 38, 0x5A6A60, 1.6f, 0.8f);
            for (int j = 0; j < 4; j++) line(cr, 210, 22 + j * 7, 270, 22 + j * 7, 0x8A9A8A, 1.2f, 0.45f - j * 0.06f);
            rect(cr, 212, 52, 56, 8, 0x3A3226, 1.0f); rect(cr, 212, 52, 56, 1.6f, 0xC8B480, 0.65f);
            rect(cr, 220, 42, 6, 11, 0x6A3A1E, 1.0f); rect(cr, 221, 39, 4, 4, 0xE8D8B8, 1.0f); rect(cr, 221, 45, 4, 4, 0xD8C8A8, 0.9f);
            rect(cr, 234, 43, 5, 9, 0xD8E4E8, 0.92f); rect(cr, 234, 40, 5, 3, 0xC8D4D8, 0.9f);
            rect(cr, 248, 45, 3, 7, 0xD8D0C0, 0.92f); rect(cr, 255, 45, 3, 7, 0xD8D0C0, 0.92f);
            for (int k = 0; k < 2; k++) { line(cr, 262 + k * 5, 42, 270 + k * 3, 53, 0x8A5A2A, 1.6f, 0.9f); rect(cr, 262 + k * 5, 42, 3, 2, 0xB86A2A, 0.9f); }
            for (int k = 0; k < 3; k++) { float sx0 = 245 + k * 2; cairo_move_to(cr, sx0, 39); cairo_curve_to(cr, sx0 + 6 * sinf(time * 1.2f + k), 30, sx0 - 5, 22, sx0 + 3 * sinf(time + k), 12); col(cr, 0xD0D8D0, 0.22f); cairo_set_line_width(cr, 1.4f); cairo_stroke(cr); }
            ad_lantern(cr, 158, 62, time, 0xFFD08A, true);
            ad_lantern(cr, 322, 62, time + 0.7f, 0xFFD08A, true);
            for (int i = 0; i < 3; i++) ell(cr, 80 + i * 140 + sinf(time * 0.2f + i) * 20, 46 + (i % 2) * 8, 70, 12, 0xC8D8D8, 0.06f);
            break;
        }
        default: break;
    }

    // ---------- 外围侧墙主题装饰 ----------
    for (int side = 0; side < 2; side++) {
        float mx = side == 0 ? 0.0f : 432.0f;
        float cx0 = side == 0 ? 24.0f : 456.0f;
        line(cr, side == 0 ? 46.0f : 434.0f, AY, side == 0 ? 46.0f : 434.0f, AY + AH, P.grout, 2.4f, 0.85f);
        line(cr, side == 0 ? 43.0f : 437.0f, AY, side == 0 ? 43.0f : 437.0f, AY + AH, P.accent, 1.0f, 0.35f);
        switch (scene) {
            case SC_PROLOGUE:
                for (int i = 0; i < 3; i++) {
                    float ly = 98 + i * 100;
                    rect(cr, mx + (side == 0 ? 12 : 28), ly, 8, 16, 0x2A3346, 1.0f); rect_o(cr, mx + (side == 0 ? 12 : 28), ly, 8, 16, 0x0B1018, 1.4f, 0.9f);
                    ad_flame(cr, cx0, ly + 2, time + i * 1.4f + side * 0.7f, 7.0f, 0xFF8A2A, 0xFFE0A0);
                }
                for (int i = 0; i < 5; i++) line(cr, mx + 4 + (i * 11) % 36, 70 + i * 55, mx + 12 + (i * 17) % 30, 88 + i * 55, 0x3A5A34, 1.4f, 0.6f);
                break;
            case SC_CLUB:
                for (int i = 0; i < 3; i++) {
                    float ly = 102 + i * 102;
                    rect(cr, cx0 - 3, ly, 6, 14, 0xC8A050, 0.85f);
                    ad_flame(cr, cx0, ly - 1, time + i * 1.1f + side, 5.2f, 0xFFB45A, 0xFFF0C0);
                    if (i < 2) { ad_barrel(cr, cx0, ly + 40, 9, 0x5A1E22, 0xC8A050); rect_o(cr, cx0 - 7, ly + 37, 14, 6, 0xE8C078, 1.0f, 0.55f); }
                }
                break;
            case SC_GARAGE:
                for (int i = 0; i < 5; i++) {
                    float ry = 70 + i * 56;
                    rect(cr, mx + 6, ry, 36, 42, 0x0D131C, 1.0f); rect_o(cr, mx + 6, ry, 36, 42, 0x05080C, 1.6f, 0.95f);
                    for (int j = 0; j < 6; j++) rect(cr, mx + 10 + (j % 2) * 16, ry + 5 + j * 5.6f, 6, 2.0f, (j + i + side) % 2 ? 0x5AD8FF : 0x57E39A, 0.45f + 0.35f * sinf(time * (3.0f + j * 0.5f) + i));
                    rect(cr, mx + 27, ry + 4, 4, 36, 0x26303E, 0.55f);
                }
                break;
            case SC_FACTORY:
                for (int i = 0; i < 3; i++) {
                    float ly = 96 + i * 100;
                    rect(cr, mx + 4, ly, 40, 8, 0x39424C, 1.0f); rect(cr, mx + 4, ly + 1.5f, 40, 2, 0x6A7888, 0.45f);
                    rect(cr, mx + 18, ly - 5, 10, 18, 0x2C343C, 1.0f); rect_o(cr, mx + 18, ly - 5, 10, 18, 0x090B0E, 1.2f, 0.85f);
                    circ(cr, cx0, ly + 4, 3.2f, 0xFF4A3A, 0.5f + 0.4f * sinf(time * 4.0f + i + side)); glow_radial(cr, cx0, ly + 4, 18, 0xFF3A2A, 0.25f);
                }
                for (int i = 0; i < 3; i++) ad_barrel(cr, cx0, 76 + i * 112 + (side ? 24 : 0), 8.5f, 0x4A3A2C, 0x2A3038);
                break;
            case SC_TUNNEL:
                for (int i = 0; i < 4; i++) {
                    float ly = 78 + i * 74;
                    rect(cr, cx0 - 2, ly, 4, 42, 0x7AD8FF, 0.40f + 0.16f * sinf(time * 4.0f + i + side));
                    glow_radial(cr, cx0, ly + 21, 28, 0x45C8FF, 0.20f);
                    rect(cr, mx + (side == 0 ? 34 : 4), ly + 8, 10, 22, 0x1A2634, 1.0f); rect_o(cr, mx + (side == 0 ? 34 : 4), ly + 8, 10, 22, 0x070C12, 1.4f, 0.9f);
                    circ(cr, side == 0 ? 39 : 441, ly + 19, 2.4f, 0xFF4A4A, 0.7f + 0.3f * sinf(time * 5.0f + i)); glow_radial(cr, side == 0 ? 39 : 441, ly + 19, 16, 0xFF3A3A, 0.28f);
                    if (i % 2 == 0) line(cr, side == 0 ? 30 : 450, ly + 19, side == 0 ? 47 : 433, ly + 19, 0xFF4A4A, 1.2f, 0.45f);
                }
                break;
            case SC_HALL:
                for (int i = 0; i < 3; i++) {
                    float py = 68 + i * 102;
                    rect(cr, mx + 12, py, 24, 86, 0x3A4350, 1.0f); rect(cr, mx + 15, py + 3, 4, 80, 0x6A788A, 0.42f);
                    rect_o(cr, mx + 12, py, 24, 86, 0x0A0D11, 1.8f, 0.9f);
                    rect(cr, mx + 8, py - 3, 32, 6, 0x5A6678, 1.0f); rect(cr, mx + 8, py + 83, 32, 6, 0x5A6678, 1.0f);
                    ad_flame(cr, cx0, py + 4, time + i + side, 6.6f, 0xFFB45A, 0xFFF0C0);
                }
                break;
            case SC_GATE:
                for (int i = 0; i < 3; i++) {
                    float ly = 82 + i * 96;
                    rect(cr, mx + 10, ly, 28, 58, 0x27332F, 1.0f); rect_o(cr, mx + 10, ly, 28, 58, 0x090E0C, 1.8f, 0.95f);
                    cairo_move_to(cr, mx + 14, ly + 12); cairo_curve_to(cr, mx + 24, ly + 4, mx + 30, ly + 24, mx + 34, ly + 18);
                    cairo_curve_to(cr, mx + 28, ly + 34, mx + 18, ly + 42, mx + 15, ly + 50);
                    col(cr, 0x7A8A6A, 0.65f); cairo_set_line_width(cr, 2.0f); cairo_stroke(cr);
                    circ(cr, mx + 22, ly + 26, 3.0f, 0x9AB08A, 0.65f);
                    ad_star(cr, cx0, ly + 50, 5, 2.2f, 4, 0.7854f, P.accent, 0.5f, 0xFFE8B0, 1.0f, 0.6f);
                }
                break;
            case SC_FURNACE:
                for (int i = 0; i < 4; i++) {
                    float ly = 74 + i * 72;
                    rect(cr, cx0 - 5, ly, 10, 26, 0x1A0C08, 0.92f);
                    rect(cr, cx0 - 3, ly + 2, 6, 22, 0xFF6A22, 0.62f + 0.18f * sinf(time * 4.0f + i + side));
                    glow_radial(cr, cx0, ly + 13, 26, 0xFF5A1A, 0.25f + 0.05f * sinf(time * 4.0f + i));
                    if (i < 2) { line(cr, mx + 6, ly - 6, mx + 42, ly - 6, 0x3A302A, 2.4f, 0.85f); rect(cr, mx + 18, ly - 12, 12, 10, 0x2A221E, 1.0f); rect_o(cr, mx + 18, ly - 12, 12, 10, 0x080605, 1.4f, 0.9f); }
                }
                break;
            case SC_ABYSS:
                for (int i = 0; i < 4; i++) {
                    float ly = 68 + i * 74;
                    rect(cr, 0, ly + 12, 48, 5, 0x2A1C44, 0.8f);
                    glow_ell(cr, cx0, ly + 15, 26, 16, 0x8A5AFF, 0.24f + 0.08f * sinf(time * 2.5f + i + side));
                    for (int k = 0; k < 3; k++) {
                        float bx = cx0 - 12 + k * 10, hh = 14 + (k % 2) * 8;
                        poly(cr, (const float[]){ bx - 4, ly + 24, bx + 4, ly + 24, bx + (k % 2 ? 2 : -2), ly + 24 - hh }, 3, k % 2 ? 0x9A6AE0 : 0x6A4AB0, 0.76f);
                    }
                    line(cr, mx + 4, ly + 30, mx + 44, ly + 38, 0x0A0612, 1.8f, 0.6f);
                }
                break;
            case SC_DAWN:
                for (int i = 0; i < 3; i++) {
                    float ly = 84 + i * 96;
                    rect(cr, mx + 4, ly, 40, 34, 0x2A3344, 0.94f); rect_o(cr, mx + 4, ly, 40, 34, 0x121822, 1.8f, 0.9f);
                    line(cr, mx + 12, ly, mx + 16, ly - 14, 0x0C1118, 1.8f, 0.85f); line(cr, mx + 28, ly, mx + 25, ly - 10, 0x0C1118, 1.4f, 0.75f);
                    line(cr, mx + 8, ly + 8, mx + 30, ly + 12, 0x111722, 1.2f, 0.6f); line(cr, mx + 30, ly + 12, mx + 24, ly + 28, 0x111722, 1.2f, 0.6f);
                    for (int k = 0; k < 3; k++) line(cr, mx + 8 + k * 11, ly + 34, mx + 12 + k * 9, ly + 24, 0x4A7A4A, 1.4f, 0.55f);
                }
                break;
            case SC_CEMETERY:
                for (int i = 0; i < 4; i++) {
                    float ly = 62 + i * 72 + (side ? 16 : 0);
                    if (i % 2 == 0) ad_pine(cr, cx0 + (side ? 4 : -4), ly + 26, 42, 0x163024, 0x203E2E);
                    else {
                        rect(cr, cx0 - 12, ly, 24, 26, 0x3A443E, 1.0f); rect_o(cr, cx0 - 12, ly, 24, 26, 0x0A0F0D, 1.8f, 0.9f);
                        tri(cr, cx0 - 15, ly, cx0, ly - 8, cx0 + 15, ly, 0x4A5650, 1.0f);
                        line(cr, cx0 - 6, ly + 8, cx0 + 6, ly + 8, 0x7A8A7A, 1.2f, 0.55f); line(cr, cx0 - 5, ly + 13, cx0 + 3, ly + 13, 0x7A8A7A, 1.0f, 0.45f);
                        ad_lantern(cr, cx0, ly + 44, time + i, 0xFFD08A, true);
                    }
                }
                break;
            default: break;
        }
    }

    // ---------- 底部前沿压墙（紧贴动态战场下沿） ----------
    rect(cr, 0, AY + AH + 2, 480, 7, P.wall, 1.0f);
    rect(cr, 0, AY + AH + 2, 480, 1.6f, P.wallHi, 0.50f);
    rect(cr, 0, AY + AH + 2, 480, 1.2f, P.accent, 0.30f);
    rect_o(cr, 0, AY + AH + 2, 480, 7, P.grout, 1.2f, 0.9f);
    for (int i = 0; i < 16; i++) rect(cr, 8 + i * 30, AY + AH + 4.0f, 18, 2.4f, P.accent, 0.30f);

}


static void ensure_arena_bg(int scene) {
    if (scene < 0 || scene >= SC_COUNT) scene = 0;
    if (g_arenaBg && g_arenaBgScene == scene && g_arenaBgCols == g.arenaCols && g_arenaBgRows == g.arenaRows) return;
    if (g_arenaBg) { cairo_surface_destroy(g_arenaBg); g_arenaBg = nullptr; }
    g_arenaBgScene = scene; g_arenaBgCols = g.arenaCols; g_arenaBgRows = g.arenaRows;
    g_arenaBg = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, (int)VIEW_W, (int)VIEW_H);
    cairo_t* c = cairo_create(g_arenaBg);
    cairo_set_operator(c, CAIRO_OPERATOR_SOURCE); cairo_set_source_rgba(c, 0, 0, 0, 1); cairo_paint(c);
    cairo_set_operator(c, CAIRO_OPERATOR_OVER);
    cairo_set_antialias(c, CAIRO_ANTIALIAS_NONE);
    drawTopDownArena(c, scene, 0.0f);
    story_architecture(c,scene);
    cairo_destroy(c);
}

// ============================ 动态战场：场景障碍 / 回血补给 / 互动出口 ============================
static void drawArenaProp(cairo_t* cr, const ArenaProp& pr, const ArenaPalette& P, float time) {
    float x = pr.x - g.camX, y = pr.y, w = pr.w, h = pr.h;
    // 统一投影
    rect(cr, x + 2.5f, y + h - 3.0f, w, 5.0f, 0x000000, 0.32f);
    rect(cr, x + 4.5f, y + h + 1.0f, w, 3.0f, 0x000000, 0.22f);
    switch (pr.kind) {
        case 0: { // 管道：钢铁圆筒 + 法兰 + 蒸汽
            if (w >= h) {
                float my = y + h * 0.5f;
                rect(cr, x, y, w, h, 0x0B0F14, 0.96f);
                rect(cr, x + 2, y + 2, w - 4, h - 4, 0x3A4A5C, 1.0f);
                rect(cr, x + 2, y + 2, w - 4, 3.0f, 0x7C94AC, 0.55f);
                rect(cr, x + 2, y + h - 5, w - 4, 3.0f, 0x18222E, 0.85f);
                for (float fx = x + 8; fx < x + w - 4; fx += 16) {
                    rect(cr, fx, y - 1, 4, h + 2, 0x1C2632, 1.0f);
                    rect(cr, fx + 1, y + 1, 1.5f, h - 2, P.accent, 0.55f);
                    circ(cr, fx + 2, y + 3, 1.2f, 0xD8E8F8, 0.7f);
                }
                for (int k = 0; k < 2; k++) {
                    float sx = x + w * (k == 0 ? 0.28f : 0.74f);
                    float sp = fmodf(time * 0.8f + k * 0.4f, 1.0f);
                    ell(cr, sx + 4.0f * sp, my - 9.0f - sp * 13.0f, 4.0f + sp * 5.0f, 3.0f + sp * 4.0f, 0xD8EEFF, 0.16f * (1.0f - sp));
                }
                glow_radial(cr, x + w * 0.5f, my, 28.0f, P.accent, 0.12f);
            } else {
                rect(cr, x, y, w, h, 0x0B0F14, 0.96f);
                rect(cr, x + 2, y + 2, w - 4, h - 4, 0x3A4A5C, 1.0f);
                rect(cr, x + 2, y + 2, 3.0f, h - 4, 0x7C94AC, 0.55f);
                rect(cr, x + w - 5, y + 2, 3.0f, h - 4, 0x18222E, 0.85f);
                for (float fy = y + 10; fy < y + h - 6; fy += 18) {
                    rect(cr, x - 1, fy, w + 2, 4, 0x1C2632, 1.0f);
                    rect(cr, x + 1, fy + 1, w - 2, 1.5f, P.accent, 0.55f);
                }
                for (int k = 0; k < 2; k++) {
                    float sy0 = y + h * (k == 0 ? 0.3f : 0.75f);
                    float sp = fmodf(time * 0.8f + k * 0.45f, 1.0f);
                    ell(cr, x + 7.0f + sp * 9.0f, sy0 - sp * 10.0f, 3.0f + sp * 4.0f, 3.5f + sp * 4.0f, 0xD8EEFF, 0.15f * (1.0f - sp));
                }
            }
            break;
        }
        case 1: { // 木箱/军用补给箱
            bool metal = (g.sceneId == SC_FACTORY || g.sceneId == SC_FURNACE || g.sceneId == SC_GARAGE);
            uint32_t c = metal ? 0x46505C : 0x6A4B32, cd = darker(c, 0.35f), ch = lighter(c, 0.35f);
            rect(cr, x, y, w, h, 0x090B0F, 0.98f);
            rect(cr, x + 2, y + 2, w - 4, h - 4, c, 1.0f);
            rect(cr, x + 2, y + 2, w - 4, 3.0f, ch, 0.65f);
            rect(cr, x + 2, y + h - 5, w - 4, 3.0f, cd, 0.9f);
            rect(cr, x + 5, y + 5, w - 10, h - 10, cd, 0.65f);
            line(cr, x + 5, y + 5, x + w - 5, y + h - 5, ch, 1.8f, 0.55f);
            line(cr, x + w - 5, y + 5, x + 5, y + h - 5, ch, 1.8f, 0.55f);
            for (int k = 0; k < 4; k++) {
                float bx = (k & 1) ? x + w - 5.0f : x + 2.5f, by = (k < 2) ? y + 2.5f : y + h - 5.0f;
                rect(cr, bx, by, 3.0f, 3.0f, 0xB8C0C8, 0.75f);
            }
            rect(cr, x + w * 0.42f, y + h * 0.40f, w * 0.16f, h * 0.20f, P.accent, 0.7f);
            break;
        }
        case 2: { // 石柱/钢柱
            bool steel = (g.sceneId == SC_TUNNEL || g.sceneId == SC_GARAGE || g.sceneId == SC_HALL);
            uint32_t c = steel ? 0x4A5868 : 0x3A423C, ch = lighter(c, 0.35f), cd = darker(c, 0.40f);
            rect(cr, x - 2, y - 2, w + 4, h + 4, 0x080B0E, 0.98f);
            rect(cr, x, y, w, h, c, 1.0f);
            rect(cr, x + 2, y + 2, w - 4, h - 4, lighter(c, 0.12f), 1.0f);
            rect(cr, x + 2, y + 2, 3.0f, h - 4, ch, 0.60f);
            rect(cr, x + w - 5, y + 2, 3.0f, h - 4, cd, 0.80f);
            rect(cr, x - 2, y - 1, w + 4, 4.0f, ch, 0.72f);
            rect(cr, x - 2, y + h - 3, w + 4, 4.0f, cd, 0.85f);
            for (int k = 1; k <= 2; k++) rect(cr, x + 3, y + h * k / 3.0f, w - 6, 1.3f, 0x0A0D10, 0.55f);
            rect(cr, x + w * 0.5f - 2.0f, y + h * 0.35f, 4.0f, h * 0.30f, P.accent, 0.35f);
            if (!steel) { rect(cr, x + 2, y + h - 9, 5, 5, 0x4A7A42, 0.45f); rect(cr, x + w - 8, y + 5, 4, 6, 0x4A7A42, 0.35f); }
            break;
        }
        case 3: { // 俱乐部酒桌/沙发
            rect(cr, x, y, w, h, 0x0C0808, 0.96f);
            rect(cr, x + 2, y + 2, w - 4, h - 4, 0x7A2630, 0.96f);
            rect(cr, x + 2, y + 2, w - 4, 3.0f, 0xC85A5A, 0.55f);
            rect(cr, x + 4, y + 4, w - 8, h - 8, 0x3A2420, 0.95f);
            rect(cr, x + w * 0.30f, y + h * 0.30f, w * 0.40f, h * 0.40f, 0x5A1E26, 1.0f);
            circ(cr, x + w * 0.42f, y + h * 0.46f, 2.2f, 0xFFE2A0, 0.85f);
            circ(cr, x + w * 0.62f, y + h * 0.56f, 1.8f, 0x7AD8A8, 0.85f);
            line(cr, x + 4, y + h - 5, x + w - 4, y + h - 5, 0xD8A850, 1.2f, 0.55f);
            break;
        }
        case 4: { // 墓碑
            rect(cr, x, y, w, h, 0x0A0F0C, 0.96f);
            rect(cr, x + 2, y + 2, w - 4, h - 4, 0x434C46, 1.0f);
            rect(cr, x + 4, y + 3, w - 8, 4.0f, 0x6A766C, 0.60f);
            rect(cr, x + w * 0.32f, y + 8, 3.0f, h * 0.42f, 0x1A221C, 0.85f);
            rect(cr, x + w * 0.32f, y + 8 + h * 0.12f, w * 0.36f, 2.5f, 0x1A221C, 0.85f);
            rect(cr, x + 3, y + h - 10, 6, 4, 0x4A7A42, 0.50f);
            rect(cr, x + w - 9, y + 8, 5, 5, 0x4A7A42, 0.40f);
            line(cr, x + 5, y + h - 3, x + w - 5, y + h - 3, 0x18201A, 2.0f, 0.8f);
            break;
        }
        case 5: { // 深渊紫晶
            glow_radial(cr, x + w * 0.5f, y + h * 0.5f, 30.0f + 3.0f * sinf(time * 2.0f + pr.id), 0x8A5AFF, 0.26f);
            rect(cr, x, y + h - 5, w, 5, 0x090512, 0.6f);
            poly(cr, (const float[]){ x + 2, y + h - 2, x + 4, y + h * 0.35f, x + w * 0.35f, y + 2, x + w * 0.52f, y + h - 2 }, 4, 0x6A48B0, 0.95f);
            poly(cr, (const float[]){ x + w * 0.42f, y + h - 2, x + w * 0.62f, y + h * 0.18f, x + w - 2, y + h * 0.55f, x + w - 2, y + h - 2 }, 4, 0x8A5AD8, 0.95f);
            line(cr, x + 8, y + h - 4, x + w * 0.35f, y + 5, 0xE0C0FF, 1.6f, 0.75f);
            line(cr, x + w * 0.62f, y + h * 0.24f, x + w - 6, y + h * 0.60f, 0xE0C0FF, 1.4f, 0.65f);
            rect(cr, x + 2, y + 2, 5, 5, 0xC89AFF, 0.45f);
            break;
        }
        case 6: { // 机柜/机械设备
            rect(cr, x, y, w, h, 0x070B10, 0.98f);
            rect(cr, x + 2, y + 2, w - 4, h - 4, 0x182430, 1.0f);
            rect(cr, x + 2, y + 2, w - 4, 3.0f, 0x4A6A80, 0.60f);
            for (int j = 0; j < 5; j++) {
                float ly = y + 7 + j * (h - 14) / 5.0f;
                rect(cr, x + 5, ly, w - 10, 2.2f, 0x0E161F, 0.95f);
                rect(cr, x + 6, ly + 0.4f, 4.0f, 1.5f, (j & 1) ? 0x5AD8FF : 0x57E39A, 0.55f + 0.35f * sinf(time * 4.0f + j + pr.id));
                rect(cr, x + w - 10, ly + 0.4f, 3.0f, 1.5f, 0xFFB050, 0.65f + 0.25f * sinf(time * 3.0f + j));
            }
            glow_radial(cr, x + w * 0.5f, y + h * 0.5f, 26.0f, 0x45C8FF, 0.14f);
            break;
        }
        case 7: { // 铁桶 / 气罐
            ad_barrel(cr, x + w * 0.5f, y + h * 0.5f + 1.0f, std::min(w, h) * 0.52f, 0x4A5A4A, 0x2A3238);
            break;
        }
        case 8: { // 火盆
            circ(cr, x + w * 0.5f, y + h * 0.52f, w * 0.46f, 0x1A1410, 1.0f);
            circ_o(cr, x + w * 0.5f, y + h * 0.52f, w * 0.46f, 0x9A7A4A, 2.0f, 0.85f);
            circ(cr, x + w * 0.5f, y + h * 0.52f, w * 0.30f, 0x2A1A12, 1.0f);
            ad_flame(cr, x + w * 0.5f, y + h * 0.5f, time + pr.id * 0.7f, w * 0.42f, 0xFF8A2A, 0xFFE8B0);
            break;
        }
        case 9: { // 互动控制台：可启动机关解锁出口
            bool ready = g.beatClearPending && g.exitGateActive && !g.consoleUsed && g.exitMode == 2;
            uint32_t sc = g.consoleUsed ? 0x57E39A : (ready ? 0x5AD8FF : 0xE8B24A);
            glow_radial(cr, x + w * 0.5f, y + h * 0.5f, ready ? 34.0f + 4.0f * sinf(time * 5.0f) : 24.0f, sc, ready ? 0.34f : 0.18f);
            rect(cr, x, y, w, h, 0x060A0E, 0.98f);
            rect(cr, x + 2, y + 2, w - 4, h - 4, 0x1E2A36, 1.0f);
            rect(cr, x + 4, y + 4, w - 8, h * 0.42f, 0x0A121A, 1.0f);
            rect_o(cr, x + 4, y + 4, w - 8, h * 0.42f, sc, 1.4f, 0.9f);
            for (int k = 0; k < 4; k++) rect(cr, x + 6 + k * 4.5f, y + 7 + (k % 2) * 3.0f, 3.0f, 1.8f, sc, 0.65f + 0.25f * sinf(time * 6.0f + k));
            for (int k = 0; k < 5; k++) rect(cr, x + 5 + k * 3.4f, y + h - 9, 2.0f, 2.0f, k == 0 ? 0xFF6A5A : 0x7A98B0, 0.8f);
            rect(cr, x + w - 8, y + h * 0.54f, 4.0f, h * 0.26f, sc, 0.8f);
            if (ready) {
                float bob = 2.0f * sinf(time * 4.0f);
                draw_text(cr, u8"机关", x + w * 0.5f, y - 16 + bob, 9.0f, sc, 0.95f, 700, 1, -1, -1, true, 0.8f);
            }
            break;
        }
        case 10: { // 断墙 / 车辆残骸
            rect(cr, x, y, w, h, 0x0A0D12, 0.96f);
            rect(cr, x + 2, y + 2, w - 4, h - 4, 0x39424E, 1.0f);
            rect(cr, x + 2, y + 2, w - 4, 3.0f, 0x6A7684, 0.55f);
            for (int k = 0; k < 3; k++) {
                float cx0 = x + w * (0.22f + k * 0.28f);
                line(cr, cx0, y + 3, cx0 + 7, y + h * 0.52f, 0x0C1016, 1.6f, 0.85f);
                line(cr, cx0 + 7, y + h * 0.52f, cx0 - 4, y + h - 4, 0x0C1016, 1.4f, 0.75f);
                line(cr, cx0 + 2, y + h * 0.55f, cx0 + 11, y + h - 7, 0x0C1016, 1.2f, 0.60f);
            }
            rect(cr, x + 3, y + h - 9, 8, 5, 0x4A6A42, 0.45f);
            line(cr, x + 4, y - 3, x + 10, y + 3, 0x6A7280, 1.8f, 0.9f);
            line(cr, x + w - 9, y - 2, x + w - 4, y + 4, 0x6A7280, 1.5f, 0.85f);
            break;
        }
        default: break;
    }
    rect_o(cr, x, y, w, h, 0xFFF0D0, 1.0f, 0.12f);
}

#include "pixel_world.h"
static void drawArenaPropsAndPickups(cairo_t* cr,float time){
    ArenaPalette P=arena_palette(g.sceneId);
    pixel::waypoints(cr,time);
    // 场景障碍/掩体
    for(const auto& pr:g.props) if(pr.x<g.arenaR && pr.x+pr.w>g.camX-90 && pr.x<g.camX+570)drawArenaProp(cr,pr,P,time);
    // 回血补给
    for (const auto& pk : g.pickups) {
        if(pk.taken||pk.x>g.arenaR)continue;
        float px = pk.x - g.camX, py = pk.y - 10.0f + sinf(time * 3.0f + pk.x) * 1.4f;
        uint32_t c1 = pk.kind == 0 ? 0x5AD8FF : (pk.kind == 1 ? 0xFF9A5A : 0x9AE8A8);
        uint32_t c2 = pk.kind == 0 ? 0xE8FBFF : (pk.kind == 1 ? 0xFFE0A0 : 0xE8FFF0);
        glow_radial(cr, px, py, 22.0f + 2.0f * sinf(time * 4.0f + pk.x), c1, 0.30f);
        rect(cr, px - 10, pk.y - 1.5f, 20, 4.0f, 0x05070B, 0.34f);
        // 垂直光柱 + 物品像素图标
        for (int k = 0; k < 3; k++) rect(cr, px - 6 + k * 5.0f, py - 20 - fmodf(time * 18.0f + k * 7.0f, 16.0f), 1.6f, 9.0f, c2, 0.20f);
        if (pk.kind == 0) {
            rect(cr, px - 4, py - 6, 8, 12, 0x0A0D12, 0.95f);
            rect(cr, px - 3, py - 5, 6, 10, c1, 1.0f);
            rect(cr, px - 3, py - 5, 2, 10, c2, 0.62f);
            rect(cr, px - 4, py - 8, 8, 3, 0xB8C8D8, 1.0f);
        } else if (pk.kind == 1) {
            line(cr, px - 5, py + 6, px + 5, py - 7, 0x8A5A2A, 2.0f, 1.0f);
            rect(cr, px - 4, py - 4, 6, 5, 0xB85A2A, 1.0f); rect(cr, px + 1, py - 7, 5, 5, 0xD87A3A, 1.0f);
            rect(cr, px - 1, py - 5, 2, 2, c2, 0.85f);
        } else {
            rect(cr, px - 3, py - 7, 6, 12, 0xD8ECF0, 0.95f);
            rect(cr, px - 2, py - 5, 4, 9, c1, 0.92f);
            rect(cr, px - 2, py - 10, 4, 3, 0xC8D8E0, 1.0f);
            rect(cr, px - 2, py - 2, 4, 3, 0xFFF2C8, 0.88f);
        }
        rect(cr, px - 5, py - 17, 10, 2.0f, c2, 0.72f); rect(cr, px - 1.6f, py - 20.4f, 3.2f, 8.8f, c2, 0.72f);
    }
    // 场景提示：清场后自行推进/机关互动
    if (g.beatClearPending && g.exitGateActive && g.exitMode == 2 && !g.exitGateOpen) {
        for (const auto& pr : g.props) if (pr.kind == 9) {
            float cx = pr.x + pr.w * 0.5f - g.camX, cy = pr.y + pr.h * 0.5f;
            for (int k = 0; k < 4; k++) {
                float a0 = time * 2.2f + k * 1.5708f;
                line(cr, cx + cosf(a0) * 24.0f, cy + sinf(a0) * 18.0f, cx + cosf(a0) * 30.0f, cy + sinf(a0) * 22.5f, 0x7AD8FF, 2.0f, 0.7f);
            }
            break;
        }
    }
}

static void drawInterludeFloor(cairo_t* cr) {
    float t=g.sceneT;
    if (g.sceneId==SC_THRONE) abyssClock(cr,240,206,118,t,0.32f);
    if (g.sceneId==SC_RESONANCE) {
        for (int i=0;i<18;i++) for (int side : {-1,1}) {
            float x=36+i*24, y=206+side*100;
            line(cr,x,y,x+10,y+side*5,0xFB955B,3,0.67f);
            if(i%3==0) line(cr,x,y,x+70,y+side*115,0xAC94AE,2,0.4f);
        }
    }
    for (const auto& e : g.enemies) {
        if (!e.alive || e.act<0) continue;
        if(e.type == ET_DEADPOOL && e.variant == 3 && e.act == 0) {
            line(cr,e.x-g.camX,e.y,e.aimX-g.camX,e.aimY,0xFF927A,1,0.6f);
            circ_o(cr,e.aimX-g.camX,e.aimY,29,0xFF8069,1.5f,0.88f);
        }
        if(e.phaseId==BOSS_HUO) {
            bool vertical=e.act==1;
            float a=std::min(1.0f,e.actT/e.windupT);
            float x=e.aimX-g.camX,y=e.aimY;
            float l=g.arenaL-g.camX,r=g.arenaR-g.camX;
            if(vertical) rect(cr,x-17,g.arenaT,34,g.arenaB-g.arenaT,0xFF694A,0.14f+a*0.18f);
            else rect(cr,l,y-17,r-l,34,0xFF694A,0.14f+a*0.18f);
            for(float v : {-17.f,17.f,17.f*(1-a),-17.f*(1-a)}) {
                if(vertical) line(cr,x+v,g.arenaT,x+v,g.arenaB,0xFFB276,1.4f,0.86f);
                else line(cr,l,y+v,r,y+v,0xFFB276,1.4f,0.86f);
            }
        } else if(e.phaseId==BOSS_REMNANT) {
            auto dial=[&](float x,float y) {
                x-=g.camX;
                circ(cr,x,y,39,0xEA1832,0.22f);
                abyssClock(cr,x,y,39,e.actT*4,0.92f);
                circ_o(cr,x,y,39*(1-e.actT/e.windupT),0xFF6170,2,0.96f);
            };
            dial(e.aimX,e.aimY);
            if(e.patIdx>1) dial(e.rewindX,e.rewindY);
        }
    }
}
// 利用原来的击破淡出时间完成接力，不暂停输入，也不增加结算等待。
static void drawLastPass(cairo_t* cr,const Enemy& e) {
    float t=e.deathT;
    if(t>1.35f) return;
    bool king=e.phaseId==BOSS_REMNANT;
    float x=e.x-g.camX,y=e.y-(king ? 36 : 24), side=x>240 ? -1.f : 1.f;
    float f=clampf(t/0.58f,0,1), fade=clampf((1.35f-t)*2,0,1);
    float bx=x+side*176*(1-f), by=y-(king ? 10 : 32)*sinf(f*3.14159f);
    if(king) {
        abyssClock(cr,x,y,70,-t*2,fade*0.66f);
        drawHeroSprite(cr,H_LHX,x+side*89,y+40,side<0?1:-1,0,false,1.45f,fade,false,0xFFD08C,0.25f);
        if (t<0.58f) {
            line(cr,x,y,x+side*67,y+7,0xFC2545,5,1);
            tri(cr,x+side*78,y+9,x+side*60,y+1,x+side*59,y+12,0xFF9A76,1);
        }
    } else {
        float d=std::max(0.f,t-0.58f)*45;
        line(cr,x-d,y-24-d,x-d,y,0xC9E8FF,4,fade);
        line(cr,x+d,y,x+2*d,y+20+d,0xC9E8FF,4,fade);
    }
    drawHeroSprite(cr,H_LPY,x+side*176,y+38,side<0?1:-1,1,true,1.4f,fade,false,0,0);
    if (t<0.58f) {
        line(cr,bx+side*34,by,bx,by,0xFFCA55,3,0.92f);
        circ(cr,bx,by,8,0x131123);
        circ_o(cr,bx,by,8,0xFFDC72,2,1);
        line(cr,bx-7,by-3,bx+7,by+3,0xFFBC56,1,1);
    } else {
        float d=(t-0.58f)*115;
        if(!king){
            drawHeroSprite(cr,H_LJZ,x+side*(38-d),y+22,side<0?1:-1,1,true,1.35f,fade,true,0xBBEFFF,0);
            line(cr,x-68,y+15,x+68,y-15,0xCFFAFF,3,fade);
            line(cr,x-53,y-34,x+53,y+10,0xFAFDFF,2,fade);
        }
        for(int i=0;i<25;i++) {
            float a=i*2.4f,u=x+d*cosf(a),v=y+d*sinf(a);
            tri(cr,u,v,u+6*cosf(a),v+6*sinf(a),u+3,v-3,i%3 ? 0xFFF0AA : 0xFF495C,fade);
        }
    }
}
static void draw_story_floor(cairo_t* cr) {
    const auto& c=g.story;
    float px=g.playerX-g.camX,py=g.playerY,t=g.sceneT;
    if(g.sceneId==SC_IRON_ALLEY || g.sceneId==SC_SPILLWAY) {
        for(int i=0;i<49;i++) {
            float x=480-fmodf(i*71+t*58,480),y=fmodf(i*37+t*190,360);
            if(c.pureT>0 && hypotf(x-px,y-py+18)<61)continue;
            line(cr,x,y,x-3,y+10,0xCCEFFF,1,.36f);
        }
    }
    if(g.sceneId==SC_EAST_PINE)for(int i=0;i<54;i++){
        float x=fmodf(73*i+t*31,480), y=360-fmodf(47*i+t*(31+i%38),360);
        rect(cr,x,y,1.3f,3,0xFFA039,.68f);
    }
    if(g.sceneId==SC_TOWER_LIGHT_32)for(int i=0;i<12;i++) {
        float a=t*.46f+i*.523599f;
        float x=240+cosf(a)*88,y=206+sinf(a)*88;
        line(cr,x-7*sinf(a),y+7*cosf(a),x+7*sinf(a),y-7*cosf(a),0xFFFFFF,4,.89f);
    }
    if(c.sweepT>0) {
        StoryThreat kind=story_threat();
        float k=1-c.sweepT/STORY_WARN,x=c.sweepX-g.camX,y=c.sweepY;
        if(kind==ST_HEAT || kind==ST_FOG) {
            float r=kind==ST_HEAT ? 35 : 63;
            int co=kind==ST_HEAT ? 0xFF7936 : 0x94F59D;
            circ(cr,x,y,r,co,.11f+.17f*k);
            circ_o(cr,x,y,r,co,1.5f,.9f);
            for(int i=0;i<7;i++) {
                float a=i*.8976f+k;
                ell_arc(cr,x,y,r*(1-k),r*(1-k),a,a+.64f,co,2,1);
                if(kind==ST_FOG)ell(cr,x+cosf(a)*r*.58f,y+sinf(a)*r*.58f,27,14,co,.12f);
            }
        } else {
            float x1,y1,x2,y2; story_line(x1,y1,x2,y2); x1-=g.camX; x2-=g.camX;
            int co=kind==ST_GRID ? 0x613AEC : kind==ST_LIGHT ? 0xDB144D : 0xFF9D31;
            cairo_save(cr);cairo_rectangle(cr,x1,g.arenaT,x2-x1,g.arenaB-g.arenaT);cairo_clip(cr);
            line(cr,x1,y1,x2,y2,co,24,.09f+.13f*k);
            line(cr,x1,y1,x2,y2,co,1+2*k,.89f);
            for(float side:{-1.f,1.f}) {
                float d=side*(1-k)*21;
                line(cr,x1,y1+d,x2,y2+d,co,1,.85f);
            }
            for(int j=0;j<15;j++){
                float f=fmodf(j+k*2,15)/15;
                rect(cr,x1+(x2-x1)*f,y1+(y2-y1)*f-1,6,2,0xFFFFFF,.88f);
            }
            cairo_restore(cr);
        }
    }
    if(c.pureT>0) {
        circ(cr,px,py,60,0x9AFAFF,.112f);
        circ_o(cr,px,py,60,0x5DC9E4,2,.72f);
        for(int i=0;i<5;i++) {
            float a=i*1.256637f+t*2.1f;
            ell_arc(cr,px,py,60,60,a,a+1.02f,0xE2FFFF,1.8f,i<c.deflections?.97f:.23f);
            if(i<c.deflections) circ(cr,px+60*cosf(a),py+60*sinf(a),2.5f,0xFFFFFF);
        }
    }
    for(auto& e:g.enemies) if(e.alive && e.boss) {
        float x=e.x-g.camX,y=e.y;
        if(e.phaseId==BOSS_LINLI_2)for(int i=0;i<3;i++) {
            float x0=221+i*19,y0=g.arenaT;
            if(i>=e.feeders){
                line(cr,x0,y0,x0-5,y0+13,0x343942,5);
                line(cr,x0-4,y0+11,x0-8,y0+17,0xff9043,2);
                rect(cr,x0-5,y0-12,10,12,0x1e2236);
                continue;
            }
            int co=!e.gridLive()?0xffbc68:e.exposed ? 0x46FFB7 : 0x7DDFFF;
            line(cr,x0,y0,x,y,0x0F2248,4,.86f);line(cr,x0,y0,x,y,co,1.5f,.9f);
            float u=fmodf(t*1.3f+.3f*i,1);
            circ(cr,x0+(x-x0)*u,y0+(y-y0)*u,2.8f,0xFFFFFF);
            rect(cr,x0-6,y0-12,12,15,0x14243A);
            rect(cr,x0-4,y0-8,8,9,co);
            if(!e.exposed) rect(cr,x0-7,y0-7,14,6,0x92A8C2);
        }
        if(g.overclockT>0 && g.stageIdx>=MANOR && e.act>=0 && e.actStep==0 &&
           (e.act==13 || e.act==14 || e.act==16 || e.act==17 || e.act==19)) {
            for(int i=0;i<4;i++) {
                float a=i*1.5708f+.2f;
                ell_arc(cr,e.aimX-g.camX,e.aimY,20,20,a,a+.89f,0xFFDD66,2,1);
            }
        }
    }
}
static void draw_story_effects(cairo_t* cr) {
    const auto& c=g.story;
    float px=g.playerX-g.camX,py=g.playerY,t=g.sceneT;
    if(c.bladeT>0) {
        cairo_save(cr); cairo_translate(cr,c.bladeX-g.camX,c.bladeY-18);
        cairo_rotate(cr,atan2f(c.bladeFromY-g.playerY,c.bladeFromX-g.playerX)+(c.bladeReturning ? 3.14159f : 0));
        for(int i=-1;i<=1;i++) line(cr,-53,i*3,-6,i*2,0xA2EFFF,1,.55f);
        line(cr,-11,0,18,0,0x387399,5);line(cr,-10,-1,19,-1,0xF2FFFF,2);
        tri(cr,17,-2,24,-2,17,2,0xFFFFFF);
        rect(cr,-19,-2,10,4,0x132B44);rect(cr,-20,-2,3,4,0xDFB16C);cairo_restore(cr);
    }
    if(c.pureT>0) {
        ell_arc(cr,px,py,60,68,3.14f,6.28f,0xD6FFFF,1.4f,.72f);
        for(int i=0;i<14;i++) {
            float a=i*.4488f+t*2;
            line(cr,px+60*cosf(a),py+60*sinf(a),px+66*cosf(a),py+66*sinf(a)-4,0xB3FFFF,1,.69f);
        }
    }
    if(c.bloodT>0 && g.active==H_QYD) {
        glow_radial(cr,px,py-33,20,0xFF9126,.66f);
        line(cr,px-6,py-33,px+6,py-33,0xFFF284,2);
        for(int i=0;i<3;i++)ell_arc(cr,px,py-12,28+i*5,14+i*5,t*6+i*2,t*6+i*2+1.6f,0xFFBA3C,1.5f,.85f);
    }
    for(const auto& e:g.enemies) if(e.boss && e.alive) {
        float x=e.x-g.camX,y=e.y-42;
        if(e.openingT>0) {
            for(int sign:{-1,1}){
                line(cr,x+sign*14,y-9,x+sign*6,y,0xFFE39B,3);
                line(cr,x+sign*14,y+9,x+sign*6,y,0xFFE39B,3);
            }
            if(e.type==ET_BLIND_BEAST)for(int i=0;i<17;i++){
                float a=i*2.4f+6*t;
                rect(cr,x+cosf(a)*30,y+sinf(a)*11,4,3,0x0D0D12,.94f);
            }
        } else if(e.type==ET_ZHANG_MIRROR && e.mirrorCount>0) {
            for(int i=0;i<std::min(3,e.mirrorCount);i++) {
                float a=t*2+i*2.0944f,u=x+cosf(a)*34,v=y+sinf(a)*24;
                tri(cr,u,v-10,u-7,v+5,u+5,v+7,0xF6D277);
                tri(cr,u,v-10,u,v+2,u+5,v+7,0xFFFCEC);
            }
        }
    }
}

static void drawCombatCues(cairo_t* cr) {
    float px=g.playerX-g.camX;
    if(g.active==H_CSJ) for(int i=0;i<g.haste;++i) {
        float x=px-(18+i*6)*g.playerFacing;
        line(cr,x,g.playerY-8,x-6*g.playerFacing,g.playerY-3,0x78FFBE,2,0.95f);
    }
    if(g.redQteFxKind==1 && g.redQteFxT>0.41f) {
        glow_radial(cr,px,g.playerY-31,16,0xFFBD33,0.7f);
        line(cr,px-15,g.playerY-31,px+15,g.playerY-31,0xFFEB92,1.4f,1);
    }
    for(const auto& z:g.zones) if(!z.dead && z.kind==ZK_WIND_EYE && z.age>=1.25f) {
        for(int i=0;i<3;++i) {
            float a=g.sceneT*5+i*2.094f;
            ell_arc(cr,z.x-g.camX,z.y,z.radius*0.7f,z.radius*0.4f,a,a+1,0xFFE697,2,0.95f);
        }
    }
    if(g.riposteT>0) {
        float x=g.playerX-g.camX;
        for(int s : {-1,1}) line(cr,x+s*7,g.playerY-55,x+s*16,g.playerY-61,0xFFD575,3,0.96f);
    }
    for(const auto& e:g.enemies) {
        if(!e.alive && (e.phaseId==BOSS_HUO || e.phaseId==BOSS_REMNANT)) drawLastPass(cr,e);
        if(!e.alive) continue;
        float x=e.x-g.camX, y=e.y-21;
        if(e.scanT>0 || e.packets){
            float d=e.scanT>0?13:17;
            for(int a:{-1,1})for(int b:{-1,1}){
                line(cr,x+a*d,y+b*d,x+a*(d-5),y+b*d,0x80faff,1.6f);
                line(cr,x+a*d,y+b*d,x+a*d,y+b*(d-5),0x80faff,1.6f);
            }
            for(int i=0;i<(e.scanT>0?3:e.packets);i++)rect(cr,x-7+5*i,y-d-5,4,3,0x80faff);
        }
        for(int i=0;i<e.timeCuts;i++) {
            float u=x+(i-1)*7;
            line(cr,u-6,y+10,u+6,y-10,0x122C47,4,0.8f);
            line(cr,u-6,y+10,u+6,y-10,0xC2FAFF,2,1);
        }
    }
    if(g.overclockT<=0 && g.sonarT<=0) return;
    for(const auto& p:g.projs) {
        float t=predicted_impact(p);
        if(t<=0) continue;
        float x=p.x-g.camX, y=p.y-15;
        for(int i=1;i<7;i++) {
            float u=t*i/7;
            rect(cr,x+p.vx*u-1,y+p.vy*u-1,2,2,0x89F9FF,0.9f);
        }
        circ_o(cr,x+p.vx*t,y+p.vy*t,5,0x9FEBFF,1,0.75f);
    }
}

#include "pixel_encounter.h"
#ifdef GOUZU_RAID
#include "../raid/presentation.h"
#endif
static void renderWorldPixels(cairo_t* cr) {
    pixel::landscape(cr);
    drawArenaPropsAndPickups(cr, (float)g.time);
    drawInterludeFloor(cr);
    draw_story_floor(cr);
    pixel::arenaCue(cr);
#ifdef GOUZU_RAID
    raid::huntFloor(cr);
#endif
    drawZonesFloor(cr, g.camX, (float)g.time);
    drawLiuGuardFloor(cr, g.camX, (float)g.time);
    auto behind=[](FxKind k){return k==FXK_PILLAR||k==FXK_BURST||k==FXK_SIGIL;};
    for(const auto& f:g.fxs)if(f.delay<=0&&behind(f.kind))drawFxEntityPixel(cr,f,g.camX,(float)g.time);
    // 残影
    for (auto& gh : g.ghosts) {
        uint32_t tint = gh.mode == 1 ? (uint32_t)gh.color : HEROES[(int)clampf((float)gh.hero, 0.0f, (float)(HERO_COUNT - 1))].color;
        float a = gh.alpha * clampf(gh.life / std::max(0.01f, gh.maxLife), 0, 1) * 0.9f;
        drawHeroSprite(cr, gh.hero, gh.x - g.camX, gh.y, gh.facing, 0.0f, true, 1.38f, a, true, tint, 0.0f);
    }
    // 角色与敌人按 Y 排序
    struct Actor { float y; int idx; };
    std::vector<Actor> actors;
    bool inVortex=false;
    for(const auto& z:g.zones)if(!z.dead&&z.fromPlayer&&(z.kind==ZK_WIND_EYE||z.kind==ZK_FIRESTORM)&&
        dist2(z.x,z.y,g.playerX,g.playerY)<z.radius+18)inVortex=true;
#ifdef GOUZU_P2P
    actors.push_back({coop::ally.y,-2});
#endif
#ifdef GOUZU_RAID
    if(raid::view){
        for(int i=0;i<raid::seats;i++)if(raid::view->w.team[i])
            actors.push_back({raid::view->pos[i].y,-10-i});
        inVortex=false;
    }else
#endif
    if(!inVortex)actors.push_back({g.playerY,-1});
    for (int i = 0; i < (int)g.enemies.size(); i++) {
        Enemy& e = g.enemies[i];
        if (!e.alive && e.deathT > (e.boss ? 2.8f : 1.0f)) continue;
        actors.push_back({ e.y, i });
    }
    std::stable_sort(actors.begin(), actors.end(), [](const Actor& a, const Actor& b) { return a.y < b.y; });
    for (auto& ac : actors) {
#ifdef GOUZU_P2P
        if(ac.idx==-2){
            coop::AsPartner partner;
            drawPlayerPixel(cr);
            continue;
        }
#endif
#ifdef GOUZU_RAID
        if(ac.idx<=-10){raid::view->actor(cr,-10-ac.idx);continue;}
#endif
        if (ac.idx < 0) { if (g.comboHandoffT <= 0.0f && g.relayLanding<=0) drawPlayerPixel(cr); }
        else { Enemy& e = g.enemies[ac.idx]; struck_pose(cr,e); }
    }
    drawLiuGuardBody(cr, g.camX, (float)g.time);
#ifdef GOUZU_RAID
    if(!raid::view)
#endif
    drawRedQteWorld(cr, g.camX, (float)g.time);
    drawZonesAir(cr, g.camX, (float)g.time);
    for (auto& p : g.projs) if(p.fromPlayer)drawProjectilePixel(cr, p, g.camX, (float)g.time);
    for (auto& f : g.fxs) if (f.delay <= 0.0f&&!behind(f.kind)) drawFxEntityPixel(cr, f, g.camX, (float)g.time);
    for (auto& p : g.parts) if (p.kind < 3) drawParticlePixel(cr, p, g.camX);
    for (auto& p : g.parts) if (p.kind >= 3) drawParticlePixel(cr, p, g.camX);
    drawCombatCues(cr);
    draw_story_effects(cr);
    pixel::cast(cr);
    if(inVortex&&g.comboHandoffT<=0&&g.relayLanding<=0)drawPlayerPixel(cr);
    pixel::hitCue(cr);
    contact_art(cr);
    drawWorldTextsPixel(cr,g.camX);
    for(auto& p:g.projs)if(!p.fromPlayer)drawProjectilePixel(cr,p,g.camX,(float)g.time);
    // 落地时绘制在连携残留的火柱和刀芒之上，避免新角色被完全挡住。
    if(g.relayLanding>0 && g.comboHandoffT<=0)drawPlayerPixel(cr);
    drawComboHandoffWorld(cr,g.camX);
    // 时间零视觉：冷蓝、钟面环、静止光尘
    if (g.timeZeroT > 0.0f) {
        float a = clampf(g.timeZeroT / 0.6f, 0.0f, 1.0f);
        rect(cr, -80, 0, 640, 360, 0x6A9AD8, 0.13f * a);
        glow_radial(cr, 240, 180, 300, 0x8FC8FF, 0.12f * a);
        for (int i = 0; i < 3; i++) {
            float rx = 110 + i * 60 + 6 * sinf((float)g.time * 1.3f + i); float ry = rx * 0.46f;
            ell_arc(cr, 240, 180, rx, ry, 0, 6.28318f, 0xBFE4FF, 1.3f, 0.22f * a);
            for (int k = 0; k < 12; k++) { float ang = k * 0.5236f + (float)g.time * 0.3f * (i % 2 ? 1 : -1); float px = 240 + cosf(ang) * rx, py = 180 + sinf(ang) * ry; line(cr, px, py, 240 + cosf(ang) * (rx - 5 - i), 180 + sinf(ang) * (ry - 2.4f - i), 0xE8F6FF, 1.1f, 0.5f * a); }
        }
        ell_arc(cr, 240, 180, 190, 88, 0, 6.28318f, 0xE8F6FF, 1.0f, 0.25f * a);
        for (int i = 0; i < 26; i++) { float px = fmodf(i * 71.3f + sinf((float)g.time * 0.4f + i) * 40.0f, 480.0f), py = fmodf(i * 43.7f + cosf((float)g.time * 0.3f + i * 1.7f) * 30.0f, 360.0f); rect(cr, px, py, 1.4f, 1.4f, 0xD8F0FF, 0.35f + 0.3f * sinf((float)g.time * 2 + i)); }

    }
    // 濒死红边
    float sharedFrac = g.sharedMaxHp > 0.01f ? (g.sharedHp / g.sharedMaxHp) : 1.0f;
    if (g.sharedHp > 0.0f && sharedFrac < 0.32f) {
        float pul = 0.5f + 0.5f * sinf((float)g.time * 5.0f);
        cairo_pattern_t* pat = cairo_pattern_create_radial(240, 180, 110, 240, 180, 310);
        cairo_pattern_add_color_stop_rgba(pat, 0, 0.8, 0.08, 0.08, 0);
        cairo_pattern_add_color_stop_rgba(pat, 0.6, 0.8, 0.08, 0.08, 0.06f * pul);
        cairo_pattern_add_color_stop_rgba(pat, 1, 0.8, 0.05, 0.05, 0.46f * pul);
        cairo_set_source(cr, pat); cairo_rectangle(cr, -80, 0, 640, 360); cairo_fill(cr); cairo_pattern_destroy(pat);
    }
    pixel::shade(cr,-80,296,640,64,0,.44f);
}

// ============================ 对话阵容布局 ============================
struct CastPos { int hero; float x, y, scale; bool lying; };
static bool cast_has(const std::vector<int>& cast, int id) { for (int c : cast) if (c == id) return true; return false; }
static int compute_cast_layout(const std::vector<int>& cast, std::vector<CastPos>& out) {
    out.clear();
    bool liuLying = g.liuFallen && cast_has(cast, H_LHX);
    std::vector<int> list;
    for(int c:cast){
        if(c<0||c>=SP_COUNT||c==SP_NARR||(c==H_LHX&&liuLying))continue;
        if(c==SP_HUO&&g.beatIdx==2)continue;
        if(c==SP_REN&&g.sceneId==SC_THRONE)continue;
        if(std::find(list.begin(),list.end(),c)==list.end())list.push_back(c);
    }
    int n=int(list.size());
    float gap=n<=1?0:std::min(128.f,(liuLying?310.f:400.f)/(n-1));
    float scale=n<=3?4.f:n<=6?3.f:2.f;
    float start=(liuLying?284:240)-(n-1)*gap*.5f;
    for(int i=0;i<n;i++)out.push_back({list[i],start+i*gap,220.f+4*(i%2),scale,false});
    if(liuLying)out.push_back({H_LHX,73,223,3.f,true});
    return (int)out.size();
}
static void drawLyingLiu(cairo_t* cr, float x, float y, float scale, float alpha) {
    cairo_save(cr);cairo_translate(cr,x-8*scale,y-6*scale);cairo_rotate(cr,1.5707963);
    pixel::actor(cr,H_LHX,0,0,scale,1,0,alpha);
    cairo_restore(cr);
}
#include "pixel_stage.h"
#include "pixel_story.h"
static void renderDialoguePixels(cairo_t* cr) {
    float off = -24.0f + sinf(g.sceneT * 0.28f) * 3.5f;
    pixel::blit(cr,g_bg[g.sceneId],off,-58,BGW,344);
    drawSceneAtmosphere(cr, g.sceneId, g.sceneT, off, false);
    if (g.dlgId < 0 || g.dlgId >= (int)DIALOGUES.size()) return;
    const auto& cast = DIALOGUES[g.dlgId].cast;
    const auto& lines = DIALOGUES[g.dlgId].lines;
    if (g.dlgLine>=0 && g.dlgLine<int(lines.size()) && pixel::cut(cr,lines[g.dlgLine])) return;
    int speaker = (g.dlgLine >= 0 && g.dlgLine < (int)lines.size()) ? lines[g.dlgLine].speaker : SP_NARR;
    if (g.sceneId >= SC_HIGHWAY && g.sceneId <= SC_THRONE) upwardRain(cr, g.sceneT);
    if (g.sceneId == SC_THRONE && g.beatIdx==0) abyssClock(cr,240,129,101,g.sceneT,0.78f);
    // 合照随对白褪色，归途才重新出现。八人和终章的队列相同。
    bool lostPhoto = g.stageIdx==INTERLUDE && g.beatIdx==0 && g.dlgLine>=2 && g.dlgLine<=5;
    bool foundPhoto = g.sceneId==SC_MORNING && g.beatIdx==0 && g.dlgLine>=2 && g.dlgLine<=3;
    if (lostPhoto || foundPhoto) {
        const int friends[]={H_CSJ,H_QYD,H_LJZ,H_WMQ,H_LHX,H_HZX,H_LPY,H_FZX};
        rect(cr,0,48,480,270,0x071322,.67f);
        cairo_save(cr); cairo_translate(cr,240,144); cairo_rotate(cr,-.055);
        cairo_scale(cr,1.65,1.65);
        rect(cr,-108,-45,225,104,0x030610,.68f);
        rect(cr,-112,-49,224,104,0xF0E6CF);
        rect(cr,-106,-43,212,84,0x748391);
        for(int j=0;j<7;j++)rect(cr,-98+j*29,-35,19,26,0x364658);
        for(int j=0;j<67;j++)rect(cr,(j*67)%201-105,-43+(j*17)%21,9,6,j%2?0xfac46e:0xb97740);
        for(int i=0;i<8;i++){
            float x=-87.5f+i*25;
            pixel::actor(cr,friends[i],x,30,1.8f,i<4?1:-1,0,1);
        }
        for(int d:{-1,1})line(cr,12+d*6,14,12+d*23,12,0x886450,4);
        if(lostPhoto && g.dlgLine>=3){
            float f=g.dlgLine==4?1:clampf(g.beatT*1.4f,0,1);
            for(int j=0;j<19;j++)rect(cr,1+(j%3),j-8,22-(j%3),1,j%4?0x748391:0x798797,clampf(f*2-j/19.f,0,1));
        }
        cairo_restore(cr);
        return;
    }
    if (g.sceneId==SC_INVERTED && g.stageIdx==INTERLUDE+1 && g.beatIdx==2) {
        float f=fabsf(fmodf(g.sceneT,3.0f)-1.5f)/1.5f;
        drawHeroSprite(cr,H_LHX,240,147,1,0,false,1.85f,0.9f,false,0,0.34f);
        float x=240+142*f;
        line(cr,x,114,x+75,85,0xFF3552,3,1);
        tri(cr,x-8,117,x+10,103,x+14,114,0xFF9056,1);
        glow_radial(cr,x,114,23,0xFF302A,0.7f);
        abyssClock(cr,240,109,53,-3*f,0.65f);
    }
    if (g.sceneId == SC_MORNING && g.beatIdx==1) {
        for (int i=0; i<4; ++i) {
            float x=174+44*i;
            if (i<3) abyssClock(cr,x,93,18,-g.sceneT,0.95f);
            else {
                circ(cr,x,93,18,0x131526); circ_o(cr,x,93,18,0x768099,2,1);
                line(cr,x-10,80,x+3,94,0x8593AB,1);
                line(cr,x+3,94,x-4,110,0x8593AB,1);
                line(cr,x+3,94,x+16,88,0x8593AB,1);
            }
        }
    }
    if(cast_has(cast,SP_REN)&&g.sceneId==SC_THRONE){
        cairo_save(cr);cairo_translate(cr,250,147);cairo_scale(cr,2,2);
        drawHound(cr,0,0,-1,g.sceneT,.92f,true,0);cairo_restore(cr);
    }
    if(g.dlgLine>=0 && g.dlgLine<int(lines.size())){
        cairo_save(cr);cairo_translate(cr,0,-12);
        drawDialogueCast(cr,cast,lines,speaker);
        cairo_restore(cr);
    }
    // 前景粒子（雨、叶、余烬）
    for (auto& p : g.parts) if (p.kind >= 3) drawParticlePixel(cr, p, 0.0f);
    drawVignettePixels(cr, 0.6f);
}

// ============================ 华丽言灵演出（像素场） ============================
static float ep(float k, float a, float b) { return clampf((k - a) / std::max(0.0001f, b - a), 0.0f, 1.0f); }
static float eo(float x) { x = clampf(x, 0.0f, 1.0f); return 1.0f - powf(1.0f - x, 3.0f); }
static float ei(float x) { x = clampf(x, 0.0f, 1.0f); return x * x * x; }
static float bellk(float k, float a, float b) { if (k <= a || k >= b) return 0.0f; float u = (k - a) / (b - a); return sinf(u * 3.14159265f); }
static void bez2(float u, float x0, float y0, float x1, float y1, float x2, float y2, float& x, float& y) {
    float v = 1.0f - u; x = v * v * x0 + 2 * v * u * x1 + u * u * x2; y = v * v * y0 + 2 * v * u * y1 + u * u * y2;
}
static void fxShard(cairo_t* cr, float x, float y, float ang, float len, float w, uint32_t c, float a) {
    float ux = cosf(ang), uy = sinf(ang), nx = -uy, ny = ux;
    tri(cr, x + ux * len, y + uy * len, x - ux * len * 0.4f + nx * w, y - uy * len * 0.4f + ny * w, x - ux * len * 0.4f - nx * w, y - uy * len * 0.4f - ny * w, c, a);
}
static void fxBurstLines(cairo_t* cr, float cx, float cy, float r, int count, uint32_t c, float alpha, uint32_t seed, float inner = 0.2f) {
    for (int i = 0; i < count; i++) {
        float a = i * 6.28318f / (float)count + sinf((float)i * 12.9f + (float)seed) * 0.22f;
        float len = r * (0.72f + 0.34f * fabsf(sinf((float)i * 3.7f + (float)seed * 0.13f)));
        line(cr, cx + cosf(a) * r * inner, cy + sinf(a) * r * inner, cx + cosf(a) * len, cy + sinf(a) * len, (i % 3 == 0) ? 0xFFFFFF : c, (i % 2) ? 2.2f : 1.2f, alpha * (0.55f + 0.25f * sinf((float)i + (float)seed)));
    }
}
static void fxSparks(cairo_t* cr, float cx, float cy, float t, int count, float radius, float speed, uint32_t c1, uint32_t c2, float alpha, float seed = 0.0f) {
    for (int i = 0; i < count; i++) {
        float a = i * 2.39996f + (i % 5) * 0.7f + seed;
        float ph = fmodf(t * speed * (0.6f + (i % 7) * 0.11f) + i * 0.137f, 1.0f);
        float rr = radius * (0.15f + ph * 0.95f);
        float px = cx + cosf(a) * rr, py = cy + sinf(a) * rr * 0.62f - ph * radius * 0.18f * sinf(a * 3.0f);
        float s = 1.2f + (i % 4) * 0.65f;
        rect(cr, px - s * 0.5f, py - s * 0.5f, s, s, (i % 3 == 0) ? c1 : c2, alpha * (1.0f - ph * 0.65f));
        if (i % 5 == 0) { line(cr, px, py, px - cosf(a) * s * 3.2f, py - sinf(a) * s * 2.2f, c1, 1.1f, alpha * (1.0f - ph) * 0.6f); }
    }
}
static void fxRays(cairo_t* cr, float cx, float cy, float r0, float r1, int count, uint32_t c, float alpha, float rot, float widthFactor = 0.03f) {
    for (int i = 0; i < count; i++) {
        float a = rot + i * 6.28318f / (float)count;
        float w = 6.28318f * widthFactor * (0.6f + 0.5f * (i % 3) * 0.4f);
        float x1 = cx + cosf(a - w) * r0, y1 = cy + sinf(a - w) * r0, x2 = cx + cosf(a + w) * r0, y2 = cy + sinf(a + w) * r0;
        float x3 = cx + cosf(a + w * 0.5f) * r1, y3 = cy + sinf(a + w * 0.5f) * r1, x4 = cx + cosf(a - w * 0.5f) * r1, y4 = cy + sinf(a - w * 0.5f) * r1;
        poly(cr, (const float[]){ x1, y1, x2, y2, x3, y3, x4, y4 }, 4, c, alpha * (0.55f + 0.35f * sinf((float)i * 2.3f + rot * 2.0f)));
    }
}
static void fxLightning(cairo_t* cr, float x1, float y1, float x2, float y2, float seed, float t, uint32_t c, float w, float alpha) {
    if (alpha <= 0.01f) return;
    cairo_save(cr);
    for (int pass = 0; pass < 2; pass++) {
        cairo_move_to(cr, x1, y1);
        for (int i = 1; i < 9; i++) {
            float u = (float)i / 9.0f;
            float jitter = (i < 8) ? sinf(i * 2.7f + seed + t * 37.0f) * 11.0f * (pass == 0 ? 1.0f : 0.55f) : 0.0f;
            cairo_line_to(cr, lerpf(x1, x2, u) + jitter * (y2 - y1) * 0.06f, lerpf(y1, y2, u) + jitter * 0.35f);
        }
        cairo_line_to(cr, x2, y2);
        col(cr, pass == 0 ? c : 0xFFFFFF, (pass == 0 ? 0.4f : 0.95f) * alpha); cairo_set_line_width(cr, pass == 0 ? w * 2.8f : w); cairo_stroke(cr);
    }
    cairo_restore(cr);
}
static void fxTornado(cairo_t* cr, float baseX, float baseY, float height, float baseW, float topW, float t, uint32_t c1, uint32_t c2, uint32_t c3, float alpha, float spin = 9.0f, int strands = 11) {
    // 发光漏斗与旋转风带
    glow_radial(cr, baseX, baseY - height * 0.12f, baseW * 1.35f, c1, 0.42f * alpha);
    glow_ell(cr, baseX, baseY, baseW * 0.95f, baseW * 0.36f, c1, 0.35f * alpha);
    for (int layer = 0; layer < 3; layer++) {
        float lw = (layer == 0 ? 9.0f : (layer == 1 ? 5.0f : 2.0f));
        uint32_t lc = layer == 0 ? c1 : (layer == 1 ? c2 : c3);
        for (int s = 0; s < strands; s++) {
            float phase = s * 6.28318f / (float)strands + layer * 1.1f;
            cairo_save(cr); cairo_set_line_width(cr, lw); col(cr, lc, alpha * (layer == 0 ? 0.16f : (layer == 1 ? 0.42f : 0.85f)));
            bool started = false;
            for (int i = 0; i <= 22; i++) {
                float u = (float)i / 22.0f;
                float yy = baseY - u * height;
                float w = lerpf(baseW, topW, powf(u, 0.8f));
                float wob = sinf(u * 8.0f + t * spin * (0.7f + layer * 0.2f) + phase) * (0.9f - u * 0.3f);
                float xx = baseX + wob * w * 0.72f + sinf(t * spin * 0.5f + layer) * w * 0.1f;
                if (!started) { cairo_move_to(cr, xx, yy); started = true; } else cairo_line_to(cr, xx, yy);
            }
            cairo_stroke(cr); cairo_restore(cr);
        }
    }
    // 漏斗主体半透明填充（逐段斜片）
    for (int i = 0; i < 18; i++) {
        float u = (float)i / 18.0f, u2 = (i + 1) / 18.0f;
        float y1 = baseY - u * height, y2 = baseY - u2 * height;
        float w1 = lerpf(baseW, topW, powf(u, 0.8f)), w2 = lerpf(baseW, topW, powf(u2, 0.8f));
        float xoff = sinf(u * 9.0f - t * spin) * w1 * 0.2f;
        poly(cr, (const float[]){ baseX - w1 * 0.55f + xoff, y1, baseX + w1 * 0.55f + xoff, y1, baseX + w2 * 0.55f + sinf(u2 * 9.0f - t * spin) * w2 * 0.2f, y2, baseX - w2 * 0.55f + sinf(u2 * 9.0f - t * spin) * w2 * 0.2f, y2 }, 4, (i % 2 == 0) ? c1 : c2, 0.10f * alpha);
    }
    // 底部旋转尘环
    for (int r = 0; r < 3; r++) { float rx = baseW * (0.65f + r * 0.24f + 0.05f * sinf(t * 5 + r)); ell_arc(cr, baseX, baseY, rx, rx * 0.36f, t * 4.0f + r, t * 4.0f + r + 4.0f, r == 1 ? c3 : c2, 2.0f, 0.55f * alpha); }
    // 卷入的碎屑
    for (int i = 0; i < 26; i++) {
        float ph = fmodf(t * (0.34f + (i % 5) * 0.05f) + i * 0.173f, 1.0f);
        float u = ph; float yy = baseY - u * height * 0.92f; float w = lerpf(baseW, topW, powf(u, 0.8f));
        float a = i * 1.7f + t * (3.0f + (i % 4));
        float px = baseX + cosf(a) * w * 0.68f, py = yy + sinf(a) * w * 0.22f;
        float s = 1.6f + (i % 4) * 1.3f;
        if (i % 3 == 0) tri(cr, px, py - s, px + s, py + s, px - s, py + s, c3, alpha * 0.8f * (1.0f - u * 0.5f));
        else rect(cr, px - s * 0.5f, py - s * 0.5f, s, s, (i % 2 == 0) ? c1 : c3, alpha * 0.78f * (1.0f - u * 0.45f));
    }
}

static void fx_leiyin_draw(cairo_t* cr, float t, float D, float k) {
    float off = -24.0f + sinf(t * 0.25f) * 4.0f;
    paintBg(cr, SC_PROLOGUE, off); drawSceneAtmosphere(cr, SC_PROLOGUE, t, off, false);
    // 氛围压暗
    rect(cr, 0, 0, 480, 360, 0x04050C, 0.34f + 0.18f * ep(k, 0.08f, 0.4f) - 0.42f * ep(k, 0.4f, 0.52f));
    if (k < .31f) {
        float u=clampf(k/.27f,0,1);
        Enemy falling; falling.facing=-1;falling.animT=t;
        drawWyvernSprite(cr,falling,425-32*u,93+210*u*u,1-u*u,.24f);
    }
    if (k < 0.54f) {
        // 曲以达
        float qa = 1.0f;
        drawHeroSprite(cr, H_QYD, 148, 306, 1, 0, false, 1.95f, 0.9f, false, 0, 0);
        // 李昀泽
        float lyzA = 1.0f - ep(k, 0.4f, 0.5f);
        float build = ep(k, 0.05f, 0.42f);
        if (lyzA > 0.02f) {
            glow_ell(cr, 304, 303, 40 + build * 34, 13 + build * 8, 0xFF8A4A, 0.35f + 0.35f * build);
            float tremble = (build > 0.3f) ? sinf(t * 42.0f) * build * 1.4f : 0.0f;
            drawHeroSprite(cr, H_LYZ, 304 + tremble, 303, 1, t + 1.0f, false, 2.05f, lyzA, false, 0, build * 0.35f);
            // 白热剪影叠层
            drawHeroSprite(cr, H_LYZ, 304 + tremble, 303, 1, t + 1.0f, false, 2.05f, 0.35f + build * 0.55f, true, mixColor(0xFFE0B0, 0xFFFFFF, build), 0);
            // 赤纹
            for (int i = 0; i < 5; i++) { float rx = 290 + i * 6.0f + sinf(t * 17 + i) * 3.0f, ry = 232 + (i % 3) * 12.0f; line(cr, rx, ry, rx + 4, ry + 12, 0xFF5A3A, 1.4f, 0.65f * build); }
        }
        // 向中心汇聚的气流与元素
        float suck = (1.0f - ep(k, 0.36f, 0.46f)) * ep(k, 0.02f, 0.12f);
        if (suck > 0.01f) {
            for (int i = 0; i < 34; i++) {
                float a = i * 2.39996f + (i % 5) * 0.4f;
                float ph = fmodf(t * (0.55f + (i % 7) * 0.07f) + i * 0.137f, 1.0f);
                float r = lerpf(300.0f, 18.0f, ph), r2 = r + 18.0f;
                float stretch = 1.0f + 0.4f * sinf(a);
                float x1 = 304 + cosf(a) * r, y1 = 238 + sinf(a) * r * 0.58f * stretch;
                float x2 = 304 + cosf(a) * r2, y2 = 238 + sinf(a) * r2 * 0.58f * stretch;
                uint32_t c = i % 4 == 0 ? 0xFFB060 : (i % 4 == 1 ? 0xB8D8FF : (i % 4 == 2 ? 0xFF7A4A : 0xFFF0D0));
                line(cr, x2, y2, x1, y1, c, i % 3 == 0 ? 2.0f : 1.2f, 0.65f * suck * (1.0f - ph * 0.35f));
                if (i % 4 == 0) rect(cr, x1 - 1.6f, y1 - 1.6f, 3.2f, 3.2f, c, 0.8f * suck);
            }
            for (int r = 0; r < 4; r++) {
                float rr = 220.0f * (1.0f - fmodf(t * 0.55f + r * 0.25f, 1.0f));
                ell_arc(cr, 304, 252, rr, rr * 0.42f, 0, 6.28318f, 0xB8D8FF, 1.4f, 0.28f * suck * (0.4f + 0.6f * (1.0f - rr / 220.0f)));
            }
            // 浮起碎石
            for (int i = 0; i < 16; i++) {
                float a = i * 1.9f + t * 0.6f; float rr = 60 + (i % 6) * 24 + 10 * sinf(t * 1.3f + i);
                float px = 304 + cosf(a) * rr, py = 290 - ep(k, 0.12f, 0.42f) * (30 + (i % 5) * 16) + sinf(t * 3 + i) * 5;
                float s = 2.0f + (i % 4) * 1.6f; rect(cr, px - s * 0.5f, py - s * 0.5f, s, s, i % 3 == 0 ? 0xFFB070 : 0x6A6478, 0.6f + 0.3f * build);
            }
            // 地面龟裂
            for (int i = 0; i < 8; i++) { float a = i * 0.785f + 0.2f; float rr = 20 + build * 64; line(cr, 304 + cosf(a) * 14, 301 + sinf(a) * 5, 304 + cosf(a) * rr, 301 + sinf(a) * rr * 0.4f, 0xFFB060, 1.6f, 0.65f * build); }
        }
        // 蓄力光核
        if (build > 0.05f) {
            float cr2 = 8.0f + build * 26.0f + 4.0f * sinf(t * 24.0f);
            glow_radial(cr, 304, 242, 60 + build * 90, 0xFFE0A0, 0.30f + 0.3f * build);
            glow_radial(cr, 304, 242, cr2 * 1.6f, 0xFFFFFF, 0.65f * build);
            circ(cr, 304, 242, cr2 * 0.55f, 0xFFFFFF, 0.85f * build);
            for (int r = 0; r < 3; r++) { float rr = 40.0f + r * 26.0f + 12.0f * sinf(t * 5.0f + r); ell_arc(cr, 304, 242, rr, rr * 0.72f, t * (2 + r), t * (2 + r) + 4.6f, r % 2 ? 0xFFE0A0 : 0xFFF6E0, 1.6f, 0.5f * build); }
        }
    }
    // ===== 爆发与炼狱 =====
    if (k >= 0.39f) {
        float coreR = 40.0f + 190.0f * eo(ep(k, 0.40f, 0.56f));
        float fade = 1.0f - ep(k, 0.62f, 0.84f);
        float cx = 304, cy = 222;
        if (k < 0.56f) {
            float burst = ep(k, 0.40f, 0.5f);
            glow_radial(cr, cx, cy, 100 + 210 * burst, 0xFFFFFF, 0.75f);
            glow_radial(cr, cx, cy, 300, 0xFFE0A0, 0.35f * (1 - ep(k, 0.5f, 0.6f)));
            circ(cr, cx, cy, 26 + 170 * eo(burst), 0xFFFFFF, 0.9f * (1 - burst * 0.35f));
            fxRays(cr, cx, cy, 40, 330, 20, 0xFFE8C0, 0.65f * (1 - burst * 0.5f), 0.15f, 0.035f);
            for (int r = 0; r < 4; r++) { float pr = ep(k, 0.40f + r * 0.025f, 0.54f + r * 0.02f); if (pr > 0 && pr < 1) { float rr = 30 + eo(pr) * 360; ell_arc(cr, cx, cy + 40, rr, rr * 0.42f, 0, 6.28318f, r % 2 ? 0xFFF2D8 : 0xFFB060, 3.4f - r * 0.5f, 0.75f * (1 - pr)); } }
            fxBurstLines(cr, cx, cy, 300 * burst, 26, 0xFFC070, 0.7f * (1 - burst), 7);
            rect(cr, 0, 0, 480, 360, 0xFFFFFF, bellk(k, 0.41f, 0.505f) * 0.88f);
        }
        // 炼狱光柱
        if (k >= 0.5f) {
            float pillarW = 48.0f + 38.0f * eo(ep(k, 0.5f, 0.64f));
            float pillarA = ep(k, 0.5f, 0.56f) * (1.0f - ep(k, 0.76f, 0.86f));
            float wob = 1.0f + 0.12f * sinf(t * 19.0f);
            glow_ell(cr, cx, 304, pillarW * 2.6f, pillarW * 0.9f, 0xFF8A3A, 0.4f * pillarA);
            glow_radial(cr, cx, 182, 190, 0xFF9A3C, 0.4f * pillarA);
            rect(cr, cx - pillarW * 1.6f, 0, pillarW * 3.2f, 360, 0xFF6A1E, 0.22f * pillarA);
            rect(cr, cx - pillarW * 1.05f * wob, 0, pillarW * 2.1f * wob, 360, 0xFF9A3C, 0.55f * pillarA);
            rect(cr, cx - pillarW * 0.62f * wob, 0, pillarW * 1.24f * wob, 360, 0xFFE0A0, 0.82f * pillarA);
            rect(cr, cx - pillarW * 0.28f * wob, 0, pillarW * 0.56f * wob, 360, 0xFFFFFF, 0.95f * pillarA);
            for (int i = 0; i < 10; i++) {
                float ph = fmodf(t * (0.7f + i * 0.07f) + i * 0.113f, 1.0f);
                float px = cx + sinf(i * 2.2f + t * 2.0f) * pillarW * 1.6f, py = 360 - ph * 380;
                float s = 2.0f + (i % 4) * 1.8f;
                rect(cr, px, py, s, s * 2.4f, i % 2 ? 0xFFE0A0 : 0xFFFFFF, 0.65f * pillarA);
            }
            for (int r = 0; r < 2; r++) { float ph = fmodf(t * 0.8f + r * 0.5f, 1.0f); float rr = 50 + ph * 230; ell_arc(cr, cx, 304, rr, rr * 0.42f, 0, 6.28318f, r ? 0xFFE0A0 : 0xFFB060, 2.4f, 0.5f * pillarA * (1 - ph)); }
        }
        // 纯血亚龙在光中崩解
        if (k >= 0.5f && k < 0.82f) {
            float da = ep(k, 0.5f, 0.58f) * (1.0f - ep(k, 0.64f, 0.8f));
            Enemy tmp; tmp.type = ET_WYVERN; tmp.facing = 1; tmp.animT = t * 2.0f; tmp.alive = true; tmp.hp = 1; tmp.maxHp = 2; tmp.phaseId = BOSS_WYVERN;
            float pushX = 370 + ep(k, 0.5f, 0.8f) * 30.0f;
            drawWyvernSprite(cr,tmp, pushX, 300, da * 0.85f, ep(k, 0.5f, 0.66f) * 0.8f);
            // 碎裂光点
            for (int i = 0; i < 34; i++) {
                float a = i * 2.1f, ph = fmodf(t * (0.8f + (i % 5) * 0.12f) + i * 0.17f, 1.0f);
                float px = pushX + cosf(a) * (20 + ph * 110), py = 270 + sinf(a) * (20 + ph * 70) - ph * 60;
                fxShard(cr, px, py, a + t * 2.0f, 4.0f + (i % 3) * 2.0f, 1.6f, i % 3 == 0 ? 0xFFF0D0 : (i % 3 == 1 ? 0xFF8A3C : 0x2C223A), 0.8f * da * (1 - ph * 0.5f));
            }
        }
        // 火焰与烟尘
        if (k >= 0.48f) {
            rect(cr, 0, 0, 480, 360, 0xFF8A2A, 0.10f * ep(k, 0.48f, 0.58f) * (1 - ep(k, 0.8f, 0.9f)));
            fxSparks(cr, cx, 296, t, 46, 230, 0.7f, 0xFFE0A0, 0xFF8A3A, fade, 2.0f);
        }
        (void)coreR;
    }
    // ===== 余烬与跪地身影 =====
    if (k >= 0.76f) {
        float a = ep(k, 0.76f, 0.9f);
        rect(cr, 0, 0, 480, 360, 0x070A18, 0.48f * a);
        // 李昀泽的余烬
        if (k < 0.95f) {
            float ea = 1.0f - ep(k, 0.82f, 0.96f);
            for (int i = 0; i < 40; i++) {
                float ph = fmodf(t * (0.22f + (i % 6) * 0.04f) + i * 0.137f, 1.0f);
                float px = 304 + sinf(i * 3.1f + t * 0.8f) * (12 + (i % 7) * 12), py = 300 - ph * 230;
                float s = 1.4f + (i % 4) * 0.8f;
                rect(cr, px, py, s, s, i % 3 == 0 ? 0xFFF0C0 : (i % 3 == 1 ? 0xFFB060 : 0xFF7A3A), 0.65f * ea * (1 - ph * 0.5f));
            }
            glow_ell(cr, 304, 303, 46, 12, 0xFF9A4A, 0.24f * ea);
        }
        float qa = ep(k, 0.80f, 0.9f);
        drawHeroSprite(cr, H_QYD, 170, 306, 1, 0, false, 1.95f, qa, false, 0, 0);
        // 火光余辉
        glow_ell(cr, 310, 260, 180, 80, 0xFF7A2A, 0.16f * qa);
        rect(cr, 0, 0, 480, 360, 0xFFB060, 0.06f * (1 - ep(k, 0.9f, 1.0f)) * qa);
    }
    fxSparks(cr, 304, 290, t, 16, 260, 0.35f, 0xFFD090, 0xFF8A3A, (1 - ep(k, 0.86f, 1.0f)) * 0.45f, 5.0f);
}

static void fx_laser_trap_draw(cairo_t* cr, float t, float D, float k) {
    float off = -24.0f + sinf(t * 0.22f) * 3.0f;
    paintBg(cr, SC_TUNNEL, off); drawSceneAtmosphere(cr, SC_TUNNEL, t, off, false);
    rect(cr, 0, 0, 480, 360, 0x060810, 0.26f);
    // 警报红光
    float alarm = 0.5f + 0.5f * sinf(t * 9.0f);
    rect(cr, 0, 0, 480, 360, 0xFF2A2A, 0.06f * alarm * (1 - ep(k, 0.7f, 0.85f)));
    // 防爆闸门
    float slam = eo(ep(k, 0.0f, 0.11f));
    float doorY = lerpf(-190.0f, 22.0f, slam);
    if (k < 0.22f) {
        for (int side = 0; side < 2; side++) {
            float dx = side == 0 ? 112 : 312;
            vbands(cr, dx, doorY, 56, 190, 0x2E3A4C, 0x161E2A, 8);
            rect_o(cr, dx, doorY, 56, 190, 0x6A7A90, 2.2f, 0.85f);
            for (int i = 0; i < 6; i++) { rect(cr, dx + 6, doorY + 16 + i * 28, 44, 5, 0x1A2330); rect(cr, dx + 8, doorY + 14 + i * 28, 40, 2, 0x566880, 0.7f); }
            for (int i = 0; i < 5; i++) rect(cr, dx + 4, doorY + 170, 48, 6, i % 2 == 0 ? 0xD8A030 : 0x141A24, 0.75f);
            rect(cr, dx + 24, doorY + 90, 8, 16, 0xFF4A3A, 0.85f); glow_radial(cr, dx + 28, doorY + 98, 14, 0xFF3A2A, 0.5f * alarm);
        }
        float landing = bellk(k, 0.09f, 0.15f);
        if (landing > 0) { rect(cr, 0, 236, 480, 10, 0xB8C8E0, 0.28f * landing); fxSparks(cr, 168, 240, t, 18, 70, 1.2f, 0xFFE0A0, 0xFF8A3A, landing, 3.0f); fxSparks(cr, 340, 240, t, 18, 70, 1.2f, 0xFFE0A0, 0xFF8A3A, landing, 8.0f); }
    }
    // 激光网格
    float gridOn = ep(k, 0.05f, 0.14f);
    float gridOff = 1.0f - ep(k, 0.68f, 0.83f);
    float gridA = gridOn * gridOff;
    // 球轨迹参数（用于切断激光）
    float ballU = ep(k, 0.55f, 0.695f);
    float bx = 0, by = 0; bez2(ballU, 214, 266, 338, 66, 390, 122, bx, by);
    bool ballFlying = k >= 0.55f && k < 0.71f;
    float valveExplode = bellk(k, 0.69f, 0.78f);
    if (gridA > 0.01f) {
        // 背景红光
        glow_radial(cr, 240, 170, 180, 0xFF2A2A, 0.10f * gridA);
        for (int gx = 0; gx < 13; gx++) {
            float x = 84 + gx * 26.0f;
            if (ballFlying && bx > x + 2) continue;
            if (k > 0.70f && ((int)(x + off) % 3 == (int)(t * 9.0f) % 3)) continue;
            float fl = 0.55f + 0.45f * sinf(t * 31.0f + gx * 1.7f);
            float a = (0.28f + 0.28f * fl) * gridA;
            rect(cr, x - 1.6f, 62, 3.2f, 196, 0xFF3A2A, a * 0.8f);
            rect(cr, x - 0.7f, 62, 1.4f, 196, 0xFFD0C0, a * 1.1f);
            circ(cr, x, 62, 2.4f, 0xFF5A4A, 0.9f * gridA); circ(cr, x, 258, 2.4f, 0xFF5A4A, 0.9f * gridA);
        }
        for (int gy = 0; gy < 8; gy++) {
            float y = 76 + gy * 25.0f;
            if (ballFlying && by > y + 4 && bx > 200) { /* 让部分横线消失制造切断感 */ if (gy % 2 == 0) continue; }
            float fl = 0.55f + 0.45f * sinf(t * 27.0f + gy * 1.3f + 1.0f);
            float a = (0.24f + 0.24f * fl) * gridA;
            rect(cr, 70, y - 1.4f, 340, 2.8f, 0xFF3A2A, a * 0.8f);
            rect(cr, 70, y - 0.6f, 340, 1.2f, 0xFFD0C0, a * 1.05f);
            rect(cr, 68, y - 3, 7, 6, 0x3A4454, 0.9f * gridA); rect(cr, 406, y - 3, 7, 6, 0x3A4454, 0.9f * gridA);
        }
        // 网格扫描亮点
        for (int i = 0; i < 5; i++) {
            float x = 84 + fmodf(t * 90.0f + i * 62.3f, 13 * 26.0f);
            float y = 76 + fmodf(t * 45.0f + i * 31.0f, 8 * 25.0f);
            glow_radial(cr, x, y, 12, 0xFF6A4A, 0.5f * gridA); circ(cr, x, y, 1.8f, 0xFFFFFF, 0.8f * gridA);
        }
    }
    // 队伍剪影与李鹏宇
    {
        int mates[4] = { H_QYD, H_CSJ, H_LJZ, H_HZX };
        float mx[4] = { 62, 88, 116, 148 };
        for (int i = 0; i < 4; i++) drawHeroSprite(cr, mates[i], mx[i] - off * 0.4f + 20 * sinf(t * 0.2f), 306 + (i % 2) * 4, 1, 0, false, 1.42f, 0.55f, true, 0x0C1424, 0);
    }
    float lpyX = 196, lpyY = 304;
    float raise = bellk(k, 0.42f, 0.60f);
    drawHeroSprite(cr, H_LPY, lpyX, lpyY, 1, t + 2.0f, false, 1.95f, 1.0f, false, 0, 0);
    // 篮球光核与预判轨迹
    float wind = ep(k, 0.40f, 0.56f) * (1 - ep(k, 0.57f, 0.62f));
    if (wind > 0.01f) {
        float cx = lpyX + 16, cy = lpyY - 26 - raise * 30;
        glow_radial(cr, cx, cy, 46, 0xFFD36B, 0.65f * wind);
        glow_radial(cr, cx, cy, 18, 0xFFFFFF, 0.65f * wind);
        for (int r = 0; r < 3; r++) { float rr = 16 + r * 13 + 4 * sinf(t * 8 + r); ell_arc(cr, cx, cy, rr, rr, t * (3 + r), t * (3 + r) + 4.6f, r % 2 ? 0xFFE8A8 : 0xFFD36B, 1.8f, 0.75f * wind); }
        for (int i = 0; i < 3; i++) { float a = i * 1.047f + t * 2.2f; line(cr, cx + cosf(a) * 28, cy + sinf(a) * 28, cx + cosf(a) * 38, cy + sinf(a) * 38, 0xFFE0A0, 2.0f, 0.8f * wind); }
    }
    if (k >= 0.40f && k < 0.56f) {
        // 弧线预判
        float pa = ep(k, 0.40f, 0.46f) * (1 - ep(k, 0.55f, 0.575f));
        for (int i = 0; i < 16; i++) {
            float u = (float)i / 15.0f; float px, py; bez2(u, 214, 266, 338, 66, 390, 122, px, py);
            circ(cr, px, py, 1.6f + (i % 2), 0xFFE0A0, 0.55f * pa * (0.4f + 0.6f * u));
        }
    }
    // 目标阀门
    {
        float vx = 390, vy = 122;
        circ(cr, vx, vy, 13, 0x2A3444); circ_o(cr, vx, vy, 13, 0x5A6A80, 2.0f, 0.9f); circ_o(cr, vx, vy, 7.5f, 0xC8A050, 2.0f, 0.9f);
        line(cr, vx - 10, vy, vx + 10, vy, 0xC8A050, 2.2f, 0.9f); line(cr, vx, vy - 10, vx, vy + 10, 0xC8A050, 2.2f, 0.9f);
        float tp = ep(k, 0.38f, 0.48f) * (1 - ep(k, 0.70f, 0.78f));
        circ_o(cr, vx, vy, 20 + 3 * sinf(t * 8), 0xFFD36B, 1.5f, 0.6f * tp + 0.2f * gridOn);
        for (int i = 0; i < 4; i++) { float a = i * 1.5708f + t * 1.6f; line(cr, vx + cosf(a) * 18, vy + sinf(a) * 18, vx + cosf(a) * 25, vy + sinf(a) * 25, 0xFFE8A8, 1.6f, 0.7f * tp); }
        glow_radial(cr, vx, vy, 16, 0xFF5A3A, 0.3f + 0.3f * alarm);
    }
    // 飞行的审判篮球
    if (k >= 0.54f && k < 0.72f) {
        // 轨迹尾焰
        for (int i = 0; i < 14; i++) {
            float u = std::max(0.0f, ballU - i * 0.035f); if (u <= 0.0f) break;
            float px, py; bez2(u, 214, 266, 338, 66, 390, 122, px, py);
            float rr = 9.0f - i * 0.5f; if (rr <= 0) break;
            circ(cr, px, py, rr, 0xFFD36B, (0.55f - i * 0.035f) * (ballU < 0.99f ? 1.0f : (1 - ep(k, 0.70f, 0.72f))));
            if (i % 3 == 0) line(cr, px, py, px - sinf(u * 12 + i) * 14, py + 10, 0xFFE8A8, 1.4f, 0.4f);
        }
        glow_radial(cr, bx, by, 46, 0xFFD36B, 0.75f);
        glow_radial(cr, bx, by, 24, 0xFFFFFF, 0.65f);
        cairo_save(cr); cairo_translate(cr, bx, by); cairo_rotate(cr, t * 18.0f);
        circ(cr, 0, 0, 10, 0xD8903C); circ_o(cr, 0, 0, 10, 0xFFF0B0, 2.0f, 0.95f);
        line(cr, -9, 0, 9, 0, 0x3A2414, 1.8f, 0.9f); line(cr, 0, -9, 0, 9, 0x3A2414, 1.8f, 0.9f);
        cairo_arc(cr, -12, 0, 10, -0.8f, 0.8f); cairo_stroke(cr); cairo_arc(cr, 12, 0, 10, 3.14f - 0.8f, 3.14f + 0.8f); cairo_stroke(cr);
        cairo_restore(cr);
        // 斩断的光痕
        for (int i = 0; i < 4; i++) { float u = std::max(0.0f, ballU - 0.05f - i * 0.07f); float px, py; bez2(u, 214, 266, 338, 66, 390, 122, px, py); line(cr, px - 16, py - 8, px + 16, py + 8, 0xFFF6D8, 1.6f, 0.5f); }
    }
    // 阀门爆裂
    if (valveExplode > 0.01f) {
        glow_radial(cr, 390, 122, 70, 0xFFD36B, 0.65f * valveExplode);
        fxBurstLines(cr, 390, 122, 62 * ep(k, 0.69f, 0.76f), 16, 0xFFD36B, 0.75f * valveExplode, 11, 0.08f);
        fxSparks(cr, 390, 122, t, 26, 90, 1.4f, 0xFFE8A8, 0xFFB050, valveExplode, 1.0f);
        rect(cr, 0, 0, 480, 360, 0xFFF0C0, 0.24f * valveExplode);
    }
    // 阀断后残留的黄金审判痕
    if (k >= 0.70f) {
        float jl = ep(k, 0.70f, 0.76f) * (1 - ep(k, 0.9f, 1.0f));
        for (int i = 0; i < 5; i++) { float yy = 100 + i * 16; line(cr, 268 + i * 14, yy, 396, yy - 10, 0xFFD36B, 1.4f, 0.35f * jl); }
        line(cr, 275, 82, 404, 138, 0xFFE8A8, 2.2f, 0.6f * jl); line(cr, 280, 146, 402, 102, 0xFFE8A8, 1.6f, 0.45f * jl);
        fxSparks(cr, 390, 122, t, 14, 56, 0.5f, 0xFFE8A8, 0xFFB050, jl * 0.7f, 2.0f);
    }
    // 蒸汽
    if (k >= 0.68f) {
        float st = ep(k, 0.68f, 0.8f);
        for (int i = 0; i < 9; i++) { float sx = 40 + i * 52 + sinf(t * 0.8f + i) * 14; float sy = 250 - fmodf(t * 14 + i * 37, 90); ell(cr, sx, sy, 20 + (i % 3) * 8, 7 + (i % 2) * 3, 0xC8D8E8, 0.055f * st); }
    }
    if (k >= 0.78f) {
        rect(cr, 0, 0, 480, 360, 0x060810, 0.2f * (1 - ep(k, 0.85f, 1.0f)));
        glow_radial(cr, 240, 250, 200, 0xFFD36B, 0.06f * (1 - ep(k, 0.9f, 1.0f)));
    }
}

static void drawBronzeSlab(cairo_t* cr, float x, float y, float w, float h, float push, float runePulse, float t) {
    vbands(cr, x, y, w, h, 0xC08648, 0x6E4424, 14);
    rect(cr, x + 3, y + 3, 5, h - 6, 0xF0C484, 0.42f);
    rect(cr, x + w - 8, y + 2, 5, h - 4, 0x3A2212, 0.55f);
    rect_o(cr, x, y, w, h, 0x3A2414, 2.4f, 0.95f); rect_o(cr, x + 4, y + 4, w - 8, h - 8, 0xE0B070, 1.0f, 0.36f);
    for (int r = 0; r < 9; r++) for (int c = 0; c < 5; c++) {
        float rx = x + 11 + c * (w - 22) / 4.0f, ry = y + 12 + r * (h - 24) / 8.0f;
        circ(cr, rx, ry, 2.3f, ((r + c) % 2 == 0) ? 0xE0B47A : 0x5A381E, 0.8f); if ((r * 5 + c) % 3 == 0) circ(cr, rx - 0.7f, ry - 0.7f, 0.9f, 0xFFF0C8, 0.7f);
    }
    // 盘龙浮雕曲线
    cairo_save(cr); cairo_set_line_width(cr, 3.2f);
    for (int s = 0; s < 3; s++) {
        float bx = x + 18 + s * (w - 36) / 2.6f;
        col(cr, 0x5A341A, 0.72f); cairo_move_to(cr, bx, y + h - 24);
        cairo_curve_to(cr, bx + 22, y + h * 0.66f, bx - 14, y + h * 0.45f, bx + 12, y + h * 0.25f);
        cairo_curve_to(cr, bx + 26, y + h * 0.14f, bx + 4, y + 16, bx + 14, y + 10); cairo_stroke(cr);
        col(cr, 0xF0C88A, 0.5f); cairo_set_line_width(cr, 1.1f);
        cairo_move_to(cr, bx - 1, y + h - 25);
        cairo_curve_to(cr, bx + 21, y + h * 0.66f - 1, bx - 15, y + h * 0.45f - 1, bx + 11, y + h * 0.25f - 1);
        cairo_curve_to(cr, bx + 25, y + h * 0.14f - 1, bx + 3, y + 15, bx + 13, y + 9); cairo_stroke(cr); cairo_set_line_width(cr, 3.2f);
    }
    cairo_restore(cr);
    // 发光符文
    float pul = 0.55f + 0.45f * sinf(t * 5.0f) * 0.5f + 0.25f * runePulse;
    for (int i = 0; i < 2; i++) {
        float rx = x + w * (i == 0 ? 0.28f : 0.72f), ry = y + h * (i == 0 ? 0.24f : 0.72f);
        glow_radial(cr, rx, ry, 16, 0x8FF2E6, 0.5f * pul);
        rect(cr, rx - 6, ry - 1.3f, 12, 2.6f, 0xB8FFF4, 0.95f * pul); rect(cr, rx - 1.3f, ry - 6, 2.6f, 12, 0xB8FFF4, 0.95f * pul);
    }
    // 推门手印与共鸣金纹
    if (push > 0.02f) {
        float hx = (x < 264) ? x + w * 0.78f : x + w * 0.22f;
        float hy = y + h * 0.42f;
        glow_radial(cr, hx, hy, 20 + 8 * push, 0xFFE0A0, 0.55f * push);
        rect(cr, hx - 6, hy - 7, 12, 11, 0xFFE0B0, 0.65f * push);
        for (int i = 0; i < 4; i++) rect(cr, hx - 7 + i * 4.2f, hy - 14, 2.8f, 8, 0xFFE0B0, 0.62f * push);
        rect(cr, hx - 10, hy - 1, 4, 7, 0xFFE0B0, 0.55f * push);
        for (int i = 0; i < 4; i++) { float a = i * 1.5708f + 0.785f; line(cr, hx + cosf(a) * 12, hy + sinf(a) * 12, hx + cosf(a) * (20 + 10 * push), hy + sinf(a) * (20 + 10 * push), 0xFFE8B0, 1.5f, 0.55f * push); }
    }
}
static void fx_bronze_gate_draw(cairo_t* cr, float t, float D, float k) {
    float off = -24.0f + sinf(t * 0.2f) * 2.0f;
    paintBg(cr, SC_GATE, off); drawSceneAtmosphere(cr, SC_GATE, t, off, false);
    rect(cr, 0, 0, 480, 360, 0x05070E, 0.3f);
    float push = ep(k, 0.18f, 0.58f);
    float openW = eo(ep(k, 0.58f, 0.82f));
    // 推门震动
    float sh = (push > 0.02f && k < 0.82f) ? (sinf(t * 43.0f) * 1.4f + sinf(t * 31.0f) * 0.8f) * push : 0.0f;
    // 门后炼狱光
    if (openW > 0.005f) {
        float gx0 = 262.0f - openW * 104.0f + sh, gx1 = 266.0f + openW * 104.0f + sh;
        float gy0 = 56, gy1 = 238;
        glow_radial(cr, (gx0 + gx1) * 0.5f, 150, 80 + openW * 120, 0xFFD070, 0.85f);
        vbands(cr, gx0, gy0, gx1 - gx0, gy1 - gy0, 0xFFF6D8, 0xFF8A2A, 10);
        rect(cr, gx0 + (gx1 - gx0) * 0.24f, gy0, (gx1 - gx0) * 0.52f, gy1 - gy0, 0xFFFFFF, 0.75f);
        // 光芒
        cairo_save(cr); cairo_translate(cr, 264, 150);
        fxRays(cr, 0, 0, 10, 300 + 80 * openW, 14, 0xFFE8A8, 0.30f * openW, 0.2f, 0.04f);
        cairo_restore(cr);
        // 门口地面光毯
        poly(cr, (const float[]){ gx0 + 6, 238, gx1 - 6, 238, gx1 + 56, 360, gx0 - 70, 360 }, 4, 0xFFD080, 0.16f * openW);
        glow_ell(cr, 264, 250, 130, 30, 0xFFD070, 0.35f * openW);
    }
    // 双扇青铜门
    float slabY = 56, slabH = 182, slabW = 92;
    drawBronzeSlab(cr, 172 - openW * 104.0f + sh, slabY, slabW, slabH, push, 1.0f, t);
    drawBronzeSlab(cr, 266 + openW * 104.0f - sh, slabY, slabW, slabH, push, 1.0f, t);
    // 门扇边缘高光
    line(cr, 263 - openW * 104.0f + sh, slabY, 263 - openW * 104.0f + sh, slabY + slabH, 0xFFF0C0, 1.6f, 0.6f - openW * 0.4f);
    line(cr, 267 + openW * 104.0f - sh, slabY, 267 + openW * 104.0f - sh, slabY + slabH, 0xFFF0C0, 1.6f, 0.6f - openW * 0.4f);
    // 门缝溢光（未开时）
    if (openW < 0.2f) { float seam = push * (0.4f + 0.3f * sinf(t * 17.0f)); line(cr, 264 + sh, 60, 264 + sh, 236, 0xFFF0C0, 2.4f, 0.5f * seam); glow_radial(cr, 264 + sh, 142, 40, 0xFFD070, 0.35f * seam); }
    // 其他队员剪影
    int mates[4] = { H_QYD, H_CSJ, H_HZX, H_WMQ };
    float mxs[4] = { 66, 98, 372, 404 };
    for (int i = 0; i < 4; i++) drawHeroSprite(cr, mates[i], mxs[i], 304 + (i % 2) * 4, 1, 0, false, 1.42f, 0.6f, true, 0x0A101C, 0);
    // 刘浩翔
    float lx = 204 + sh * 2.2f, ly = 307;
    float aura = ep(k, 0.02f, 0.24f) * (1 - ep(k, 0.86f, 0.98f));
    if (aura > 0.01f) {
        glow_ell(cr, lx, ly, 34, 11, 0xD99755, 0.42f * aura);
        glow_radial(cr, lx, ly - 28, 46 + 10 * sinf(t * 6.0f), 0xFFB050, 0.22f * aura);
        // 地面龟裂
        for (int i = 0; i < 7; i++) { float a = i * 0.897f + 0.3f; line(cr, lx + cosf(a) * 10, ly + sinf(a) * 4, lx + cosf(a) * (22 + 18 * aura), ly + sinf(a) * (8 + 6 * aura), 0xFFD080, 1.4f, 0.55f * aura); }
    }
    drawHeroSprite(cr, H_LHX, lx, ly, 1, t + 0.6f, false, 2.05f, 1.0f, false, 0, 0);
    // 青铜御座：身覆青铜光泽的剪影叠层
    if (aura > 0.01f) {
        drawHeroSprite(cr, H_LHX, lx, ly, 1, t + 0.6f, false, 2.05f, 0.42f * aura, true, 0xFFC878, 0);
        // 巨大青铜手臂推向门
        float ext = push;
        if (ext > 0.01f) {
            float hy = 176 - 4 * push + sinf(t * 41.0f) * push * 0.8f;
            float hx1 = lx + 18, hx2 = 248 + (openW * 42.0f) + sh;
            poly(cr, (const float[]){ hx1, 212, hx1 - 6, 236, hx2 - 10, hy + 28, hx2 + 8, hy + 22, hx2 + 10, hy - 4, hx1 + 16, 196 }, 6, 0xC08648, 0.42f * ext);
            poly(cr, (const float[]){ hx1 + 4, 214, hx1, 232, hx2 - 8, hy + 22, hx2 + 6, hy + 18, hx2 + 8, hy + 2, hx1 + 14, 200 }, 6, 0xFFD890, 0.26f * ext);
            line(cr, hx1 + 8, 204, hx2 + 4, hy, 0xFFF0C0, 2.0f, 0.6f * ext);
            // 手掌
            glow_radial(cr, hx2 + 4, hy + 10, 24, 0xFFD890, 0.55f * ext);
            circ(cr, hx2 + 4, hy + 10, 11, 0xE0A860, 0.6f * ext); circ_o(cr, hx2 + 4, hy + 10, 11, 0xFFF0C0, 1.8f, 0.75f * ext);
            for (int i = 0; i < 4; i++) { rect(cr, hx2 - 8 + i * 5.4f, hy - 8, 4.2f, 15, 0xE0A860, 0.55f * ext); rect(cr, hx2 - 8 + i * 5.4f, hy - 8, 4.2f, 4, 0xFFF0C0, 0.5f * ext); }
            for (int i = 0; i < 3; i++) { float a = i * 1.256f + t * 1.2f; circ(cr, hx2 + 4 + cosf(a) * 22, hy + 10 + sinf(a) * 15, 2.2f, 0xFFE8B0, 0.65f * ext); }
        }
    }
    // 落尘与推门碎屑
    if (k >= 0.14f && k < 0.86f) {
        float dustA = ep(k, 0.14f, 0.24f) * (1 - ep(k, 0.78f, 0.88f));
        for (int i = 0; i < 26; i++) {
            float ph = fmodf(t * (0.35f + (i % 5) * 0.06f) + i * 0.157f, 1.0f);
            float px = 166 + i * 8.6f + sinf(i * 2.1f) * 7, py = 64 + ph * 176;
            rect(cr, px, py, 1.6f + (i % 3) * 0.8f, 2.4f + (i % 2) * 1.8f, 0xC8B89A, 0.42f * dustA * (1 - ph * 0.5f));
        }
    }
    // 开门冲击闪光与尘浪
    if (k >= 0.58f) {
        float blast = bellk(k, 0.64f, 0.76f);
        if (blast > 0.01f) {
            rect(cr, 0, 0, 480, 360, 0xFFF0C0, 0.52f * blast);
            for (int i = 0; i < 10; i++) { float a = bellk(k, 0.62f + i * 0.006f, 0.74f + i * 0.008f); if (a > 0.01f) ell(cr, 264 + (i - 4.5f) * 26 * ep(k, 0.64f, 0.8f), 246 + (i % 3) * 8, 20, 8, 0xD8C8A8, 0.35f * a); }
            fxSparks(cr, 264, 150, t, 26, 130, 1.0f, 0xFFF0C0, 0xFFC070, blast, 4.0f);
        }
        // 门开后的暖光充满
        float opened = openW;
        rect(cr, 0, 0, 480, 360, 0xFFB060, 0.10f * opened + 0.10f * bellk(k, 0.66f, 0.84f));
        glow_radial(cr, 264, 160, 220, 0xFFD070, 0.22f * opened);
        // 强光中刘浩翔回身
        if (k >= 0.80f) {
            float back = ep(k, 0.80f, 0.9f);
            drawHeroSprite(cr, H_LHX, lx - 12, ly, -1, t, false, 2.05f, back, true, 0xFFD890, 0);
        }
    }
    // 飞散尘埃
    if (k >= 0.75f) { float da = 1 - ep(k, 0.85f, 1.0f); fxSparks(cr, 264, 200, t, 18, 200, 0.35f, 0xFFE8B0, 0xFFB050, 0.45f * da, 1.0f); }
}

static void fx_wind_fire_draw(cairo_t* cr, float t, float D, float k) {
    float off = -24.0f + sinf(t * 0.25f) * 3.0f;
    paintBg(cr, SC_FURNACE, off); drawSceneAtmosphere(cr, SC_FURNACE, t, off, false);
    rect(cr, 0, 0, 480, 360, 0x07060A, 0.24f);
    float pullP = ep(k, 0.12f, 0.26f);
    float spinP = ep(k, 0.12f, 0.44f);
    float fireMix = ep(k, 0.46f, 0.58f);
    float stormA = ep(k, 0.12f, 0.22f) * (1 - ep(k, 0.86f, 1.0f));
    float baseX = 304, baseY = 296, H = 252;
    // 被卷入的重装死侍
    for (int i = 0; i < 4; i++) {
        float startX = 356 + i * 28.0f, startY = 288 + (i % 2) * 18.0f;
        float inPull = ep(k, 0.14f + i * 0.02f, 0.42f + i * 0.02f);
        float a = 1.0f - ep(k, 0.50f, 0.63f + (i % 2) * 0.03f);
        if (a <= 0.01f) continue;
        float ang = t * (2.0f + i * 0.3f) + i * 1.7f;
        float px = lerpf(startX, baseX + cosf(ang) * (26 + i * 6), inPull) + sinf(t * 4 + i) * 6 * inPull;
        float py = lerpf(startY, 286 - (inPull * 64) + sinf(ang) * 14, inPull);
        Enemy tmp; tmp.type = ET_HEAVY; tmp.facing = -1; tmp.animT = t * 2.0f; tmp.variant = i == 3 ? 1 : 0; tmp.alive = true; tmp.hp = 1; tmp.maxHp = 2;
        cairo_save(cr); cairo_translate(cr, px, py); cairo_rotate(cr, inPull * sinf(t * 3.0f + i) * 0.8f); cairo_translate(cr, -px, -py);
        drawEnemyHumanoid(cr, tmp, px, py, 1.2f + i * 0.03f, a * (0.55f + 0.45f * (1 - inPull * 0.3f)), 0);
        cairo_restore(cr);
    }
    // 刘浩翔与才盛杰
    {
        float liuX = 130 + 8 * ep(k, 0.24f, 0.4f);
        drawHeroSprite(cr, H_LHX, liuX, 305, 1, t, false, 1.82f, 0.95f, false, 0, 0);
        // 青铜护壁残光
        float sa = ep(k, 0.02f, 0.1f) * (1 - ep(k, 0.26f, 0.4f));
        if (sa > 0.01f) { ell_arc(cr, liuX + 6, 286, 30, 34, -1.2f, 1.6f, 0xFFD38A, 4.0f, 0.6f * sa); ell_arc(cr, liuX + 6, 286, 36, 40, -1.0f, 1.4f, 0xFFF0C0, 1.6f, 0.7f * sa); glow_radial(cr, liuX + 8, 284, 42, 0xFFC060, 0.25f * sa); }
        // 才盛杰的绿色残影
        float csjP = ep(k, 0.06f, 0.26f);
        if (k < 0.34f) {
            float cxStart = 242, cyStart = 300, cxEnd = 148, cyEnd = 302;
            for (int i = 4; i >= 0; i--) {
                float u = clampf(csjP - i * 0.085f, 0.0f, 1.0f);
                float px = lerpf(cxStart, cxEnd, u), py = lerpf(cyStart, cyEnd, u) - sinf(u * 3.14159f) * 14;
                float a = (i == 0) ? 0.95f : (0.45f - i * 0.07f);
                if (a > 0.02f) drawHeroSprite(cr, H_CSJ, px, py, -1, t, i == 0, 1.72f, a, i > 0, 0x4DFF9A, 0);
            }
        }
        // 残局时两人站在后方
        if (k > 0.86f) { float pa = ep(k, 0.86f, 0.95f); drawHeroSprite(cr, H_CSJ, 164, 304, 1, t, false, 1.8f, pa, false, 0, 0); }
    }
    // 黄梓轩
    {
        float hzX = 208, hzY = 305;
        float hzA = k < 0.9f ? 1.0f : (1.0f - ep(k, 0.9f, 1.0f) * 0.0f);
        float castP = ep(k, 0.10f, 0.22f);
        if (k < 0.9f) {
            drawHeroSprite(cr, H_HZX, hzX, hzY, 1, t + 2.0f, false, 1.92f, 0.95f * hzA, false, 0, 0);
            if (castP > 0.01f) {
                glow_radial(cr, baseX, baseY - 50, 120, 0x7DE3D8, 0.24f * castP * (1 - fireMix));
                // 施法手势与风环
                for (int r = 0; r < 3; r++) { float rr = 30 + r * 16 + 4 * sinf(t * 5 + r); ell_arc(cr, hzX + 4, hzY - 36, rr, rr * 0.8f, t * (2 + r), t * (2 + r) + 4.6f, 0x8FF2E6, 1.8f, 0.55f * castP * (1 - fireMix)); }
                line(cr, hzX + 6, hzY - 42, baseX - 26, baseY - 90, 0x9FF4EA, 2.0f, 0.4f * castP * (1 - fireMix));
            }
        }
    }
    // 王明谦的跃斩
    {
        float leap = ep(k, 0.36f, 0.52f);
        if (k >= 0.34f && k < 0.66f) {
            float px, py; bez2(leap, 142, 286, 196, 144, 286, 208, px, py);
            for (int i = 3; i >= 1; i--) { float u = clampf(leap - i * 0.07f, 0, 1); float gx, gy; bez2(u, 142, 286, 196, 144, 286, 208, gx, gy); drawHeroSprite(cr, H_WMQ, gx, gy, 1, t, false, 1.9f, 0.38f, true, 0xFF7A3C, 0); }
            drawHeroSprite(cr, H_WMQ, px, py, 1, t + 3.0f, false, 1.95f, 1.0f, false, 0, 0.15f * bellk(k, 0.44f, 0.54f));
            // 火焰拖尾
            for (int i = 0; i < 16; i++) { float u = std::max(0.0f, leap - i * 0.035f); float gx, gy; bez2(u, 142, 286, 196, 144, 286, 208, gx, gy); float s = 5.0f - i * 0.25f; if (s > 0.5f) { glow_radial(cr, gx, gy - 16, s * 3.0f, 0xFF7A2A, 0.28f); rect(cr, gx - s * 0.4f, gy - 16 - s * 0.6f, s * 0.8f, s * 1.2f, 0xFFB050, 0.5f); } }
        }
    }
    // 风眼 / 火龙卷
    if (stormA > 0.01f) {
        float compress = 1.0f - 0.2f * bellk(k, 0.36f, 0.5f);
        float windA = stormA * (1.0f - fireMix * 0.85f);
        float fireA = stormA * fireMix;
        if (windA > 0.01f) {
            fxTornado(cr, baseX, baseY, H * (0.55f + 0.45f * spinP), 58 * compress, 86 * compress, t, 0x7DE3D8, 0xB8FFF4, 0xFFFFFF, windA, 8.5f, 11);
        }
        if (fireA > 0.01f) {
            fxTornado(cr, baseX, baseY, H * (0.7f + 0.3f * spinP), 62 * compress, 100 * compress, t * 1.4f, 0xFF6A1E, 0xFFB040, 0xFFF6D8, fireA, 12.0f, 13);
            // 顶部与底部烈焰
            for (int i = 0; i < 10; i++) {
                float a = i * 0.628f + t * 2.4f;
                float fx = baseX + cosf(a) * (40 + 18 * sinf(t * 5 + i)), fy = baseY + sinf(a) * 16;
                float fh = 26 + 24 * fabsf(sinf(t * 8 + i * 1.3f));
                flame_tongue(cr, fx, fy + 4, 7 + (i % 3) * 3, fh, 0xFF7A2A, 0xFFE08A, i + 3);
            }
            glow_radial(cr, baseX, baseY - 90, 150, 0xFF8A2A, 0.35f * fireA);
            fxSparks(cr, baseX, baseY - 60, t, 46, 190, 0.9f, 0xFFE8A8, 0xFF7A2A, fireA * 0.9f, 2.0f);
        }
        // 压缩瞬间的亮环
        float comp = bellk(k, 0.36f, 0.48f);
        if (comp > 0.01f) { ell_arc(cr, baseX, baseY, 110 - comp * 34, 42 - comp * 12, 0, 6.28318f, 0xE8FFF8, 2.4f, 0.65f * comp); glow_radial(cr, baseX, baseY - 120, 120, 0xB8FFF4, 0.25f * comp); }
    }
    // 君焰斩击
    if (k >= 0.44f && k < 0.62f) {
        float sp = ep(k, 0.445f, 0.56f);
        drawSlashArc(cr, 292, 210, 96, 1.02f, 2.5f, 1, sp, 0xFF8A3C, true, false);
        drawSlashArc(cr, 288, 205, 132, 1.22f, 2.1f, -1, sp, 0xFFD060, true, false);
    }
    // 点火闪白与冲击波
    if (k >= 0.46f && k < 0.7f) {
        float flash = bellk(k, 0.47f, 0.58f);
        rect(cr, 0, 0, 480, 360, 0xFFF6E0, 0.56f * flash);
        for (int r = 0; r < 3; r++) { float pr = ep(k, 0.48f + r * 0.025f, 0.64f + r * 0.03f); if (pr > 0 && pr < 1) { float rr = 40 + eo(pr) * 250; ell_arc(cr, baseX, baseY, rr, rr * 0.4f, 0, 6.28318f, r == 0 ? 0xFFE8A8 : (r == 1 ? 0xFFB050 : 0xFF7A2A), 3.0f, 0.65f * (1 - pr)); } }
    }
    // 炼狱热度
    if (k >= 0.5f && k < 0.9f) {
        float ha = bellk(k, 0.5f, 0.9f);
        rect(cr, 0, 0, 480, 360, 0xFF7A2A, 0.10f * ha);
        glow_ell(cr, baseX, baseY, 180, 60, 0xFF8A2A, 0.25f * ha);
        fxSparks(cr, baseX, baseY - 30, t, 34, 220, 0.55f, 0xFFE8A8, 0xFF8A3A, ha * 0.8f, 9.0f);
    }
    // 尾声：余烬与并肩身影
    if (k >= 0.84f) {
        float a = ep(k, 0.84f, 0.93f);
        rect(cr, 0, 0, 480, 360, 0x08060A, 0.42f * a * (1 - 0.2f * ep(k, 0.95f, 1.0f)));
        for (int i = 0; i < 8; i++) { float ph = fmodf(t * (0.2f + i * 0.02f) + i * 0.14f, 1.0f); ell(cr, baseX + sinf(i * 2.2f + t * 0.6f) * (40 + i * 14), 226 - ph * 90, 30 + i * 4, 14 + i * 2, 0x8A8088, 0.06f * a * (1 - ph)); }
        // 并肩而立的两人
        float sa = ep(k, 0.88f, 0.96f);
        drawHeroSprite(cr, H_HZX, 206, 304, 1, t, false, 1.82f, 0.95f * sa, false, 0, 0);
        drawHeroSprite(cr, H_WMQ, 258, 305, -1, t, false, 1.9f, 0.95f * sa, false, 0, 0);
        glow_ell(cr, 232, 306, 74, 16, 0xFF8A3A, 0.22f * sa);
        fxSparks(cr, 256, 300, t, 22, 160, 0.32f, 0xFFD890, 0xFF8A3A, 0.55f * sa, 4.0f);
    }
}

static void fx_zhang_slash_draw(cairo_t* cr, float t, float D, float k) {
    float off = -24.0f + sinf(t * 0.2f) * 2.0f;
    paintBg(cr, SC_FURNACE, off); drawSceneAtmosphere(cr, SC_FURNACE, t, off, false);
    rect(cr, 0, 0, 480, 360, 0x05050A, 0.30f);
    Enemy zhang; zhang.type = ET_ZHANG; zhang.facing = -1; zhang.animT = t * 0.7f; zhang.alive = true; zhang.hp = 1; zhang.maxHp = 2;
    float darkA = ep(k, 0.30f, 0.44f) * 0.92f * (1 - ep(k, 0.64f, 0.82f) * 0.82f);
    // 斩击白线
    float cutLine = bellk(k, 0.33f, 0.44f) + ep(k, 0.44f, 0.50f) * (1 - ep(k, 0.56f, 0.66f)) * 0.75f + bellk(k, 0.80f, 0.94f) * 0.35f;
    if (k < 0.64f) {
        // A/B：铁桥上的张子牧与下方曲以达
        float split = ep(k, 0.44f, 0.5f);
        float za = 1.0f - ep(k, 0.44f, 0.5f) * 0.25f;
        drawZhangSprite(cr,zhang, 372, 106, za, 0);
        // 张子牧的嘲讽轮廓与桥上阴影
        rect(cr, 366, 108, 18, 3, 0x120C0A, 0.5f);
        float qStart = 168, qEnd = 250;
        if (k < 0.42f) {
            // 曲以达起点
            drawHeroSprite(cr, H_QYD, qStart, 306, 1, 0, false, 1.92f, 0.95f, false, 0, 0);
            // 冲刺残影（弧线掠向铁桥）
            float dash = ep(k, 0.15f, 0.34f);
            if (dash > 0.01f) {
                for (int i = 6; i >= 1; i--) {
                    float u = clampf(dash - i * 0.055f, 0.0f, 1.0f);
                    float px, py; bez2(u, qStart, 298, 236, 196, 338, 118, px, py);
                    drawHeroSprite(cr, H_QYD, px, py, 1, t, true, 1.85f, 0.5f - i * 0.06f, true, i % 2 ? 0x4A8AFF : 0xA8D8FF, 0);
                }
                float u = dash; float px, py; bez2(u, qStart, 298, 236, 196, 338, 118, px, py);
                drawHeroSprite(cr, H_QYD, px, py, 1, t, true, 1.85f, 0.92f, false, 0, 0.15f);
                // 蓝色刀光拖尾
                for (int i = 0; i < 6; i++) { float u2 = clampf(dash - 0.02f - i * 0.03f, 0, 1); float gx, gy; bez2(u2, qStart, 298, 236, 196, 338, 118, gx, gy); line(cr, gx - 10, gy - 36, gx + 22, gy - 32, i % 2 ? 0x8FC8FF : 0xFFFFFF, 2.2f, 0.35f * dash); }
            }
        }
        (void)qEnd; (void)split;
    }
    // 斩击瞬间的横向刀光
    if (cutLine > 0.01f) {
        float y = 150.0f;
        float sweep = ep(k, 0.34f, 0.44f);
        float x1 = 20 + sweep * 30, x2 = 460 - sweep * 20;
        glow_ell(cr, 240, y, 250, 8, 0xBFE4FF, 0.35f * clampf(cutLine, 0, 1));
        line(cr, x1, y, x2, y, 0xBFE4FF, 7.0f, 0.25f * cutLine);
        line(cr, x1, y, x2, y, 0xFFFFFF, 2.4f, 0.95f * clampf(cutLine, 0, 1));
        line(cr, x1, y - 1, x1 + (x2 - x1) * 0.45f, y - 1, 0xE8F6FF, 1.0f, 0.8f * cutLine);
        // 刀锋末端闪点
        glow_radial(cr, x2 - 10, y, 16, 0xBFE4FF, 0.6f * cutLine);
    }
    // 黑暗阶段
    if (darkA > 0.01f) {
        rect(cr, 0, 0, 480, 360, 0x03040A, darkA);
        // 黄金瞳在黑暗中亮起
        float eyeA = ep(k, 0.40f, 0.48f) * (1 - ep(k, 0.8f, 0.92f));
        if (eyeA > 0.01f) {
            glow_radial(cr, 228, 196, 26, 0xFFC840, 0.55f * eyeA);
            glow_radial(cr, 252, 196, 24, 0xFFC840, 0.5f * eyeA);
            rect(cr, 221, 193, 13, 5, 0xFFD24A, 0.95f * eyeA); rect(cr, 247, 193, 12, 5, 0xFFD24A, 0.95f * eyeA);
            rect(cr, 225, 194, 5, 2.2f, 0xFFFBE0, 0.9f * eyeA); rect(cr, 250, 194, 4.5f, 2.2f, 0xFFFBE0, 0.9f * eyeA);
            rect(cr, 232, 200, 16, 2.2f, 0x140F0E, 0.25f * eyeA);
        }
        // 张子牧被腰斩的剪影（上下错位）
        float sp = ep(k, 0.42f, 0.54f);
        if (sp > 0.01f) {
            float za = (1.0f - ep(k, 0.64f, 0.8f)) * 0.95f;
            cairo_save(cr); cairo_rectangle(cr, 0, 0, 480, 150); cairo_clip(cr);
            drawZhangSprite(cr,zhang, 368 - 5 * sp, 106 - 3 * sp, za, 0.08f); cairo_restore(cr);
            cairo_save(cr); cairo_rectangle(cr, 0, 150, 480, 210); cairo_clip(cr);
            drawZhangSprite(cr,zhang, 368 + 7 * sp, 106 + 5 * sp, za * (1 - 0.3f * sp), 0.05f); cairo_restore(cr);
            // 切口红光
            line(cr, 346 - 5 * sp, 150, 392 + 7 * sp, 150, 0xFF5A5A, 2.2f, 0.55f * (1 - ep(k, 0.54f, 0.68f)));
        }
        // 曲以达收刀的暗影与蓝光
        float qa = ep(k, 0.46f, 0.58f);
        if (qa > 0.01f) {
            drawHeroSprite(cr, H_QYD, 246, 306, -1, t, false, 1.95f, 0.85f * qa, false, 0, 0);
            if (k < 0.72f) {
                float gl = bellk(k, 0.56f, 0.72f);
                line(cr, 232, 272, 268, 234, 0xBFE4FF, 2.2f, 0.85f * gl);
                line(cr, 232, 272, 264, 240, 0xFFFFFF, 1.0f, 0.95f * gl);
                glow_radial(cr, 252, 254, 20, 0x8FC8FF, 0.55f * gl);
            }
        }
        // 像素血瓣 / 灰烬
        for (int i = 0; i < 26; i++) {
            float ph = fmodf(t * (0.20f + (i % 5) * 0.035f) + i * 0.137f, 1.0f);
            float px = 320 + sinf(i * 2.3f + t * 0.8f) * (18 + (i % 6) * 9), py = 152 + ph * 110 + (i % 4) * 6;
            float s = 1.6f + (i % 4) * 0.9f;
            if (i % 4 == 0) { rect(cr, px, py, s * 1.8f, s, 0xB8303A, 0.55f * (1 - ph) * darkA); }
            else rect(cr, px, py, s, s, i % 3 == 0 ? 0xFF6A6A : (i % 3 == 1 ? 0x7A8A9A : 0x3A3A4A), 0.55f * (1 - ph * 0.5f) * darkA);
        }
    }
    // 尾声：灰烬散去，高炉重归暖光
    if (k >= 0.62f) {
        float back = ep(k, 0.64f, 0.84f);
        // 张子牧化作灰烬
        float za = 1.0f - ep(k, 0.64f, 0.8f);
        if (za > 0.02f) drawZhangSprite(cr,zhang, 372, 106, za * 0.85f, 1.0f - za);
        for (int i = 0; i < 34; i++) {
            float ph = fmodf(t * (0.24f + (i % 5) * 0.05f) + i * 0.157f, 1.0f);
            float px = 340 + sinf(i * 2.1f + i * 0.05f) * 40 + ph * 26 * ((i % 2) ? 1 : -1), py = 112 + ph * 150 + (i % 5) * 5;
            float s = 1.4f + (i % 4) * 0.7f;
            rect(cr, px, py, s, s, i % 3 == 0 ? 0x6A6A76 : (i % 3 == 1 ? 0x9A9AA4 : 0x2A2A36), 0.55f * back * (1 - ph * 0.6f));
        }
        float qa = ep(k, 0.7f, 0.84f);
        drawHeroSprite(cr, H_QYD, 246, 306, 1, t + 1.0f, false, 1.95f, qa, false, 0, 0);
        // 归鞘后的最后一缕寒光
        float glint = bellk(k, 0.86f, 0.98f);
        if (glint > 0.01f) {
            line(cr, 218, 282, 270, 246, 0xBFE4FF, 1.8f, 0.6f * glint); glow_radial(cr, 240, 262, 22, 0x9CCFFF, 0.45f * glint);
            fxShard(cr, 236, 266, -0.6f, 8.0f * glint, 2.0f, 0xFFFFFF, 0.85f * glint);
        }
        glow_ell(cr, 246, 306, 52, 12, 0xFF9A4A, 0.16f * qa);
        fxSparks(cr, 250, 296, t, 14, 190, 0.35f, 0xFFD090, 0xFF8A3A, 0.45f * back * (1 - ep(k, 0.94f, 1.0f)), 6.0f);
        rect(cr, 0, 0, 480, 360, 0xFF9A4A, 0.05f * back);
    }
}

static void drawGungnirSpear(cairo_t* cr, float tipX, float tipY, float angle, float len, float alpha, float glowPulse) {
    cairo_save(cr); cairo_translate(cr, tipX, tipY); cairo_rotate(cr, angle);
    glow_radial(cr, -len * 0.55f, 0, 70, 0xB88CFF, 0.35f * alpha);
    glow_radial(cr, 0, 0, 46, 0xFFD070, 0.55f * alpha * (0.7f + 0.3f * glowPulse));
    // 枪杆
    rect(cr, -len, -2.4f, len * 0.72f, 4.8f, 0x2A1838, 0.95f * alpha);
    rect(cr, -len, -1.0f, len * 0.72f, 2.0f, 0x8A5AD8, 0.85f * alpha);
    for (int i = 0; i < 8; i++) { float px = -len * 0.18f - i * len * 0.085f; rect(cr, px, -3.4f, 4.0f, 6.8f, 0xD8A850, 0.85f * alpha); rect(cr, px, -1.4f, 4.0f, 2.8f, 0xFFE8A8, 0.75f * alpha); }
    // 尾端配重
    poly(cr, (const float[]){ -len - 12, 0, -len, -7, -len * 0.9f, 0, -len, 7 }, 4, 0x3A2050, 0.95f * alpha);
    poly(cr, (const float[]){ -len - 8, 0, -len, -3.6f, -len * 0.92f, 0, -len, 3.6f }, 4, 0xFFD070, 0.75f * alpha);
    // 枪头：黑金枪刃
    poly(cr, (const float[]){ 18, 0, 2, -11, -14, -8, -len * 0.24f, -3.2f, -len * 0.24f, 3.2f, -14, 8, 2, 11 }, 7, 0x2E1848, alpha);
    poly(cr, (const float[]){ 18, 0, 4, -6.4f, -12, -4.2f, -len * 0.2f, -1.4f, -len * 0.2f, 1.4f, -12, 4.2f, 4, 6.4f }, 7, 0xFFD070, 0.95f * alpha);
    poly(cr, (const float[]){ 18, 0, 5, -2.8f, -8, -1.4f, -8, 1.4f, 5, 2.8f }, 5, 0xFFFFFF, 0.92f * alpha);
    // 侧钩
    poly(cr, (const float[]){ -len * 0.2f, -4, -len * 0.24f - 16, -15, -len * 0.24f - 4, -6 }, 3, 0xE8B860, 0.9f * alpha);
    poly(cr, (const float[]){ -len * 0.2f, 4, -len * 0.24f - 16, 15, -len * 0.24f - 4, 6 }, 3, 0xE8B860, 0.9f * alpha);
    // 缠绕的符文环
    for (int i = 0; i < 3; i++) {
        float px = -len * (0.28f + i * 0.16f); float rr = 12 + i * 2;
        ell_arc(cr, px, 0, rr, rr * 0.45f, g.time * (2 + i), g.time * (2 + i) + 4.8f, i % 2 ? 0xFFE0A0 : 0xC8A0FF, 1.8f, 0.65f * alpha);
    }
    cairo_restore(cr);
}
static void fx_gungnir_draw(cairo_t* cr, float t, float D, float k) {
    float off = -24.0f + sinf(t * 0.2f) * 3.0f;
    paintBg(cr, SC_ABYSS, off); drawSceneAtmosphere(cr, SC_ABYSS, t, off, false);
    rect(cr, 0, 0, 480, 360, 0x05040C, 0.26f);
    // 任禹翰
    Enemy ren; ren.type = ET_REN; ren.facing = -1; ren.animT = t * (k < .44f ? 0.8f : 1.8f); ren.phaseId = BOSS_REN_2; ren.alive = true; ren.hp = 1; ren.maxHp = 2;
    float renJit = (k >= .5f && k < .7f) ? 1.5f : 1.0f;
    drawRenSprite(cr,ren, 386 + sinf(t * 29.0f) * renJit, 306, 0.95f, 0.0f);
    // 队伍剪影
    int mates[4] = { H_QYD, H_CSJ, H_LJZ, H_LPY };
    float mxs[4] = { 46, 72, 98, 124 };
    for (int i = 0; i < 4; i++) drawHeroSprite(cr, mates[i], mxs[i], 304 + (i % 2) * 5, 1, 0, false, 1.45f, 0.55f, true, 0x0A0A18, 0);
    bool liuAlivePhase = k < 0.72f;
    // 昆古尼尔成形
    float form = ep(k, 0.06f, 0.30f);
    float launch = ep(k, 0.36f, 0.435f);
    float spearAngle = 2.43f;
    float hoverX = 306 + sinf(t * 1.6f) * 3, hoverY = 138 + sinf(t * 2.2f) * 5;
    // 目标位置：刘浩翔
    float liuX = 178, liuY = 306;
    if (k >= 0.46f && k < 0.70f) liuX = 178 - ep(k, 0.47f, 0.69f) * 20.0f;
    if (k >= 0.70f) liuX = 158 - ep(k, 0.70f, 0.78f) * 36.0f;
    float targetX = 178, targetY = 276;
    if (k < 0.36f) {
        // A/B：蓄势与因果锁定
        glow_radial(cr, hoverX - 40, hoverY - 30, 110, 0xB88CFF, 0.25f * form);
        // 能量汇聚丝线
        for (int i = 0; i < 26; i++) {
            float a = i * 2.39996f + i * 0.13f; float ph = fmodf(t * (0.7f + (i % 5) * 0.09f) + i * 0.137f, 1.0f);
            float r0 = lerpf(170, 16, ph), r1 = r0 + 20;
            uint32_t c = i % 3 == 0 ? 0xFFD070 : (i % 3 == 1 ? 0xC8A0FF : 0x7A4AD8);
            line(cr, hoverX + cosf(a) * r0, hoverY + sinf(a) * r0 * 0.62f, hoverX + cosf(a) * r1, hoverY + sinf(a) * r1 * 0.62f, c, 1.5f, 0.6f * form * (1 - ph * 0.4f));
        }
        // 符文法阵
        for (int r = 0; r < 4; r++) {
            float rx = 34 + r * 17 + 5 * sinf(t * 2.0f + r); float rot = t * (r % 2 ? -1.0f : 1.4f) * (1 + r * 0.3f);
            ell_arc(cr, hoverX - 20, hoverY + 8, rx, rx * 0.5f, rot, rot + 2.4f, r % 2 ? 0xFFE0A0 : 0xC8A0FF, 1.8f, 0.55f * form);
            ell_arc(cr, hoverX - 20, hoverY + 8, rx, rx * 0.5f, rot + 3.14f, rot + 3.14f + 1.7f, r % 2 ? 0xFFE0A0 : 0xC8A0FF, 1.4f, 0.45f * form);
            for (int q = 0; q < 8; q++) { float a = q * 0.785f + rot; float px = hoverX - 20 + cosf(a) * rx, py = hoverY + 8 + sinf(a) * rx * 0.5f; rect(cr, px - 1.5f, py - 1.5f, 3.0f, 3.0f, r % 2 ? 0xFFE8B0 : 0xD8B8FF, 0.7f * form); }
        }
        // 长枪成形（从短到长）
        float len = 40.0f + 230.0f * eo(form);
        drawGungnirSpear(cr, hoverX + 44, hoverY - 26, spearAngle, len, 0.35f + 0.65f * form, sinf(t * 6.0f) * 0.5f + 0.5f);
        // 因果锁定的金线
        if (k >= 0.14f) {
            float lock = ep(k, 0.14f, 0.28f);
            line(cr, hoverX + 34, hoverY - 20, targetX, targetY, 0xFFD070, 1.4f, 0.45f * lock * (0.5f + 0.5f * sinf(t * 9.0f)));
            for (int i = 0; i < 6; i++) { float u = fmodf(t * 0.9f + i / 6.0f, 1.0f); float px = lerpf(hoverX + 34, targetX, u), py = lerpf(hoverY - 20, targetY, u); rect(cr, px - 1.8f, py - 1.8f, 3.6f, 3.6f, 0xFFE8A8, 0.75f * lock); }
            // 刘浩翔身上的锁定准星
            circ_o(cr, targetX, targetY, 26 + 4 * sinf(t * 7), 0xFFD070, 1.8f, 0.75f * lock);
            for (int i = 0; i < 4; i++) { float a = i * 1.5708f - t * 1.3f; line(cr, targetX + cosf(a) * 20, targetY + sinf(a) * 20, targetX + cosf(a) * 32, targetY + sinf(a) * 32, 0xFFE8A8, 2.0f, 0.8f * lock); line(cr, targetX + cosf(a + 1.5708f) * 13, targetY + sinf(a + 1.5708f) * 13, targetX + cosf(a + 1.5708f) * 34, targetY + sinf(a + 1.5708f) * 34, 0xFFD070, 1.2f, 0.6f * lock); }
        }
    }
    // 发射阶段
    if (k >= 0.36f && k < 0.48f) {
        float u = launch;
        float tx = lerpf(hoverX + 44, targetX, 0), ty = 0; (void)tx; (void)ty;
        float sx0 = hoverX + 44, sy0 = hoverY - 26;
        float px = lerpf(sx0, targetX, u * u * 0.4f + u * 0.6f), py = lerpf(sy0, targetY, u * u * 0.4f + u * 0.6f);
        // 拖尾与瞬间残影
        for (int i = 9; i >= 1; i--) {
            float uu = clampf(u - i * 0.028f, 0.0f, 1.0f); float gx = lerpf(sx0, targetX, uu), gy = lerpf(sy0, targetY, uu);
            drawGungnirSpear(cr, gx, gy, spearAngle, 150, 0.22f * (1 - i * 0.08f), 0.8f);
        }
        drawGungnirSpear(cr, px, py, spearAngle, 200, 1.0f, 1.0f);
        // 音爆环
        for (int r = 0; r < 3; r++) ell_arc(cr, px + 20, py - 10, 20 + r * 14, (20 + r * 14) * 0.7f, 0, 6.28318f, r ? 0xC8A0FF : 0xFFE8B0, 2.2f - r * 0.4f, 0.6f * (1 - u));
        if (u > 0.65f) { rect(cr, 0, 0, 480, 360, 0xFFFFFF, (u - 0.65f) * 1.4f); }
    }
    // 命中前爆裂
    if (k >= 0.42f && k < 0.62f) {
        float ib = ep(k, 0.42f, 0.52f);
        glow_radial(cr, 178, 274, 100 + 100 * ib, 0xFFD070, 0.65f * (1 - ib * 0.7f));
        glow_radial(cr, 178, 274, 60, 0xFFFFFF, 0.75f * (1 - ib));
        fxBurstLines(cr, 178, 274, 120 * ib + 20, 22, 0xC8A0FF, 0.75f * (1 - ib * 0.6f), 13);
        for (int r = 0; r < 3; r++) { float rr = 30 + ib * (150 + r * 26); ell_arc(cr, 178, 284, rr, rr * 0.42f, 0, 6.28318f, r ? 0xC8A0FF : 0xFFE8A8, 3.0f - r * 0.5f, 0.65f * (1 - ib)); }
        fxLightning(cr, 178, 270, 260, 230, 2.0f, t, 0xC8A0FF, 2.0f, 0.6f * (1 - ib));
        fxLightning(cr, 178, 270, 110, 210, 5.0f, t, 0xFFD070, 1.8f, 0.5f * (1 - ib));
        rect(cr, 0, 0, 480, 360, 0xFFF0D0, bellk(k, 0.42f, 0.5f) * 0.62f);
    }
    // 刘浩翔：青铜御座硬扛
    if (k < 0.86f) {
        // 青铜碎片壁障
        if (k >= 0.46f && k < 0.74f) {
            float hold = ep(k, 0.46f, 0.52f);
            float stress = ep(k, 0.50f, 0.70f);
            float cx = targetX + 8;
            float rx = 46.0f - stress * 8.0f;
            glow_radial(cr, cx, 272, rx * 1.6f, 0xFFB050, 0.42f * hold);
            // 青铜巨盾（多层八边形 + 裂纹）
            for (int ring = 0; ring < 3; ring++) {
                float rr = rx + ring * 9;
                cairo_save(cr); cairo_translate(cr, cx, 272); cairo_scale(cr, 0.8f, 1.0f);
                cairo_set_line_width(cr, ring == 0 ? 4.5f : 2.2f); col(cr, ring == 0 ? 0xFFE0A0 : 0xD99755, (ring == 0 ? 0.85f : 0.45f) * hold);
                for (int s = 0; s < 8; s++) { float a0 = s * 0.7854f + 0.3927f, a1 = a0 + 0.7854f; cairo_arc(cr, 0, 0, rr, a0, a1); cairo_stroke(cr); if (s % 2 == 0) { float mxp = cosf(a0 + 0.3927f) * rr, myp = sinf(a0 + 0.3927f) * rr; circ(cr, mxp, myp, 2.4f, 0xFFF0C0, 0.75f * hold); } }
                cairo_restore(cr);
            }
            // 撞击处的同心阵纹
            for (int r = 0; r < 3; r++) { float ph = fmodf(t * 1.4f + r * 0.33f, 1.0f); float rr = 26 + ph * 86; ell_arc(cr, cx, 296, rr, rr * 0.36f, 0, 6.28318f, r % 2 ? 0xFFD890 : 0xFFB050, 2.0f, 0.5f * hold * (1 - ph)); }
            // 青铜裂纹
            for (int i = 0; i < 9; i++) { float a = i * 0.698f + 0.25f; float r0 = rx * 0.35f, r1 = rx * (0.75f + 0.2f * sinf(i * 2.1f)) + stress * 9; line(cr, cx + cosf(a) * r0, 272 + sinf(a) * r0 * 0.75f, cx + cosf(a) * r1, 272 + sinf(a) * r1 * 0.75f, i % 2 ? 0xFF7A3C : 0xFFE8B0, 1.8f + stress, 0.82f * hold); if (i % 3 == 0) fxShard(cr, cx + cosf(a) * r1, 272 + sinf(a) * r1 * 0.75f, a, 6.0f + stress * 8, 2.4f, 0xFFD38A, 0.85f * hold); }
            // 顶住的枪尖反复冲击
            for (int f = 0; f < 4; f++) {
                float ph = fmodf(t * 2.6f + f * 0.25f, 1.0f); if (ph > 0.45f) continue;
                float rr = 8 + ph * 44;
                circ_o(cr, cx - 8, 272, rr, 0xFFF0C0, 2.4f - ph * 2.0f, 0.75f * hold * (1 - ph / 0.45f));
                fxSparks(cr, cx - 8, 272, t, 10, 40 + ph * 60, 1.6f, 0xFFF4D0, 0xFFB050, 0.75f * hold * (1 - ph / 0.45f), (float)f * 2.0f);
            }
            // 刘浩翔的青铜身姿
            float holdJit = (k < 0.70f) ? sinf(t * 51.0f) * stress * 1.5f : 0.0f;
            drawHeroSprite(cr, H_LHX, liuX + holdJit, 306, 1, t + 0.5f, false, 2.08f, 0.55f + 0.4f * hold, true, 0xFFB860, 0);
            drawHeroSprite(cr, H_LHX, liuX + holdJit, 306, 1, t + 0.5f, false, 2.08f, 0.55f * hold, true, 0xFFE8B8, 0);
            // 地面被推开的裂痕与尘
            for (int i = 0; i < 7; i++) { float a = i * 0.9f + 0.4f; line(cr, liuX - 10 + cosf(a) * 12, 306, liuX - 16 + cosf(a) * (36 + stress * 24), 306 + sinf(a) * 7, 0xFFC878, 1.5f, 0.55f * hold); }
            // 枪尖抵住盾牌
            drawGungnirSpear(cr, cx - 24 - stress * 4, 272, spearAngle, 160, 0.95f * hold, 1.0f);
        } else if (k < 0.46f) {
            drawGungnirSpear(cr, targetX, targetY, spearAngle, 190, ep(k, 0.38f, 0.44f), 1.0f);
        }
    }
    // 青铜破碎
    if (k >= 0.68f) {
        float br = ep(k, 0.68f, 0.80f);
        float flash = bellk(k, 0.69f, 0.785f);
        if (br < 0.999f) {
            drawGungnirSpear(cr, targetX - 8, 274, spearAngle, 200, 1.0f - br * 0.4f, 1.0f);
            drawHeroSprite(cr, H_LHX, liuX - 4, 306, 1, t, false, 2.05f, 1.0f - br, false, 0, br * 0.7f);
            drawHeroSprite(cr, H_LHX, liuX - 4, 306, 1, t, false, 2.05f, 0.6f * (1 - br), true, 0xFFE0A0, 0);
        }
        // 青铜碎片炸开
        for (int i = 0; i < 80; i++) {
            float a = i * 2.39996f + (i % 7) * 0.45f;
            float ph = fmodf(t * (0.6f + (i % 5) * 0.12f) + i * 0.173f, 1.0f) * br;
            float dist = 8 + ph * (70 + (i % 6) * 24);
            float px = liuX + cosf(a) * dist, py = 276 + sinf(a) * dist * 0.72f - ph * ph * 46 + (i % 4) * 3;
            float sz = 2.0f + (i % 5) * 1.3f;
            fxShard(cr, px, py, a + t * (1.5f + (i % 3)), sz * 2.2f, sz * 0.9f, i % 3 == 0 ? 0xFFF0C0 : (i % 3 == 1 ? 0xD99755 : 0xB87838), 0.9f * (1 - ph * 0.45f));
            if (i % 9 == 0) glow_radial(cr, px, py, 12, 0xFFD070, 0.35f * (1 - ph));
        }
        fxBurstLines(cr, liuX, 276, 40 + br * 110, 20, 0xFFD38A, 0.6f * (1 - br * 0.6f), 21);
        rect(cr, 0, 0, 480, 360, 0xFFF0D8, flash * 0.72f);
        rect(cr, 0, 0, 480, 360, 0xB8302A, bellk(k, 0.73f, 0.82f) * 0.25f);
        // 倒下的刘浩翔
        if (k >= 0.78f) {
            float la = ep(k, 0.78f, 0.84f);
            drawLyingLiu(cr, 112, 302, 1.92f, 0.96f * la);
            // 插在地上的昆古尼尔
            drawGungnirSpear(cr, 132, 282, spearAngle, 190, 0.85f * la, 0.4f);
        }
        // 落下的青铜碎雪
        if (k >= 0.76f) {
            float sa = ep(k, 0.76f, 0.84f) * (1 - ep(k, 0.94f, 1.0f));
            for (int i = 0; i < 46; i++) {
                float ph = fmodf(t * (0.18f + (i % 5) * 0.035f) + i * 0.137f, 1.0f);
                float px = 60 + i * 8.0f + sinf(t * 0.9f + i * 1.7f) * 14, py = 80 + ph * 250;
                fxShard(cr, px, py, i * 1.3f + t * 1.2f, 4.0f + (i % 4) * 1.6f, 1.6f, i % 3 == 0 ? 0xFFE8B0 : (i % 3 == 1 ? 0xD99755 : 0x9A6A38), 0.65f * sa * (1 - ph * 0.4f));
            }
        }
    }
    // 王明谦与黄梓轩奔向刘浩翔 + 任禹翰
    if (k >= 0.80f) {
        float ra = ep(k, 0.80f, 0.9f);
        rect(cr, 0, 0, 480, 360, 0x060510, 0.42f * ra);
        float run = ep(k, 0.8f, 1.0f);
        float wx = lerpf(250, 186, run), wx2 = lerpf(286, 214, run);
        drawHeroSprite(cr, H_WMQ, wx, 306, -1, t * 1.6f, true, 1.72f, 0.9f * ra, false, 0, 0);
        drawHeroSprite(cr, H_HZX, wx2, 304, -1, t * 1.6f + 1, true, 1.66f, 0.85f * ra, false, 0, 0);
        glow_ell(cr, 132, 304, 60, 14, 0xFFB050, 0.2f * ra);
        fxSparks(cr, 132, 292, t, 16, 110, 0.32f, 0xFFE0A0, 0xD99755, 0.55f * ra, 3.0f);
        // 任禹翰的黄金瞳在暗处
        glow_radial(cr, 366, 208, 30, 0xFFD24A, 0.5f * ra); glow_radial(cr, 398, 208, 30, 0xFFD24A, 0.5f * ra);
    }
}

static void drawClockDial(cairo_t* cr, float cx, float cy, float R, float t, float alpha, float cracks) {
    if (alpha <= 0.01f) return;
    glow_radial(cr, cx, cy, R * 1.15f, 0x8FC8FF, 0.12f * alpha);
    // 表盘底
    ell(cr, cx, cy, R, R, 0x0E1A2E, 0.18f * alpha);
    for (int r = 0; r < 4; r++) { float rr = R * (1.0f - r * 0.055f); ell_arc(cr, cx, cy, rr, rr, 0, 6.28318f, r % 2 ? 0xBFE4FF : 0x8FC8FF, r == 0 ? 2.6f : 1.2f, (r == 0 ? 0.65f : 0.35f) * alpha); }
    for (int i = 0; i < 60; i++) {
        float a = i * 0.10472f - 1.5708f; float r0 = R * (i % 5 == 0 ? 0.86f : 0.92f), r1 = R * 0.965f;
        line(cr, cx + cosf(a) * r0, cy + sinf(a) * r0, cx + cosf(a) * r1, cy + sinf(a) * r1, i % 5 == 0 ? 0xE8F6FF : 0xAFD0F0, i % 5 == 0 ? 2.2f : 1.0f, (i % 5 == 0 ? 0.8f : 0.5f) * alpha);
    }
    // 内圈符文与齿轮齿
    ell_arc(cr, cx, cy, R * 0.76f, R * 0.76f, t * 0.6f, t * 0.6f + 4.4f, 0x8FC8FF, 1.6f, 0.5f * alpha);
    ell_arc(cr, cx, cy, R * 0.76f, R * 0.76f, t * 0.6f + 3.14f, t * 0.6f + 3.14f + 4.0f, 0xD8F0FF, 1.2f, 0.4f * alpha);
    for (int i = 0; i < 12; i++) { float a = i * 0.5236f + t * 0.25f; float rr = R * 0.76f; float px = cx + cosf(a) * rr, py = cy + sinf(a) * rr; rect(cr, px - 2, py - 2, 4, 4, 0xE0F4FF, 0.65f * alpha); }
    // 指针
    float ha = t * 0.55f - 1.2f, ma = t * 3.4f; float sa = t * 9.0f + 1.0f;
    line(cr, cx, cy, cx + cosf(ha) * R * 0.5f, cy + sinf(ha) * R * 0.5f, 0xD8F0FF, 4.2f, 0.8f * alpha);
    line(cr, cx, cy, cx + cosf(ma) * R * 0.74f, cy + sinf(ma) * R * 0.74f, 0xFFFFFF, 2.6f, 0.85f * alpha);
    line(cr, cx, cy, cx + cosf(sa) * R * 0.82f, cy + sinf(sa) * R * 0.82f, 0xFF8A7A, 1.3f, 0.8f * alpha);
    circ(cr, cx, cy, 5.0f, 0xBFE4FF, 0.8f * alpha); circ(cr, cx, cy, 2.4f, 0x0E1A2E, 0.9f * alpha);
    // 裂痕
    if (cracks > 0.01f) {
        for (int i = 0; i < 6; i++) {
            float a = i * 1.047f + 0.4f; float px = cx, py = cy;
            cairo_save(cr); col(cr, 0xFFFFFF, 0.75f * cracks * alpha); cairo_set_line_width(cr, 1.8f); cairo_move_to(cr, cx + cosf(a) * R * 0.12f, cy + sinf(a) * R * 0.12f);
            for (int s = 0; s < 4; s++) { px += cosf(a + sinf(s * 2.3f + i) * 0.5f) * R * 0.22f; py += sinf(a + sinf(s * 1.7f + i) * 0.5f) * R * 0.22f; cairo_line_to(cr, px, py); }
            cairo_stroke(cr); cairo_restore(cr);
        }
    }
}
static void fx_time_zero_draw(cairo_t* cr, float t, float D, float k) {
    float off = -24.0f + sinf(t * 0.2f) * 3.0f;
    paintBg(cr, SC_ABYSS, off); drawSceneAtmosphere(cr, SC_ABYSS, t, off, false);
    rect(cr, 0, 0, 480, 360, 0x05040C, 0.28f);
    float blue = ep(k, 0.10f, 0.24f) * (1 - ep(k, 0.80f, 0.94f));
    float clockA = ep(k, 0.10f, 0.24f) * (1 - ep(k, 0.92f, 1.0f));
    float cracks = ep(k, 0.69f, 0.77f);
    // 任禹翰
    {
        Enemy ren; ren.type = ET_REN; ren.facing = -1; ren.animT = t * 1.1f; ren.phaseId = BOSS_REN_3; ren.alive = true; ren.hp = 1; ren.maxHp = 2;
        float jit = (k >= 0.5f && k < 0.7f) ? 2.2f : 0.8f;
        float ra = k < 0.8f ? 0.92f : 0.92f;
        drawRenSprite(cr,ren, 386 + sinf(t * 37.0f) * jit, 306, ra, 0.0f);
        if (k >= 0.5f && k < 0.7f) {
            float attack = ep(k, 0.5f, 0.68f);
            // 审判般的赤黑斩痕在龙王身上交错
            for (int i = 0; i < 16; i++) {
                float a = fmodf(t * (2.0f + (i % 4) * 0.7f) + i * 0.37f, 1.0f);
                float x1 = 336 + (i * 13 % 80), y1 = 186 + (i * 29 % 100); float len = 30 + (i % 4) * 12;
                float ang = -0.9f + (i % 5) * 0.42f;
                float fl = 0.4f + 0.6f * fabsf(sinf(t * 23.0f + i * 1.7f));
                line(cr, x1, y1, x1 + cosf(ang) * len, y1 + sinf(ang) * len, i % 2 ? 0xFFFFFF : 0xFF6A7A, 1.6f + (i % 3) * 0.7f, 0.8f * attack * fl);
                if (i % 4 == 0) { fxShard(cr, x1 + cosf(ang) * len, y1 + sinf(ang) * len, ang, 6, 2.2f, 0xFFD0D0, 0.75f * attack * fl); fxSparks(cr, x1, y1, t, 6, 30, 1.8f, 0xFFD0D0, 0xB82A3A, 0.7f * attack * fl, (float)i); }
            }
            // 龙血飞溅
            for (int i = 0; i < 18; i++) { float ph = fmodf(t * (0.7f + (i % 4) * 0.12f) + i * 0.17f, 1.0f); float px = 360 + i * 4 + sinf(i * 2.1f) * 20 - ph * 24, py = 230 + (i % 5) * 14 + ph * 40; rect(cr, px, py, 2.4f + (i % 3), 2.0f, i % 2 ? 0xB82A3A : 0x7A1020, 0.75f * attack * (1 - ph * 0.5f)); }
        }
        if (k >= 0.8f) { rect(cr, 0, 0, 480, 360, 0x06040F, 0.28f * ep(k, 0.8f, 0.9f)); }
    }
    // 时间零冷色覆盖
    rect(cr, -80, 0, 640, 360, 0x6A9AD8, 0.16f * blue);
    glow_radial(cr, 240, 180, 250, 0x8FC8FF, 0.10f * blue);
    drawClockDial(cr, 238, 178, 154, t, 0.55f * clockA, cracks);
    // 冻结的悬浮碎屑与光尘
    if (k >= 0.12f) {
        float fa = ep(k, 0.12f, 0.24f) * (1 - ep(k, 0.8f, 0.94f));
        for (int i = 0; i < 30; i++) {
            float px = 40 + i * 14.0f + sinf(i * 2.1f) * 9, py = 70 + (i * 47 % 220) + sinf(t * 0.35f + i) * 4;
            float s = 1.6f + (i % 4) * 0.8f;
            rect(cr, px, py, s, s, i % 3 == 0 ? 0xFFFFFF : 0xBFE4FF, 0.55f * fa);
            if (i % 5 == 0) { glow_radial(cr, px, py, 8, 0x8FC8FF, 0.28f * fa); fxShard(cr, px, py, i * 1.3f, 5.0f, 1.6f, 0xBFE4FF, 0.6f * fa); }
        }
    }
    // 李佳铮
    float lx = 232.0f;
    if (k < 0.12f) lx = 220 + 12 * ep(k, 0.0f, 0.12f);
    if (k >= 0.66f && k < 0.9f) lx -= ep(k, 0.67f, 0.79f) * 26.0f;
    float ly = 306.0f, sc = 2.0f;
    float aliveA = 1.0f;
    if (k >= 0.66f && k < 0.82f) aliveA = 1.0f - ep(k, 0.69f, 0.78f) * 0.85f;
    if (k >= 0.82f) aliveA = ep(k, 0.82f, 0.93f) * 0.95f + 0.05f;
    // 残存村正之刃
    if (k < 0.35f) {
        float crackGlow = 0.55f + 0.45f * sinf(t * 13.0f);
        glow_radial(cr, lx + 44, ly - 88, 26, 0xFF5A5A, 0.26f * crackGlow);
        line(cr, lx + 18, ly - 58, lx + 78, ly - 118, 0x1A1A22, 5.0f, 0.95f);
        line(cr, lx + 18, ly - 58, lx + 78, ly - 118, 0xC8D0DC, 2.2f, 0.85f);
        line(cr, lx + 22, ly - 60, lx + 80, ly - 120, 0xFF7A6A, 1.2f, 0.75f * crackGlow);
        for (int i = 0; i < 6; i++) { float u = 0.2f + i * 0.12f; float px = lerpf(lx + 18, lx + 78, u), py = lerpf(ly - 58, ly - 118, u); line(cr, px, py - 2, px + 4, py + 2, 0xFF5A5A, 1.0f, 0.8f); line(cr, px + 1, py + 3, px - 3, py + 1, 0xFFB0A0, 0.9f, 0.55f); }
        line(cr, lx + 14, ly - 54, lx + 22, ly - 62, 0x8A6A40, 4.2f); line(cr, lx + 16, ly - 57, lx + 24, ly - 64, 0xE0C890, 1.6f);
    } else if (k < 0.9f) {
        // 碎裂后的刀柄
        line(cr, lx + 12, ly - 52, lx + 24, ly - 62, 0x8A6A40, 4.0f, aliveA);
        fxShard(cr, lx + 28, ly - 66, -0.8f, 8.0f, 2.2f, 0xD8E0EA, aliveA * 0.8f);
    }
    // 以达/众人倒地的暗影
    if (k >= 0.12f) {
        int fallen[3] = { H_QYD, H_CSJ, H_LPY };
        float fxs[3] = { 96, 128, 160 };
        for (int i = 0; i < 3; i++) {
            cairo_save(cr); cairo_translate(cr, fxs[i], 304); cairo_rotate(cr, -1.35f); cairo_translate(cr, -fxs[i], -304);
            drawHeroSprite(cr, fallen[i], fxs[i], 304 + (i % 2) * 4, 1, 0, false, 1.55f, 0.45f, true, 0x0A1020, 0);
            cairo_restore(cr);
        }
    }
    // 李佳铮本体与衣摆
    if (aliveA > 0.02f) {
        drawHeroSprite(cr, H_LJZ, lx, ly, 1, t * 0.7f + 2.0f, false, sc, aliveA, false, 0, 0);
        if (blue > 0.01f) drawHeroSprite(cr, H_LJZ, lx, ly, 1, t * 0.7f + 2.0f, false, sc, 0.38f * blue, true, 0x9FD8FF, 0);
        // 被风掀起的风衣碎布与蓝光
        for (int i = 0; i < 5; i++) { float bx = lx + sinf(t * 2.0f + i) * 6, by = ly - 28 - i * 8; poly(cr, (const float[]){ bx, by, bx - 14 - i * 4, by + 5 + sinf(t * 5 + i) * 4, bx - 6 - i * 3, by + 10, bx + 2, by + 4 }, 4, 0x8A7448, 0.65f * aliveA * blue); }
    }
    // 千刃：拆解成刃群
    float strike = ep(k, 0.32f, 0.44f);
    float attack = ep(k, 0.50f, 0.68f);
    float backlash = ep(k, 0.66f, 0.735f);
    float cx = lx, cy = ly - 64.0f;
    if (k >= 0.32f && k < 0.80f) {
        int count = 150;
        for (int i = 0; i < count; i++) {
            float seed = (float)i * 2.39996f + (float)(i % 11) * 0.31f;
            float layer = (i % 9) * 0.5f + 0.6f;
            float orbitR = (18.0f + (i % 13) * 5.0f + 8.0f * sinf(t * 1.7f + i)) * (0.35f + strike * 0.9f);
            float spin = t * (1.6f + (i % 7) * 0.25f) * (((i / 7) % 2 == 0) ? 1.0f : -1.0f);
            float oa = seed + spin;
            float ox = cx + cosf(oa) * orbitR, oy = cy + sinf(oa) * orbitR * 0.62f + sinf(t * 2.0f + i * 0.5f) * 6.0f;
            float tx2 = 342.0f + (float)((i * 37) % 74), ty2 = 196.0f + (float)((i * 53) % 100);
            float alpha = 0.92f;
            float px = ox, py = oy; float ang = oa + 1.57f; float len = 5.0f + (i % 7) * 1.15f; float w = 1.4f + (i % 3) * 0.65f;
            uint32_t colr = (i % 5 == 0) ? 0xFFFFFF : ((i % 5 == 1) ? 0xFFD0D0 : ((i % 3 == 0) ? 0xFF4A5A : 0x2A0A16));
            if (attack > 0.001f && k < 0.66f) {
                float u = clampf(attack * 1.45f - (i % 10) * 0.045f, 0.0f, 1.0f);
                if (u > 0.0f) {
                    float nx = -(ty2 - oy), ny = (tx2 - ox); float nl = std::max(1.0f, sqrtf(nx * nx + ny * ny));
                    float arc = sinf(u * 3.14159f) * 30.0f * (((i % 2) ? 1.0f : -1.0f));
                    px = lerpf(ox, tx2, u * u * 0.35f + u * 0.65f) + nx / nl * arc;
                    py = lerpf(oy, ty2, u * u * 0.35f + u * 0.65f) + ny / nl * arc;
                    ang = atan2f(ty2 - oy, tx2 - ox) + (1.0f - u) * (oa - atan2f(ty2 - oy, tx2 - ox));
                    if (u > 0.86f) { glow_radial(cr, tx2, ty2, 10, 0xFF6A7A, 0.45f); }
                }
            }
            if (backlash > 0.001f) {
                float delay = (i % 10) * 0.028f;
                float u = clampf((backlash - delay) / (1.0f - delay + 0.001f), 0.0f, 1.0f);
                float sx0 = tx2, sy0 = ty2;
                float nx = -(cy - sy0), ny = (cx - sx0); float nl = std::max(1.0f, sqrtf(nx * nx + ny * ny));
                float arc = sinf(u * 3.14159f) * 34.0f * (((i % 2) ? 1.0f : -1.0f));
                px = lerpf(sx0, cx, u * u * 0.5f + u * 0.5f) + nx / nl * arc;
                py = lerpf(sy0, cy, u * u * 0.5f + u * 0.5f) + ny / nl * arc;
                ang = atan2f(cy - sy0, cx - sx0) + (1.0f - u) * 2.0f;
            }
            if (k >= 0.74f) {
                // 落地飘散
                float ph = fmodf(t * (0.22f + (i % 6) * 0.04f) + i * 0.137f, 1.0f);
                px = 40 + (i * 29 % 400) + sinf(i * 1.3f + t * 0.6f) * 10; py = 86 + ph * 232; ang = i * 1.3f + t; alpha = (1 - ep(k, 0.82f, 0.94f)) * (1 - ph * 0.35f);
            }
            if (px < 20 || px > 460) alpha *= 0.6f;
            fxShard(cr, px, py, ang, len, w, colr, alpha);
        }
        // 刃群的轨迹流线与血雾
        if (k >= 0.34f && k < 0.68f) {
            for (int r = 0; r < 4; r++) { float rr = 32 + r * 18 + 6 * sinf(t * 5 + r); ell_arc(cr, cx, cy, rr, rr * 0.62f, t * (4 + r * 0.4f), t * (4 + r * 0.4f) + 3.4f, r % 2 ? 0xFF5A6A : 0xFFD0D0, 2.0f, 0.32f * (1 - ep(k, 0.64f, 0.68f)) * (k > 0.34f ? 1.0f : 0.0f)); }
        }
    }
    // 反噬爆裂
    if (k >= 0.66f && k < 0.84f) {
        float b = ep(k, 0.665f, 0.735f);
        glow_radial(cr, cx - 6, cy, 50 + 100 * b, 0xFF4A5A, 0.55f * (1 - b * 0.6f));
        glow_radial(cr, cx - 6, cy, 30, 0xFFFFFF, 0.75f * (1 - b));
        fxBurstLines(cr, cx - 6, cy, 30 + b * 100, 22, 0xFF6A7A, 0.8f * (1 - b * 0.5f), 17, 0.1f);
        for (int r = 0; r < 2; r++) { float rr = 20 + b * (120 + r * 30); ell_arc(cr, cx - 6, ly - 6, rr, rr * 0.42f, 0, 6.28318f, r ? 0xFF5A6A : 0xFFE0E0, 2.6f, 0.55f * (1 - b)); }
        // 血雾像素
        for (int i = 0; i < 46; i++) {
            float a = i * 1.7f + 0.4f, sp = 34 + (i % 9) * 8; float ph = b;
            float px = cx - 6 + cosf(a) * sp * ph, py = cy + sinf(a) * sp * 0.65f * ph - ph * ph * 26 * ((i % 2) ? 1 : 0.4f);
            rect(cr, px, py, 2.0f + (i % 4), 1.8f + (i % 2), i % 3 == 0 ? 0xFFD0D0 : (i % 3 == 1 ? 0xFF4A5A : 0xB81E32), 0.82f * (1 - b * 0.65f));
        }
        rect(cr, 0, 0, 480, 360, 0xFFE8E8, bellk(k, 0.67f, 0.745f) * 0.52f);
        rect(cr, 0, 0, 480, 360, 0xB82030, bellk(k, 0.70f, 0.785f) * 0.22f);
        // 倒飞的风衣碎布
        for (int i = 0; i < 12; i++) { float a = i * 0.8f + t; float px = cx - 8 + cosf(a) * (40 + (i % 4) * 16) * b - 18 * b, py = cy + sinf(a) * 30 * b; fxShard(cr, px, py, a * 2, 7.0f + (i % 3) * 3, 2.6f, 0x9A8458, 0.75f * (1 - b * 0.6f)); }
    }
    // 李佳铮重新站起：三块表仍亮，第四块出现裂纹
    if (k >= 0.82f) {
        float rise = ep(k, 0.82f, 0.93f);
        float wx = lx + 15, wy = ly - 37;
        // 四块表
        for (int i = 0; i < 4; i++) {
            float yy = wy + i * 5.0f - 4;
            bool deadWatch = (i == 3 && k >= 0.86f);
            rect(cr, wx, yy, 6.0f, 4.0f, deadWatch ? 0x1A2028 : 0x1E3858, 0.95f * rise);
            if (!deadWatch) { glow_radial(cr, wx + 3, yy + 2, 9, 0x5AB8FF, 0.5f * rise * (0.7f + 0.3f * sinf(t * 6 + i))); rect(cr, wx + 1, yy + 1, 4.0f, 2.2f, 0x6AC8FF, 0.95f * rise); }
            else { rect(cr, wx + 1, yy + 1, 4.0f, 2.2f, 0x2E3440, 0.9f); line(cr, wx + 1.5f, yy + 1, wx + 5, yy + 3.2f, 0xE8F0FF, 1.0f, 0.9f * rise); line(cr, wx + 3.5f, yy + 1, wx + 2, yy + 3.4f, 0xE8F0FF, 0.7f, 0.7f * rise); glow_radial(cr, wx + 4, yy + 2, 8, 0x9FD8FF, 0.25f * rise); }
        }
        glow_radial(cr, lx, ly - 40, 46, 0xFFE0B0, 0.20f * rise);
        drawVignettePixels(cr, 0.4f);
    }
    // 时间恢复：由冷蓝回归正常
    rect(cr, 0, 0, 480, 360, 0xBFE4FF, 0.05f * ep(k, 0.9f, 1.0f));
}

static void fx_erase_draw(cairo_t* cr, float t, float D, float k) {
    float off = -24.0f + sinf(t * 0.2f) * 2.0f;
    paintBg(cr, SC_ABYSS, off); drawSceneAtmosphere(cr, SC_ABYSS, t, off, false);
    rect(cr, 0, 0, 480, 360, 0x05040B, 0.30f);
    float eraseRen = ep(k, 0.50f, 0.70f);
    float mono = ep(k, 0.14f, 0.32f) * (1 - ep(k, 0.64f, 0.80f));
    float dawnBack = ep(k, 0.64f, 0.84f);
    // 倒地的同伴
    {
        int fallen[4] = { H_QYD, H_CSJ, H_WMQ, H_HZX };
        float fxpos[4] = { 86, 114, 142, 170 };
        for (int i = 0; i < 4; i++) {
            cairo_save(cr); cairo_translate(cr, fxpos[i], 304 + (i % 2) * 3); cairo_rotate(cr, -1.4f); cairo_translate(cr, -fxpos[i], -304);
            drawHeroSprite(cr, fallen[i], fxpos[i], 304, 1, 0, false, 1.48f, 0.62f, true, 0x0A0E1A, 0);
            cairo_restore(cr);
        }
        rect(cr, 60, 300, 160, 9, 0x04050A, 0.35f);
    }
    // 任禹翰（逐渐被抹除）
    if (eraseRen < 0.995f) {
        Enemy ren; ren.type = ET_REN; ren.facing = -1; ren.animT = t * 0.9f; ren.phaseId = BOSS_REN_4; ren.alive = true; ren.hp = 1; ren.maxHp = 2;
        float ra = 0.95f * (1.0f - eraseRen);
        drawRenSprite(cr,ren, 382, 306, ra, mono * 0.25f);
        if (k < 0.16f) {
            float gather = ep(k, 0.0f, 0.12f);
            for (int i = 0; i < 26; i++) { float a = i * 2.39996f + t * 1.6f; float rr = 50 + (i % 6) * 15 + 8 * sinf(t * 2 + i); float px = 382 + cosf(a) * rr, py = 260 + sinf(a) * rr * 0.6f; line(cr, px, py, px + cosf(a + 1.2f) * 8, py + sinf(a + 1.2f) * 5, i % 2 ? 0x8A4AD8 : 0x3A2050, 1.5f, 0.55f * gather); }
            glow_radial(cr, 360, 250, 90, 0x6A2AB0, 0.16f * gather);
        }
        // 抹除时的白色竖切裂隙
        if (eraseRen > 0.01f) {
            float slits = eraseRen;
            for (int i = 0; i < 16; i++) {
                float sx = 326 + i * 7.4f; float hh = 130.0f * clampf(slits * 1.6f - (i % 4) * 0.08f, 0.0f, 1.0f);
                rect(cr, sx, 306 - hh, 2.2f, hh, 0xFFFFFF, 0.7f * (1 - eraseRen * 0.4f));
                glow_radial(cr, sx, 306 - hh * 0.55f, 12, 0xFFFFFF, 0.22f * (1 - eraseRen));
            }
        }
    }
    // 世界褪色（只洗掉背景与任禹翰）
    if (mono > 0.01f) {
        rect(cr, 0, 0, 480, 360, 0xE4E6EC, 0.44f * mono);
        rect(cr, 0, 0, 480, 360, 0xBFC8D8, 0.10f * mono);
        // 停滞的白色尘
        for (int i = 0; i < 34; i++) {
            float px = 60 + i * 11.7f + sinf(i * 2.1f) * 12, py = 80 + (i * 53 % 230);
            rect(cr, px, py, 1.6f, 1.6f, 0xFFFFFF, 0.45f * mono);
        }
        // 从李佳铮扩散的白色同心圆
        float ring = fmodf(t * 0.35f, 1.0f);
        for (int r = 0; r < 3; r++) { float ph = fmodf(ring + r * 0.33f, 1.0f); float rr = 30 + ph * 300; ell_arc(cr, 232, 270, rr, rr * 0.64f, 0, 6.28318f, 0xFFFFFF, 1.4f, 0.25f * (1 - ph) * mono); }
    }
    // 李佳铮始终保持深色剪影/色彩
    float ljX = 222.0f, ljY = 306.0f, ljScale = 2.0f;
    {
        glow_ell(cr, ljX, ljY, 32, 10, 0xFFFFFF, 0.15f * (mono + ep(k, 0.32f, 0.44f)));
        drawHeroSprite(cr, H_LJZ, ljX, ljY, 1, t * 0.35f + 0.4f, false, ljScale, 0.98f, false, 0, 0);
        // 白色轮廓光
        if (mono > 0.01f) drawHeroSprite(cr, H_LJZ, ljX, ljY, 1, t * 0.35f + 0.4f, false, ljScale, 0.42f * mono, true, 0xFFFFFF, 0);
        // 碎裂的村正半截
        float raise = 1.0f - ep(k, 0.42f, 0.60f);
        float bx1 = ljX + 16, by1 = ljY - 56, bx2 = ljX + 16 + 30 * raise + 8, by2 = ljY - 56 - 54 * raise - 8;
        line(cr, bx1, by1, bx2, by2, 0x14141C, 5.0f, 0.95f); line(cr, bx1, by1, bx2, by2, 0xE8F0F8, 2.2f, 0.92f);
        line(cr, bx1 - 2, by1 + 4, bx1 + 8, by1 - 8, 0x8A6A40, 4.0f); line(cr, bx1 - 1, by1 + 2, bx1 + 4, by1 - 5, 0xE8D8A8, 1.4f);
        for (int i = 0; i < 4; i++) { float u = 0.22f + i * 0.2f; float px = lerpf(bx1, bx2, u), py = lerpf(by1, by2, u); fxShard(cr, px, py + (i % 2 ? 2 : -2), atan2f(by2 - by1, bx2 - bx1) + 0.4f * (i % 2 ? 1 : -1), 5, 1.6f, 0xFFFFFF, 0.75f); }
    }
    // 决定性的一线
    {
        float lineA = bellk(k, 0.30f, 0.40f) + ep(k, 0.40f, 0.44f) * (1 - ep(k, 0.46f, 0.56f)) * 0.85f;
        if (lineA > 0.01f) {
            float y = 230.0f; float w = ep(k, 0.30f, 0.35f);
            glow_ell(cr, 240, y, 240, 5, 0xFFFFFF, 0.35f * lineA);
            line(cr, 30, y, 30 + 420 * w, y, 0xFFFFFF, 7.0f, 0.22f * lineA);
            line(cr, 30, y, 30 + 420 * w, y, 0xFFFFFF, 2.0f, 0.96f * clampf(lineA, 0, 1));
            for (int i = 0; i < 6; i++) { float px = 322 + i * 14.0f; circ(cr, px, y, 1.8f, 0xFFFFFF, 0.75f * lineA); }
        }
        // 静止的两拍留白
        float still = bellk(k, 0.40f, 0.46f);
        if (still > 0.01f) { rect(cr, 0, 0, 480, 360, 0xFFFFFF, 0.18f * still); }
    }
    // 任禹翰化为白色飞灰
    if (k >= 0.46f && eraseRen < 0.999f) {
        float er = eraseRen;
        for (int i = 0; i < 110; i++) {
            float sx0 = 332 + (i * 29 % 96), sy0 = 196 + (i * 47 % 106);
            float ph = clampf(er * 1.5f - (i % 13) * 0.035f, 0.0f, 1.0f);
            float px = sx0 + ph * (70 + (i % 7) * 22) + sinf(t * 1.7f + i) * 8;
            float py = sy0 - ph * (34 + (i % 6) * 9) + sinf(t * 2.1f + i * 1.3f) * 5;
            float s = 1.6f + (i % 4) * 1.0f;
            if (i % 5 == 0) { fxShard(cr, px, py, i * 1.1f + t * 1.6f, 5.0f + (i % 3) * 2.2f, 1.5f, 0xFFFFFF, 0.75f * (1 - ph * 0.6f)); }
            else rect(cr, px, py, s, s, i % 2 ? 0xFFFFFF : 0xE8ECF4, 0.72f * (1 - ph * 0.55f));
        }
        // 干净的空地光斑
        glow_ell(cr, 380, 302, 52, 12, 0xFFFFFF, 0.16f * (1 - er));
        float ring = ep(k, 0.5f, 0.68f);
        ell_arc(cr, 380, 290, 40 + ring * 80, (40 + ring * 80) * 0.45f, 0, 6.28318f, 0xFFFFFF, 1.8f, 0.35f * (1 - ring) * er);
    }
    // 四分之一
    if (k >= 0.70f) {
        float wa = ep(k, 0.70f, 0.78f);
        // 李佳铮垂下手臂，表盘碎裂
        float wx = ljX + 15, wy = ljY - 37;
        for (int i = 0; i < 4; i++) {
            float yy = wy + i * 5.0f - 4; bool crack = (i == 3 && k >= 0.78f);
            rect(cr, wx, yy, 6.0f, 4.0f, crack ? 0x1A2028 : 0x1E3858, 0.95f * wa);
            if (!crack) { glow_radial(cr, wx + 3, yy + 2, 10, 0x5AB8FF, 0.55f * wa * (0.7f + 0.3f * sinf(t * 5 + i))); rect(cr, wx + 1, yy + 1, 4.0f, 2.2f, 0x6AC8FF, 0.95f * wa); }
            else { rect(cr, wx + 1, yy + 1, 4.0f, 2.2f, 0x2E3440, 0.95f); line(cr, wx + 1.4f, yy + 1, wx + 5, yy + 3.2f, 0xFFFFFF, 1.1f, 0.95f * wa); line(cr, wx + 3.4f, yy + 1, wx + 2, yy + 3.4f, 0xFFFFFF, 0.7f, 0.8f * wa); glow_radial(cr, wx + 4, yy + 2, 9, 0x9FD8FF, 0.28f * wa); fxSparks(cr, wx + 4, yy + 2, t, 5, 14, 1.5f, 0x9FD8FF, 0x5AB8FF, 0.6f * wa, (float)i); }
        }
        // 色彩回归暖光
        if (dawnBack > 0.01f) { rect(cr, 0, 0, 480, 360, 0xFFD8A0, 0.05f * dawnBack); glow_radial(cr, 240, 260, 190, 0xFFD8A0, 0.10f * dawnBack); }
        // 同伴缓缓苏醒的剪影
        float wake = ep(k, 0.84f, 0.96f);
        if (wake > 0.01f) {
            int aliveH[3] = { H_QYD, H_CSJ, H_WMQ };
            float ax[3] = { 172, 130, 88 };
            for (int i = 0; i < 3; i++) { float pa = wake * 0.55f; cairo_save(cr); cairo_translate(cr, ax[i], 306); cairo_rotate(cr, -1.25f * (1 - wake * 0.7f)); cairo_translate(cr, -ax[i], -306); drawHeroSprite(cr, aliveH[i], ax[i], 306, 1, t, false, 1.5f, pa, false, 0, 0.3f * mono); cairo_restore(cr); }
        }
    }
    if (k >= 0.86f) { rect(cr, 0, 0, 480, 360, 0x05040B, 0.28f * ep(k, 0.86f, 0.96f)); }
}

static void fx_dawn_draw(cairo_t* cr, float t, float D, float k) {
    float pan = -34.0f + ep(k, 0.0f, 1.0f) * 22.0f;
    paintBg(cr, SC_DAWN, pan);
    drawSceneAtmosphere(cr, SC_DAWN, t, pan, false);
    // 初暗渐明
    rect(cr, 0, 0, 480, 360, 0x141A30, 0.36f * (1.0f - ep(k, 0.0f, 0.28f)));
    float sunX = 360 + pan, sunY = 116;
    float bloom = ep(k, 0.05f, 0.4f);
    glow_radial(cr, sunX, sunY, 150 + 30 * sinf(t * 0.8f), 0xFFE8B0, 0.55f + 0.2f * bloom);
    glow_radial(cr, sunX, sunY, 50, 0xFFFFFF, 0.65f);
    fxRays(cr, sunX, sunY, 24, 430, 18, 0xFFF0C0, 0.18f + 0.14f * bloom + 0.03f * sinf(t * 1.3f), t * 0.08f, 0.022f);
    // 镜头光晕
    for (int i = 0; i < 5; i++) {
        float u = 0.22f + i * 0.2f; float fx = lerpf(sunX, 110, u), fy = lerpf(sunY, 320, u);
        float rr = 10 + (i % 3) * 9 + 3 * sinf(t * 2 + i); uint32_t c = i % 2 ? 0xFFE0B0 : (i % 3 == 0 ? 0xB8E8FF : 0xFFD0C0);
        glow_radial(cr, fx, fy, rr, c, 0.22f * bloom);
        ell_arc(cr, fx, fy, rr * 0.7f, rr * 0.7f, 0, 6.28318f, c, 1.4f, 0.35f * bloom);
    }
    // 飞鸟
    for (int i = 0; i < 9; i++) {
        float bx = fmodf(i * 76.0f + t * (16 + i * 2.2f) + 140, 660.0f) - 60 + pan;
        float by = 38 + (i % 4) * 17 + sinf(t * 1.4f + i) * 5; float s = 3.5f + (i % 3) * 1.4f;
        float flap = sinf(t * 7.0f + i * 1.7f) * s * 0.5f;
        line(cr, bx - s, by + flap, bx, by - s * 0.35f, 0x2A2E44, 1.5f, 0.8f); line(cr, bx, by - s * 0.35f, bx + s, by + flap, 0x2A2E44, 1.5f, 0.8f);
    }
    // 从废墟中走出的幸存者
    {
        int aliveH[7] = { H_QYD, H_CSJ, H_LJZ, H_LPY, H_WMQ, H_HZX, H_FZX };
        float walk = ep(k, 0.04f, 0.64f);
        for (int i = 0; i < 7; i++) {
            float sx0 = 168.0f + i * 21.0f, sy0 = 288.0f - (i % 2) * 3;
            float ex = 92.0f + i * 49.0f, ey = 300.0f + (i % 2) * 8;
            float e = eo(walk);
            float px = lerpf(sx0, ex, e) + sinf(i * 2.1f) * 4 * (1 - e), py = lerpf(sy0, ey, e);
            bool moving = walk < 0.995f;
            float bounce = moving ? -fabsf(sinf(t * 7.0f + i)) * 2.6f : 0.0f;
            float sc = lerpf(1.28f, 1.62f, e);
            float ghostA = (1.0f - ep(k, 0.16f, 0.44f)) * 0.9f;
            float normalA = ep(k, 0.10f, 0.42f);
            // 朝光而行的剪影
            if (ghostA > 0.02f) drawHeroSprite(cr, aliveH[i], px, py + bounce, 1, t * 1.1f + i, moving, sc, ghostA, true, 0x2A2E44, 0);
            if (normalA > 0.02f) drawHeroSprite(cr, aliveH[i], px, py + bounce, 1, t * 1.1f + i, moving, sc, normalA, false, 0, 0.10f * bloom);
            // 王明谦替刘浩翔带出的青铜碎片
            if (i == 4) {
                float hxs = px + 12 * sc, hys = py - 18 * sc + bounce;
                glow_radial(cr, hxs, hys, 14, 0xFFC878, 0.55f);
                fxShard(cr, hxs, hys, -0.7f + sinf(t * 2) * 0.1f, 7.0f * sc * 0.5f, 2.6f, 0xFFD890, 0.95f);
                for (int q = 0; q < 3; q++) { float a = q * 2.1f + t * 1.2f; rect(cr, hxs + cosf(a) * 10, hys + sinf(a) * 8, 1.8f, 1.8f, 0xFFF0C0, 0.65f); }
            }
        }
    }
    // 湿地面金辉与光尘
    for (int i = 0; i < 26; i++) {
        float px = fmodf(i * 61.3f + t * (4 + i % 4 * 2) + 200, 500.0f) - 10 + pan * 0.5f;
        float py = 250.0f - fmodf(t * (6 + i % 5 * 3) + i * 37.0f, 160.0f);
        float s = 1.4f + (i % 3) * 0.8f;
        rect(cr, px, py, s, s, i % 3 == 0 ? 0xFFFFFF : 0xFFF0C0, 0.35f + 0.3f * sinf(t * 1.6f + i));
    }
    glow_ell(cr, 150 + pan, 290, 52, 8, 0xFFF0C8, 0.25f + 0.06f * sinf(t * 2.2f));
    glow_ell(cr, 392 + pan, 316, 60, 9, 0xFFE8B8, 0.22f + 0.06f * sinf(t * 1.9f));
    for (int i = 0; i < 7; i++) ell(cr, 90 + i * 52 + sinf(t * 0.5f + i) * 10 + pan, 250 - fmodf(t * 4 + i * 21, 40), 18, 5, 0xFFF2E0, 0.05f);
    // 终幕渐白
    float fadeW = ep(k, 0.86f, 0.99f);
    rect(cr, 0, 0, 480, 360, 0xFFF4D8, 0.78f * fadeW);
    glow_radial(cr, sunX, sunY, 200 + 100 * fadeW, 0xFFFFFF, 0.55f * fadeW);
}

static void renderFxPixels(cairo_t* cr) {
    int id = g.fxId;
    if (id < 0 || id >= FX_COUNT) return;
    float t = g.fxT, D = std::max(0.01f, g.fxDur), k = clampf(t / D, 0.0f, 1.0f);
    switch (id) {
        case FX_LEIYIN: fx_leiyin_draw(cr, t, D, k); break;
        case FX_LASER_TRAP: fx_laser_trap_draw(cr, t, D, k); break;
        case FX_BRONZE_GATE: fx_bronze_gate_draw(cr, t, D, k); break;
        case FX_WIND_FIRE: fx_wind_fire_draw(cr, t, D, k); break;
        case FX_ZHANG_SLASH: fx_zhang_slash_draw(cr, t, D, k); break;
        case FX_GUNGNIR: fx_gungnir_draw(cr, t, D, k); break;
        case FX_TIME_ZERO: fx_time_zero_draw(cr, t, D, k); break;
        case FX_ERASE: fx_erase_draw(cr, t, D, k); break;
        case FX_DAWN: fx_dawn_draw(cr, t, D, k); break;
        default: break;
    }
    for (auto& p : g.parts) if (p.kind >= 3) drawParticlePixel(cr, p, 0.0f);
    if (id != FX_DAWN) drawVignettePixels(cr, 0.55f);
}

// ============================ 界面绘制基础 ============================
static void rrect_path(cairo_t* cr, float x, float y, float w, float h, float r) {
    r = std::min(r, std::min(w, h) * 0.5f);
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -1.5708f, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, 1.5708f);
    cairo_arc(cr, x + r, y + h - r, r, 1.5708f, 3.14159f);
    cairo_arc(cr, x + r, y + r, r, 3.14159f, 4.71239f);
    cairo_close_path(cr);
}
static void fill_rrect(cairo_t* cr, float x, float y, float w, float h, float r, uint32_t c, float a = 1.0f) {
    rrect_path(cr, x, y, w, h, r); col(cr, c, a); cairo_fill(cr);
}
static void stroke_rrect(cairo_t* cr, float x, float y, float w, float h, float r, uint32_t c, float lw, float a = 1.0f) {
    rrect_path(cr, x, y, w, h, r); col(cr, c, a); cairo_set_line_width(cr, lw); cairo_stroke(cr);
}
static void ui_panel(cairo_t* cr, float x, float y, float w, float h, float alpha = 0.93f, uint32_t accent = 0xD8A860, float r = 10.0f) {
    pixel::slash(cr,x,y+4,w,h,0,0x040717,alpha*.76f);
    pixel::slash(cr,x,y,w,h,0,mixColor(pixel::black,accent,.57f),alpha);
    pixel::slash(cr,x+3,y+3,w-6,h-6,0,pixel::black,alpha);
    rect(cr,x+5,y,std::min(48.f,w*.3f),3,accent,alpha);
    rect(cr,x+w-18,y+h-3,13,3,accent,.8f*alpha);
}
static void ui_bar(cairo_t* cr, float x, float y, float w, float h, float frac, uint32_t c1, uint32_t c2, uint32_t bg = 0x060910, bool shine = true) {
    int fill=int(roundf((w-2)*clampf(frac,0,1)));
    rect(cr,x-2,y-2,w+4,h+4,0x06091a,.91f);
    rect(cr,x,y,w,h,bg);
    if(fill<=0)return;
    float band=h<=6?1:3;
    rect(cr,x+1,y,fill,h,c1);
    rect(cr,x+1,y+h-band,fill,band,c2);
    if(shine)rect(cr,x+1,y,fill,band,0xffffff,.49f);
}
static void push_hit(float x, float y, float w, float h, HitAction action, int arg = 0) {
    if (action == HA_NONE) return;
    UIHit hh; hh.x = x; hh.y = y; hh.w = w; hh.h = h; hh.action = action; hh.arg = arg; hh.circle = false; g.hits.push_back(hh);
}
void draw_ui_hit(float x, float y, float w, float h, HitAction action, int arg) { push_hit(x, y, w, h, action, arg); }
void draw_ui_hit_circle(float cx, float cy, float r, HitAction action, int arg) {
    if (action == HA_NONE) return;
    UIHit hh; hh.x = cx - r; hh.y = cy - r; hh.w = r * 2; hh.h = r * 2; hh.action = action; hh.arg = arg; hh.circle = true; hh.arg = arg;
    g.hits.push_back(hh);
    UIHit& b = g.hits.back(); b.x = cx; b.y = cy; b.w = r; // circle: x,y=center, w=radius
}
static std::string utf8_prefix(const std::string& s, int n) {
    int cnt = 0; size_t i = 0;
    while (i < s.size() && cnt < n) { unsigned char c = s[i]; i++; while (i < s.size() && (s[i] & 0xC0) == 0x80) i++; cnt++; }
    return s.substr(0, i);
}
static void paint_surface_frame(cairo_t* cr, cairo_surface_t* surf, float x, float y, float w, float h, float sw, float sh) {
    if (!surf) return;
    cairo_save(cr); rrect_path(cr, x, y, w, h, 5); cairo_clip(cr);
    cairo_translate(cr, x, y); cairo_scale(cr, w / sw, h / sh);
    cairo_set_source_surface(cr, surf, 0, 0);
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST);
    cairo_rectangle(cr, 0, 0, sw, sh); cairo_fill(cr); cairo_restore(cr);
}
static void draw_name_tag(cairo_t* cr, float cx, float topY, const std::string& name, uint32_t accent, uint32_t accent2, float alpha, bool speaker, float scale = 1.0f) {
    float px = 14.0f * scale, padX = 9.0f * scale, hh = 25.0f * scale;
    float tw = 0, th = 0; text_size(cr, name, px, 700, -1, -1, 0, tw, th);
    float ww = tw + padX * 2 + 9.0f * scale;
    float x = cx - ww * 0.5f, y = topY - hh - 5.0f * scale;
    // 小三角指向
    tri(cr, cx - 5.0f * scale, y + hh - 1, cx + 5.0f * scale, y + hh - 1, cx, y + hh + 6.0f * scale, 0x070B14, 0.86f * alpha);
    tri(cr, cx - 4.0f * scale, y + hh, cx + 4.0f * scale, y + hh, cx, y + hh + 5.0f * scale, speaker ? 0xFFE2A0 : accent2, 0.85f * alpha);
    fill_rrect(cr, x, y, ww, hh, 5.0f * scale, 0x070B14, 0.88f * alpha);
    stroke_rrect(cr, x, y, ww, hh, 5.0f * scale, 0x000000, 2.2f * scale, 0.6f * alpha);
    stroke_rrect(cr, x, y, ww, hh, 5.0f * scale, speaker ? 0xFFE2A0 : accent, speaker ? 1.6f * scale : 1.0f * scale, (speaker ? 0.95f : 0.62f) * alpha);
    if (speaker) glow_radial(cr, cx, y + hh * 0.5f, ww * 0.65f, accent, 0.16f * alpha);
    rect(cr, x + padX * 0.55f, y + hh * 0.5f - 3.0f * scale, 6.0f * scale, 6.0f * scale, accent, alpha);
    rect(cr, x + padX * 0.55f + 1.5f * scale, y + hh * 0.5f - 1.5f * scale, 3.0f * scale, 3.0f * scale, 0xFFFFFF, 0.65f * alpha);
    draw_text(cr, name, x + padX + 9.0f * scale, y + (hh - th) * 0.5f - 1.0f * scale, px, speaker ? 0xFFF6E2 : 0xE6ECF6, alpha, 700, 0, -1, -1, true, 0.7f);
}

// ============================ 右侧角色面板 ============================
static void draw_hero_info_block(cairo_t* cr, float x, float y, float w, int heroId, bool showQuote) {
    const HeroDef& hd = HEROES[heroId];
    const HeroState& hs = g.heroes[heroId];
    float cy = y;
    if (showQuote) {
        draw_text(cr, std::string(u8"“") + hd.quote + u8"”", x, cy, 13.5f, 0xC8D4E8, 0.92f, 400, 0, w, 21.0f, false);
        float tw = 0, th = 0; text_size(cr, hd.quote, 13.5f, 400, w, 21.0f, 0, tw, th); cy += th + 12.0f;
    }
    for (int j = 0; j < 3; j++) {
        float cx = x + 13.0f;
        circ(cr, cx, cy + 12.0f, 13.0f, 0x0C1422, 0.95f);
        uint32_t cc = hs.cd[j] <= 0.0f ? hd.color : 0x2A3448;
        circ_o(cr, cx, cy + 12.0f, 13.0f, cc, 1.8f, 0.95f);
        auto key=action_prompt(K_S1+j);
        draw_text(cr, key, cx, cy + 3.5f, 12.0f, hs.cd[j] <= 0.0f ? 0xF4F8FF : 0x8A98AC, 1.0f, 700, 1);
        draw_text(cr, hd.skills[j].name, x + 34.0f, cy - 1.0f, 15.0f, hs.cd[j] <= 0.0f ? 0xFFF0D0 : 0xA0AABC, 1.0f, 700);
        char cdb[32]; if (hs.cd[j] > 0.0f) snprintf(cdb, sizeof(cdb), u8"冷却 %.1fs", hs.cd[j]); else snprintf(cdb, sizeof(cdb), u8"就绪 · %.0fs", hd.skills[j].cd);
        draw_text(cr, cdb, x + w, cy + 2.0f, 10.5f, hs.cd[j] > 0.0f ? 0x7A8AA0 : 0x7DE3D8, 0.9f, 400, 2);
        float tw = 0, th = 0; text_size(cr, hd.skills[j].desc, 12.0f, 400, w - 34.0f, 17.0f, 0, tw, th);
        draw_text(cr, hd.skills[j].desc, x + 34.0f, cy + 17.0f, 12.0f, 0xA8B6CA, 0.95f, 400, 0, w - 34.0f, 17.0f);
        cy += std::max(38.0f, th + 23.0f);
    }
}
// ============================ 战斗 HUD / 虚拟按键 ============================
static cairo_surface_t* g_sceneSurf = nullptr;
static void drawRedQteOverlay(cairo_t*,double);
static void drawSlowmoOverlay(cairo_t*,double,bool party=false);
#include "pixel_hud.h"
static void draw_aim_arrow(cairo_t* cr){
    float dx,dy;
    if(!g.rosterOpen&&!g.route.walkIn&&device_aim(dx,dy)){
        cairo_save(cr);
        cairo_translate(cr,160+2*(g.playerX-g.camX),2*(g.playerY-14));
        cairo_rotate(cr,atan2f(dy/1.2f,dx));
        for(int side:{-1,1}){
            line(cr,48,side*9,61,0,pixel::black,6);
            line(cr,48,side*9,61,0,pixel::gold,3);
        }
        cairo_restore(cr);
    }
}
#include "pixel_controls.h"
#ifdef GOUZU_RAID
#include "../raid/ui.h"
#endif
#ifdef GOUZU_P2P
#include "../p2p/hud.h"
#endif
static void draw_play_hud(cairo_t* cr,double time){
    draw_aim_arrow(cr);
    pixelStatus(cr,time);
    // 互动按钮（清场后的控制台 / 撤离点，支持触屏与 F 键）
    if (g.interactPrompt && g.interactPromptKind>0) {
        float bx = 530, by = 648, bw = 220, bh = 52;
        float pul = 0.75f + 0.25f * sinf((float)time * 6.0f);
        ui_panel(cr, bx, by, bw, bh, 0.90f, 0x7AD8FF, 10);
        glow_radial(cr, bx + bw * 0.5f, by + bh * 0.5f, 110, 0x45C8FF, 0.12f * pul);
        const char* lbl = g.interactPromptKind == 1 ? u8"F / 点按 · 启动控制台" : (g.interactPromptKind == 2 ? u8"F / 点按 · 进入撤离点" : u8"F / 点按 · 互动");
        draw_text(cr, action_prompt(K_INTERACT)+(lbl+1), bx + bw * 0.5f, by + 14, 17.0f, 0xE8FBFF, 0.96f, 700, 1, -1, -1, true, 0.7f);
        push_hit(bx, by, bw, bh, HA_INTERACT);
    }
    draw_controls(cr, time);
}

// 连携换人小面板：仅 0.3 秒展示「起手 → 接力」双人立绘与进度，不使用巨幅标题


// ============================ 红光 QTE / 完美闪避慢放 叠加层 ============================
static void drawRedQteOverlay(cairo_t* cr, double time) {
    if (g.redQteActive) {
        float puls = 0.55f + 0.45f * sinf((float)time * 32.0f);
        float fa = 0.20f + 0.16f * puls;
        cairo_pattern_t* tp = cairo_pattern_create_linear(0, 0, 0, 110);
        cairo_pattern_add_color_stop_rgba(tp, 0, 1.0f, 0.06f, 0.06f, fa + 0.12f);
        cairo_pattern_add_color_stop_rgba(tp, 1, 1.0f, 0.06f, 0.06f, 0.0f);
        cairo_set_source(cr, tp); cairo_rectangle(cr, 0, 0, DESIGN_W, 110); cairo_fill(cr); cairo_pattern_destroy(tp);
        cairo_pattern_t* bp = cairo_pattern_create_linear(0, DESIGN_H, 0, DESIGN_H - 110);
        cairo_pattern_add_color_stop_rgba(bp, 0, 1.0f, 0.06f, 0.06f, fa + 0.10f);
        cairo_pattern_add_color_stop_rgba(bp, 1, 1.0f, 0.06f, 0.06f, 0.0f);
        cairo_set_source(cr, bp); cairo_rectangle(cr, 0, DESIGN_H - 110, DESIGN_W, 110); cairo_fill(cr); cairo_pattern_destroy(bp);
        for (int i = 0; i < 10; i++) {
            float y = 40.0f + i * 68.0f;
            float off = sinf((float)time * 24.0f + i) * 26.0f;
            line(cr, -20.0f, y + off, 90.0f + (i % 3) * 22.0f, y - 26.0f + off, i % 2 ? 0xFF4A4A : 0xFFB0B0, 2.2f, 0.24f + 0.12f * puls);
            line(cr, DESIGN_W + 20.0f, y - off, DESIGN_W - 90.0f - (i % 3) * 22.0f, y - 26.0f - off, i % 2 ? 0xFF4A4A : 0xFFB0B0, 2.2f, 0.24f + 0.12f * puls);
        }
        float px = 160.0f + (g.playerX - g.camX) * 2.0f, py = g.playerY * 2.0f;
        float bw = 132.0f, bh = 10.0f, bx = px - bw * 0.5f, by = py - 186.0f;
        float frac = clampf(g.redQteT / std::max(.01f,g.redQteT+g.redQteChargeT), 0.0f, 1.0f);
        fill_rrect(cr, bx - 4, by - 4, bw + 8, bh + 8, 4, 0x100406, 0.92f);
        stroke_rrect(cr, bx - 4, by - 4, bw + 8, bh + 8, 4, 0xFF6A6A, 1.6f, 0.92f);
        rect(cr, bx, by, bw * frac, bh, frac > 0.35f ? 0xFF3A3A : 0xFF8A8A, 0.98f);
        rect(cr, bx, by, bw * frac, 2.4f, 0xFFE0E0, 0.75f);
        draw_text_stroked(cr, u8"闪 避！", px, by - 36.0f, 22.0f, 0xFFF0EC, 0x2A0505, 4.0f, 0.78f + 0.22f * puls, 800, 1);
    }
    if (g.redQteFxT > 0.0f && g.redQteFxKind == 2) {
        float a = clampf(g.redQteFxT / 0.65f, 0.0f, 1.0f);
        cairo_pattern_t* tp = cairo_pattern_create_linear(0, 0, 0, 120);
        cairo_pattern_add_color_stop_rgba(tp, 0, 1.0f, 0.05f, 0.05f, 0.45f * a);
        cairo_pattern_add_color_stop_rgba(tp, 1, 1.0f, 0.05f, 0.05f, 0.0f);
        cairo_set_source(cr, tp); cairo_rectangle(cr, 0, 0, DESIGN_W, 120); cairo_fill(cr); cairo_pattern_destroy(tp);
        cairo_pattern_t* bp = cairo_pattern_create_linear(0, DESIGN_H, 0, DESIGN_H - 120);
        cairo_pattern_add_color_stop_rgba(bp, 0, 1.0f, 0.05f, 0.05f, 0.45f * a);
        cairo_pattern_add_color_stop_rgba(bp, 1, 1.0f, 0.05f, 0.05f, 0.0f);
        cairo_set_source(cr, bp); cairo_rectangle(cr, 0, DESIGN_H - 120, DESIGN_W, 120); cairo_fill(cr); cairo_pattern_destroy(bp);
    }
}
static void drawSlowmoOverlay(cairo_t* cr, double time,bool party) {
    if (g.slowmoT <= 0.0f) return;
    float rem = clampf(g.slowmoT, 0.0f, PERFECT_DODGE_SLOWMO);
    float elapsed = PERFECT_DODGE_SLOWMO - rem;
    float a = clampf(elapsed / 0.05f, 0.0f, 1.0f) * clampf(rem / 0.11f, 0.0f, 1.0f);
    if (a < 0.01f) return;
    rect(cr, 0, 0, DESIGN_W, DESIGN_H, 0x6FD8FF, 0.055f * a);
    cairo_pattern_t* tp = cairo_pattern_create_linear(0, 0, 0, 90);
    cairo_pattern_add_color_stop_rgba(tp, 0, 0.55f, 0.90f, 1.0f, 0.26f * a);
    cairo_pattern_add_color_stop_rgba(tp, 1, 0.55f, 0.90f, 1.0f, 0.0f);
    cairo_set_source(cr, tp); cairo_rectangle(cr, 0, 0, DESIGN_W, 90); cairo_fill(cr); cairo_pattern_destroy(tp);
    cairo_pattern_t* bp = cairo_pattern_create_linear(0, DESIGN_H, 0, DESIGN_H - 90);
    cairo_pattern_add_color_stop_rgba(bp, 0, 0.55f, 0.90f, 1.0f, 0.26f * a);
    cairo_pattern_add_color_stop_rgba(bp, 1, 0.55f, 0.90f, 1.0f, 0.0f);
    cairo_set_source(cr, bp); cairo_rectangle(cr, 0, DESIGN_H - 90, DESIGN_W, 90); cairo_fill(cr); cairo_pattern_destroy(bp);
    for (int i = 0; i < 16; i++) {
        float y = 18.0f + i * 45.0f + sinf((float)time * 2.0f + i) * 5.0f;
        float len = 180.0f + (i % 4) * 80.0f;
        float x = fmodf((float)time * 520.0f + i * 173.0f, DESIGN_W + 400.0f) - 200.0f;
        line(cr, x, y, x + len, y - 12.0f, i % 3 == 0 ? 0xFFFFFF : 0x9FE8FF, (i % 4 == 0) ? 2.6f : 1.2f, (0.12f + 0.06f * (i % 3)) * a);
    }
    float px = 160.0f + (g.playerX - g.camX) * 2.0f, py = g.playerY * 2.0f - 56.0f;
    float dl = std::max(1.0f, sqrtf(g.dodgeVX * g.dodgeVX + g.dodgeVY * g.dodgeVY));
    float dx = g.dodgeVX / dl, dy = g.dodgeVY / dl * 0.72f;
    for (int i = 0; i < 6; i++) {
        float off = (i - 2.5f) * 13.0f;
        line(cr, px - dx * 130.0f - dy * off, py - dy * 130.0f + dx * off, px - dx * 30.0f - dy * off, py - dy * 30.0f + dx * off, i % 2 ? 0xFFFFFF : 0x9FE8FF, 2.0f, 0.42f * a);
    }
    float bw = 78.0f, bh = 112.0f;
    for (int k = 0; k < 4; k++) {
        float sxk = (k % 2 == 0) ? -1.0f : 1.0f, syk = (k < 2) ? -1.0f : 1.0f;
        line(cr, px + sxk * bw, py + syk * bh, px + sxk * (bw - 22.0f), py + syk * bh, 0xFFFFFF, 3.0f, 0.85f * a);
        line(cr, px + sxk * bw, py + syk * bh, px + sxk * bw, py + syk * (bh - 24.0f), 0xFFFFFF, 3.0f, 0.85f * a);
        line(cr, px + sxk * (bw + 8.0f), py + syk * bh, px + sxk * (bw + 8.0f), py + syk * (bh - 36.0f), 0x9FE8FF, 1.6f, 0.6f * a);
    }
    draw_text(cr, party?u8"完美闪避":u8"完美闪避 · 0.5 秒慢放", DESIGN_W * 0.5f, party?154.f:108.f, party?19.f:13.f, 0xE8FBFF, a, 700, 1, -1, -1, true, 0.8f);
}

// ============================ 技能切入 / 专属连携演出 / 选择界面 / 开场教学 ============================
// 技能释放爽感：全屏薄色滤镜、放射速度线、斜切刀光、上下黑边与技能名横幅

static void draw_combo_cutin(cairo_t* cr, double time) {
    if (!g.comboAnimating) return;
    int A = g.comboAnimA, B = g.comboAnimB;
    if (A < 0 || A >= HERO_COUNT || B < 0 || B >= HERO_COUNT) return;
    float dur = std::max(0.12f, g.comboAnimDur);
    float u = clampf(1.0f - g.comboAnimT / dur, 0.0f, 1.0f);
    float aIn = clampf(u / 0.14f, 0.0f, 1.0f);
    float aOut = clampf((1.0f - u) / 0.16f, 0.0f, 1.0f);
    float a = easeOut(std::min(aIn, aOut));
    if (a < 0.01f && u > 0.5f) { (void)time; return; }
    int cA = HEROES[A].color, cA2 = HEROES[A].color2, cB = HEROES[B].color, cB2 = HEROES[B].color2;
    float ease = easeOut(clampf(u / 0.34f, 0.0f, 1.0f));
    // 暗场与左右撞色斜切
    rect(cr, 0, 0, DESIGN_W, DESIGN_H, 0x04060B, 0.72f * a);
    float band = 460.0f * ease;
    poly(cr, (const float[]){ -300 + band, 0, 430 + band, 0, 160 + band, 720, -570 + band, 720 }, 4, (uint32_t)cA, 0.24f * a);
    poly(cr, (const float[]){ 1280 + 300 - band, 0, 1280 + 560 - band, 0, 1700 - band, 720, 1280 - 180 - band, 720 }, 4, (uint32_t)cB, 0.26f * a);
    // 斜向速度线
    for (int i = 0; i < 20; i++) {
        float yy = 10.0f + i * 38.0f + sinf((float)time * 11.0f + i) * 3.0f;
        float len = 200.0f + (i % 5) * 90.0f;
        float ox = ((i % 2) ? (1.0f - ease) * -620.0f : (1.0f - ease) * 620.0f);
        float sx0 = (i % 2) ? 1280.0f + ox : 0.0f + ox;
        float dir = (i % 2) ? -1.0f : 1.0f;
        line(cr, sx0, yy, sx0 + dir * len, yy - 42.0f, (i % 3 == 0) ? 0xFFFFFF : ((i % 2) ? cB2 : cA2), (i % 4 == 0) ? 3.6f : 1.5f, (0.18f + 0.08f * (i % 3)) * a);
    }
    // 中央贯穿斩线
    float sw = u * 1.35f;
    float ly = 640.0f - sw * 640.0f;
    line(cr, -140, ly + 220, 1420, ly - 120, (uint32_t)cB, 26.0f, 0.16f * a);
    line(cr, -140, ly + 220, 1420, ly - 120, (uint32_t)cA, 10.0f, 0.34f * a);
    line(cr, -140, ly + 220, 1420, ly - 120, 0xFFFFFF, 3.0f, 0.78f * a);
    // 中央交叉闪击（无文字）
    float cx = 640.0f, cy = 360.0f;
    float cr0 = 120.0f + 120.0f * easeOut(clampf(u / 0.6f, 0.0f, 1.0f));
    ell_arc(cr, cx, cy, cr0, cr0 * 0.56f, 0, 6.28318f, (uint32_t)cB2, 3.0f, 0.46f * a);
    ell_arc(cr, cx, cy, cr0 * 0.62f, cr0 * 0.34f, 0, 6.28318f, 0xFFFFFF, 2.0f, 0.55f * a);
    for (int k = 0; k < 2; k++) {
        float ang = k == 0 ? -0.62f : 0.62f;
        float len = 180.0f + 70.0f * ease;
        line(cr, cx - cosf(ang) * len, cy - sinf(ang) * len * 0.6f, cx + cosf(ang) * len, cy + sinf(ang) * len * 0.6f,
             k == 0 ? (uint32_t)cA2 : (uint32_t)cB2, 5.0f, 0.65f * a);
        line(cr, cx - cosf(ang) * len * 0.8f, cy - sinf(ang) * len * 0.48f, cx + cosf(ang) * len * 0.8f, cy + sinf(ang) * len * 0.48f,
             0xFFFFFF, 1.6f, 0.85f * a);
    }
    // 左右立绘快速切入
    float pw = 224.0f, ph = 252.0f;
    float ax = -240.0f + (160.0f + 240.0f) * ease;
    float bx = 1280.0f + 240.0f - (1280.0f + 240.0f - 896.0f) * ease;
    float ay = 172.0f, by = 172.0f;
    glow_radial(cr, ax + pw * 0.5f, ay + ph * 0.5f, 185.0f, (uint32_t)cA, 0.26f * a);
    glow_radial(cr, bx + pw * 0.5f, by + ph * 0.5f, 185.0f, (uint32_t)cB, 0.26f * a);
    if (g_portrait[A]) {
        fill_rrect(cr, ax - 8, ay - 8, pw + 16, ph + 16, 10, 0x05070D, 0.95f * a);
        stroke_rrect(cr, ax - 8, ay - 8, pw + 16, ph + 16, 10, (uint32_t)cA, 4.0f, 0.95f * a);
        stroke_rrect(cr, ax - 2, ay - 2, pw + 4, ph + 4, 6, (uint32_t)cA2, 1.4f, 0.7f * a);
        paint_surface_frame(cr, g_portrait[A], ax, ay, pw, ph, 72.0f, 72.0f);
    }
    if (g_portrait[B]) {
        fill_rrect(cr, bx - 8, by - 8, pw + 16, ph + 16, 10, 0x05070D, 0.95f * a);
        stroke_rrect(cr, bx - 8, by - 8, pw + 16, ph + 16, 10, (uint32_t)cB, 4.0f, 0.95f * a);
        stroke_rrect(cr, bx - 2, by - 2, pw + 4, ph + 4, 6, (uint32_t)cB2, 1.4f, 0.7f * a);
        paint_surface_frame(cr, g_portrait[B], bx, by, pw, ph, 72.0f, 72.0f);
    }
    // 只保留角色名与定位的小铭牌，不再显示巨幅连携标题
    float nameY = 448.0f;
    poly(cr, (const float[]){ ax + 14, nameY - 6, ax + pw - 4, nameY - 6, ax + pw - 18, nameY + 34, ax, nameY + 34 }, 4, 0x05070D, 0.66f * a);
    poly(cr, (const float[]){ bx + 4, nameY - 6, bx + pw - 14, nameY - 6, bx + pw, nameY + 34, bx + 18, nameY + 34 }, 4, 0x05070D, 0.66f * a);
    rect(cr, ax + 12, nameY - 6, 52.0f, 2.4f, (uint32_t)cA, 0.95f * a);
    rect(cr, bx + 12, nameY - 6, 52.0f, 2.4f, (uint32_t)cB, 0.95f * a);
    draw_text_stroked(cr, HEROES[A].name, ax + pw * 0.5f, nameY - 1, 24.0f, 0xFFF4E4, 0x060810, 3.4f, a, 700, 1);
    draw_text_stroked(cr, HEROES[B].name, bx + pw * 0.5f, nameY - 1, 24.0f, 0xFFF4E4, 0x060810, 3.4f, a, 700, 1);
    // 中央连接符号（纯图形）
    tri(cr, 600, 470, 680, 470, 640, 504, (uint32_t)cB, 0.55f * a);
    tri(cr, 616, 470, 664, 470, 640, 490, 0xFFFFFF, 0.60f * a);
    // 角标小三角
    float ca = 0.55f * a;
    for (int k = 0; k < 2; k++) {
        float side = k == 0 ? 1.0f : -1.0f;
        float ccx = k == 0 ? 64.0f : 1216.0f;
        tri(cr, ccx, 40, ccx + side * 46, 44, ccx, 48, (uint32_t)(k == 0 ? cA : cB), ca);
        tri(cr, ccx, 672, ccx + side * 46, 676, ccx, 680, (uint32_t)(k == 0 ? cA : cB), ca);
    }
    // 开场白闪与尾声淡出
    if (u < 0.20f) rect(cr, 0, 0, DESIGN_W, DESIGN_H, 0xFFFFFF, (0.20f - u) * 2.2f);
    if (u > 0.80f) rect(cr, 0, 0, DESIGN_W, DESIGN_H, 0x04060B, (u - 0.80f) / 0.20f * 0.5f);
    (void)time;
}

static void draw_combo_ui(cairo_t* cr, double time) {
    if (!g.comboSelecting) return;
    int lastHero = g.comboChain.empty() ? g.active : g.comboChain.back();
    // 停帧暗场与速度线（不显示大标题、不弹出操作提示）
    rect(cr, 0, 0, DESIGN_W, DESIGN_H, 0x03060C, 0.40f);
    for (int i = 0; i < 14; i++) {
        float y = 26.0f + i * 47.0f + sinf((float)time * 1.2f + i) * 6.0f;
        float x0 = (i % 2 == 0) ? -40.0f : 900.0f;
        line(cr, x0, y, x0 + 420.0f, y - 22.0f, (i % 3 == 0) ? 0xFFE2A8 : 0xFFFFFF, (i % 4 == 0) ? 2.0f : 1.0f, 0.10f + 0.05f * (i % 3));
    }
    // 底部渐隐，让卡片成为视觉中心
    cairo_pattern_t* bp = cairo_pattern_create_linear(0, 420, 0, 720);
    cairo_pattern_add_color_stop_rgba(bp, 0, 0.01f, 0.015f, 0.03f, 0.0f); cairo_pattern_add_color_stop_rgba(bp, 0.45f, 0.01f, 0.015f, 0.03f, 0.62f); cairo_pattern_add_color_stop_rgba(bp, 1, 0.01f, 0.015f, 0.03f, 0.92f);
    cairo_set_source(cr, bp); cairo_rectangle(cr, 0, 420, DESIGN_W, 300); cairo_fill(cr); cairo_pattern_destroy(bp);
    // 顶部仅保留一条细小的连携路线，不再是巨幅标题
    std::string chainStr;
    for (int i = 0; i < (int)g.comboChain.size(); i++) {
        if (i > 0) chainStr += u8"  →  ";
        chainStr += HEROES[g.comboChain[i]].name;
    }
    if (!chainStr.empty() && (int)g.comboChain.size() > 1)
        draw_text(cr, chainStr, 640, 28, 14.0f, 0xFFE2A8, 0.82f, 500, 1, -1, -1, true, 0.6f);
    // 全屏点击关闭（先压入，卡片热区后压入覆盖）
    push_hit(0, 0, DESIGN_W, DESIGN_H, HA_COMBO_CANCEL);
    int cand[9]; int n = combo_collect_candidates(cand, 9);
    if (n <= 0) return;
    float gap = 24.0f;
    float cardW = (n == 1) ? 244.0f : 214.0f;
    float totalW = n * cardW + (n - 1) * gap;
    float startX = (DESIGN_W - totalW) * 0.5f;
    float y = (n == 1) ? 492.0f : 500.0f, cardH = 176.0f;
    for (int ci = 0; ci < n; ci++) {
        int slot = cand[ci]; int id = g.roster[slot]; const HeroDef& hd = HEROES[id];
        float x = startX + ci * (cardW + gap);
        fill_rrect(cr, x, y, cardW, cardH, 10, 0x11223A, 0.95f);
        stroke_rrect(cr, x, y, cardW, cardH, 10, hd.color, 2.4f, 0.96f);
        glow_radial(cr, x + cardW * 0.5f, y + 50.0f, 88.0f, hd.color, 0.20f);
        stroke_rrect(cr, x + 4, y + 4, cardW - 8, cardH - 8, 8, hd.color2, 0.9f, 0.28f);
        // 键位序号
        fill_rrect(cr, x + 7, y + 7, 23, 20, 4, 0x060B14, 0.94f); stroke_rrect(cr, x + 7, y + 7, 23, 20, 4, hd.color, 1.1f, 0.85f);
        char kb[4]; snprintf(kb, sizeof(kb), "%d", slot + 1);
        draw_text(cr, kb, x + 18.5f, y + 9, 11.0f, 0xFFE2A0, 0.95f, 700, 1);
        // 大头像
        float pw = 68.0f, ph = 76.0f, px = x + (cardW - pw) * 0.5f, py = y + 12.0f;
        fill_rrect(cr, px - 3, py - 3, pw + 6, ph + 6, 6, 0x05080F, 0.96f);
        paint_surface_frame(cr, g_portrait[id], px, py, pw, ph, 72.0f, 72.0f);
        stroke_rrect(cr, px - 3, py - 3, pw + 6, ph + 6, 6, hd.color, 2.0f, 0.95f);
        // 专属连携名
        const char* bond = combo_bond_name(lastHero, id);
        draw_text(cr, bond, x + cardW * 0.5f, y + 94, 12.5f, 0xFFD890, 0.98f, 700, 1, cardW - 12.0f);
        // 名字与定位
        draw_text(cr, hd.name, x + cardW * 0.5f, y + 112, 21.0f, 0xFFF4E2, 1.0f, 700, 1, cardW - 10.0f, -1, true, 0.55f);
        draw_text(cr, utf8_prefix(hd.role, 9), x + cardW * 0.5f, y + 142, 10.0f, hd.color2, 0.92f, 500, 1, cardW - 10.0f);
        draw_text(cr, u8"★ 专属连携", x + cardW * 0.5f, y + 158, 9.5f, 0xFFCF7A, 0.90f, 600, 1);
        push_hit(x, y, cardW, cardH, HA_COMBO_PICK, slot);
    }
}

static void draw_tutorial_overlay(cairo_t* cr, double time) {
    if (g.tutorialDone || g.stageIdx != 0) return;
    if (!g.curBeat || g.curBeat->kind != BEAT_WAVE || g.curBeat->waveId != W_TUTORIAL) return;
    if(g.rosterOpen||g.comboHandoffT>0)return;
    const int step=std::min(7,g.tutorialStep);
    std::string tips[]={
        u8"别站在包围圈里。推摇杆或按方向键，先绕出去。",
        action_prompt(K_ATTACK)+u8"  普攻。贴近了再出刀，两刀蓄满风，第三刀交叉斩。",
        action_prompt(K_S1)+u8"  第一技能。朝弹道放风刃，截住一发就能蓄满风。",
        action_prompt(K_DODGE)+u8"  闪避。血条下三格体力，每闪耗一格，停下来就能回。",
        g.redQteActive?u8"就是现在！按闪避穿过红光，慢下来的瞬间就能反击。":
                          u8"看敌人身上的红光。亮起时闪避能回血，还能免费还一招。",
        action_prompt(K_S2)+u8"  连携。我们两个接力！出招后由搭档接手，双方等十五秒。",
        action_prompt(K_S3)+u8"  大招。等它们排成一线再冲。换我用莱茵时，要留意生命。",
        action_prompt(K_QUICK_SWAP)+u8"  快切。等四秒能再换。交接会自动闪避，不花体力。"};
    float y=g.redQteActive?149:93;
    ui_panel(cr,347,y,590,94,.95f,g.redQteActive?0xff9069:pixel::gold,10);
    pixel::portrait(cr,H_LYZ,353,y+11,68,pixel::gold);
    draw_text(cr,u8"李昀泽   /   "+std::to_string(step+1)+" · 8",433,y+8,16,pixel::gold,1,700);
    draw_text(cr,tips[step],433,y+35,16,pixel::paper,1,600,0,488,23);
    draw_text(cr,g.input.last==Device::Pad?u8"SELECT 跳过":u8"跳过教学",916,y+8,14,0x9fc4d4,.98f,600,2);
    push_hit(827,y,108,40,HA_TUTOR_SKIP);
    (void)time;
}

// ============================ 头顶名牌 ============================
static void draw_world_tags(cairo_t* cr) {
    for(const Enemy& e:g.enemies)if(e.alive){
        float x=160+(e.x-g.camX)*2,y=e.y*2;
        if(x<32||x>1248){
            int d=x>640?1:-1;
            x=d>0?1252:28;
            tri(cr,x-9*d,y-12,x+9*d,y,x-9*d,y+12,0xff7963,.98f);
        }else if(!e.boss&&e.hp<e.maxHp) {
            ui_bar(cr,x-25,y+8,50,5,e.hp/std::max(1.f,e.maxHp),0xff806c,0xda352b);
        }
    }
    if(g.route.passage||g.exitGateActive){
        float x=g.exitGateActive?g.exitGateX:g.route.next;
        if(g.exitGateActive&&!g.exitGateOpen)for(auto& p:g.props)if(p.kind==9)x=p.x;
        float sx=160+(x-g.camX)*2;
        if(sx>1180||sx<100){
            float d=sx>640?1:-1;
            float u=d>0?1212:68;
            for(int i=0;i<2;i++){
                line(cr,u,330,u+14*d,344,pixel::gold,4);line(cr,u,358,u+14*d,344,pixel::gold,4);
                u+=d*16;
            }
        }
    }
}
static const char* dialogue_location(Shot shot){
    // Only physical places. Beat titles sometimes contain the outcome of a fight.
    if(shot==Shot::Garden && g.stageIdx>0)return u8"回忆 · 工附庄园";
    if(shot==Shot::Bridge && g.sceneId!=SC_FURNACE)return u8"回忆 · 红星铁桥";
    if(shot==Shot::Court)return u8"回忆 · 工附球场";
    if(shot==Shot::Road||shot==Shot::Pass)return u8"矿区省道";
    if(shot==Shot::Tap&&g.sceneId==SC_HALF_MOUNTAIN)return u8"半山酒店 · 地下车库";
    if(shot==Shot::Dark&&g.sceneId==SC_TOWER_LIGHT_25)return u8"同一时刻 · 尘塔";
    if(g.sceneId==SC_CLUB&&g.stageIdx>=PART_TWO)return u8"河畔老洋楼";
    if(shot==Shot::Carry||shot==Shot::Retreat||shot==Shot::Buried||shot==Shot::Lift||shot==Shot::White||shot==Shot::Relay)
        return u8"勃朗峰 · 西南裂谷";
    if(shot==Shot::Severed)return u8"冰门 · 左侧门框";
    static const char* names[]={
        u8"工附庄园",u8"私人俱乐部",u8"车库",u8"红星第七炼钢厂",u8"地下二层 · 排风竖井",u8"中转大厅",
        u8"青铜门",u8"高炉车间",u8"地下三层",u8"红星 · 黎明",u8"西山墓园",
        u8"卢布尔雅那 · 龙桥",u8"喀斯特黑市",u8"铁匠巷",u8"半山酒店",
        u8"光之塔",u8"光之塔 · 中庭",u8"光之塔 · 镜阵",u8"尘之塔",u8"尘之塔 · 铁棺回廊",
        u8"尘之塔 · 三十四层",u8"双塔连廊",u8"黑松庄园",u8"战备库",u8"停机坪",u8"H145 机舱",
        u8"勃朗峰 · 冰门",u8"勃朗峰 · 隔离舱",u8"北环高架",u8"倒悬古城",u8"玄铁断桥",u8"碎钟王座",
        u8"北环 · 清晨",u8"引水渠",u8"二〇七",u8"黑松林"};
    static_assert(sizeof(names)/sizeof(*names)==SC_COUNT);
    return names[g.sceneId];
}
static void draw_dialogue_box(cairo_t* cr, double time) {
    if (g.dlgId < 0 || g.dlgId >= (int)DIALOGUES.size()) return;
    const auto& dlg = DIALOGUES[g.dlgId];
    if (dlg.lines.empty()) return;
    int li = std::max(0, std::min((int)dlg.lines.size() - 1, g.dlgLine));
    int sp = dlg.lines[li].speaker;
    std::string full = dlg.lines[li].text;
    int shown = std::max(0, (int)floorf(g.dlgChars + 0.001f));
    std::string text = g.dlgLineDone ? full : utf8_prefix(full, shown);
    uint32_t accent = 0xD8A860, accent2 = 0xFFE2A0;
    std::string nm = u8"旁白", role = u8"雨夜 · 叙述";
    if (sp >= 0 && sp < HERO_COUNT) { accent = HEROES[sp].color; accent2 = HEROES[sp].color2; nm = HEROES[sp].name; role = HEROES[sp].role; }
    else if (sp == SP_ZHANG) { accent = 0xFF6A6A; accent2 = 0xFFB0A0; nm = u8"张子牧"; role = u8"前工附庄园执事 · 叛徒"; }
    else if (sp == SP_REN) { accent = 0xFFD24A; accent2 = 0xFF8A6A; nm = u8"任禹翰"; role = u8"第五位龙王 · 大狗与哮之王"; }
    else if (sp == SP_MIAO) { accent = 0x9FD8FF; accent2 = 0xD8F0FF; nm = u8"苗恒溪"; role = u8"卡塞尔执行部 · 白鸮"; }
    else if (sp == SP_HUO) { accent = 0xA1D7FC; accent2 = 0xD8F2FF; nm = u8"霍燃"; role = u8"深渊守门人 · 鸣啸"; }
    else if (sp == SP_LIN) { accent = 0x6AB8FF; accent2 = 0xD8F4FF; nm = u8"林力"; role = u8"林氏集团董事长 · 三合会掌舵人"; }
    const bool narr=sp==SP_NARR;
    const float t=float(time);
    pixel::shade(cr,0,416,1280,110,0,.72f);
    rect(cr,0,521,1280,199,pixel::black,.96f);
    rect(cr,0,519,1280,4,accent);
    pixel::slash(cr,56,468,555,52,8,pixel::black,.95f);
    pixel::portrait(cr,sp,62,476,90,accent);
    draw_text(cr,nm,171,473,28,pixel::paper,1,800,0,-1,-1,true);
    if(narr)draw_text(cr,dialogue_location(dlg.lines[li].shot),264,483,18,accent2,1,500,0,-1,-1,true);
    if(!narr)draw_text(cr,role,194+28*int(nm.size()/3),485,15,accent2,1,500,0,-1,-1,true);
    float px=26,w=0,h=0;
    while(px>13){text_size(cr,full,px,500,988,px*1.42f,0,w,h);if(h<=146)break;--px;}
    draw_text(cr,text,171,545,px,0xf1f2ef,1,500,0,988,px*1.42f);
    char pos[40];snprintf(pos,sizeof pos,"%02d  /  %02d",li+1,int(dlg.lines.size()));
    draw_text(cr,pos,1201,487,15,accent2,1,600,2);
    if(g.dlgLineDone)pixel::advance(cr,t,accent);
}


static float capWindow(float k, float a, float b, float fade = 0.035f) {
    if (k < a || k > b) return 0.0f;
    float inA = clampf((k - a) / fade, 0, 1), outA = clampf((b - k) / fade, 0, 1);
    return std::min(inA, outA);
}
static void cap_bottom(cairo_t* cr,float k,float a,float b,const std::string& text,const std::string& who="",uint32_t accent=0xffd890){
    float alpha=capWindow(k,a,b);
    if(alpha<=0)return;
    pixel::shade(cr,0,508,1280,212,0,.94f*alpha);
    pixel::kite(cr,80,611,6,accent,alpha);
    draw_text(cr,who,97,594,19,accent,alpha,700,0,-1,-1,true);
    draw_text(cr,text,96,627,23,pixel::paper,alpha,600,0,1080,30,true);
}
static void draw_fx_overlay(cairo_t* cr, double time) {
    if (g.state != GS_FX || g.fxId < 0) return;
    int id = g.fxId; float k = clampf(g.fxT / std::max(0.01f, g.fxDur), 0.0f, 1.0f);
    if(id>=FX_COUNT)return;
    static constexpr int cast[]={H_LYZ,H_LPY,H_LHX,H_HZX,H_QYD,H_LHX,H_LJZ,H_LJZ,H_QYD};
    int lead=cast[id];
    if(id==FX_WIND_FIRE&&k>.425f)lead=H_WMQ;
    if(id==FX_ZHANG_SLASH&&k<.23f)lead=SP_ZHANG;
    float a=capWindow(k,.045f,id==FX_WIND_FIRE?.6f:.38f,.075f);
    if(id!=FX_DAWN&&a>0){
        float x=-65-(1-a)*187;
        uint32_t co=lead<HERO_COUNT?HEROES[lead].color:0xff936a;
        pixel::slash(cr,x+10,95,227,297,52,pixel::black,a*.8f);
        pixel::portrait(cr,lead,x,82,276,co,a);
        pixel::slash(cr,x+245,66,3,302,50,co,a);
    }

    switch (id) {
        case FX_LEIYIN:
            cap_bottom(cr, k, 0.20f, 0.43f, u8"亚龙坠下。李昀泽松开了最后一点束缚。", u8"言灵 · 莱茵", 0xFFBA69);
            cap_bottom(cr, k, 0.02f, 0.19f, u8"以达。帮我——活下去。", u8"李昀泽", 0xFF9A6A);
            cap_bottom(cr, k, 0.47f, 0.74f, u8"“帮我活下去啊，以达。”", u8"李昀泽 · 最后的嘱托", 0xFFD890);
            break;
        case FX_LASER_TRAP:
            cap_bottom(cr, k, 0.20f, 0.38f, u8"交给我。", u8"李鹏宇", 0xFFD36B);
            break;
        case FX_BRONZE_GATE:
            cap_bottom(cr, k, 0.03f, 0.19f, u8"常规办法打不开？那就不用常规办法。让让，看胖爷的。", u8"刘浩翔", 0xFFD890);
            cap_bottom(cr, k, 0.60f, 0.96f, u8"开了。这破门，比胖爷的年夜饭还沉。", u8"刘浩翔", 0xFFD890);
            break;
        case FX_WIND_FIRE:
            cap_bottom(cr, k, 0.02f, 0.17f, u8"胖爷！撤！", u8"才盛杰", 0x7DFFB8);
            cap_bottom(cr, k, 0.20f, 0.42f, u8"明谦，风眼锁死了！点燃它！", u8"黄梓轩", 0x8FF2E6);
            cap_bottom(cr, k, 0.43f, 0.58f, u8"等的就是这句话——！", u8"王明谦", 0xFF9A5A);
            break;
        case FX_ZHANG_SLASH:
            cap_bottom(cr, k, 0.02f, 0.20f, u8"只要你放过我，我把秘密全都告诉你……", u8"张子牧", 0xFF8A8A);
            cap_bottom(cr, k, 0.42f, 0.64f, u8"李昀泽死的时候，连一句遗言都没来得及说完。", u8"曲以达", 0x9FD8FF);
            break;
        case FX_GUNGNIR:
            cap_bottom(cr, k, 0.24f, 0.42f, u8"想动我兄弟……先问问胖爷这身肉答不答应！", u8"刘浩翔", 0xFFD890);
            cap_bottom(cr, k, 0.84f, 0.985f, u8"“帮我……多吃两串烤腰子……”", u8"刘浩翔 · 最后的遗言", 0xFFE2C0);
            break;
        case FX_TIME_ZERO:
            cap_bottom(cr, k, 0.02f, 0.14f, u8"以达，明谦，带大家退后。接下来的事，交给我。", u8"李佳铮", 0xFFE2A8);
            cap_bottom(cr, k, 0.84f, 0.985f, u8"别怕。有我在，你们一个都不会死。", u8"李佳铮", 0xFFE2A8);
            break;
        case FX_ERASE:
            cap_bottom(cr, k, 0.02f, 0.32f, u8"Something for nothing.", u8"李佳铮", 0xFFE2A8);
            cap_bottom(cr, k, 0.72f, 0.985f, u8"四分之一。他平静地拉下袖口，没有告诉任何人。", u8"李佳铮", 0xFFE2A8);
            break;
        case FX_DAWN:
            break;
        default: break;
    }
    if(id==FX_DAWN && k>.72f)draw_text(cr,u8"工  附  晨  曦",640,128,45,pixel::paper,capWindow(k,.72f,1),800,1,-1,-1,true);
    // 跳过提示
    float sk = g.fxT > 0.6f ? 1.0f : 0.45f;
    pixel::slash(cr,1120,22,108,37,12,pixel::black,.7f*sk);
    draw_text(cr,u8"跳过  ›",1181,28,16,pixel::paper,sk,600,1);
    pixel::slash(cr,0,717,1280*k,3,6,pixel::gold);
    // 全屏点击跳过（最高优先级）
    push_hit(0, 0, 1280, 720, HA_CONTINUE);
    (void)time;
}

// ============================ 全屏菜单 / 叠层 ============================
static void fullscreen_backdrop(cairo_t* cr, int scene, double time, float overlayA = 0.66f, uint32_t tint = 0x050810, bool animateAtmos = true) {
    pixel::scene(cr,scene);
    rect(cr,0,0,1280,720,tint,overlayA*.84f);
    pixel::shade(cr,0,0,1280,720,0,.46f);
    if(animateAtmos)pixel::air(cr,time,false);
}
static bool ui_menu_button(cairo_t* cr, float x, float y, float w, float h, const std::string& label, const std::string& sub, bool selected, HitAction action, int arg, const std::string& keyHint = "", uint32_t accent = 0xFFD890, bool enabled = true, float time = 0.0f) {
    bool hov=false;
    ui_panel(cr,x,y,w,h,enabled?.9f:.52f,selected?accent:0x62778a);
    if(selected){
        pixel::slash(cr,x+1,y+1,w-15,h-2,12,accent,.16f);
        pixel::slash(cr,x+1,y,5,h,12,accent);
        pixel::kite(cr,x+w-24,y+h*.5f,5,accent);
    }
    if (!keyHint.empty()) {
        fill_rrect(cr, x + 16, y + h * 0.5f - 13, 26, 26, 5, 0x060A12, 0.85f); stroke_rrect(cr, x + 16, y + h * 0.5f - 13, 26, 26, 5, selected ? accent : 0x44546E, 1.0f, 0.7f);
        draw_text(cr, keyHint, x + 29, y + h * 0.5f - 8.5f, 12.0f, selected ? accent : 0x9AAAC0, 0.9f, 700, 1);
    }
    float lx = x + 28 + (keyHint.empty() ? 0 : 30);
    if (sub.empty()) draw_text(cr, label, x + w * 0.5f, y + (h - 26.0f) * 0.5f, 21.0f, selected ? 0xFFF4DC : (enabled ? 0xDCE4F0 : 0x6A7688), 1.0f, 600, 1);
    else {
        draw_text(cr, label, lx, y + 8, 21.0f, selected ? 0xFFF4DC : (enabled ? 0xE4EAF2 : 0x6A7688), 1.0f, 700, 0, -1, -1, false);
        draw_text(cr, sub, lx, y + h - 26, 12.0f, selected ? accent : 0x8A9AB0, enabled ? 0.92f : 0.55f, 400);
    }
    if (action != HA_NONE) push_hit(x, y, w, h, action, arg);
    return hov;
}
static void draw_pause_overlay(cairo_t* cr, double time) {
    rect(cr, 0, 0, DESIGN_W, DESIGN_H, 0x03060C, 0.74f);
    glow_radial(cr, 640, 360, 460, 0x3A5A9A, 0.12f);
    ui_panel(cr, 300, 36, 680, 648, 0.96f, 0xD8A860, 12);
    draw_text(cr, u8"暂停", 342, 56, 38.0f, 0xFFF2D8, 1.0f, 800, 0, -1, -1, true, 0.7f);
    draw_text(cr, u8"暂停 · 当前剧情进度已自动保存", 344, 104, 13.0f, 0xD8B070, 0.95f, 500);
    draw_text(cr, g.curBeat ? g.curBeat->objective : u8"", 960, 72, 14.0f, 0xC8D6E8, 0.9f, 500, 2);
    draw_text(cr, u8"ESC 继续", 960, 92, 11.0f, 0x8A9AB0, 0.8f, 400, 2);
    std::string toggleLabel = std::string(u8"屏幕按键：") + (g.save.screenButtons ? u8"开启" : u8"关闭");
    static const char* levels[]={"关闭","轻微","标准"};
    std::string labels[]={"继续战斗","重试当前段落","装备与天赋",toggleLabel,std::string("震屏  ·  ")+levels[g.save.camera],"返回标题"};
    HitAction acts[]={HA_RESUME,HA_RESTART_BEAT,HA_MENU_EQUIP,HA_TOGGLE_BTN,HA_SHAKE,HA_BACK_TITLE};
    for(int i=0;i<6;++i)
        ui_menu_button(cr,338,129+i*40,604,37,labels[i],"",g.pauseIdx==i,acts[i],0,"",0xFFD890,true,time);
    rect(cr, 338, 376, 604, 1, 0x4A5A78, 0.5f);
    draw_text(cr, u8"当前角色", 342, 386, 11.0f, 0xD8B070, 0.9f, 600);
    int id = g.active;
    draw_text(cr, HEROES[id].name, 342, 401, 23.0f, 0xFFF0D8, 1.0f, 700);
    draw_text(cr, HEROES[id].role, 470, 411, 13.0f, HEROES[id].color, 0.95f, 500);
    const Enemy* opponent=nullptr;
    for(auto& e:g.enemies)if(e.boss&&e.alive){opponent=&e;break;}
    draw_hero_info_block(cr,342,439,596,id,!opponent);
    if(opponent){
        rect(cr,338,597,604,49,0x0b1829);
        rect(cr,338,597,4,49,pixel::gold);
        draw_text(cr,boss_cue(*opponent).tip,352,601,15,0xffe8b6,1,500,0,580,19,false);
    }
    char eqb[128]; snprintf(eqb, sizeof(eqb), u8"饰品加成：伤害 +%.0f%%  生命 +%.0f%%  移速 +%.0f%%", (equip_atk_mul() - 1.0f) * 100.0f, (equip_hp_mul() - 1.0f) * 100.0f, (equip_speed_mul() - 1.0f) * 100.0f);
    draw_text(cr, eqb, 640, 655, 11.0f, 0x9FD8C8, 0.86f, 500, 1);
}
static void drawAccessoryIcon(cairo_t*, int, float, float, float, float);
static void draw_clear_overlay(cairo_t* cr, double time) {
    float et = g.titleT * 0.001f;
    rect(cr, 0, 0, DESIGN_W, DESIGN_H, 0x03060C, clampf((et - 0.04f) / 0.38f, 0.0f, 1.0f));
    if (g.newKeepsake < 0 || et < 0.4f) return;
    const auto& a = ACCESSORIES[g.newKeepsake];
    glow_radial(cr, 640, 300, 300, a.color, 0.12f);
    draw_text(cr, u8"工 附 纪 念 物", 640, 156, 16, a.color, 1, 600, 1);
    drawAccessoryIcon(cr, a.id, 640, 268, 67, (float)time);
    draw_text(cr, a.name, 640, 350, 32, 0xFFF1D8, 1, 700, 1);
    draw_text(cr, a.desc, 640, 407, 17, 0xC3CDDF, 1, 400, 1);
    draw_text(cr, a.effect, 640, 466, 19, a.color, 1, 600, 1);
    draw_text(cr, u8"已收入「装备与天赋」 · 可在暂停菜单装备", 640, 556, 15, 0xA3B7CC, 1, 400, 1);
    push_hit(0, 0, DESIGN_W, DESIGN_H, HA_CONTINUE);
}
static void draw_gameover_overlay(cairo_t* cr, double time) {
    rect(cr, 0, 0, DESIGN_W, DESIGN_H, 0x10040A, 0.78f);
    cairo_pattern_t* vp = cairo_pattern_create_radial(640, 360, 80, 640, 360, 560);
    cairo_pattern_add_color_stop_rgba(vp, 0, 0.5f, 0.05f, 0.08f, 0.22f); cairo_pattern_add_color_stop_rgba(vp, 1, 0, 0, 0, 0.6f);
    cairo_set_source(cr, vp); cairo_rectangle(cr, 0, 0, DESIGN_W, DESIGN_H); cairo_fill(cr); cairo_pattern_destroy(vp);
    ui_panel(cr, 340, 160, 600, 400, 0.95f, 0xFF8A7A, 12);
    draw_text(cr, u8"全 员 倒 下", 640, 190, 46.0f, 0xFFD8C8, 1.0f, 800, 1, -1, -1, true, 0.75f);
    draw_text(cr, u8"雨还没有停。", 640, 258, 18.0f, 0xFFB8A8, 0.9f, 500, 1);
    draw_text(cr, u8"当前目标：" + (g.curBeat ? g.curBeat->objective : std::string(u8"战斗")), 640, 300, 15.0f, 0xE8D8D0, 0.95f, 500, 1);
    draw_text(cr, u8"重试将从当前段落开始时的队伍状态重新出发。", 640, 326, 12.5f, 0x9AA8BA, 0.85f, 400, 1);
    ui_menu_button(cr, 460, 378, 360, 52, u8"重试当前段落", u8"", true, HA_RETRY_BEAT, 0, g.input.last==Device::Pad?"A":"Enter", 0xFFD890, true, (float)time);
    ui_menu_button(cr, 500, 446, 280, 42, u8"返回标题", u8"", false, HA_BACK_TITLE, 0, "", 0xFFD890, true, (float)time);
    draw_text(cr, u8"提示：点击右上角「换人」可以更简洁地切换角色并分摊伤害。", 640, 512, 12.0f, 0x8A9AB0, 0.85f, 400, 1);
}
static void draw_chapters_screen(cairo_t* cr, double time) {
    const int n=STAGES.size(),visible=8;
    const int start=std::max(0,std::min(g.chapterScroll,std::max(0,n-visible)));
    const int focus=std::max(0,std::min(g.chapterIdx,n-1));
    fullscreen_backdrop(cr,STAGES[focus].beats[0].scene,time,.6f);
    pixel::shade(cr,0,0,1280,170,.87f,0);
    draw_text(cr,u8"章节选择",72,28,36,pixel::paper,1,800);
    draw_text(cr,u8"工附晨曦    /    神犬之渊    /    光与尘之歌    /    悼亡的野心家",74,85,16,pixel::gold,1,500);
    std::string count=std::to_string(std::min(n,g.save.unlockedStage+1))+"  /  "+std::to_string(n);
    draw_text(cr,count,1204,56,22,pixel::paper,1,600,2);
    for(int i=start;i<start+visible&&i<n;i++){
        int k=i-start;
        float x=72+(k%4)*289,y=141+(k/4)*221,w=267,h=198;
        auto& st=STAGES[i];bool sel=i==focus;
        bool ok=i<=g.save.unlockedStage||g.chapterUnlockedAll||g.save.cleared;
        uint32_t co=sel?pixel::gold:ok?0xa6c8cf:0x647787;
        pixel::slash(cr,x,y,w-22,h,22,co,sel?1:.55f);
        cairo_save(cr);
        cairo_move_to(cr,x+23,y+2);cairo_line_to(cr,x+w-2,y+2);
        cairo_line_to(cr,x+w-23,y+h-2);cairo_line_to(cr,x+2,y+h-2);cairo_clip(cr);
        pixel::scene(cr,st.beats[0].scene,x,y,w,h);
        pixel::shade(cr,x,y+43,w,h-43,.01f,.99f);
        if(!ok)rect(cr,x,y,w,h,pixel::black,.85f);
        pixel::slash(cr,x+7,y+12,62,33,5,sel?co:pixel::black,.95f);
        draw_text(cr,(i<9?"0":"")+std::to_string(i+1),x+44,y+14,20,sel?pixel::black:co,1,800,1);
        if(ok)draw_text(cr,st.kicker,x+23,y+123,12,pixel::gold,1,500,0,-1,-1,true);
        draw_text(cr,ok?st.title:u8"未解锁",x+21,y+146,21,ok?pixel::paper:co,1,700,0,-1,-1,true);
        cairo_restore(cr);
        if(sel)pixel::slash(cr,x+2,y+h,90,4,4,pixel::gold);
        if(ok)push_hit(x,y,w,h,HA_CHAPTER,i);
    }
    ui_menu_button(cr,71,615,162,51,u8"返回标题","",false,HA_BACK_TITLE,0);
    if(start>0)ui_menu_button(cr,936,615,120,51,u8"上一页","",false,HA_CHAPTER_PAGE,-8);
    if(start+visible<n)ui_menu_button(cr,1074,615,120,51,u8"下一页","",false,HA_CHAPTER_PAGE,8);
    draw_text(cr,g.input.last==Device::Pad?u8"方向键选择章节     A 进入     B 返回":u8"W / S 选择章节     Enter 进入     Esc 返回",281,631,15,pixel::paper,.88f,500);
}
static void draw_help_screen(cairo_t* cr, double time) {
    fullscreen_backdrop(cr, SC_ABYSS, time, 0.80f, 0x04050E);
    ui_panel(cr, 64, 32, 1152, 656, 0.95f, 0x8FA8D0, 12);
    draw_text(cr, u8"操作说明", 100, 48, 35.0f, 0xFFF2D8, 1.0f, 800, 0, -1, -1, true, 0.7f);
    draw_text(cr, u8"HOW TO PLAY · 俯视动作 · 全程离线 · 内建程序化 BGM / 音效（M 静音）", 102, 92, 11.5f, 0xD8B070, 0.9f, 500);
    rect(cr, 92, 112, 1096, 1.2f, 0x4A5A78, 0.55f);
    // 左列
    float cx1 = 100, cy = 132;
    draw_text(cr, u8"键盘", cx1, cy, 18.0f, 0xFFE2A8, 1.0f, 700); cy += 34;
    struct KeyRow { std::string key; const char* desc; };
    KeyRow keys[13] = {
        { key_name(K_UP)+key_name(K_LEFT)+key_name(K_DOWN)+key_name(K_RIGHT)+" / ↑↓←→", u8"移动（八方向）" }, { key_name(K_ATTACK)+" / 触控", u8"弧状普攻（按住连续攻击）" }, { key_name(K_S1)+"  "+key_name(K_S3), u8"第一技能和大招" },
        { key_name(K_S2), u8"与固定搭档接力，冷却 15 秒" }, { key_name(K_SUMMON), u8"刘浩翔支援（剧情在场时）" },
        { key_name(K_DODGE)+" / Shift", u8"闪避消耗一格体力" }, { key_name(K_SLOT1)+" … "+key_name(K_SLOT9), u8"直接切换队员，自动闪避" }, { key_name(K_QUICK_SWAP)+" / Tab", u8"快切不耗体力，冷却四秒" },
        { key_name(K_INTERACT), u8"互动：启动场景机关 / 进入撤离点" },
        { key_name(K_TOGGLE_BTN), u8"显示 / 隐藏屏幕虚拟按键" }, { "Enter", u8"推进对话 · 跳过言灵演出" }, { "Esc / "+key_name(K_CANCEL), u8"暂停 / 返回 · 关闭换人弹窗" }, { "F11 / M", u8"全屏窗口 / 静音" }
    };
    for (int i = 0; i < 13; i++) {
        float y = cy + i * 31.0f;
        fill_rrect(cr, cx1, y, 132, 26, 5, 0x0A1220, 0.9f); stroke_rrect(cr, cx1, y, 132, 26, 5, 0x5A7298, 1.0f, 0.75f);
        draw_text(cr, keys[i].key, cx1 + 66, y + 4, 12.0f, 0xFFE6B8, 0.95f, 600, 1);
        draw_text(cr, keys[i].desc, cx1 + 146, y + 3, 13.0f, 0xD0DAE8, 0.95f, 400);
    }
    // 中列
    float cx2 = 462; cy = 132;
    draw_text(cr, u8"鼠标 / 触控", cx2, cy, 18.0f, 0xFFE2A8, 1.0f, 700); cy += 34;
    const char* touch[5] = { u8"拖动左侧摇杆移动，右侧交叉双刀为普攻。", u8"标题或暂停页中可更改按键和触控位置。", u8"红光亮起时闪避。盾牌图标可召唤刘浩翔。", u8"「下一位」直接轮换，「换人」打开队伍。", u8"点对话显示全文，右上角可暂停。" };
    for (int i = 0; i < 5; i++) { circ(cr, cx2 + 6, cy + 9, 3.2f, 0x7DE3D8, 0.9f); draw_text(cr, touch[i], cx2 + 20, cy, 12.5f, 0xD0DAE8, 0.95f, 400, 0, 310.0f, 17.0f); cy += 22; }
    cy += 8;
    draw_text(cr, u8"战斗机制", cx2, cy, 18.0f, 0xFFE2A8, 1.0f, 700); cy += 30;
    const char* tips[8] = {u8"左上角是全队共享生命。换人时会保留生命和每个人的技能冷却。",u8"压制狙击手和炮台后，跟随金色路标推进。最多可以带着两名追兵进入下一段。",u8"曲以达每道风刃可切开一枚普通子弹。村雨回程也能拦截两枚普通子弹。",u8"用连携与搭档接力换人，双方冷却 15 秒。搭档不在场时改为单人释放。",u8"才盛杰突袭命中标记后，趁第一技能亮起再次突进。君焰能点燃风眼。",u8"召唤刘浩翔后，留在守护圈内能减轻伤害。每份场地补给只能拾取一次。",u8"在红光蓄力的 0.8 秒内闪避，可触发短暂慢放、恢复生命并免费释放技能。",u8"走近控制台互动开门，抵达出口后自动进入下一段。"};
    for (int i = 0; i < 8; i++) {
        float y = cy + i * 42.0f;
        pixel::slash(cr,cx2,y,334,40,6,0x182735,.62f);
        draw_text(cr, tips[i], cx2 + 12, y + 2, 12.0f, 0xC8D6E8, 0.95f, 400, 0, 318.0f, 16.5f);
    }
    // 右列
    float cx3 = 832; cy = 132;
    draw_text(cr, u8"角色与支援", cx3, cy, 18.0f, 0xFFE2A8, 1.0f, 700); cy += 34;
    for (int i = 0; i < HERO_COUNT; i++) {
        float y = cy + i * 48.0f;
        fill_rrect(cr, cx3, y, 350, 42, 6, 0x0B1422, 0.78f); stroke_rrect(cr, cx3, y, 350, 42, 6, HEROES[i].color, 1.0f, 0.45f);
        pixel::portrait(cr,i,cx3+2,y+2,38,HEROES[i].color);
        draw_text(cr, HEROES[i].name, cx3 + 50, y + 4, 16.0f, 0xFFF0DC, 1.0f, 700);
        draw_text(cr, HEROES[i].role, cx3 + 50, y + 24, 11.5f, HEROES[i].color, 0.95f, 500);
        std::string hstat = (i == H_LHX) ? u8"独立支援 · 青铜守护" : ((i == H_LYZ) ? ((g.save.lyzUnlocked || g.save.cleared) ? u8"第八人 · 可用" : u8"通关整个故事解锁") : u8"可操作");
        draw_text(cr, hstat, cx3 + 336, y + 13, 10.5f, (i == H_LHX) ? 0xD99755 : (i == H_LYZ ? 0xFFC890 : 0x8EA2BC), 0.88f, 500, 2);
    }
    ui_menu_button(cr, 100, 623, 210, 42, u8"返回标题", u8"", false, HA_BACK_TITLE, 0, g.input.last==Device::Pad?"B":"Esc", 0xFFD890, true, (float)time);
    draw_text(cr, u8"李昀泽通关后加入队伍    /    刘浩翔可在剧情允许时提供场外支援", 1180, 636, 11.5f, 0x8A9AB0, 0.85f, 400, 2);
}
static void draw_ending_screen(cairo_t* cr, double time) {
    fullscreen_backdrop(cr, SC_GLACIER_ICE, time, 0.44f, 0x0A1220);
    float et = g.titleT * 0.001f;
    cairo_pattern_t* p = cairo_pattern_create_linear(0, 0, 0, 720);
    cairo_pattern_add_color_stop_rgba(p, 0, 0.02f, 0.03f, 0.06f, 0.55f); cairo_pattern_add_color_stop_rgba(p, 0.35, 0.02f, 0.03f, 0.06f, 0.20f);
    cairo_pattern_add_color_stop_rgba(p, 0.7, 0.02f, 0.03f, 0.06f, 0.38f); cairo_pattern_add_color_stop_rgba(p, 1, 0.02f, 0.03f, 0.06f, 0.86f);
    cairo_set_source(cr, p); cairo_rectangle(cr, 0, 0, 1280, 720); cairo_fill(cr); cairo_pattern_destroy(p);
    float a1 = clampf((et - 0.4f) / 1.2f, 0, 1);
    draw_text_stroked(cr, u8"白 光", 640, 58, 54.0f, 0xFFF6E8, 0x0A1220, 6.0f, a1, 800, 1);
    draw_text(cr, u8"EPILOGUE · 源茧 · 未完待续", 640, 130, 14.0f, 0x9FD8FF, 0.9f * a1, 600, 1);
    rect(cr, 640 - 130 * a1, 160, 260 * a1, 1.2f, 0x9FD8FF, 0.55f * a1);
    auto lineAt = [&](float t0, const std::string& s, float y, float px, uint32_t c, int weight = 400) {
        float a = clampf((et - t0) / 1.0f, 0, 1); if (a <= 0.01f) return;
        draw_text(cr, s, 640, y + (1 - eo(a)) * 10, px, c, a * 0.97f, weight, 1, 900.0f, 32.0f, true, 0.8f);
    };
    lineAt(1.2f, u8"“今以汝之血，献吾主之重生。”", 196, 30.0f, 0xE8F6FF, 700);
    lineAt(2.3f, u8"第一部《工附晨曦》 · 第二部《光与尘之歌》 · 第三部《悼亡的野心家》", 254, 18.0f, 0xFFE2B0, 600);
    lineAt(6.3f, u8"—— 第三部《悼亡的野心家》· 未完待续 ——", 506, 22.0f, 0xFFE4B0, 700);
    lineAt(7.3f, u8"饰品三槽与永久天赋已保留 · 可返回章节选择重玩任意章节", 574, 14.0f, 0xC8D6E8);
    float a2 = clampf((et - 8.0f) / 1.0f, 0, 1);
    if (a2 > 0.01f) {
        glow_radial(cr, 640, 664, 220, 0x9FD8FF, 0.14f * a2);
        draw_text(cr, u8"已通关三部曲 · 制作名单 →", 640, 640, 15.0f, 0xFFF0D0, a2 * 0.95f, 600, 1);
        draw_text(cr, u8"点击画面 / Enter 继续", 640, 674, 12.0f, 0xC8D6E8, a2 * (0.55f + 0.35f * fabsf(sinf((float)time * 2.4f))), 400, 1);
    }
    push_hit(0, 0, 1280, 720, HA_CONTINUE);
}
static void draw_credits_screen(cairo_t* cr, double time) {
    fullscreen_backdrop(cr, SC_DAWN, time, 0.62f, 0x05070E);
    float et = g.titleT * 0.001f;
    struct CL { const char* text; float px; uint32_t col; int weight; float gap; int align; };
    std::vector<CL> lines = {
        { u8"狗族：三部曲", 52, 0xFFF2D8, 800, 12, 1 }, { u8"2D 像素动作游戏 · 原著改编", 18, 0xFFD890, 500, 44, 1 },
        { u8"改编自《狗族：工附晨曦》《光与尘之歌》《悼亡的野心家》", 22, 0xFFE8C0, 600, 10, 1 }, { u8"“这世上总有一场雨，需要有人用余生去等它停下来。”", 17, 0xC8D6E8, 400, 58, 1 },
        { u8"—— 登场角色 ——", 15, 0xD8B070, 700, 14, 1 },
        { u8"曲以达  ·  双刀蜘蛛切 / 童子切 · 言灵·镰鼬", 16, 0xDCE6F4, 500, 6, 1 }, { u8"才盛杰  ·  翡翠爪刀 · 言灵·刹那", 16, 0xDCE6F4, 500, 6, 1 },
        { u8"李佳铮  ·  御神刀·村雨 · 言灵·时间零", 16, 0xDCE6F4, 500, 6, 1 }, { u8"李鹏宇  ·  炼金篮球 · 审判 / 离垢净土", 16, 0xDCE6F4, 500, 6, 1 },
        { u8"刘浩翔  ·  青铜御座 · 守护", 16, 0xFFD890, 600, 6, 1 }, { u8"王鸣谦  ·  黑刀狄克推多 · 言灵·君焰", 16, 0xDCE6F4, 500, 6, 1 },
        { u8"黄梓轩  ·  言灵·风王之瞳", 16, 0xDCE6F4, 500, 6, 1 }, { u8"樊宗希  ·  言灵·天演", 16, 0xDCE6F4, 500, 6, 1 },
        { u8"李昀泽  ·  言灵·莱茵（序列 112）", 16, 0xFFC890, 600, 6, 1 }, { u8"任禹翰  ·  第五位龙王 · 大狗与哮之王", 16, 0xFFB0A0, 500, 6, 1 },
        { u8"张子牧  ·  三合会二当家 · 言灵·镜瞳", 16, 0xD8C890, 500, 6, 1 },
        { u8"苗恒溪  ·  卡塞尔执行部白鸮 · 七宗罪·饕餮", 16, 0x9FD8FF, 600, 6, 1 }, { u8"林力  ·  林氏集团董事长 · 言灵·因陀罗", 16, 0x8AE8FF, 600, 54, 1 },
        { u8"—— 旅程 ——", 15, 0xD8B070, 700, 14, 1 },
        { u8"雨夜的工附旧梦  ·  俱乐部与地下车库  ·  暴雨中的炼钢厂", 15, 0xDCE6F4, 400, 8, 1 },
        { u8"炼金机关与青铜巨门  ·  高炉风火  ·  深渊龙王", 15, 0xDCE6F4, 400, 8, 1 },
        { u8"龙桥白鸮  ·  喀斯特止水村雨  ·  雨巷离垢净土  ·  双子塔光与尘", 15, 0xDCE6F4, 400, 8, 1 },
        { u8"双壁同开与空室黑刃  ·  黑松庄园死而复生者  ·  镜瞳破镜  ·  绝境夺翼", 15, 0xDCE6F4, 400, 8, 1 },
        { u8"午夜逆潮  ·  勃朗峰雪线  ·  因陀罗雷海  ·  源茧白光", 15, 0xDCE6F4, 400, 54, 1 },
        { u8"—— 制作 ——", 15, 0xD8B070, 700, 14, 1 },
        { u8"程序 / 美术 / 策划：本地原生实现", 16, 0xDCE6F4, 500, 8, 1 }, { u8"C++17 · GTK3 · Cairo · Pango · 像素程序化绘制", 16, 0xDCE6F4, 500, 8, 1 },
        { u8"全程离线 · 无外部素材 · 原生像素画面与言灵演出", 16, 0x9FE4D8, 500, 54, 1 },
        { u8"白光吞没了一切。而在白光之后，故事仍将继续。", 20, 0xFFE8C0, 600, 20, 1 }, { u8"—— 未完待续 ——", 26, 0xFFF2D8, 800, 90, 1 }
    };
    float total = 0; for (auto& l : lines) total += l.px * 1.35f + l.gap;
    float y = 720.0f - et * 86.0f;
    for (auto& l : lines) {
        float lh = l.px * 1.35f;
        if (y + lh > 80 && y < 680) {
            draw_text(cr, l.text, 640, y, l.px, l.col, 0.96f, l.weight, 1, -1, -1, true, 0.75f);
        }
        y += lh + l.gap;
    }
    // 上下渐隐遮罩
    cairo_pattern_t* tp = cairo_pattern_create_linear(0, 0, 0, 130);
    cairo_pattern_add_color_stop_rgba(tp, 0, 0.02f, 0.03f, 0.06f, 0.95f); cairo_pattern_add_color_stop_rgba(tp, 1, 0.02f, 0.03f, 0.06f, 0);
    cairo_set_source(cr, tp); cairo_rectangle(cr, 0, 0, 1280, 130); cairo_fill(cr); cairo_pattern_destroy(tp);
    cairo_pattern_t* bp = cairo_pattern_create_linear(0, 600, 0, 720);
    cairo_pattern_add_color_stop_rgba(bp, 0, 0.02f, 0.03f, 0.06f, 0); cairo_pattern_add_color_stop_rgba(bp, 1, 0.02f, 0.03f, 0.06f, 0.95f);
    cairo_set_source(cr, bp); cairo_rectangle(cr, 0, 600, 1280, 120); cairo_fill(cr); cairo_pattern_destroy(bp);
    draw_text(cr, u8"CREDITS · 点击画面 / Enter 返回标题", 640, 682, 12.5f, 0xC8D6E8, 0.75f, 400, 1);
    (void)total;
    push_hit(0, 0, 1280, 720, HA_CREDITS_BACK);
}

// ============================ 标题画面 ============================
static cairo_surface_t* g_titleSurf = nullptr;


#include "pixel_manor.h"
void render_title_scene(cairo_t* cr) {
    pixel::title(cr,g_titleSurf,g.time);
    draw_text(cr,u8"工    附    晨    曦",226,227,24,pixel::gold,1,700,1);
    const bool progress=g.save.unlockedStage>0||g.save.cleared||g.save.hasResume;
    const char* labels[]={u8"继续故事",u8"开始故事",
#ifdef GOUZU_RAID
        u8"联机讨伐",
#endif
        u8"章节选择",u8"装备与天赋",u8"操作说明",u8"退出"};
    HitAction actions[]={HA_MENU_CONTINUE,HA_MENU_START,
#ifdef GOUZU_RAID
        HA_RAID,
#endif
        HA_MENU_CHAPTERS,HA_MENU_EQUIP,HA_MENU_HELP,HA_MENU_QUIT};
    constexpr int rows=sizeof(labels)/sizeof(*labels);
    for(int i=0;i<rows;i++){
        float y=rows==7?282+i*51:298+i*55;
        bool enabled=i||progress,selected=i==(g.menuIdx==0&&!progress?1:g.menuIdx);
        if(selected){
            rect(cr,78,y+2,274,40,0xd58940);
            rect(cr,74,y+6,282,32,0xffd37d);
            rect(cr,80,y+2,269,3,0xffedae);
            rect(cr,98,y+13,6,19,0x951d35);rect(cr,104,y+17,5,11,0x951d35);rect(cr,109,y+21,5,4,0x951d35);
            for(int h=0;h<4;h++)rect(cr,354+8*h,y+8+4*(h%2),4,27-6*h,0xffbb5b);
        }else{
            rect(cr,100,y+18,8,8,pixel::gold,enabled?.79f:.28f);
        }
        draw_text(cr,labels[i],137,y+5,23,selected?pixel::black:pixel::paper,enabled?1:.38f,selected?800:500);
        if(enabled)push_hit(60,y,290,49,actions[i],0);
    }
    if(appUpdate::manual){
        const int stage=appUpdate::status.load();
        rect(cr,879,644,359,50,0x0a1626,.94f);
        rect(cr,879,644,359,2,((stage>=appUpdate::LookupError&&stage<=appUpdate::StorageError)||stage==appUpdate::InvalidFeed)?0xff9876:pixel::cyan);
        draw_text(cr,"v4.0.0",896,655,18,pixel::gold,1,700);
        draw_text(cr,appUpdate::label(stage),982,655,18,pixel::paper,1,600);
        if(!appUpdate::busy(stage))push_hit(879,644,359,50,HA_UPDATE,0);
    }
    line(cr,78,653,316,653,pixel::gold,1,.55f);
    draw_text(cr,u8"上下选择   /   回车或轻触确认",79,665,14,0xeedab4,.82f,500);
}
void build_all_bg() {
    register_fonts();
    if (g_wingSurf) { cairo_surface_destroy(g_wingSurf); g_wingSurf = nullptr; } g_wingScene = -1;
    if (g_combatWingSurf) { cairo_surface_destroy(g_combatWingSurf); g_combatWingSurf = nullptr; } g_combatWingScene = -1;
    if (g_arenaBg) { cairo_surface_destroy(g_arenaBg); g_arenaBg = nullptr; } g_arenaBgScene = -1; g_arenaBgCols = g_arenaBgRows = -1;
    typedef void (*BgFn)(cairo_t*);
    static BgFn fns[SC_COUNT] = { bg_prologue, bg_club, bg_garage, bg_factory, bg_tunnel, bg_hall, bg_gate, bg_furnace, bg_abyss, bg_dawn, bg_cemetery,
        bg_dragon_bridge, bg_karst_market, bg_iron_alley, bg_half_mountain, bg_tower_light_25, bg_tower_light_28, bg_tower_light_32,
        bg_tower_dark_11, bg_tower_dark_22, bg_tower_dark_34, bg_skybridge, bg_manor_cellar, bg_manor_cave, bg_pine_helipad,
        bg_h145_cabin, bg_glacier_gate, bg_glacier_ice,
        [](cairo_t* c){ringRoad(c,false);}, [](cairo_t* c){drownedCity(c,SC_INVERTED);},
        [](cairo_t* c){drownedCity(c,SC_RESONANCE);}, [](cairo_t* c){drownedCity(c,SC_THRONE);},
        [](cairo_t* c){ringRoad(c,true);}, bg_spillway,bg_room207,bg_east_pine };
    for (int i = 0; i < SC_COUNT; i++) {
        if (g_bg[i]) cairo_surface_destroy(g_bg[i]);
        g_bg[i] = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, (int)BGW, (int)BGH);
        cairo_t* c = cairo_create(g_bg[i]);
        cairo_set_operator(c, CAIRO_OPERATOR_SOURCE); cairo_set_source_rgba(c, 0, 0, 0, 1); cairo_paint(c);
        cairo_set_operator(c, CAIRO_OPERATOR_OVER); cairo_set_antialias(c, CAIRO_ANTIALIAS_NONE);
        if(i==SC_PROLOGUE){
            cairo_scale(c,BGW/320.,BGH/180.);
            pixel::manor({c});
        }else fns[i](c);
        cairo_destroy(c);
    }
    build_portraits();
}
void invalidate_bg_cache() {
    pixel::resetCels();
    for(auto& actor:pixel::sprites)for(auto& img:actor)if(img){cairo_surface_destroy(img);img=nullptr;}
    for (int i = 0; i < SC_COUNT; i++) { if (g_bg[i]) { cairo_surface_destroy(g_bg[i]); g_bg[i] = nullptr; } }
    if (g_wingSurf) { cairo_surface_destroy(g_wingSurf); g_wingSurf = nullptr; } g_wingScene = -1;
    if (g_combatWingSurf) { cairo_surface_destroy(g_combatWingSurf); g_combatWingSurf = nullptr; } g_combatWingScene = -1;
    if (g_arenaBg) { cairo_surface_destroy(g_arenaBg); g_arenaBg = nullptr; } g_arenaBgScene = -1; g_arenaBgCols = g_arenaBgRows = -1;
    for (int i = 0; i < HERO_COUNT; i++) { if (g_portrait[i]) { cairo_surface_destroy(g_portrait[i]); g_portrait[i] = nullptr; } }
    for (int i = 0; i < SP_COUNT-HERO_COUNT; i++) { if (g_spPortrait[i]) { cairo_surface_destroy(g_spPortrait[i]); g_spPortrait[i] = nullptr; } }
    if (g_titleSurf) { cairo_surface_destroy(g_titleSurf); g_titleSurf = nullptr; }
    if (g_sceneSurf) { cairo_surface_destroy(g_sceneSurf); g_sceneSurf = nullptr; }
    if (g_pixVig) { cairo_surface_destroy(g_pixVig); g_pixVig = nullptr; }
    if (g_titleLeft) { cairo_surface_destroy(g_titleLeft); g_titleLeft = nullptr; }
}
// ============================ 第二、三部剧情 CG ============================
static void cgGradient(cairo_t* cr, uint32_t top, uint32_t bottom, uint32_t glow, float gx, float gy, float gr, float ga) {
    cairo_pattern_t* p = cairo_pattern_create_linear(0, 0, 0, 720);
    cairo_pattern_add_color_stop_rgb(p, 0, ((top >> 16) & 255) / 255.0, ((top >> 8) & 255) / 255.0, (top & 255) / 255.0);
    cairo_pattern_add_color_stop_rgb(p, 1, ((bottom >> 16) & 255) / 255.0, ((bottom >> 8) & 255) / 255.0, (bottom & 255) / 255.0);
    cairo_set_source(cr, p); cairo_rectangle(cr, 0, 0, 1280, 720); cairo_fill(cr); cairo_pattern_destroy(p);
    if (ga > 0.001f) glow_radial(cr, gx, gy, gr, glow, ga);
}
static void cgFigure(cairo_t* cr,int id,float x,float y,float step,int dir,float alpha=1){
    if(id>=0){
        pixel::actor(cr,id,x,y,step,dir,g.cgT,alpha);
        return;
    }
    // 止水铺老人、黑市拍卖师。
    cairo_save(cr);cairo_translate(cr,x,y);cairo_scale(cr,step,step);
    pixel::Pen p{cr};
    p.box(-5,-9,10,9,pixel::ink);p.box(-4,-7,8,6,id==-1?0x613b30:0x662945);
    p.box(-6,-16,12,9,pixel::ink);p.box(-4,-18,8,4,pixel::ink);
    p.box(-4,-14,9,6,id==-1?0xe69550:0xf3d487);
    p.box(-1,-12,1,2,pixel::ink);p.box(3,-12,1,2,pixel::ink);
    if(id==-1){p.box(-5,-16,10,2,0xc5ac91);p.box(-3,-9,8,3,0xffe1bd);}
    else p.box(-6,-15,12,2,0xbc3554);
    cairo_restore(cr);
}
static void cgNine(cairo_t* cr,float x,float y,float s,float t){
    for(int i=0;i<HERO_COUNT;i++)
        cgFigure(cr,i,x+i*34*s,y+(i%2)*6,4,1,.94f);
}
static void renderCGPixels(cairo_t* cr, double time) {
    float t = g.cgT; (void)t;
    switch (g.cgId) {
        case CG_BRIDGE: {
            cgGradient(cr, 0x07182A, 0x02070E, 0x3A7AA0, 640, 420, 520, 0.18f);
            for (int i = 0; i < 50; i++) { float x = fmodf(i * 97.3f, 1280.0f), y = fmodf(i * 41.7f, 250.0f); rect(cr, x, y, 2, 2, 0xC8D8F0, 0.20f + (i % 3) * 0.12f); }
            vbands(cr, 0, 468, 1280, 252, 0x0A2234, 0x02080E, 18);
            for (int i = 0; i < 26; i++) rect(cr, (i * 137) % 1240, 486 + (i * 17) % 200, 46 + (i % 4) * 22, 2, i % 3 ? 0x4A8AA8 : 0xFFC478, 0.10f + (i % 4) * 0.03f);
            rect(cr, 0, 430, 1280, 34, 0x2A3C50, 1.0f); rect(cr, 0, 430, 1280, 5, 0x8AA2B8, 0.45f);
            for (int i = 0; i < 4; i++) ell(cr, 120 + i * 360, 466, 130, 104, 0x030A12, 1.0f);
            rect(cr, 0, 400, 1280, 38, 0x3A4E64, 1.0f); rect(cr, 0, 400, 1280, 4, 0x9CB4C8, 0.38f);
            // 青铜翼龙四尊
            for (int i = 0; i < 4; i++) {
                float x = 110 + i * 360, y = 360;
                rect(cr, x - 28, y + 22, 56, 32, 0x263A3C); tri(cr, x - 40, y + 26, x + 40, y + 26, x, y + 2, 0x3E5A56);
                ell(cr, x, y - 16, 16, 22, 0x3A5C54); ell(cr, x + (i % 2 ? 9 : -9), y - 38, 11, 14, 0x4A6E62);
                tri(cr, x - 12, y - 40, x - 78, y - 82, x - 26, y - 14, 0x2E5048, 0.95f);
                tri(cr, x + 12, y - 40, x + 82, y - 82, x + 26, y - 14, 0x2E5048, 0.95f);
                circ(cr, x + (i % 2 ? 8 : -8), y - 36, 3.0f, 0xFFD870, 0.9f); line(cr, x - 8, y - 8, x + 26, y - 20, 0x243A36, 2.4f, 0.7f);
            }
            // 暖灯与浓雾
            glow_radial(cr, 640, 330, 130, 0xFFC478, 0.42f); rect(cr, 634, 344, 12, 56, 0x111820); rect(cr, 610, 330, 60, 22, 0xFFE8B0, 0.92f);
            for (int i = 0; i < 5; i++) ell(cr, 120 + i * 260 + sinf((float)time * 0.3f + i) * 24, 430 + (i % 2) * 20, 190, 34, 0xC8E0F0, 0.055f);
            cgFigure(cr,SP_MIAO,850,470,8,-1);
            cgFigure(cr,H_CSJ,470,470,8,1);
            for (int i = 0; i < 72; i++) { float x = fmodf(i * 89.7f - (float)time * 120.0f + 5000.0f, 1440.0f) - 80.0f; float y = fmodf(i * 53.1f + (float)time * 420.0f + 5000.0f, 820.0f) - 50.0f; line(cr, x, y, x - 12, y + 34, i % 4 ? 0x9CC4F0 : 0xD8ECFF, 2.0f, 0.18f + (i % 3) * 0.06f); }

            break;
        }
        case CG_CUNYU: {
            cgGradient(cr, 0x1A1410, 0x060403, 0xFFB860, 420, 420, 360, 0.18f);
            // 石室与刀架
            for (int i = 0; i < 7; i++) rect(cr, 40 + i * 178, 0, 46, 560, i % 2 ? 0x1E1812 : 0x17130E, 0.72f);
            rect(cr, 0, 540, 1280, 180, 0x1C1510, 1.0f); for (int i = 0; i < 8; i++) line(cr, i * 180, 540, i * 150 - 80, 720, 0x0C0906, 2.0f, 0.6f);
            // 柜台与煤油灯
            rect(cr, 90, 430, 350, 150, 0x2A1C12, 0.96f); rect(cr, 90, 430, 350, 10, 0x7A5A38, 0.55f);
            glow_radial(cr, 240, 360, 110, 0xFFC070, 0.38f); rect(cr, 228, 330, 24, 46, 0xFFD890, 0.85f); rect(cr, 218, 322, 44, 14, 0x5A3C20, 0.95f);
            // 墙上空刀钩
            rect(cr, 780, 230, 14, 14, 0x2A2C30, 0.9f); rect(cr, 920, 230, 14, 14, 0x2A2C30, 0.9f);
            // 老人剪影
            cgFigure(cr,-1,280,500,8,1);
            // 李佳铮与出鞘村雨
            cgFigure(cr,H_LJZ,700,545,12,1);
            glow_radial(cr, 860, 370, 190, 0xBFEAFF, 0.42f);
            line(cr, 630, 366, 1080, 350, 0xE8F6FF, 5.0f, 0.96f); line(cr, 630, 370, 1080, 354, 0x9FE0FF, 11.0f, 0.20f); line(cr, 760, 362, 1080, 352, 0xFFFFFF, 2.0f, 0.9f);
            for (int i = 0; i < 5; i++) { float y = 382 + i * 18; line(cr, 700 + i * 14, y, 1010 + i * 8, y - 10, 0xB8ECFF, 1.4f, 0.26f - i * 0.035f); }

            break;
        }
        case CG_MARKET: {
            cgGradient(cr, 0x0E1C18, 0x030806, 0xD8C878, 640, 320, 420, 0.16f);
            for (int i = 0; i < 26; i++) { float x = 20 + i * 49; float h = 60 + (i * 37) % 130; tri(cr, x - 18, 0, x + 18, 0, x + ((i % 3) - 1) * 14, h, i % 3 ? 0x1A2A26 : 0x263C34, 0.95f); }
            // 三层石台与环形包厢
            for (int t = 0; t < 3; t++) { float y = 360 + t * 96; rect(cr, 0, y, 1280, 28, t % 2 ? 0x27322A : 0x1E2822, 0.98f); rect(cr, 0, y, 1280, 4, 0x6A7A5A, 0.32f); rect(cr, 0, y + 28, 1280, 72, 0x080E0C, 0.72f); }
            for (int i = 0; i < 9; i++) { float x = 80 + i * 140; rect(cr, x, 260, 92, 50, 0x141C1A, 0.95f); rect_o(cr, x, 260, 92, 50, 0x4A5A4A, 1.4f, 0.5f); glow_radial(cr, x + 46, 300, 34, i % 2 ? 0xFFC060 : 0x8AE0B0, 0.24f); }
            // 主钟乳殿圆台与面具拍卖师
            ell(cr, 640, 468, 230, 72, 0x1A2420, 0.98f); ell_o(cr, 640, 468, 230, 72, 0xD8C878, 3.0f, 0.45f);
            cgFigure(cr,-2,540,442,8,1);
            // 血清推车与水晶管
            rect(cr, 590, 400, 100, 52, 0x141A1C, 0.98f); rect(cr, 608, 372, 64, 34, 0xD8ECF4, 0.28f); rect_o(cr, 608, 372, 64, 34, 0xFFFFFF, 2.0f, 0.55f);
            rect(cr, 632, 374, 16, 30, 0x6AC8FF, 0.85f); rect(cr, 636, 377, 8, 24, 0xE8FAFF, 0.8f); glow_radial(cr, 640, 388, 86, 0x6AC8FF, 0.36f);
            // 聚光灯与尘埃
            poly(cr, (const float[]){ 602, 0, 678, 0, 760, 430, 520, 430 }, 4, 0xD8F0FF, 0.075f);
            for (int i = 0; i < 70; i++) { float x = (i * 79.3f + (float)time * (i % 3) * 8.0f) - floorf((i * 79.3f + (float)time * (i % 3) * 8.0f) / 1280.0f) * 1280.0f; float y = 100 + fmodf(i * 47.1f, 500.0f); rect(cr, x, y, 2, 2, i % 3 ? 0xD8E8D0 : 0xFFD078, 0.16f + (i % 4) * 0.08f); }

            break;
        }
        case CG_ALLEY: {
            cgGradient(cr, 0x26384A, 0x0A121A, 0x8AC8E8, 640, 360, 420, 0.16f);
            poly(cr, (const float[]){ 0, 0, 360, 150, 360, 570, 0, 720 }, 4, 0x1A2734, 1.0f);
            poly(cr, (const float[]){ 1280, 0, 920, 150, 920, 570, 1280, 720 }, 4, 0x141F2A, 1.0f);
            for (int i = 0; i < 7; i++) { line(cr, 0, 60 + i * 92, 350, 170 + i * 62, 0x0B1118, 3.0f, 0.55f); line(cr, 1280, 50 + i * 92, 930, 170 + i * 62, 0x090E14, 3.0f, 0.55f); }
            poly(cr, (const float[]){ 360, 150, 920, 150, 840, 560, 440, 560 }, 4, 0x3A586C, 0.24f);
            vbands(cr, 0, 540, 1280, 180, 0x1C2A36, 0x070C12, 14);
            for (int i = 0; i < 7; i++) { ell(cr, 200 + i * 150, 635 + (i % 2) * 30, 80, 15, 0x4A687C, 0.28f); ell(cr, 206 + i * 150, 631 + (i % 2) * 30, 48, 7, 0x9CC8E8, 0.18f); }
            // 离垢净土球形气墙
            glow_radial(cr, 640, 390, 252, 0x8AE8F0, 0.20f);
            ell_o(cr, 640, 390, 250, 240, 0xB8F4FF, 4.0f, 0.62f); ell_o(cr, 640, 390, 232, 222, 0xFFFFFF, 1.4f, 0.34f); ell_o(cr, 640, 390, 270, 260, 0x8AE8F0, 2.0f, 0.22f);
            for (int i = 0; i < 10; i++) { float a = i * 0.628f; line(cr, 640 + cosf(a) * 242, 390 + sinf(a) * 232, 640 + cosf(a) * 262, 390 + sinf(a) * 252, 0xD8FAFF, 2.0f, 0.38f); }
            // 雨滴被排开的弧形水帘
            for (int i = 0; i < 24; i++) { float a = -2.8f + i * 0.24f; line(cr, 640 + cosf(a) * 270, 390 + sinf(a) * 260, 640 + cosf(a) * 292, 390 + sinf(a) * 282, 0xB8E8F8, 2.0f, 0.28f); }
            cgFigure(cr,H_LPY,640,540,12,1);
            // 黑色篮球与折线轨迹
            glow_radial(cr, 856, 332, 50, 0x8AE8F0, 0.35f); circ(cr, 856, 332, 26, 0x080A0E, 0.98f); circ_o(cr, 856, 332, 26, 0x7DE3D8, 2.2f, 0.7f);
            for (int i = 0; i < 3; i++) { float a = (float)time * 2.0f + i * 2.1f; line(cr, 856 + cosf(a) * 48, 332 + sinf(a) * 30, 856 + cosf(a + 1.4f) * 86, 332 + sinf(a + 1.4f) * 48, i % 2 ? 0xD8F8FF : 0x8AE8F0, 3.0f, 0.30f); }
            // 倒地的外围队员
            for (int i = 0; i < 4; i++) { float x = 190 + i * 64, y = 610 - (i % 2) * 22; rect(cr, x, y, 56, 14, 0x0A0E14, 0.85f); ell(cr, x + 58, y + 4, 9, 8, 0x141820, 0.85f); }
            for (int i = 0; i < 78; i++) { float x = fmodf(i * 83.7f - (float)time * 160.0f + 5000.0f, 1440.0f) - 80.0f; float y = fmodf(i * 57.3f + (float)time * 460.0f + 5000.0f, 820.0f) - 50.0f; line(cr, x, y, x - 10, y + 28, i % 4 ? 0x9CC4F0 : 0xD8ECFF, 1.8f, 0.20f + (i % 3) * 0.06f); }

            break;
        }
        case CG_TOWERS: {
            cgGradient(cr, 0x0C162A, 0x040811, 0x5A9AD0, 640, 500, 560, 0.14f);
            for (int i = 0; i < 70; i++) { float x = fmodf(i * 173.3f, 1280.0f), y = fmodf(i * 67.1f, 310.0f); rect(cr, x, y, 2, 2, 0xD8E8FF, 0.18f + (i % 4) * 0.10f); }
            // 阿尔卑斯远山
            for (int i = 0; i < 6; i++) tri(cr, -100 + i * 250, 550, 180 + i * 220, 300 + (i % 2) * 70, 500 + i * 180, 550, 0x16283E, 0.86f);
            // 城市天际线
            for (int i = 0; i < 26; i++) { float x = i * 52 + (i % 3) * 12; rect(cr, x, 500 - (i % 5) * 24, 36, 60 + (i % 5) * 24, 0x101C2E, 0.96f); for (int k = 0; k < 5; k++) rect(cr, x + 5 + (k % 2) * 15, 516 - (i % 5) * 24 + k * 12, 7, 4, i % 4 == 0 ? 0xFFCA70 : 0x5A90B8, 0.45f); }
            // 白塔
            rect(cr, 520, 120, 150, 400, 0xDFF0FF, 0.98f); rect(cr, 548, 80, 94, 44, 0xF4FAFF, 0.98f); rect(cr, 590, 30, 10, 52, 0xDFF0FF, 0.96f);
            for (int i = 0; i < 20; i++) rect(cr, 530, 144 + i * 18, 130, 3, 0x8FC0E8, 0.55f);
            for (int i = 0; i < 8; i++) rect(cr, 538 + (i % 3) * 42, 150 + i * 42, 18, 26, 0xFFFFFF, 0.36f + (i % 2) * 0.16f);
            glow_radial(cr, 595, 300, 260, 0x9FD8FF, 0.28f);
            // 黑塔
            rect(cr, 700, 130, 150, 390, 0x070B12, 0.99f); rect(cr, 728, 92, 94, 42, 0x0A0F16, 0.99f); rect(cr, 770, 42, 10, 52, 0x111822, 0.96f);
            for (int i = 0; i < 12; i++) rect(cr, 712, 160 + i * 28, 22, 5, 0xFF4A5A, 0.28f + 0.22f * sinf(i * 1.7f + (float)time * 1.2f));
            glow_radial(cr, 775, 300, 180, 0x7A4AD0, 0.14f);
            // 空中连廊与灯光
            rect(cr, 670, 230, 32, 26, 0x5A6A80, 0.98f); rect(cr, 670, 230, 32, 5, 0xF0F6FF, 0.55f); glow_radial(cr, 686, 243, 40, 0xC8E8FF, 0.30f);
            for (int i = 0; i < 5; i++) ell(cr, 160 + i * 260 + sinf((float)time * 0.2f + i) * 30, 530 + (i % 2) * 44, 230, 30, 0xB8D0E8, 0.07f);

            break;
        }
        case CG_ATRIUM: {
            cgGradient(cr, 0xF4FAFF, 0x9AB6CC, 0xFFFFFF, 640, 180, 520, 0.36f);
            // 八角中庭透视
            for (int i = 0; i < 8; i++) { float a = i * 0.7854f + 0.3927f; line(cr, 640, 170, 640 + cosf(a) * 700, 170 + sinf(a) * 430, 0x9AB8D0, 4.0f, 0.55f); }
            for (int i = 0; i < 3; i++) ell_o(cr, 640, 250, 500 - i * 90, 270 - i * 50, 0x8AA8C0, 3.0f, 0.45f);
            // 穹顶玻璃外的夜
            ell(cr, 640, 150, 330, 120, 0x1A3450, 0.92f); for (int i = 0; i < 6; i++) line(cr, 640 + (i - 3) * 100, 40, 640 + (i - 3) * 64, 260, 0x8AA8C0, 3.0f, 0.7f);
            // 高大白柱与回廊
            for (int i = 0; i < 6; i++) { float x = 90 + i * 220; rect(cr, x - 22, 90, 44, 440, 0xE8F2FA, 0.95f); rect(cr, x - 10, 90, 12, 440, 0xFFFFFF, 0.65f); }
            rect(cr, 0, 520, 1280, 200, 0xE0EEF8, 0.96f); for (int i = 0; i < 12; i++) line(cr, 0, 540 + i * 16, 1280, 540 + i * 16, 0x8AA8C0, 1.2f, 0.22f);
            // 蓝粉散落
            for (int i = 0; i < 70; i++) { float x = fmodf(i * 97.1f, 1200.0f) + 40, y = 300 + fmodf(i * 37.7f, 310.0f); circ(cr, x, y, 2.0f + (i % 3), i % 2 ? 0x4A9AE8 : 0x9A6AE0, 0.22f); }
            // 红色面巾残影与黑刃碎片
            for (int i = 0; i < 5; i++) { float x = 240 + i * 120, y = 600 - (i % 3) * 24; rect(cr, x, y, 76, 18, 0x0A0E16, 0.86f); ell(cr, x + 80, y + 6, 12, 9, 0x0A0E16, 0.86f); rect(cr, x + 68, y + 4, 18, 8, 0xD82A3A, 0.72f); }
            // 苗恒溪与饕餮
            glow_radial(cr, 870, 360, 240, 0xD8B45A, 0.32f);
            cgFigure(cr,SP_MIAO,820,550,12,-1);
            cairo_save(cr); cairo_translate(cr, 870, 330); cairo_rotate(cr, -0.28f + sinf((float)time * 1.7f) * 0.05f);
            cairo_move_to(cr, -190, 26); cairo_curve_to(cr, -80, -70, -44, 38, 60, -26); cairo_curve_to(cr, 150, -78, 214, -64, 280, -118);
            col(cr, 0xC89A4A, 0.86f); cairo_set_line_width(cr, 16.0f); cairo_stroke(cr);
            cairo_move_to(cr, -190, 26); cairo_curve_to(cr, -80, -70, -44, 38, 60, -26); cairo_curve_to(cr, 150, -78, 214, -64, 280, -118);
            col(cr, 0xFFF2C0, 0.74f); cairo_set_line_width(cr, 4.0f); cairo_stroke(cr);
            cairo_restore(cr);
            line(cr, 620, 598, 1070, 450, 0xFFFFFF, 3.0f, 0.42f);

            break;
        }
        case CG_SKYBRIDGE_STAB: {
            cgGradient(cr, 0x242830, 0x080A0E, 0x8A9AB0, 640, 360, 420, 0.12f);
            rect(cr, 0, 0, 1280, 720, 0x0A0C10, 0.20f);
            // 空室、展示台与两翼落入的防爆闸
            rect(cr, 0, 0, 1280, 110, 0x1A1E24, 0.95f); rect(cr, 0, 596, 1280, 124, 0x15191E, 0.96f);
            for (int i = 0; i < 8; i++) rect(cr, i * 160 + 20, 0, 24, 720, 0x101318, 0.55f);
            rect(cr, 0, 0, 150, 720, 0x0C0F14, 0.96f); rect(cr, 1120, 0, 160, 720, 0x0C0F14, 0.96f);
            glow_radial(cr, 640, 90, 220, 0xD8ECFF, 0.22f);
            rect(cr, 558, 470, 164, 76, 0x1A2028, 0.98f); rect(cr, 576, 434, 128, 42, 0x9AE0FF, 0.10f); rect(cr, 600, 446, 80, 20, 0x2A0C0E, 0.55f);
            // 林力：黑刀贯穿苗恒溪
            cgFigure(cr,SP_LIN,590,489,12,1);
            // 苗恒溪
            cgFigure(cr,SP_MIAO,816,482,12,-1);
            // 黑刀与贯穿血迹
            line(cr, 650, 388, 980, 388, 0x030406, 16.0f, 0.99f); line(cr, 654, 386, 976, 386, 0x8AE8FF, 2.0f, 0.42f);
            glow_radial(cr, 850, 388, 68, 0xFF2A3A, 0.42f);
            ell(cr, 822, 390, 26, 34, 0xB81828, 0.64f); ell(cr, 842, 388, 16, 22, 0xE83040, 0.55f);
            for (int i = 0; i < 7; i++) { float x = 836 + i * 9, y = 410 + i * 18; ell(cr, x, y, 5 - i * 0.4f, 8, 0xA01624, 0.62f); }
            // 才盛杰伸出的手
            cgFigure(cr,H_CSJ,1020,510,12,-1);
            cgFigure(cr,H_LJZ,389,503,8,1,.88f);
            cgFigure(cr,H_QYD,241,502,8,1,.88f);
            // 血珠
            for (int i = 0; i < 3; i++) { float y = 442 + i * 26; ell(cr, 672 + i * 4, y, 4, 6, 0xD82A3A, 0.85f - i * 0.2f); }

            break;
        }
        case CG_MIRROR: {
            cgGradient(cr, 0x0A1218, 0x030506, 0x4A6A68, 640, 360, 420, 0.12f);
            for (int i = 0; i < 14; i++) { float x = 40 + i * 92; tri(cr, x - 26, 0, x + 26, 0, x + ((i % 3) - 1) * 22, 140 + (i % 4) * 34, 0x142224, 0.94f); }
            for (int i = 0; i < 5; i++) { rect(cr, 110 + i * 260, 80, 72, 640, 0x121C1E, 0.9f); rect(cr, 126 + i * 260, 80, 16, 640, 0x263E3A, 0.35f); }
            vbands(cr, 0, 570, 1280, 150, 0x1E2626, 0x080B0C, 12);
            // 镜面几何残影
            for (int i = 0; i < 8; i++) { float a = i * 0.785f; line(cr, 640, 360, 640 + cosf(a) * 560, 360 + sinf(a) * 330, 0xFFD87A, 2.0f, 0.06f + 0.03f * sinf((float)time * 1.2f + i)); }
            for (int i = 0; i < 4; i++) ell_o(cr, 640, 360, 180 + i * 96, 112 + i * 62, 0xFFD87A, 2.0f, 0.14f);
            // 镜像复制出的英雄残影
            for (int i = 0; i < 7; i++) { float x = 130 + i * 170, y = 620 - (i % 3) * 28; cgFigure(cr,i,x,y,8,1,.3f); }
            // 张子牧
            cgFigure(cr,SP_ZHANG,640,556,16,1);
            rect(cr, 600, 420, 80, 58, 0x666A70, 0.68f); // 灰色连帽衫阴影
            glow_radial(cr, 626, 316, 46, 0xFFD87A, 0.56f); glow_radial(cr, 670, 316, 46, 0xFFD87A, 0.56f);
            ell(cr, 622, 314, 15, 8, 0xFFE8A8, 0.92f); ell(cr, 668, 314, 15, 8, 0xFFE8A8, 0.92f);
            ell(cr, 622, 314, 5, 8, 0x1A1206, 0.92f); ell(cr, 668, 314, 5, 8, 0x1A1206, 0.92f);
            // 暗灰短剑
            line(cr, 706, 456, 820, 290, 0x24282E, 12.0f, 0.98f); line(cr, 708, 454, 820, 290, 0xD8DCE0, 2.0f, 0.5f);
            for (int i = 0; i < 80; i++) { float x = fmodf(i * 83.3f, 1260.0f) + 10, y = 160 + fmodf(i * 47.9f, 420.0f); rect(cr, x, y, 2.2f, 2.2f, i % 4 ? 0xD8F0E8 : 0xFFD87A, 0.12f + (i % 4) * 0.06f); }

            break;
        }
        case CG_HELI: {
            cgGradient(cr, 0x0C1626, 0x04060B, 0x4A6A8A, 640, 380, 520, 0.16f);
            for (int i = 0; i < 60; i++) { float x = fmodf(i * 163.1f, 1280.0f), y = fmodf(i * 71.3f, 320.0f); rect(cr, x, y, 2, 2, 0xD8E8FF, 0.16f + (i % 4) * 0.08f); }
            for (int i = 0; i < 5; i++) tri(cr, -120 + i * 290, 500, 180 + i * 260, 260 + (i % 2) * 54, 500 + i * 220, 500, 0x122034, 0.86f);
            // 黑松林
            for (int i = 0; i < 20; i++) { float x = i * 68 - 10, h = 160 + (i * 37) % 120; tri(cr, x - h * 0.32f, 640, x + h * 0.32f, 640, x, 640 - h, i % 2 ? 0x0C1614 : 0x0A120E, 0.96f); rect(cr, x - 6, 620, 12, 44, 0x120E0A, 0.9f); }
            vbands(cr, 0, 620, 1280, 100, 0x2C343C, 0x11161C, 10);
            // 山坡火光
            for (int i = 0; i < 6; i++) { glow_radial(cr, 80 + i * 62, 560 + (i % 2) * 20, 86, 0xFF5A1A, 0.36f); poly(cr, (const float[]){ 50.0f + i * 62.0f, 610.0f, 100.0f + i * 62.0f, 610.0f, 78.0f + i * 62.0f + sinf((float)time * 8.0f + i) * 14.0f, 512.0f - (i % 3) * 30.0f }, 3, i % 2 ? 0xFF8A2A : 0xFFB04A, 0.62f); }
            // H145 直升机
            float hx = 720, hy = 290;
            rect(cr, hx - 130, hy - 38, 250, 88, 0x10151B, 0.98f); poly(cr, (const float[]){ hx + 120, hy - 20, hx + 300, hy - 52, hx + 300, hy + 22, hx + 120, hy + 28 }, 4, 0x12171E, 0.98f);
            rect(cr, hx + 280, hy - 62, 54, 14, 0x1A2028, 0.96f); rect(cr, hx - 188, hy - 18, 38, 60, 0x1A222A, 0.96f);
            // 旋翼
            line(cr, hx - 6, hy - 48, hx - 6, hy - 62, 0x1A2028, 10.0f);
            for (int i = 0; i < 6; i++) { float a = (float)time * 18.0f + i * 1.047f; line(cr, hx - 6 + cosf(a) * 280, hy - 66 + sinf(a) * 24, hx - 6 - cosf(a) * 280, hy - 66 - sinf(a) * 24, i % 2 ? 0xB8C8D8 : 0x4A5664, 5.0f, 0.36f); }
            // 舱窗与探照灯
            rect(cr, hx + 48, hy - 24, 62, 30, 0x3A5268, 0.85f); rect(cr, hx - 92, hy - 24, 48, 28, 0xFFD890, 0.42f);
            glow_radial(cr, hx + 40, hy + 26, 110, 0xFFF0C0, 0.24f); poly(cr, (const float[]){ hx + 42, hy + 22, hx + 100, hy + 22, hx + 250, 620, hx - 130, 620 }, 4, 0xFFF0C0, 0.07f);
            // 起落架与挂在舱外的才盛杰
            line(cr, hx - 120, hy + 86, hx + 150, hy + 86, 0x1A2028, 8.0f); line(cr, hx - 70, hy + 52, hx - 70, hy + 86, 0x1A2028, 5.0f); line(cr, hx + 98, hy + 52, hx + 98, hy + 86, 0x1A2028, 5.0f);
            cgFigure(cr,H_CSJ,hx+174,hy+160,4,-1);
            // 下方张子牧
            cgFigure(cr,SP_ZHANG,760,614,8,1);
            for (int i = 0; i < 120; i++) { float x = fmodf(i * 71.3f - (float)time * 70.0f + 5000.0f, 1440.0f) - 80.0f; float y = fmodf(i * 43.1f + (float)time * 80.0f + 5000.0f, 820.0f) - 50.0f; line(cr, x, y, x - 10, y + 6, 0xE8F4FF, 2.0f, 0.18f + (i % 3) * 0.07f); }

            break;
        }
        case CG_GLACIER: {
            cgGradient(cr, 0x0A1830, 0x163452, 0x4A9AE0, 640, 360, 520, 0.20f);
            for (int i = 0; i < 60; i++) { float x = fmodf(i * 173.1f, 1280.0f), y = fmodf(i * 59.7f, 300.0f); rect(cr, x, y, 2, 2, 0xD8E8FF, 0.16f + (i % 4) * 0.08f); }
            for (int i = 0; i < 5; i++) tri(cr, -160 + i * 320, 560, 130 + i * 270, 210 + (i % 2) * 80, 520 + i * 220, 560, 0x162C48, 0.90f);
            // 千米蓝冰壁
            poly(cr, (const float[]){ 0, 250, 280, 280, 1000, 280, 1280, 200, 1280, 720, 0, 720 }, 6, 0x1C4264, 1.0f);
            for (int i = 0; i < 8; i++) poly(cr, (const float[]){ 0.0f + i * 10.0f, 300.0f + i * 42.0f, 300.0f, 320.0f + i * 42.0f, 980.0f, 320.0f + i * 42.0f, 1280.0f - i * 10.0f, 260.0f + i * 42.0f }, 4, i % 2 ? 0x2A5A82 : 0x173A58, 0.44f);
            // 钛合金巨门与裂口蓝光
            rect(cr, 490, 260, 300, 440, 0x121820, 1.0f); rect(cr, 522, 286, 236, 414, 0x070E18, 1.0f);
            rect(cr, 594, 302, 92, 398, 0x061424, 0.98f); rect(cr, 618, 318, 44, 382, 0x2A6A9A, 0.42f);
            glow_radial(cr, 640, 430, 290, 0x4A9AE0, 0.42f); poly(cr, (const float[]){ 594, 302, 686, 302, 900, 720, 380, 720 }, 4, 0x6AC8FF, 0.10f);
            // 雪坪与蓝冰脊
            vbands(cr, 0, 590, 1280, 130, 0xA8C8DC, 0x3A586C, 14);
            for (int i = 0; i < 6; i++) { float x = 30 + i * 230; poly(cr, (const float[]){ x, 700.0f, x + 54.0f, 610.0f - (i % 2) * 22.0f, x + 132.0f, 700.0f, x + 88.0f, 720.0f }, 4, 0x6A9AB8, 0.72f); poly(cr, (const float[]){ x + 28, 660, x + 54, 618, x + 88, 660 }, 3, 0xCCE8FA, 0.42f); }
            // 张子牧在冰门前
            cgFigure(cr,SP_ZHANG,815,600,12,-1);
            // 九人梯队
            cgNine(cr, 65, 605, 2.25f, (float)time * 0.8f);
            // 暴雪
            for (int i = 0; i < 150; i++) { float x = fmodf(i * 67.3f - (float)time * 160.0f + 5000.0f, 1440.0f) - 80.0f; float y = fmodf(i * 47.1f + (float)time * 92.0f + 5000.0f, 820.0f) - 50.0f; line(cr, x, y, x - 16, y + 6, i % 4 ? 0xE8F4FF : 0xB8DCFF, 2.0f, 0.18f + (i % 4) * 0.06f); }

            break;
        }
        case CG_INDRA: {
            cgGradient(cr, 0x0E1028, 0x04050C, 0x5A4AB0, 640, 160, 540, 0.26f);
            // 雷云涡旋
            for (int i = 0; i < 6; i++) ell(cr, 640 + sinf(i * 2.1f) * 120, 92 + i * 24, 430 - i * 40, 54 - i * 4, i % 2 ? 0x2A2450 : 0x1A1838, 0.65f);
            for (int i = 0; i < 7; i++) { float a = i * 0.9f + (float)time * 0.4f; ell_o(cr, 640, 86, 360 - i * 26, 72 - i * 5, 0x8A7AE0, 2.0f, 0.20f + 0.10f * sinf((float)time * 2 + i)); }
            // 远山
            for (int i = 0; i < 5; i++) tri(cr, -100 + i * 320, 600, 150 + i * 280, 330 + (i % 2) * 60, 480 + i * 240, 600, 0x141E34, 0.92f);
            vbands(cr, 0, 600, 1280, 120, 0x263A54, 0x0E1828, 12);
            // 雷电
            for (int i = 0; i < 4; i++) { float tx = 240 + i * 230 + sinf(i * 1.7f) * 40; fxLightning(cr, 640, 110, tx, 620, i * 13.7f + 3.0f, (float)time, i % 2 ? 0x9AE8FF : 0xE8FAFF, 6.0f, 0.65f); fxLightning(cr, 640, 110, tx, 620, i * 17.1f + 7.0f, (float)time, 0x5AB8FF, 16.0f, 0.18f); }
            // 林力与因陀罗
            glow_radial(cr, 640, 410, 260, 0x5AB8FF, 0.34f);
            cgFigure(cr,SP_LIN,640,587,16,-1);
            // 电浆护罩
            ell_o(cr, 640, 400, 250, 260, 0x8AE8FF, 5.0f, 0.52f); ell_o(cr, 640, 400, 224, 234, 0xE8FAFF, 2.0f, 0.30f);
            for (int i = 0; i < 12; i++) { float a = i * 0.523f + (float)time; line(cr, 640 + cosf(a) * 236, 400 + sinf(a) * 246, 640 + cosf(a + 0.35f) * 280, 400 + sinf(a + 0.35f) * 290, i % 2 ? 0x8AE8FF : 0xFFFFFF, 2.4f, 0.36f); }
            // 九人在冰脊后
            for (int i = 0; i < 9; i++) { cgFigure(cr,i,41+i*64,621+(i%2)*9,4,1,.85f); }
            for (int i = 0; i < 140; i++) { float x = fmodf(i * 71.1f - (float)time * 120.0f + 5000.0f, 1440.0f) - 80.0f; float y = fmodf(i * 41.3f + (float)time * 86.0f + 5000.0f, 820.0f) - 50.0f; line(cr, x, y, x - 14, y + 8, i % 4 ? 0xD8ECFF : 0x8AE8FF, 2.0f, 0.16f + (i % 4) * 0.06f); }

            break;
        }
        case CG_WHITE: {
            cgGradient(cr, 0xEAF6FF, 0x8AC8F0, 0xFFFFFF, 640, 360, 620, 0.86f);
            // 能量奇点与放射光
            glow_radial(cr, 640, 350, 460, 0xFFFFFF, 0.98f); for (int i = 0; i < 32; i++) { float a = i * 0.1963f + (float)time * 0.1f; line(cr, 640, 350, 640 + cosf(a) * 900, 350 + sinf(a) * 620, i % 3 ? 0xFFFFFF : 0x9FE8FF, i % 2 ? 6.0f : 2.0f, 0.18f + (i % 4) * 0.08f); }
            for (int i = 0; i < 4; i++) ell_o(cr, 640, 350, 150 + i * 86, 100 + i * 54, i % 2 ? 0xFFFFFF : 0x6AC8FF, 4.0f, 0.28f + 0.08f * sinf((float)time * 1.4f + i));
            // 崩裂的蓝冰与钛合金门碎片
            for (int i = 0; i < 24; i++) { float x = fmodf(i * 173.3f, 1240.0f) + 20, y = fmodf(i * 93.7f, 560.0f) + 60; tri(cr, x, y, x + 20 + (i % 4) * 8, y + 8, x + 8, y + 34 + (i % 3) * 10, i % 2 ? 0x9FD8FF : 0x5A9AC8, 0.28f); }
            // 九个剪影，正带走昏迷的张子牧
            for (int i = 0; i < 9; i++) cgFigure(cr,i,172+i*115,565+((i%2)?12:0),8,1);
            // 被扛着的张子牧
            cgFigure(cr,SP_ZHANG,580,444,8,1);
            // 强光颗粒
            for (int i = 0; i < 100; i++) { float x = fmodf(i * 163.7f, 1280.0f), y = fmodf(i * 71.1f, 720.0f); circ(cr, x, y, 2.0f + (i % 3), 0xFFFFFF, 0.20f + (i % 4) * 0.08f); }

            break;
        }
        default: {
            cgGradient(cr, 0x0A1220, 0x03060C, 0x8FB4D8, 640, 360, 500, 0.14f);

            break;
        }
    }

}

// ============================ 宝箱与装备界面 ============================

static void draw_cg_screen(cairo_t* cr,double time){
    struct Shot {const char *title,*sub,*quote;uint32_t accent;};
    static const Shot shots[]={
        {u8"龙桥 · 冷雾重逢", u8"第二部《光与尘之歌》· 卢布尔雅那", u8"“晚上好，各位。欢迎来到斯洛文尼亚。”", 0x9FD8FF},
        {u8"止水 · 御神刀村雨", u8"喀斯特地底 · 四十二年等待", u8"“心若止水，方能出鞘。无垢空明，绝不背叛握刀之人。”", 0xBFEAFF},
        {u8"喀斯特地底 · 午夜暗拍", u8"拍品019 · 天空与风之王血系次代种古龙血清", u8"“起拍价，两百八十万欧元。”", 0xE8C878},
        {u8"雨巷无尘 · 言灵·离垢净土", u8"铁匠巷 · 李鹏宇", u8"“血清已经进了我血管。至于你们顶楼那张门禁卡——洗干净脖子等着。”", 0x7DE3D8},
        {u8"林氏双子塔 · 光与尘", u8"卢布尔雅那金融新区 · 两百米高空", u8"“那两座塔，是两座进来就出不去的活死人墓。”", 0x9FD8FF},
        {u8"红巾与饕餮", u8"光之塔二十八层 · 纯白中庭", u8"“青铜炼狱·七宗罪之一，饕餮。下一次，我未必刚好在五米之内。”", 0xFFD890},
        {u8"空室与黑刃", u8"林氏双子塔三十五层 · 猎场收网", u8"黑刀从她后背贯入，又从胸口透出。在血珠落地前，世界静止。", 0x9FD8FF},
        {u8"镜瞳 · 死而复生者", u8"黑松庄园地下溶洞 · 张子牧", u8"“你拔出什么刀，镜子里就会伸出同样锋利、甚至更精准的一把刀。”", 0xFFD87A},
        {u8"绝境夺翼", u8"黑松林停机坪 · Airbus H145", u8"“抢飞机，直接飞勃朗峰！——我来挡住他！”", 0x9FE8FF},
        {u8"雪线之下 · 勃朗峰", u8"海拔三千六百米 · 冰川巨门", u8"“按计划，清场。”", 0x6AC8FF},
        {u8"因陀罗之域", u8"林力 · 三合会真正的掌舵人", u8"“在我的因陀罗领域里，空气是我的，风雪是我的，你们脚下这块万年蓝冰，也是我的。”", 0x8AE8FF},
        {u8"源茧 · 白光", u8"午夜零点 · 勃朗峰三百米蓝冰", u8"零点", 0xFFF2C8},
        {u8"狗族", u8"光与尘之歌 · 悼亡的野心家", u8"未完待续。", 0xFFD890},
    };
    const int id=g.cgId>=0&&g.cgId<CG_COUNT?g.cgId:CG_COUNT;
    const auto& frame=shots[id];
    auto* surf=cairo_image_surface_create(CAIRO_FORMAT_RGB24,320,180);
    auto* p=cairo_create(surf);cairo_set_antialias(p,CAIRO_ANTIALIAS_NONE);
    cairo_scale(p,.25,.25);renderCGPixels(p,time);cairo_destroy(p);
    pixel::blit(cr,surf,0,0,1280,720);cairo_surface_destroy(surf);
    pixel::shade(cr,0,353,1280,367,0,.99f);
    float x=76-38*expf(-6*g.cgT);
    draw_text(cr,frame.sub,x,480,18,frame.accent,1,600,0,-1,-1,true);
    draw_text(cr,frame.title,x,506,41,pixel::paper,1,800,0,-1,-1,true);
    line(cr,x,581,x+1090,581,frame.accent,1,.5f);
    pixel::kite(cr,x-12,581,6,frame.accent);
    draw_text(cr,frame.quote,x,602,23,0xeff6f7,1,500,0,1060,32,true);
    pixel::advance(cr,time,frame.accent);push_hit(0,0,1280,720,HA_CG_NEXT);
}

static void drawAccessoryIcon(cairo_t* cr, int id, float cx, float cy, float r, float time) {
    if (id < 0 || id >= ACC_COUNT) return;
    uint32_t c = ACCESSORIES[id].color; uint32_t hi = lighter(c, 0.45f);
    glow_radial(cr, cx, cy, r * 1.7f, c, 0.30f + 0.06f * sinf(time * 2.0f + id));
    // 工附纪念物：与场景像素风格一致，格子尺寸跟随图标半径。
    if(id==ACC_SHEATH||id==ACC_GUARD||id==ACC_FEATHER||id==ACC_MIRROR||id==ACC_THUNDER){
        cairo_save(cr);cairo_translate(cr,cx,cy);cairo_scale(cr,r/20,r/20);
        if(id==ACC_SHEATH){
            for(int j=-5;j<5;j++){
                rect(cr,2*j,-2*j,6,6,0x203864);
                rect(cr,2*j,-2*j,3,3,j%3?c:pixel::gold);
            }
            rect(cr,5,-10,7,2,pixel::gold);rect(cr,10,-8,5,3,pixel::gold);
        }else if(id==ACC_FEATHER){
            for(int j=-6;j<=5;j++){
                float v=7-std::abs(j);
                rect(cr,j*2-v,-2*j,2*v,3,j%3?c:hi);
                rect(cr,2*j-1,-2*j,2,2,0xfffbea);
            }
        }else if(id==ACC_THUNDER){
            pixel::Pen pen{cr};
            pen.fill(c,{-2,-15,10,-15,1,-2,10,-2,-9,16,-3,3,-12,3});
            pen.fill(hi,{0,-14,5,-14,-5,0,-9,0});
        }else{
            pixel::kite(cr,0,0,16,c);
            pixel::kite(cr,0,0,12,0x15243b);
            if(id==ACC_MIRROR){pixel::kite(cr,0,0,9,hi);rect(cr,-3,0,6,3,0xffffff);}
            else{rect(cr,-7,-4,14,3,c);rect(cr,-2,-1,4,10,hi);rect(cr,-4,-9,8,4,c);}
        }
        cairo_restore(cr);return;
    }
    if(id==ACC_EARPIECE||id==ACC_BRACER||id==ACC_EMBER||id==ACC_BELL){
        static const char* const headset[] = {
            "....+++++....","..++#####++..",".+#.......#+.",".#.........#.","#...........#",
            "#...........#","##+.......+##","#+#.......#+#","#+#.......#+#",".##.......##.",
            "..........#..","......++##...","............."};
        static const char* const bracer[] = {
            ".............",".....++++++..","...++#####...","..+#:::::#...","..#::+++::#..",
            ".+#:+#:+::#..",".#:++::+::#..",".#::::++::#..","..#::++:::#+.","..#::####++..",
            "..#++#+++....","..+++........","............."};
        static const char* const ember[] = {
            ".......+.....","......+#.....","....#.+##....","....##++#..#.","..#.#+++#..#.",
            "..##++@++###.",".##++@@@++##.",".##+@@+@++##.",".##+@++@++##.","..#++@@@++#..",
            "...##+++##...","....#####....","............."};
        static const char* const bell[] = {
            "....rr.rr....","....r.r.r....",".....rrr.....","....r+++r....","...r+#++#r...",
            "..r#+####r...","..r#+####:r..","..r#++###:r..","..##+####::..",".++++++++++:.",
            ".:::::::::::.", ".....##:.....","............."};
        auto glyph = id == ACC_EARPIECE ? headset : id == ACC_BRACER ? bracer : id == ACC_EMBER ? ember : bell;
        float unit = std::max(1.0f, roundf(r / 7.0f));
        for (int y = 0; y < 13; ++y) for (int x = 0; x < 13; ++x) {
            char v = glyph[y][x];
            if (v == '.') continue;
            uint32_t ink = v == 'r' ? 0xE64C41 : v == '@' ? 0xFFF4BD : v == '+' ? hi :
                           v == ':' ? mixColor(c, 0x10182C, 0.6f) : c;
            rect(cr, roundf(cx + (x - 6.5f) * unit), roundf(cy + (y - 6.5f) * unit), unit, unit, ink, 1);
        }
        return;
    }
    int shape = id % 5;
    if (shape == 0) { // 怀表/徽章
        circ(cr, cx, cy, r * 0.72f, 0x111824, 0.96f); circ_o(cr, cx, cy, r * 0.72f, c, 3.0f, 0.96f); circ(cr, cx, cy, r * 0.46f, 0x0B1018, 0.9f);
        line(cr, cx, cy, cx, cy - r * 0.36f, hi, 2.4f, 0.95f); line(cr, cx, cy, cx + r * 0.28f, cy + r * 0.10f, 0xF2FAFF, 2.2f, 0.9f); circ(cr, cx, cy, r * 0.10f, hi, 0.95f);
        rect(cr, cx - r * 0.16f, cy - r * 1.02f, r * 0.32f, r * 0.24f, c, 0.95f);
    } else if (shape == 1) { // 吊坠/护符
        line(cr, cx - r * 0.34f, cy - r * 0.86f, cx, cy - r * 0.36f, hi, 2.2f, 0.75f); line(cr, cx + r * 0.34f, cy - r * 0.86f, cx, cy - r * 0.36f, hi, 2.2f, 0.75f);
        poly(cr, (const float[]){ cx, cy - r * 0.54f, cx + r * 0.56f, cy + r * 0.06f, cx, cy + r * 0.78f, cx - r * 0.56f, cy + r * 0.06f }, 4, c, 0.95f);
        poly(cr, (const float[]){ cx, cy - r * 0.36f, cx + r * 0.28f, cy + r * 0.04f, cx, cy + r * 0.52f, cx - r * 0.28f, cy + r * 0.04f }, 4, hi, 0.42f);
        circ(cr, cx, cy + r * 0.10f, r * 0.15f, 0xFFFFFF, 0.78f);
    } else if (shape == 2) { // 晶体/雷核
        poly(cr, (const float[]){ cx, cy - r * 0.9f, cx + r * 0.58f, cy - r * 0.20f, cx + r * 0.32f, cy + r * 0.76f, cx - r * 0.28f, cy + r * 0.82f, cx - r * 0.60f, cy - r * 0.14f }, 5, c, 0.94f);
        line(cr, cx, cy - r * 0.84f, cx, cy + r * 0.74f, hi, 2.4f, 0.72f); line(cr, cx - r * 0.46f, cy - r * 0.10f, cx + r * 0.46f, cy - r * 0.22f, 0xFFFFFF, 1.8f, 0.48f);
        for (int i = 0; i < 4; i++) { float a = i * 1.57f + time * 1.5f; line(cr, cx + cosf(a) * r * 0.72f, cy + sinf(a) * r * 0.5f, cx + cosf(a) * r * 1.05f, cy + sinf(a) * r * 0.76f, hi, 1.8f, 0.55f); }
    } else if (shape == 3) { // 羽毛/气流
        line(cr, cx - r * 0.34f, cy + r * 0.86f, cx + r * 0.22f, cy - r * 0.82f, 0xD8ECF8, 2.6f, 0.92f);
        for (int i = 0; i < 5; i++) { float yy = cy - r * 0.62f + i * r * 0.28f; line(cr, cx + r * 0.06f - i * 3, yy, cx - r * 0.54f + i * 4, yy + r * 0.10f, c, 5.0f, 0.58f); line(cr, cx + r * 0.06f - i * 3, yy, cx + r * 0.58f - i * 3, yy - r * 0.10f, hi, 4.0f, 0.38f); }
    } else { // 护腕/棱镜
        rect(cr, cx - r * 0.62f, cy - r * 0.34f, r * 1.24f, r * 0.68f, c, 0.88f); rect_o(cr, cx - r * 0.62f, cy - r * 0.34f, r * 1.24f, r * 0.68f, hi, 2.4f, 0.86f);
        for (int i = 0; i < 3; i++) line(cr, cx - r * 0.36f + i * r * 0.34f, cy - r * 0.28f, cx - r * 0.16f + i * r * 0.34f, cy + r * 0.28f, 0xFFFFFF, 1.8f, 0.54f);
        circ(cr, cx, cy, r * 0.20f, 0xFFFFFF, 0.82f);
    }
}
static void drawChestGraphic(cairo_t* cr, float cx, float cy, float s, bool open, uint32_t glow, float time) {
    glow_radial(cr, cx, cy - 30 * s, 150 * s, glow, open ? 0.38f : 0.18f + 0.05f * sinf(time * 2.4f));
    ell(cr, cx, cy + 64 * s, 108 * s, 20 * s, 0x030508, 0.52f);
    // 底座
    rect(cr, cx - 92 * s, cy - 4 * s, 184 * s, 76 * s, 0x2A1B12, 0.98f); rect(cr, cx - 88 * s, cy, 176 * s, 66 * s, 0x5A3C24, 0.98f);
    rect(cr, cx - 88 * s, cy, 176 * s, 8 * s, 0x9A7248, 0.55f); rect(cr, cx - 88 * s, cy + 56 * s, 176 * s, 10 * s, 0x24160E, 0.85f);
    for (int i = 0; i < 3; i++) { rect(cr, cx - 88 * s + i * 66 * s, cy, 9 * s, 66 * s, 0xB8924A, 0.88f); rect(cr, cx - 88 * s + i * 66 * s + 2 * s, cy + 2 * s, 2.5f * s, 62 * s, 0xFFE0A0, 0.45f); }
    rect(cr, cx - 16 * s, cy + 20 * s, 32 * s, 28 * s, 0xD8B45A, 0.95f); rect(cr, cx - 6 * s, cy + 31 * s, 12 * s, 10 * s, 0x0A0C10, 0.95f);
    if (!open) {
        poly(cr, (const float[]){ cx - 96 * s, cy - 4 * s, cx - 86 * s, cy - 56 * s, cx - 56 * s, cy - 78 * s, cx + 56 * s, cy - 78 * s, cx + 86 * s, cy - 56 * s, cx + 96 * s, cy - 4 * s }, 6, 0x4A301C, 0.98f);
        poly(cr, (const float[]){ cx - 86 * s, cy - 56 * s, cx - 56 * s, cy - 78 * s, cx + 56 * s, cy - 78 * s, cx + 86 * s, cy - 56 * s, cx + 80 * s, cy - 44 * s, cx - 80 * s, cy - 44 * s }, 6, 0x6A482C, 0.98f);
        for (int i = 0; i < 3; i++) { line(cr, cx - 88 * s + i * 66 * s + 4 * s, cy - 4 * s, cx - 78 * s + i * 62 * s + 14 * s, cy - 68 * s, 0xD8B45A, 4.0f * s, 0.88f); }
    } else {
        // 打开的箱盖与光束
        poly(cr, (const float[]){ cx - 96 * s, cy - 8 * s, cx - 112 * s, cy - 92 * s, cx - 72 * s, cy - 118 * s, cx + 64 * s, cy - 118 * s, cx + 108 * s, cy - 94 * s, cx + 96 * s, cy - 8 * s }, 6, 0x3A2414, 0.90f);
        poly(cr, (const float[]){ cx - 86 * s, cy - 10 * s, cx - 52 * s, cy - 56 * s, cx + 52 * s, cy - 56 * s, cx + 86 * s, cy - 10 * s }, 4, 0x120C08, 0.88f);
        for (int i = 0; i < 7; i++) { float a = -1.3f + i * 0.43f; line(cr, cx, cy - 10 * s, cx + sinf(a) * 150 * s, cy - 10 * s - cosf(a) * 130 * s, i % 2 ? glow : 0xFFF4D8, 4.0f * s, 0.22f + 0.06f * sinf(time * 3 + i)); }
        for (int i = 0; i < 12; i++) { float a = i * 0.523f + time * 0.6f; rect(cr, cx + cosf(a) * 52 * s, cy - 34 * s + sinf(a) * 20 * s, 4 * s, 4 * s, i % 2 ? 0xFFF4D8 : glow, 0.52f); }
    }
}
static void draw_chest_screen(cairo_t* cr, double time) {
    fullscreen_backdrop(cr, g.sceneId, time, 0.66f, 0x060912);
    const auto& st = STAGES[std::max(0, std::min((int)STAGES.size() - 1, g.stageIdx))];
    draw_text(cr, u8"战 后 宝 箱", 640, 30, 38.0f, 0xFFF2D8, 1.0f, 800, 1, -1, -1, true, 0.72f);
    draw_text(cr, st.kicker + u8" · " + st.title, 640, 82, 14.0f, 0xFFD890, 0.94f, 600, 1);
    bool opened = g.chestOpened >= 1; bool claimed = g.chestOpened == 2;
    int tier = g.curBeat ? std::max(1, std::min(4, g.curBeat->chestTier)) : 1;
    uint32_t rarityCol = tier >= 4 ? 0xFFD070 : (tier == 3 ? 0xBFEAFF : (tier == 2 ? 0xC8A8FF : 0x9FD8B8));
    // 左侧宝箱舞台
    ui_panel(cr, 84, 116, 528, 528, 0.88f, rarityCol, 12);
    glow_radial(cr, 348, 350, 170, rarityCol, opened ? 0.26f : 0.12f);
    drawChestGraphic(cr, 348, 370, 1.55f, opened || claimed, rarityCol, (float)time);
    draw_text(cr, claimed ? u8"该宝箱的强化已领取" : (opened ? u8"宝箱已开启" : g.input.last==Device::Pad?u8"按 A 开启宝箱":u8"点击宝箱 / 按 Enter 开启"), 348, 582, 15.0f, opened || claimed ? 0xC8D6E8 : 0xFFE8B0, 0.92f, 600, 1);
    // 右侧奖励面板
    ui_panel(cr, 636, 116, 560, 528, 0.92f, rarityCol, 12);
    if (!opened && !claimed) {
        draw_text(cr, u8"封印的战后馈赠", 916, 168, 25.0f, 0xFFF2D8, 1.0f, 700, 1);
        draw_text(cr, u8"每场关键战斗结束后，三合会据点中遗留的炼金补给箱会出现在战场中央。", 694, 232, 16.0f, 0xDCE6F4, 0.92f, 400, 0, 446.0f, 26.0f);
        draw_text(cr, u8"开启后随机获得一件饰品或一枚天赋球：饰品可装备到三个共享槽位，天赋球永久强化闪避、技能或全队生命。", 694, 318, 16.0f, 0xDCE6F4, 0.92f, 400, 0, 446.0f, 26.0f);
        draw_text(cr, u8"宝箱等级：" + std::to_string(tier) + u8" 阶  ·  越深入原著章节，战利品越强", 916, 430, 16.0f, rarityCol, 0.96f, 600, 1);
        ui_menu_button(cr, 736, 500, 360, 58, u8"开启宝箱", u8"", true, HA_CHEST_OPEN, 0, g.input.last==Device::Pad?"A":"Enter", rarityCol, true, (float)time);
        push_hit(84, 116, 528, 528, HA_CHEST_OPEN);
    } else if (claimed) {
        draw_text(cr, u8"已经领取过的宝箱", 916, 220, 26.0f, 0xDCE6F4, 1.0f, 700, 1);
        draw_text(cr, u8"重复挑战不会再次获得同一份永久强化，避免数值膨胀。", 694, 292, 16.0f, 0xC8D6E8, 0.9f, 400, 0, 446.0f, 26.0f);
        ui_menu_button(cr, 736, 500, 360, 58, u8"继续剧情", u8"", true, HA_CHEST_TAKE, 0, g.input.last==Device::Pad?"A":"Enter", rarityCol, true, (float)time);
    } else if (g.chestRewardKind == 0 && g.chestRewardId >= 0 && g.chestRewardId < ACC_COUNT) {
        const auto& a = ACCESSORIES[g.chestRewardId];
        drawAccessoryIcon(cr, a.id, 720, 236, 60, (float)time);
        draw_text(cr, a.name, 806, 170, 32.0f, 0xFFF4E2, 1.0f, 800, 0, 350.0f, -1, true, 0.6f);
        draw_text(cr, tier >= 4 ? u8"★★★★ 第四阶饰品" : (tier == 3 ? u8"★★★ 第三阶饰品" : (tier == 2 ? u8"★★ 第二阶饰品" : u8"★ 第一阶饰品")), 808, 216, 14.0f, rarityCol, 0.96f, 600);
        draw_text(cr, a.desc, 682, 296, 16.0f, 0xE4ECF6, 0.94f, 400, 0, 468.0f, 25.0f);
        char sb[128]; snprintf(sb, sizeof(sb), u8"伤害 +%d%%    共享生命 +%d%%    移速 +%d%%", (int)roundf(a.atk * 100), (int)roundf(a.hp * 100), (int)roundf(a.speed * 100));
        draw_text(cr, sb, 682, 386, 17.0f, 0xFFE2B0, 0.98f, 700);
        draw_text(cr, u8"所有角色共用 · 三个槽位 · 可随时在「装备与天赋」更换", 682, 416, 12.5f, 0xA8B8CC, 0.9f, 400);
        for (int i = 0; i < 3; i++) {
            char lab[64]; int eq = g.save.equipSlots[i];
            if (eq >= 0) snprintf(lab, sizeof(lab), u8"槽位%d · %s", i + 1, ACCESSORIES[eq].name);
            else snprintf(lab, sizeof(lab), u8"槽位%d · 空", i + 1);
            bool sel = (g.chestEquippedSlot == i || (g.chestEquippedSlot < 0 && eq < 0));
            ui_menu_button(cr, 676 + (i % 2) * 246, 450 + (i / 2) * 60, 232, 48, lab, u8"", sel, HA_CHEST_SLOT, i, "", rarityCol, true, (float)time);
        }
        ui_menu_button(cr, 922, 500, 232, 58, u8"收下并继续", u8"", true, HA_CHEST_TAKE, 0, g.input.last==Device::Pad?"A":"Enter", rarityCol, true, (float)time);
        draw_text(cr, g.input.last==Device::Pad?u8"X / Y / LB 装备到槽位 1 / 2 / 3    A 继续":u8"点击槽位可立刻装备，也可稍后在装备界面更换。", 916, 586, 12.0f, 0x9AAAC0, 0.85f, 400, 1);
    } else if (g.chestRewardKind == 1 && g.chestRewardId >= 0 && g.chestRewardId < TAL_COUNT) {
        const auto& tl = TALENTS[g.chestRewardId]; int lv = talent_lv(g.chestRewardId);
        // 天赋球
        glow_radial(cr, 720, 232, 76, tl.color, 0.42f); circ(cr, 720, 232, 52, 0x0A1018, 0.96f); circ_o(cr, 720, 232, 52, tl.color, 4.0f, 0.95f);
        circ(cr, 720, 232, 34, tl.color, 0.34f); circ(cr, 720, 232, 18, 0xFFFFFF, 0.60f);
        for (int i = 0; i < 6; i++) { float a = i * 1.047f + (float)time * 0.8f; line(cr, 720 + cosf(a) * 58, 232 + sinf(a) * 58, 720 + cosf(a) * 74, 232 + sinf(a) * 74, tl.color, 2.2f, 0.62f); }
        draw_text(cr, tl.name, 806, 170, 32.0f, 0xFFF4E2, 1.0f, 800, 0, 350.0f, -1, true, 0.6f);
        char lvb[64]; snprintf(lvb, sizeof(lvb), u8"天赋球 · 已永久强化至 Lv.%d / %d", lv, tl.maxLv);
        draw_text(cr, lvb, 808, 216, 14.0f, tl.color, 0.96f, 700);
        draw_text(cr, tl.desc, 682, 292, 20.0f, 0xFFF2DC, 0.98f, 700);
        draw_text(cr, tl.perLv, 682, 332, 17.0f, 0xFFD890, 0.96f, 600);
        draw_text(cr, u8"天赋球效果永久生效，跨关卡、跨周目保留；升级幅度刻意保持克制，不会让角色过早超模。", 682, 388, 15.0f, 0xDCE6F4, 0.9f, 400, 0, 468.0f, 24.0f);
        ui_menu_button(cr, 736, 500, 360, 58, u8"收下并继续", u8"", true, HA_CHEST_TAKE, 0, "Enter", tl.color, true, (float)time);
    }
    push_hit(0, 0, 1280, 720, HA_NONE);
    draw_text(cr, u8"战后宝箱 · 三个共享饰品槽 · 天赋永久成长", 640, 672, 12.0f, 0xB8C6D8, 0.8f, 400, 1);
}
static void draw_equip_screen(cairo_t* cr, double time) {
    pixel::scene(cr,SC_KARST_MARKET);
    pixel::shade(cr,0,0,1280,720,.42f,.93f);
    pixel::slash(cr,89,12,331,688,42,pixel::black,.85f);
    pixel::slash(cr,434,90,743,519,36,pixel::black,.73f);
    line(cr,434,90,1177,90,pixel::gold,1,.5f);
    draw_text(cr, u8"装备与天赋", 128, 36, 34.0f, 0xFFF2D8, 1.0f, 800, 0, -1, -1, true, 0.7f);
    draw_text(cr, u8"共享饰品三槽 · 永久天赋成长 · 点击饰品即可装备", 130, 78, 12.5f, 0xD8B070, 0.92f, 500);
    ui_menu_button(cr, 1024, 36, 134, 38, u8"返回", u8"", false, HA_EQUIP_BACK, 0, g.input.last==Device::Pad?"B":"Esc", 0xFFD890, true, (float)time);
    bool pad=g.input.last==Device::Pad;
    std::string learn=g.training?u8"查看饰品":u8"分配天赋   +"+std::to_string(g.save.unspent());
    ui_menu_button(cr,718,36,275,38,learn.c_str(),"",false,HA_TRAIN,0,pad?"Y":key_name(K_S1).c_str(),0x84e8cf,true,time);
    if(g.training){
        draw_text(cr,u8"可用天赋点  "+std::to_string(g.save.unspent())+" / "+std::to_string(g.save.budget()),128,115,24,pixel::gold,1,800);
        draw_text(cr,u8"初始 1 点，每过 3 章再得 1 点。讨伐每获 3 球另得 1 点，最多额外 4 点。",420,120,16,0xbbccdd,1,500);
        for(int i=0;i<TAL_COUNT;i++){
            auto& t=TALENTS[i];int lv=talent_lv(i);
            float y=164+81*i;
            bool focus=g.track==i,can=g.save.unspent()&&lv<t.maxLv;
            ui_panel(cr,128,y,1030,70,.94f,focus?t.color:0x425269,6);
            rect(cr,131,y+5,5,60,t.color,focus?1:.55f);
            draw_text(cr,t.name,160,y+18,23,t.color,1,800);
            draw_text(cr,t.perLv,316,y+23,17,0xe8e8dc,1,600);
            for(int k=0;k<t.maxLv;k++){
                int x=846+k*24;
                rect(cr,x,y+29,19,12,k<lv?t.color:0x344257,1);
                if(k<g.save.talentLv[i])rect(cr,x+7,y+32,5,5,0x142332,1);
            }
            draw_text(cr,std::to_string(lv)+"/"+std::to_string(t.maxLv),1010,y+23,17,t.color,1,700);
            draw_text(cr,lv==t.maxLv?u8"满级":"+1",1090,y+22,18,can?pixel::gold:0x758394,1,800);
            push_hit(128,y,1030,70,HA_INVEST,i);
        }
        draw_text(cr,u8"点击条目或按确认投入。带中心刻印的宝箱天赋永久保留。",130,607,16,0xc6d8e8,1,600);
        draw_text(cr,u8"二级专精    曲以达交叉斩留一层风  ·  才盛杰满速标记  ·  李佳铮接刀强化并减冷却  ·  李鹏宇第三球穿透",130,652,15,0xe4cfaa,1,600);
        draw_text(cr,u8"                   王鸣谦强化灼烧  ·  黄梓轩风刃减速杂兵  ·  樊宗希两击扫描  ·  李昀泽扩大溅射",130,678,15,0xe4cfaa,1,600);
        ui_menu_button(cr,849,592,309,52,u8"收回已分配点数","",false,HA_INVEST,TAL_COUNT,pad?"X":"Backspace",0xe7bd89,true,time);
        return;
    }
    // 左：三个槽位
    draw_text(cr, u8"饰品槽位", 128, 106, 17.0f, 0xFFE2B0, 0.96f, 700);
    for (int i = 0; i < 3; i++) {
        float y = 136 + i * 78; int eq = g.save.equipSlots[i]; bool sel = (g.equipSlot == i);
        ui_panel(cr,128,y,300,68,.89f,sel?pixel::gold:0x7791a5,6);
        if(sel)pixel::slash(cr,128,y,293,68,10,pixel::gold,.14f);
        if (eq >= 0) {
            drawAccessoryIcon(cr, eq, 170, y + 34, 22, (float)time);
            draw_text(cr, ACCESSORIES[eq].name, 204, y + 10, 17.0f, 0xFFF2DC, 0.98f, 700, 0, 210.0f);
            char sb[80]; snprintf(sb, sizeof(sb), u8"攻+%d%% 命+%d%% 速+%d%%", (int)roundf(ACCESSORIES[eq].atk * 100), (int)roundf(ACCESSORIES[eq].hp * 100), (int)roundf(ACCESSORIES[eq].speed * 100));
            draw_text(cr, sb, 204, y + 37, 12.0f, 0xFFD890, 0.9f, 500);
        } else {
            draw_text(cr, u8"空槽位", 152, y + 14, 17.0f, 0x8A9AB0, 0.9f, 600);
            draw_text(cr, u8"从右侧选择一件已收集饰品", 152, y + 38, 11.5f, 0x6A7A90, 0.85f, 400);
        }
        draw_text(cr, i == 0 ? u8"槽 1" : (i == 1 ? u8"槽 2" : u8"槽 3"), 404, y + 22, 12.0f, sel ? 0xFFE2A0 : 0x9AAAC0, 0.9f, 600, 2);
        push_hit(128, y, 300, 68, HA_EQUIP_SLOT, i);
    }
    // 左下：天赋
    draw_text(cr, u8"永久天赋", 128, 390, 17.0f, 0xFFE2B0, 0.96f, 700);
    ui_panel(cr, 128, 418, 300, 178, 0.72f, 0x6A7A98, 8);
    for (int i = 0; i < TAL_COUNT; i++) {
        float y = 430 + i * 32; int lv = talent_lv(i);
        draw_text(cr, TALENTS[i].name, 142, y + 2, 13.5f, TALENTS[i].color, 0.96f, 700);
        char lvtx[24]; snprintf(lvtx, sizeof(lvtx), "Lv.%d/%d", lv, TALENTS[i].maxLv);
        draw_text(cr, lvtx, 410, y + 4, 10.5f, 0xB8C8DC, 0.85f, 500, 2);
        for (int k = 0; k < TALENTS[i].maxLv; k++) rect(cr, 250 + k * 12, y + 9, 8, 6, k < lv ? TALENTS[i].color : 0x263244, k < lv ? 0.9f : 0.7f);
    }
    // 右：已收集饰品网格
    int owned[ACC_COUNT]; int n = get_owned_accessories(owned, ACC_COUNT);
    char oh[64]; snprintf(oh, sizeof(oh), u8"已收集饰品  %d / %d  ·  点击装备到槽位 %d", n, ACC_COUNT, g.equipSlot + 1);
    draw_text(cr, oh, 452, 106, 17.0f, 0xFFE2B0, 0.96f, 700);
    for (int i = 0; i < ACC_COUNT; i++) {
        int col = i % 4, row = i / 4; float x = 452 + col * 178, y = 136 + row * 77;
        pixel::slash(cr,x,y,156,69,12,0x091322,i<n?.91f:.36f);
        if (i < n) {
            int id = owned[i]; bool equipped = false; int slotOf = -1;
            for (int s = 0; s < 3; s++) if (g.save.equipSlots[s] == id) { equipped = true; slotOf = s; }
            bool sel = (g.equipSel == i);
            uint32_t co=sel?pixel::gold:equipped?pixel::cyan:ACCESSORIES[id].color;
            pixel::slash(cr,x,y,5,69,12,co,.96f);
            pixel::slash(cr,x+4,y,152,69,12,co,sel?.24f:.08f);
            if(sel)line(cr,x,y+69,x+156,y+69,co,2);
            drawAccessoryIcon(cr, id, x + 34, y + 34, 19, (float)time);
            draw_text(cr, ACCESSORIES[id].name, x + 62, y + 4, 14.0f, 0xFFF2DC, 0.98f, 700, 0, 104.0f);
            char sb[64]; snprintf(sb, sizeof(sb), u8"攻%d%% 命%d%% 速%d%%", (int)roundf(ACCESSORIES[id].atk * 100), (int)roundf(ACCESSORIES[id].hp * 100), (int)roundf(ACCESSORIES[id].speed * 100));
            draw_text(cr, sb, x + 62, y + 27, 11.0f, 0xFFD890, 0.86f, 500, 0, 104.0f);
            draw_text(cr, equipped ? (u8"已装备 · 槽" + std::to_string(slotOf + 1)) : (ACCESSORIES[id].effect ? u8"技能效果" : u8"点击装备"), x + 62, y + 45, 12.0f, equipped ? 0x7DE3D8 : (ACCESSORIES[id].effect ? ACCESSORIES[id].color : 0x7A8AA0), 0.86f, 500, 0, 104.0f);
            push_hit(x, y, 168, 69, HA_EQUIP_ITEM, id);
        } else {
            pixel::kite(cr,x+84,y+34,13,0x7d99af,.5f);
            pixel::kite(cr,x+84,y+34,11,pixel::black);
            pixel::kite(cr,x+84,y+34,4,pixel::gold,.48f);
        }
    }
    if (n > 0) {
        const auto& a = ACCESSORIES[owned[g.equipSel]];
        fill_rrect(cr, 452, 522, 702, 56, 6, 0x152237, 0.95f);
        rect(cr, 452, 527, 3, 46, a.color, 1);
        draw_text(cr, a.name, 468, 527, 14, a.color, 1, 700);
        draw_text(cr, a.effect ? a.effect : a.desc, 468, 550, 15, 0xEBF3FF, 1, 500);
    } else {
        draw_text(cr, u8"完成第一章后，获得第一件工附纪念物。", 452, 540, 15, 0xB3CDE2);
    }
    // 总加成与操作
    float atk = (equip_atk_mul() - 1.0f) * 100.0f, hp = (equip_hp_mul() - 1.0f) * 100.0f, spd = (equip_speed_mul() - 1.0f) * 100.0f;
    char total[160]; snprintf(total, sizeof(total), u8"当前总加成：伤害 +%.0f%%  ·  共享生命 +%.0f%%  ·  移速 +%.0f%%", atk, hp, spd);
    draw_text(cr, total, 452, 584, 15.0f, 0xFFE2B0, 0.96f, 700);
    ui_menu_button(cr, 452, 614, 230, 46, u8"卸下当前槽位", u8"", false, HA_EQUIP_UNEQUIP, 0, g.input.last==Device::Pad?"X":"⌫", 0xFFB07A, g.save.equipSlots[g.equipSlot] >= 0, (float)time);
    draw_text(cr, u8"← → 切换槽位 · ↑ ↓ 选择饰品 · Enter 装备 · Esc 返回", 1154, 672, 11.5f, 0x9AAAC0, 0.82f, 400, 2);
    if (g.equipMsgT > 0.0f && !g.equipMsg.empty()) draw_text(cr, g.equipMsg, 700, 632, 14.0f, 0x9FE4D8, std::min(1.0f, g.equipMsgT * 1.5f), 600);
    push_hit(0, 0, 1280, 720, HA_NONE);
}

void render_design(cairo_t* cr, double time) {
    g.hits.clear();
    register_fonts();
    if (!g_bg[0]) build_all_bg();
    // 背景底色（防止任何缝隙）
    cairo_set_source_rgb(cr, 0.015f, 0.022f, 0.04f); cairo_paint(cr);
    double rp0 = rp_now();
    #ifdef GOUZU_RAID
    if(raid::active){raid::draw(cr);return;}
#endif
    if(g.editMode){draw_bindings(cr);return;}
    bool pausedDialogue=g.state==GS_PAUSE && g.pauseFrom==GS_DIALOGUE;
    if(g.state==GS_DIALOGUE||pausedDialogue){
        auto* frame=cairo_image_surface_create(CAIRO_FORMAT_RGB24,480,270);
        auto* layer=cairo_create(frame);cairo_set_antialias(layer,CAIRO_ANTIALIAS_NONE);
        cairo_translate(layer,0,-48);renderDialoguePixels(layer);cairo_destroy(layer);
        pixel::blit(cr,frame,0,0,1280,720);cairo_surface_destroy(frame);
        draw_dialogue_box(cr,time);
        if(g.fadeBlack>0)rect(cr,0,0,1280,720,pixel::black,g.fadeBlack);
        if(pausedDialogue){
            rect(cr,0,0,1280,720,pixel::black,.65f);
            ui_panel(cr,403,200,474,288,.99f,pixel::gold);
            binding_button(cr,0,1056,24,180,g.input.connected?u8"SELECT · 键位":u8"键位设置");
            draw_text(cr,u8"对话暂停",640,230,30,pixel::paper,1,800,1);
            for(int i=0;i<2;i++)ui_menu_button(cr,453,298+i*74,374,55,
                i?u8"返回标题":u8"继续对话","",g.pauseIdx==i,i?HA_BACK_TITLE:HA_RESUME,0,"",pixel::gold,true,time);
        }else{
            push_hit(0,0,1280,720,HA_DIALOGUE_ADVANCE);
            ui_panel(cr,1176,22,73,55,.9f,pixel::gold);
            for(int x:{1201,1217})rect(cr,x,38,8,22,pixel::paper);
            push_hit(1164,10,98,80,HA_PAUSE);
        }
        return;
    }
    if (g.state == GS_CG) { draw_cg_screen(cr, time); g_rprof[0] = (rp_now() - rp0) * 1000.0; return; }
    if (g.state == GS_CHEST) { draw_chest_screen(cr, time); g_rprof[0] = (rp_now() - rp0) * 1000.0; return; }
    if (g.state == GS_EQUIP) { draw_equip_screen(cr, time); g_rprof[0] = (rp_now() - rp0) * 1000.0; return; }
    if (g.state == GS_TITLE) { render_title_scene(cr); binding_button(cr,0,1056,24,180,g.input.connected?u8"SELECT · 键位":u8"键位设置"); g_rprof[0] = (rp_now() - rp0) * 1000.0; return; }
    if (g.state == GS_CHAPTERS) { draw_chapters_screen(cr, time); g_rprof[0] = (rp_now() - rp0) * 1000.0; return; }
    if (g.state == GS_HELP) { draw_help_screen(cr, time); g_rprof[0] = (rp_now() - rp0) * 1000.0; return; }
    if (g.state == GS_ENDING) { draw_ending_screen(cr, time); g_rprof[0] = (rp_now() - rp0) * 1000.0; return; }
    if (g.state == GS_CREDITS) { draw_credits_screen(cr, time); g_rprof[0] = (rp_now() - rp0) * 1000.0; return; }
    if(!g_sceneSurf)g_sceneSurf=cairo_image_surface_create(CAIRO_FORMAT_RGB24,640,360);
    cairo_t* layer=cairo_create(g_sceneSurf);
    cairo_set_antialias(layer,CAIRO_ANTIALIAS_NONE);
    rect(layer,0,0,640,360,pixel::black);
    if(g.state==GS_FX&&g.fxId>=0){
        pixel::scene(layer,g.sceneId,0,0,640,360);
        rect(layer,0,0,640,360,pixel::black,.67f);
        cairo_translate(layer,80,0);
        cairo_rectangle(layer,0,0,480,360);cairo_clip(layer);
        renderFxPixels(layer);
    }else{
        cairo_translate(layer,80,0);renderWorldPixels(layer);
    }
    cairo_destroy(layer);
    pixel::grade(g_sceneSurf);
    auto& hit=g.heroes[std::clamp(g.active,0,int(HERO_COUNT)-1)].touch;
    float scale=g.save.shakeScale();
    pixel::blit(cr,g_sceneSurf,roundf(std::clamp(g.shakeX+hit.face*hit.kick()*3,-4.f,4.f)*scale),
                roundf(std::clamp(g.shakeY-hit.kick()*1.7f,-3.f,3.f)*scale),1280,720);
    double rp1=rp_now(),rp2=rp1;
    g_rprof[1]=(rp1-rp0)*1000;g_rprof[2]=0;

    // 全局闪白 / 受击红（全屏）
    if (g.flashWhite > 0.005f) rect(cr, 0, 0, DESIGN_W, DESIGN_H, 0xFFFFFF, clampf(g.flashWhite, 0.0f, g.state==GS_PLAY?.15f:.86f));
    if (g.flashRed > 0.005f) rect(cr, 0, 0, DESIGN_W, DESIGN_H, 0xFF2A2A, clampf(g.flashRed * 0.72f, 0.0f, 0.5f));
    // 设计层不再叠加全屏暗角混合层：像素场景已有暗角，节省约 13ms/帧
    double rp3 = rp_now(); g_rprof[3] = (rp3 - rp2) * 1000.0;
    // 各状态叠加（已删除右侧常驻侧栏；换人界面仅在需要时弹出）
#ifdef GOUZU_P2P
    if(g.state==GS_PLAY||g.state==GS_GAMEOVER){
        draw_pair_hud(cr);
        return;
    }
#endif
    if (g.state == GS_PLAY) {
        draw_world_tags(cr);
        draw_play_hud(cr, time);

        if (g.redQteActive || g.redQteFxT > 0.0f) drawRedQteOverlay(cr, time);
        if (g.slowmoT > 0.0f) drawSlowmoOverlay(cr, time);
        if (g.rosterOpen) draw_roster_popup(cr, time);
        draw_tutorial_overlay(cr, time);
    } else if (g.state == GS_DIALOGUE) {
        draw_world_tags(cr);
        draw_dialogue_box(cr, time);
    } else if (g.state == GS_FX) {
        draw_fx_overlay(cr, time);
    } else if (g.state == GS_PAUSE) {
        draw_pause_overlay(cr, time);
        binding_button(cr,0,1056,24,180,g.input.connected?u8"SELECT · 键位":u8"键位设置");

    } else if (g.state == GS_GAMEOVER) {
        draw_gameover_overlay(cr, time);
    }
    double rp4 = rp_now(); g_rprof[4] = (rp4 - rp3) * 1000.0;
    double rp5 = rp_now(); g_rprof[5] = (rp5 - rp4) * 1000.0;
    // 对话全屏推进热区（置于最上层）
    if (g.state == GS_DIALOGUE) push_hit(0, 0, DESIGN_W, DESIGN_H, HA_DIALOGUE_ADVANCE);
    // 连续剧情过场：章节收束时只做短暂黑场淡出，不显示结算菜单；切入新场景时再淡入
    if (g.state == GS_CLEAR) {
        draw_clear_overlay(cr, time);
    } else if (g.fadeBlack > 0.004f) {
        rect(cr, 0, 0, DESIGN_W, DESIGN_H, 0x03060C, clampf(g.fadeBlack, 0.0f, 1.0f));
    }
}
void render_game_to_png(const char* path, int w, int h) {
    register_fonts();
    if (!g_bg[0]) build_all_bg();
    cairo_surface_t* surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t* cr = cairo_create(surf);
    cairo_set_source_rgb(cr, 0.015f, 0.022f, 0.04f); cairo_paint(cr);
    cairo_save(cr); cairo_scale(cr, (double)w / DESIGN_W, (double)h / DESIGN_H);
    render_design(cr, g.time);
    cairo_restore(cr);
    cairo_surface_write_to_png(surf, path);
    cairo_destroy(cr); cairo_surface_destroy(surf);
}
bool dump_shots(const char* dir) {
    std::string d(dir);
    std::string cmd = "mkdir -p '" + d + "'"; int rc = system(cmd.c_str()); (void)rc;
    register_fonts(); game_init(); build_all_bg();
    int count = 0;
    auto shot = [&](const char* name) {
        char path[512]; snprintf(path, sizeof(path), "%s/%s", d.c_str(), name);
        g.fadeBlack = 0.0f; // 截图不叠加过场淡入黑幕
        render_game_to_png(path, 1280, 720); count++;
        printf("[shot] %s\n", path);
    };
    auto prepDialogue = [&](int dlgLine) {
        g.dlgLine = std::min(dlgLine, (int)DIALOGUES[g.dlgId].lines.size() - 1);
        g.dlgChars = 9999.0f; g.dlgLineDone = true; g.sceneT = 1.2f; g.time = 2.0;
    };
    // 01 标题
    g.save.unlockedStage = 5; g.save.cleared = false; g.menuIdx = 0; g.state = GS_TITLE; g.time = 2.0; g.sceneId = SC_PROLOGUE;
    shot("01_title.png");
    // 02 序章对话
    game_init(); g.time = 2.0; start_stage(0, false, 0); prepDialogue(2); shot("02_prologue_dialogue.png");
    // 03 序章战斗
    game_init(); g.time = 3.0; start_stage(0, false, 1); g.closeDelay = 0.0f; spawn_wave_now(W_TUTORIAL);
    for (int i = 0; i < 55; i++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
    g.hitstop = 0.0f; g.state = GS_PLAY; g.heroes[g.active].atkCd = 0.0f; g.playerX = 600; g.playerY = 300;
    cast_skill(0); basic_attack(); for (int i = 0; i < 7; i++) update_game(1.0f / 60.0f);
    g.hitstop = 0.0f; shot("03_prologue_combat.png");
    // 04 莱茵蓄势
    game_init(); g.time = 2.5; start_stage(0, false, 6); g.fxT = 3.0f; g.sceneT = 1.0f; shot("04_fx_leiyin.png");
    // 05 莱茵爆发
    g.fxT = 5.6f; shot("05_fx_leiyin_burst.png");
    // 06 俱乐部对话
    game_init(); g.time = 2.0; start_stage(1, false, 0); prepDialogue(2); shot("06_club_dialogue.png");
    // 07 车库对话
    game_init(); g.time = 2.0; start_stage(1, false, 2); prepDialogue(2); shot("07_garage_dialogue.png");
    // 08 炼钢厂外围战斗
    game_init(); g.time = 3.0; start_stage(2, false, 0); g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
    for (int i = 0; i < 45; i++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
    g.hitstop = 0.0f; shot("08_factory_combat.png");
    // 09 激光机关
    game_init(); g.time = 2.0; start_stage(2, false, 2); g.fxT = 4.45f; g.sceneT = 1.0f; shot("09_fx_laser_trap.png");
    // 10 中转大厅尸潮
    game_init(); g.time = 3.0; start_stage(2, false, 5); g.closeDelay = 0.0f; spawn_wave_now(W_HALL_HORDE);
    for (int i = 0; i < 40; i++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
    g.hitstop = 0.0f; shot("10_hall_horde.png");
    // 11 青铜巨门
    game_init(); g.time = 2.0; start_stage(3, false, 0); g.fxT = 4.65f; g.sceneT = 1.0f; shot("11_fx_bronze_gate.png");
    // 12 风火炼狱
    game_init(); g.time = 2.0; start_stage(3, false, 6); g.fxT = 5.6f; g.sceneT = 1.0f; shot("12_fx_wind_fire.png");
    // 13 孤刀断怨
    game_init(); g.time = 2.0; start_stage(3, false, 8); g.fxT = 3.7f; g.sceneT = 1.0f; shot("13_fx_zhang_slash.png");
    // 14 任禹翰 · 王权
    game_init(); g.time = 3.0; start_stage(4, false, 2); g.closeDelay = 0.0f; spawn_boss_phase(BOSS_REN_1); g.bossActive = true;
    for (int i = 0; i < 140; i++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
    g.hitstop = 0.0f; shot("14_boss_ren.png");
    // 15 昆古尼尔
    game_init(); g.time = 2.0; start_stage(4, false, 5); g.fxT = 2.95f; g.sceneT = 1.0f; shot("15_fx_gungnir.png");
    g.fxT = 6.5f; shot("16_fx_gungnir_shatter.png");
    // 17 时间零
    game_init(); g.time = 2.0; start_stage(5, false, 2); g.fxT = 5.2f; g.sceneT = 1.0f; shot("17_fx_time_zero.png");
    // 18 空白
    game_init(); g.time = 2.0; start_stage(5, false, 5); g.fxT = 5.9f; g.sceneT = 1.0f; shot("18_fx_erase.png");
    // 19 晨曦
    game_init(); g.time = 2.0; start_stage(5, false, 7); g.fxT = 4.7f; g.sceneT = 1.0f; shot("19_fx_dawn.png");
    // 20 墓园尾声
    game_init(); g.time = 2.0; start_stage(6, false, 0); prepDialogue(4); shot("20_cemetery_dialogue.png");
    // 21 操作说明
    game_init(); g.state = GS_HELP; g.time = 2.0; shot("21_help.png");
    // 22 暂停
    game_init(); g.time = 3.0; start_stage(2, false, 0); g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
    for (int i = 0; i < 30; i++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
    g.state = GS_PAUSE; g.pauseIdx = 1; g.hitstop = 0.0f; shot("22_pause.png");
    // 23 全员倒下
    game_init(); g.time = 3.0; start_stage(3, false, 3); g.state = GS_GAMEOVER; g.titleT = 600;
    g.curBeat = &STAGES[3].beats[3]; shot("23_gameover.png");
    // 24 尾声
    game_init(); g.save.cleared = true; g.save.unlockedStage = 6; g.state = GS_ENDING; g.titleT = 9200; g.time = 2.0; shot("24_ending.png");
    // 25 制作名单
    game_init(); g.state = GS_CREDITS; g.titleT = 12000; g.time = 2.0; shot("25_credits.png");
    // 26 通关后的八人换人弹窗（李昀泽作为第八人；刘浩翔为独立支援技能）
    game_init(); g.time = 3.0; g.save.cleared = true; g.save.lyzUnlocked = true; g.save.unlockedStage = 6;
    start_stage(2, false, 5); g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; spawn_wave_now(W_HALL_HORDE);
    for (int i = 0; i < 30; i++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
    g.hitstop = 0.0f; g.switchCd = 0.0f; switch_hero(7, true); g.rosterOpen = true; shot("26_roster_eight.png");
    // 27 连携攻击选择界面（停帧 + 下方同伴头像）
    game_init(); g.time = 3.0; g.save.cleared = true; g.save.lyzUnlocked = true; g.save.unlockedStage = 6;
    start_stage(2, false, 0); g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
    for (int i = 0; i < 30; i++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
    g.hitstop = 0.0f; g.switchCd = 0.0f; g.heroes[g.active].cd[1] = 0.0f; g.state = GS_PLAY; cast_skill(1); shot("27_combo_chain.png");
    // 28 刘浩翔青铜守护支援（不切换当前角色）
    game_init(); g.time = 3.0; start_stage(2, false, 0); g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
    for (int i = 0; i < 26; i++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
    g.hitstop = 0.0f; g.state = GS_PLAY; trigger_action(HA_SUMMON_LIU);
    for (int i = 0; i < 12; i++) update_game(1.0f / 60.0f); shot("28_liu_guard.png");
    // 29 章节选择
    game_init(); g.time = 2.0; g.save.unlockedStage = 5; g.state = GS_CHAPTERS; g.chapterIdx = 3; shot("29_chapters.png");
    // 30 专属连携切入演出（曲以达 → 才盛杰 · 双刃疾影）
    game_init(); g.time = 3.0; g.save.cleared = true; g.save.lyzUnlocked = true; g.save.unlockedStage = 6;
    start_stage(2, false, 0); g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
    for (int i = 0; i < 30; i++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
    g.hitstop = 0.0f; if (g.active != H_QYD) { for (int i = 0; i < g.rosterCount; i++) if (g.roster[i] == H_QYD) { g.activeSlot = i; g.active = H_QYD; break; } }
    g.heroes[H_QYD].cd[1] = 0.0f; g.state = GS_PLAY; cast_skill(1);
    { int cand[9]; int cn = combo_collect_candidates(cand, 9); if (cn > 0) trigger_action(HA_COMBO_PICK, cand[0]); }
    g.comboAnimT = g.comboAnimDur * 0.46f; shot("30_combo_cutin.png");
    // 31 技能释放切入（角色技能名横幅 + 速度线 + 斜切刀光）
    game_init(); g.time = 3.0; start_stage(2, false, 0); g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
    for (int i = 0; i < 30; i++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
    g.hitstop = 0.0f; g.state = GS_PLAY; g.castFxHero = g.active; g.castFxSlot = 2; g.castFxT = 0.30f; shot("31_skill_cutin.png");
    // 32 红光必杀蓄力（随机敌人闪耀红光，0.8 秒闪避窗口）
    game_init(); g.time = 3.0; start_stage(2, false, 0); g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
    for (int i = 0; i < 30; i++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
    for (auto& e : g.enemies) e.spawnT = 0.0f;
    g.hitstop = 0.0f; g.state = GS_PLAY; g.redQteActive = true; g.redQteT = 0.45f; g.redQteChargeT = 0.35f; g.redQteEnemyId = g.enemies.empty() ? -1 : g.enemies[0].id; g.redQteFxT = 0.0f;
    shot("32_red_qte.png");
    // 33 完美闪避慢放：闪避动作高亮与青色拖影
    g.redQteActive = false; g.slowmoT = 0.45f; g.dodgeVX = -600.0f; g.dodgeVY = 0.0f; g.dodgeIFrames = 0.3f; g.state = GS_PLAY; shot("33_slowmo_dodge.png");
    // 34/35 连携换人演出：第一人起手 → 第二人接力（0.3 秒短时停）
    game_init(); g.time = 3.0; start_stage(2, false, 0); g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
    for (int i = 0; i < 26; i++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
    for (int i = 0; i < g.rosterCount; i++) if (g.roster[i] == H_QYD) { g.activeSlot = i; g.active = H_QYD; break; }
    g.state = GS_PLAY; g.heroes[H_QYD].cd[1] = 0.0f; g.comboHandoffT = 0.0f;
    if (g.active == H_QYD && g.rosterCount > 1) cast_skill(1);
    g.comboHandoffT = g.comboHandoffDur * 0.62f; shot("34_combo_handoff_start.png");
    g.comboHandoffT = g.comboHandoffDur * 0.28f; shot("35_combo_handoff_relay.png");
    // 36~46 全十一章俯视方格战场巡礼：同一套 Q 版角色/敌人，各自原著主题布景
    {
        int galScenes[11] = { SC_PROLOGUE, SC_CLUB, SC_GARAGE, SC_FACTORY, SC_TUNNEL, SC_HALL, SC_GATE, SC_FURNACE, SC_ABYSS, SC_DAWN, SC_CEMETERY };
        const char* galSlugs[11] = { "prologue", "club", "garage", "factory", "tunnel", "hall", "gate", "furnace", "abyss", "dawn", "cemetery" };
        int galHeroes[11] = { H_QYD, H_LJZ, H_CSJ, H_WMQ, H_FZX, H_LPY, H_LHX, H_HZX, H_LYZ, H_QYD, H_LJZ };
        for (int si = 0; si < 11; si++) {
            game_init(); g.time = 3.0; start_stage(0, false, 1); g.closeDelay = 0.0f; spawn_wave_now(W_TUTORIAL);
            g.tutorialDone = true; g.tutorialStep = 99;
            for (int k = 0; k < 18; k++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
            g.sceneId = galScenes[si]; g.sceneT = 0.9f + si * 0.37f; g.time = 3.0 + si * 0.21f;
            configure_scene_arena(g.sceneId); // 应用本章动态战场尺寸与障碍/补给布置
            g.state = GS_PLAY; g.hitstop = 0.0f; g.redQteActive = false; g.slowmoT = 0.0f;
            g.rosterCount = 1; g.roster[0] = galHeroes[si]; g.activeSlot = 0; g.active = galHeroes[si];
            g.heroLocked = false; g.forcedHero = -1; g.comboHandoffT = 0.0f;
            g.sharedMaxHp = 180.0f; g.sharedHp = 156.0f; g.heroes[g.active].hp = HEROES[g.active].maxHp;
            float aw = g.arenaR - g.arenaL, ah = g.arenaB - g.arenaT;
            g.playerX = g.arenaL + aw * 0.27f; g.playerY = g.arenaT + ah * 0.60f; g.playerVX = g.playerVY = 0.0f; g.playerFacing = 1; g.playerMoving = false; g.dodging = false;
            int kk = 0;
            for (auto& e : g.enemies) { if (!e.alive) continue; e.spawnT = 0.0f; e.x = clampf(g.arenaL + aw * (0.62f + (kk % 2) * 0.12f), g.arenaL + 20.0f, g.arenaR - 20.0f); e.y = clampf(g.arenaT + ah * (0.26f + kk * 0.17f), g.arenaT + 20.0f, g.arenaB - 24.0f); e.hp = e.maxHp; kk++; if (kk >= 4) break; }
            char nm[80]; snprintf(nm, sizeof(nm), "36_arena_%02d_%s.png", si + 1, galSlugs[si]);
            shot(nm);
        }
    }
    // 47 清场后自行前往撤离点（炼钢厂动态小战场 + 管道/木箱掩体 + 出口）
    game_init(); g.time = 3.0; start_stage(2, false, 0); g.tutorialDone = true; g.state = GS_PLAY;
    g.enemies.clear(); g.exitMode = 1; g.beatClearPending = true; g.exitGateActive = true; g.exitGateOpen = true;
    g.exitGateX = g.arenaR - 22.0f; g.exitGateY = (g.arenaT + g.arenaB) * 0.5f + 12.0f;
    g.playerX = g.exitGateX - 46.0f; g.playerY = g.exitGateY + 4.0f; g.playerFacing = 1;
    g.interactPrompt = true; g.interactPromptKind = 2; g.exitGateT = 0.4f; g.redQteActive = false; g.slowmoT = 0.0f;
    g.sharedHp = g.sharedMaxHp * 0.72f; shot("47_factory_exit_advance.png");
    // 48 中转大厅控制台互动解锁出口
    game_init(); g.time = 3.0; start_stage(2, false, 5); g.tutorialDone = true; g.state = GS_PLAY;
    g.enemies.clear(); g.beatClearPending = true; g.exitGateActive = true; g.exitGateOpen = false; g.exitMode = 2; g.consoleUsed = false;
    g.exitGateX = g.arenaR - 22.0f; g.exitGateY = (g.arenaT + g.arenaB) * 0.5f + 12.0f;
    for (auto& pr : g.props) if (pr.kind == 9) { g.nearConsoleId = pr.id; g.playerX = pr.x + pr.w * 0.5f - 24.0f; g.playerY = pr.y + pr.h * 0.5f + 16.0f; break; }
    g.playerFacing = 1; g.interactPrompt = true; g.interactPromptKind = 1; g.redQteActive = false; g.slowmoT = 0.0f;
    g.sharedHp = g.sharedMaxHp * 0.64f; shot("48_hall_console_interact.png");
    game_init();control_action(0);control_action(1);shot("49_keys.png");
    control_action(2);control_action(14);shot("50_layout.png");control_action(4);
    start_stage(0,false,1);g.closeDelay=0;spawn_wave_now(W_TUTORIAL);
    g.tutorialStep=5;g.stamina=48;for(auto& e:g.enemies)e.spawnT=0;shot("51_coach.png");
    game_init();start_stage(MANOR+6,false,1);g.closeDelay=0;spawn_boss_phase(BOSS_LINLI_2);
    g.enemies.back().spawnT=0;g.story.pressure=4;shot("52_cables.png");
    game_init();gamepad_connected(true);gamepad_button(11,true);gamepad_button(11,false);
    shot("53_pad.png");control_action(8);shot("54_mouse.png");control_action(4);
    start_stage(0,false,1);g.closeDelay=0;spawn_wave_now(W_TUTORIAL);
    for(auto& e:g.enemies)e.spawnT=0;
    g.tutorialStep=2;g.save.screenButtons=true;gamepad_axes(0,0,1,-.25f);
    shot("55_pad_aim.png");
    gamepad_axes(0,0,0,0);gamepad_button(8,true);gamepad_button(8,false);
    shot("56_pad_party.png");
#ifdef GOUZU_RAID
    start_title();raid::action(raid::Open);shot("57_raid.png");
    raid::room=std::make_unique<raid::Room>();
    auto& r=*raid::room;r.host=true;r.team={1,2,3,4,5};
    for(int i=1;i<5;i++)r.peers[i].last=raid::nowMs();
    shot("58_room.png");
    r.fight=true;raid::syncPage();r.world.begin(r.team);
    r.world.prepare();shot("59_crown.png");
    r.world.turn=1;r.world.prepare();shot("60_fire.png");
    r.world.warning=0;r.world.assist=2.6f;
    raid::Orders m{};m[0].buttons=raid::chain;r.world.step(m);shot("61_assist.png");
    m[2].buttons=raid::chain;r.world.step(m);
    for(int i=0;i<8;i++)r.world.step({});
    shot("62_chain.png");
    r.world.begin(r.team);r.world.expanded=r.world.detailed=true;g.save.screenButtons=true;
    for(int i=0;i<100;i++)raid::storyStep(r.session,r.world,{});
    shot("63_room_campaign.png");
    m={};m[0]={{-.45f,-1},raid::roll};m[1].buttons=raid::skill;
    raid::storyStep(r.session,r.world,m);
    for(int i=0;i<7;i++)raid::storyStep(r.session,r.world,{});
    shot("64_room_dodge.png");
    for(int i=0;i<320&&r.world.redTarget<0;i++)raid::storyStep(r.session,r.world,{});
    shot("65_room_red.png");
    m={};m[0]={{1,-.3f},raid::roll};
    raid::storyStep(r.session,r.world,m);
    for(int i=0;i<8;i++)raid::storyStep(r.session,r.world,{});
    shot("66_room_counter.png");
    m={};m[0].buttons=m[2].buttons=raid::chain;
    raid::storyStep(r.session,r.world,m);
    for(int i=0;i<11;i++)raid::storyStep(r.session,r.world,{});
    shot("67_room_chain.png");
    for(int hunt=1;hunt<3;hunt++){
        r.session.reset();auto& w=r.world;w.begin(r.team);w.expanded=w.detailed=true;w.hunt=hunt;w.tier=2;
        for(int i=0;i<350&&!w.echo;i++){
            raid::Orders order{};
            if(i==168)order[1].buttons=raid::skill;
            raid::storyStep(r.session,w,order);
        }
        for(int i=0;i<27;i++)raid::storyStep(r.session,w,{});
        shot(hunt==1?"68_mirror.png":"69_thunder.png");
    }
    {
        r.session.reset();auto& w=r.world;w.begin(r.team);
        w.enhanced=w.detailed=w.expanded=true;w.hunt=raid::Mirror;
        for(int i=0;i<124;i++)raid::storyStep(r.session,w,{});
        raid::Orders go{};go[1].buttons=raid::chain;go[2].buttons=raid::ultimate;
        raid::storyStep(r.session,w,go);
        for(int i=0;i<18;i++)raid::storyStep(r.session,w,{});
        w.drop={436,231};w.dropLife=7;
        shot("71_link.png");
        for(int k=0;k<3;k++){
            w.hunt=k;w.cut=32;w.chapter=k?2:3;
            shot(k==0?"72_judgement.png":k==1?"73_glass.png":"74_line.png");
        }
    }
    raid::close();
#endif
    g.state=GS_EQUIP;g.training=true;g.track=TAL_SKILL_DMG;
    g.save.unlockedStage=TOWERS;g.save.trained[3]=3;g.save.trained[1]=2;
    g.save.talentLv[0]=1;
    shot("70_growth.png");
    printf("[shots] %d screenshots written to %s\n", count, d.c_str());
    return true;
}

// ============================ 应用图标（512 传统图标 + 432 自适应前景/背景） ============================

static void icon_write_png(cairo_surface_t* surf, const std::string& path) {
    std::string cmd = "mkdir -p '" + path.substr(0, path.find_last_of('/')) + "'";
    int rc = system(cmd.c_str()); (void)rc;
    cairo_surface_flush(surf);
    cairo_surface_write_to_png(surf, path.c_str());
}

void render_icon_to_png(const char* dir) {
    register_fonts();
    std::string d(dir ? dir : "apk_build/icons");
    for(int layer=0;layer<3;++layer){
        int size=layer?432:512;
        auto s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,size,size);
        auto cr=cairo_create(s);
        cairo_set_antialias(cr,CAIRO_ANTIALIAS_NONE);
        if(layer!=2){
            rect(cr,0,0,size,size,0x204797);
            rect(cr,0,size*.6f,size,size*.4f,0x3484cd);
        }
        if(layer!=1){
            float scale=layer?12.f:22.f;
            cairo_translate(cr,size/2,layer?336:434);cairo_scale(cr,scale,scale);
            pixel::sprite({cr},H_QYD,0,false);
            cairo_identity_matrix(cr);
            if(!layer){
                cairo_scale(cr,4,4);
                pixel::logotype({cr},26,91,0x0c0e26);
                pixel::logotype({cr},24,88,0xffedbe);
            }
        }
        const char* names[]={"/ic_launcher_512.png","/ic_launcher_bg_432.png","/ic_launcher_fg_432.png"};
        icon_write_png(s,d+names[layer]);cairo_destroy(cr);cairo_surface_destroy(s);
    }
    // ---------- 4) 传统 192×192 备用 ----------
    {
        cairo_surface_t* in = cairo_image_surface_create_from_png((d + "/ic_launcher_512.png").c_str());
        if (cairo_surface_status(in) == CAIRO_STATUS_SUCCESS) {
            cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 192, 192);
            cairo_t* cr = cairo_create(out);
            cairo_scale(cr, 192.0 / 512.0, 192.0 / 512.0);
            cairo_set_source_surface(cr, in, 0, 0); cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST); cairo_paint(cr);
            cairo_destroy(cr);
            icon_write_png(out, d + "/ic_launcher_192.png");
            cairo_surface_destroy(out);
        }
        cairo_surface_destroy(in);
    }
    printf("[icon] icons written to %s\n", d.c_str());
}
