// 狗族：工附晨曦 — 原生窗口入口（GTK3 + Cairo），支持自测 / 截图 / Broadway
#include "core.h"
#include <gtk/gtk.h>
#include <gdk/gdkkeysyms.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <string>
#include <algorithm>

#ifdef _WIN32
static int setenv(const char* name, const char* value, int overwrite) { (void)overwrite; return _putenv_s(name, value); }
#endif

static GtkWidget* g_window = nullptr;
static GtkWidget* g_area = nullptr;
static gint64 g_lastTick = 0;
static gboolean g_fullscreen = FALSE;
static bool g_muteHeld = false;

// ============================ 坐标映射 ============================
static void widget_to_design(double wx, double wy, double& dx, double& dy, double& scale) {
    int ww = gtk_widget_get_allocated_width(g_area), hh = gtk_widget_get_allocated_height(g_area);
    if (ww <= 0 || hh <= 0) { scale = 1.0; dx = wx; dy = wy; return; }
    scale = std::min((double)ww / DESIGN_W, (double)hh / DESIGN_H);
    double ox = (ww - DESIGN_W * scale) * 0.5, oy = (hh - DESIGN_H * scale) * 0.5;
    dx = (wx - ox) / scale; dy = (wy - oy) / scale;
}
static bool in_design(double dx, double dy) { return dx >= 0 && dy >= 0 && dx <= DESIGN_W && dy <= DESIGN_H; }

// ============================ 点击 / 虚拟摇杆 ============================
static void dispatch_click(double dx, double dy) {
    // 从后往前（后绘制的 UI 在最上层）
    for (int i = (int)g.hits.size() - 1; i >= 0; i--) {
        const UIHit& h = g.hits[i];
        if (h.circle) {
            double ddx = dx - h.x, ddy = dy - h.y;
            if (ddx * ddx + ddy * ddy <= (double)h.w * (double)h.w) { trigger_action(h.action, h.arg); return; }
        } else {
            if (dx >= h.x && dx <= h.x + h.w && dy >= h.y && dy <= h.y + h.h) { trigger_action(h.action, h.arg); return; }
        }
    }
    // 标题/菜单空白点击不处理
}
static void update_joystick(double dx, double dy) {
    touch_joystick_update((float)dx, (float)dy);
}
static gboolean on_button_press(GtkWidget* widget, GdkEventButton* ev, gpointer data) {
    (void)widget; (void)data;
    if (ev->type != GDK_BUTTON_PRESS) return FALSE;
    double scale = 1.0, dx = 0, dy = 0;
    widget_to_design(ev->x, ev->y, dx, dy, scale);
    g.mouseX = (float)dx; g.mouseY = (float)dy;
    if (!in_design(dx, dy)) return TRUE;
    if (ev->button == 1) {
        // 战斗中的虚拟摇杆区域（左下方）
        if (g.state == GS_PLAY && !g.rosterOpen && !g.comboSelecting && !g.comboAnimating && g.save.screenButtons && dx < 560.0 && dy > 230.0) {
            g.joyActive = true; touch_joystick_begin((float)dx, (float)dy); return TRUE;
        }
        dispatch_click(dx, dy);
    }
    return TRUE;
}
static gboolean on_button_release(GtkWidget* widget, GdkEventButton* ev, gpointer data) {
    (void)widget; (void)ev; (void)data;
    if (g.joyActive) { g.joyActive = false; g.joyHeld = false; g.joyX = 0.0f; g.joyY = 0.0f; }
    return TRUE;
}
static gboolean on_motion(GtkWidget* widget, GdkEventMotion* ev, gpointer data) {
    (void)widget; (void)data;
    double scale = 1.0, dx = 0, dy = 0;
    widget_to_design(ev->x, ev->y, dx, dy, scale);
    g.mouseX = (float)dx; g.mouseY = (float)dy;
    if (g.joyActive && g.state == GS_PLAY) update_joystick(dx, dy);
    return TRUE;
}

// ============================ 键盘 ============================
static void set_key(int k, bool down) {
    if (k < 0 || k >= K_COUNT) return;
    if (down) {
        bool was = g.keyDown[k];
        g.keyDown[k] = true;
        if (!was) g.keyPressed[k] = true;
    } else g.keyDown[k] = false;
}
static void handle_keyval(guint kv, bool down) {
    switch (kv) {
        case GDK_KEY_Left: case GDK_KEY_a: case GDK_KEY_A: set_key(K_LEFT, down); break;
        case GDK_KEY_Right: case GDK_KEY_d: case GDK_KEY_D: set_key(K_RIGHT, down); break;
        case GDK_KEY_Up: case GDK_KEY_w: case GDK_KEY_W: set_key(K_UP, down); break;
        case GDK_KEY_Down: case GDK_KEY_s: case GDK_KEY_S: set_key(K_DOWN, down); break;
        case GDK_KEY_j: case GDK_KEY_J: set_key(K_ATTACK, down); break;
        case GDK_KEY_u: case GDK_KEY_U: set_key(K_S1, down); break;
        case GDK_KEY_i: case GDK_KEY_I: set_key(K_S2, down); break;
        case GDK_KEY_o: case GDK_KEY_O: set_key(K_S3, down); break;
        case GDK_KEY_space: set_key(K_DODGE, down); set_key(K_CONFIRM, down); break;
        case GDK_KEY_Shift_L: case GDK_KEY_Shift_R: set_key(K_DODGE, down); break;
        case GDK_KEY_Return: case GDK_KEY_KP_Enter: set_key(K_CONFIRM, down); break;
        case GDK_KEY_f: case GDK_KEY_F: set_key(K_INTERACT, down); break;
        case GDK_KEY_BackSpace: set_key(K_BACKSPACE, down); break;
        case GDK_KEY_Escape: case GDK_KEY_p: case GDK_KEY_P: set_key(K_CANCEL, down); break;
        case GDK_KEY_b: case GDK_KEY_B: set_key(K_TOGGLE_BTN, down); break;
        case GDK_KEY_Tab: case GDK_KEY_ISO_Left_Tab: set_key(K_TAB, down); break;
        case GDK_KEY_q: case GDK_KEY_Q: set_key(K_QUICK_SWAP, down); break;
        case GDK_KEY_l: case GDK_KEY_L: set_key(K_SUMMON, down); break;
        case GDK_KEY_1: case GDK_KEY_KP_1: set_key(K_SLOT1, down); break;
        case GDK_KEY_2: case GDK_KEY_KP_2: set_key(K_SLOT2, down); break;
        case GDK_KEY_3: case GDK_KEY_KP_3: set_key(K_SLOT3, down); break;
        case GDK_KEY_4: case GDK_KEY_KP_4: set_key(K_SLOT4, down); break;
        case GDK_KEY_5: case GDK_KEY_KP_5: set_key(K_SLOT5, down); break;
        case GDK_KEY_6: case GDK_KEY_KP_6: set_key(K_SLOT6, down); break;
        case GDK_KEY_7: case GDK_KEY_KP_7: set_key(K_SLOT7, down); break;
        case GDK_KEY_8: case GDK_KEY_KP_8: set_key(K_SLOT8, down); break;
        case GDK_KEY_9: case GDK_KEY_KP_9: set_key(K_SLOT9, down); break;
        default: break;
    }
}
static gboolean on_key_press(GtkWidget* widget, GdkEventKey* ev, gpointer data) {
    (void)widget; (void)data;
    if (ev->keyval == GDK_KEY_F11) {
        g_fullscreen = !g_fullscreen;
        if (g_fullscreen) gtk_window_fullscreen(GTK_WINDOW(g_window)); else gtk_window_unfullscreen(GTK_WINDOW(g_window));
        return TRUE;
    }
    if (ev->keyval == GDK_KEY_m || ev->keyval == GDK_KEY_M) {
        if (!g_muteHeld) { audio_toggle_mute(); g_muteHeld = true; }
        return TRUE;
    }
    handle_keyval(ev->keyval, true);
    return TRUE;
}
static gboolean on_key_release(GtkWidget* widget, GdkEventKey* ev, gpointer data) {
    (void)widget; (void)data;
    if (ev->keyval == GDK_KEY_m || ev->keyval == GDK_KEY_M) { g_muteHeld = false; return TRUE; }
    handle_keyval(ev->keyval, false);
    return TRUE;
}

// ============================ 绘制 / 主循环 ============================
static gboolean on_draw(GtkWidget* widget, cairo_t* cr, gpointer data) {
    (void)data;
    int ww = gtk_widget_get_allocated_width(widget), hh = gtk_widget_get_allocated_height(widget);
    cairo_set_source_rgb(cr, 0.008f, 0.012f, 0.025f); cairo_paint(cr);
    if (ww <= 0 || hh <= 0) return TRUE;
    double s = std::min((double)ww / DESIGN_W, (double)hh / DESIGN_H);
    double ox = (ww - DESIGN_W * s) * 0.5, oy = (hh - DESIGN_H * s) * 0.5;
    cairo_save(cr);
    cairo_rectangle(cr, ox, oy, DESIGN_W * s, DESIGN_H * s); cairo_clip(cr);
    cairo_translate(cr, ox, oy); cairo_scale(cr, s, s);
    render_design(cr, g.time);
    cairo_restore(cr);
    // 画框
    cairo_save(cr); cairo_rectangle(cr, ox - 1, oy - 1, DESIGN_W * s + 2, DESIGN_H * s + 2);
    cairo_set_source_rgba(cr, 0.85, 0.66, 0.38, 0.35); cairo_set_line_width(cr, 1.5); cairo_stroke(cr); cairo_restore(cr);
    return TRUE;
}
static gboolean on_tick(gpointer data) {
    (void)data;
    gint64 now = g_get_monotonic_time();
    double dt = (now - g_lastTick) / 1000000.0; g_lastTick = now;
    if (dt <= 0.0 || dt > 0.12) dt = 1.0 / 60.0;
    update_game((float)dt);
    audio_sync_context();
    for (int i = 0; i < K_COUNT; i++) g.keyPressed[i] = false;
    if (g.quitRequested) { gtk_main_quit(); return FALSE; }
    if (g_area) gtk_widget_queue_draw(g_area);
    return TRUE;
}
static gboolean on_delete(GtkWidget* w, GdkEvent* ev, gpointer d) { (void)w; (void)ev; (void)d; g.quitRequested = true; return FALSE; }
static gboolean on_destroy(GtkWidget* w, gpointer d) { (void)w; (void)d; gtk_main_quit(); return FALSE; }

static int run_gui(int argc, char** argv) {
    gtk_init(&argc, &argv);
    register_fonts();
    game_init();
    build_all_bg();
    audio_init();
    audio_sync_context();
    g_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(g_window), u8"狗族：工附晨曦 — 2D 像素动作");
    gtk_window_set_default_size(GTK_WINDOW(g_window), 1280, 720);
    gtk_window_set_resizable(GTK_WINDOW(g_window), TRUE);
    g_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(g_area, 640, 360);
    gtk_widget_set_can_focus(g_area, TRUE);
    gtk_widget_add_events(g_area, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_POINTER_MOTION_MASK | GDK_BUTTON_MOTION_MASK | GDK_KEY_PRESS_MASK | GDK_KEY_RELEASE_MASK);
    gtk_container_add(GTK_CONTAINER(g_window), g_area);
    g_signal_connect(g_window, "delete-event", G_CALLBACK(on_delete), nullptr);
    g_signal_connect(g_window, "destroy", G_CALLBACK(on_destroy), nullptr);
    g_signal_connect(g_window, "key-press-event", G_CALLBACK(on_key_press), nullptr);
    g_signal_connect(g_window, "key-release-event", G_CALLBACK(on_key_release), nullptr);
    g_signal_connect(g_area, "draw", G_CALLBACK(on_draw), nullptr);
    g_signal_connect(g_area, "button-press-event", G_CALLBACK(on_button_press), nullptr);
    g_signal_connect(g_area, "button-release-event", G_CALLBACK(on_button_release), nullptr);
    g_signal_connect(g_area, "motion-notify-event", G_CALLBACK(on_motion), nullptr);
    gtk_widget_set_events(g_window, gtk_widget_get_events(g_window) | GDK_KEY_PRESS_MASK | GDK_KEY_RELEASE_MASK);
    gtk_widget_show_all(g_window);
    gtk_widget_grab_focus(g_area);
    g_lastTick = g_get_monotonic_time();
    g_timeout_add(16, on_tick, nullptr);
    gtk_main();
    audio_shutdown();
    return 0;
}

// ============================ 自测 / 截图 ============================
static int run_selftest() {
    setenv("GOUZU_SAVE", "/dev/null", 1);
    game_init(); g.autoBot = true; g.testMode = true;
    g.save = SaveData();
    printf("== 狗族：工附晨曦 · 自动通关测试 ==\n");
    bool allOk = true;
    for (int stage = 0; stage < (int)STAGES.size(); stage++) {
        start_stage(stage, false, 0);
        g.autoBot = true; g.testMode = true;
        int frames = 0; const int maxFrames = 60 * 60 * 14;
        bool ok = false;
        float stageStart = (float)g.stageClock;
        int lastBeat = -1;
        while (frames < maxFrames) {
            if (g.beatIdx != lastBeat) { lastBeat = g.beatIdx; if (g.state == GS_PLAY || g.state == GS_DIALOGUE || g.state == GS_FX) { /* progress quiet */ } }
            update_game(1.0f / 60.0f);
            frames++;
            if (g.state == GS_GAMEOVER) break;
            if (g.state == GS_CLEAR) { ok = true; break; }
        }
        printf("stage %d [%s] %s  frames=%d  sim=%.1fs  deaths=%d  kills=%d  maxCombo=%d  hpRatio=%.2f\n",
               stage, STAGES[stage].title.c_str(), ok ? "CLEAR" : "FAIL", frames, frames / 60.0f, g.stageDeaths, (int)g.stageKills, g.maxCombo,
               (float)((g.sharedMaxHp > 0.0f) ? g.sharedHp / g.sharedMaxHp : 0.0f));
        if (!ok) {
            printf("  -> state=%d stage=%d beat=%d/%d waveId=%d bossPhase=%d enemies=%d bossActive=%d\n", (int)g.state, g.stageIdx, g.beatIdx, (int)STAGES[stage].beats.size(), g.waveId, g.bossPhaseId, (int)g.enemies.size(), (int)g.bossActive);
            for (int i = 0; i < g.rosterCount; i++) { int id = g.roster[i]; printf("     hero %d hp=%.1f/%.1f\n", id, g.heroes[id].hp, HEROES[id].maxHp); }
            allOk = false; break;
        }
        (void)stageStart;
    }
    printf("%s\n", allOk ? "SELFTEST OK" : "SELFTEST FAILED");
    return allOk ? 0 : 1;
}

static void layout_hits_offscreen() {
    static cairo_surface_t* s = nullptr;
    if (!s) s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 1280, 720);
    cairo_t* cr = cairo_create(s);
    cairo_set_source_rgb(cr, 0, 0, 0); cairo_paint(cr);
    render_design(cr, g.time);
    cairo_destroy(cr);
}
static bool click_action(HitAction act, int arg, bool matchArg = true) {
    for (int i = (int)g.hits.size() - 1; i >= 0; i--) {
        const UIHit& h = g.hits[i];
        if (h.action != act) continue; if (matchArg && h.arg != arg) continue;
        double cx, cy;
        if (h.circle) { cx = h.x; cy = h.y; } else { cx = h.x + h.w * 0.5; cy = h.y + h.h * 0.5; }
        dispatch_click(cx, cy); return true;
    }
    return false;
}
static int run_uitest() {
    setenv("GOUZU_SAVE", "/dev/null", 1);
    int pass = 0, fail = 0;
    auto check = [&](const char* name, bool ok) { if (ok) { pass++; printf("  PASS  %s\n", name); } else { fail++; printf("  FAIL  %s\n", name); } };
    printf("== UI 交互测试 ==\n");
    register_fonts(); build_all_bg();
    // 1. 标题菜单点击开始故事
    game_init(); g.state = GS_TITLE; g.menuIdx = 1; g.time = 1.0; layout_hits_offscreen();
    bool clicked = click_action(HA_MENU_START, 0, false);
    check("title: click 开始故事 starts prologue", clicked && g.stageIdx == 0 && g.state == GS_DIALOGUE);
    // 2. 对话推进
    layout_hits_offscreen();
    int li0 = g.dlgLine; bool hadDlg = click_action(HA_DIALOGUE_ADVANCE, 0, false);
    click_action(HA_DIALOGUE_ADVANCE, 0, false);
    check("dialogue: full-screen click advances lines", hadDlg && (g.dlgLine > li0 || g.dlgLineDone));
    // 3. 战斗 HUD / 剧情锁定 / 简洁换人 / 技能与连携 / 暂停
    g.autoBot = false; g.testMode = false; start_stage(0, false, 1); g.closeDelay = 0.0f; spawn_wave_now(W_TUTORIAL);
    for (int i = 0; i < 8; i++) update_game(1.0f / 60.0f);
    g.state = GS_PLAY; g.switchCd = 0.0f; g.hitstop = 0.0f;
    check("tutorial: prologue first battle shows tutorial and defaults to 曲以达 (not locked)", !g.tutorialDone && !g.heroLocked && g.active == H_QYD);
    layout_hits_offscreen();
    bool ro = click_action(HA_ROSTER_OPEN, 0, false);
    bool defaultNotLocked = ro && g.rosterOpen; // 剧情指定只是默认角色，仍可自由换人
    layout_hits_offscreen();
    float clockBefore = g.stageClock; update_game(0.25f); bool frozen = fabs((double)g.stageClock - clockBefore) < 0.0001;
    layout_hits_offscreen();
    bool sw = click_action(HA_ROSTER_PICK, 1, true);
    check("roster: story default hero is not locked; popup pauses battle, pick card 2 -> 李昀泽", defaultNotLocked && ro && frozen && sw && g.active == H_LYZ && g.activeSlot == 1 && !g.rosterOpen);
    layout_hits_offscreen();
    bool sk = click_action(HA_SKILL, 0, true);
    bool hasSigil = false, hasShape = false;
    for (auto& fx : g.fxs) {
        if (fx.kind == FXK_SIGIL) hasSigil = true;
        if (fx.kind == FXK_SLASH || fx.kind == FXK_WIND_SLASH || fx.kind == FXK_FIRE_SLASH || fx.kind == FXK_BEAM || fx.kind == FXK_PILLAR || fx.kind == FXK_LIGHTNING || fx.kind == FXK_SHARD_BURST) hasShape = true;
    }
    check("hud: click skill casts, cooldown & skill-shaped VFX (no sigil circle)", sk && g.heroes[H_LYZ].cd[0] > 14.0f && hasShape && !hasSigil);
    g.heroes[H_LYZ].atkCd = 0.0f;
    layout_hits_offscreen();
    bool ba = click_action(HA_BASIC, 0, true);
    bool hasImpact = false; for (auto& fx : g.fxs) if (fx.kind == FXK_IMPACT) hasImpact = true;
    check("hud: click basic attack triggers cooldown/projectile & impact star", ba && (g.heroes[H_LYZ].atkCd > 0.0f || !g.projs.empty()) && hasImpact);
    // 连携攻击：瞬发单次换人（不套娃、不停帧、不慢放），双方进入 15 秒冷却
    g.heroes[H_LYZ].cd[1] = 0.0f; g.heroes[H_QYD].cd[1] = 0.0f; g.switchCd = 0.0f; g.slowmoT = 0.0f; layout_hits_offscreen();
    float clockCombo = g.stageClock;
    bool comboStart = click_action(HA_SKILL, 1, true);
    bool instantSwitch = g.active == H_QYD && g.heroes[H_LYZ].cd[1] >= 14.99f && g.heroes[H_QYD].cd[1] >= 14.99f && !g.comboSelecting && !g.comboAnimating && g.slowmoT == 0.0f && g.comboHandoffT > 0.25f && g.comboHandoffFrom == H_LYZ && g.comboHandoffTo == H_QYD;
    bool frozenInHandoff = fabs((double)g.stageClock - (double)clockCombo) < 0.0001;
    for (int ci = 0; ci < 4; ci++) update_game(0.05f); // 0.2s：仍在 0.3s 换人演出内
    bool stillHandoff = g.comboHandoffT > 0.0f && fabs((double)g.stageClock - (double)clockCombo) < 0.02;
    for (int ci = 0; ci < 4; ci++) update_game(0.05f); // 演出结束，时间继续流动
    bool resumed = g.comboHandoffT == 0.0f && g.stageClock > clockCombo + 0.04f;
    int activeAfter = g.active;
    g.state = GS_PLAY; cast_skill(1); // 搭档刚换上来，连携已在冷却：不能继续套娃换人
    bool noNest = g.active == activeAfter && g.comboChain.size() == 2;
    check("combo: single partner LYZ→QYD, 0.3s handoff, 15s cd, no nesting",
          comboStart && instantSwitch && frozenInHandoff && stillHandoff && resumed && noNest);
    bool graphOk = combo_partner_rank(H_QYD, H_CSJ) == 0 && combo_partner_rank(H_QYD, H_LYZ) == 1 && combo_partner_rank(H_QYD, H_LJZ) == 99 &&
                   combo_partner_rank(H_CSJ, H_LJZ) == 0 && combo_partner_rank(H_CSJ, H_QYD) == 99 && combo_partner_rank(H_CSJ, H_LPY) == 99 &&
                   combo_partner_rank(H_LJZ, H_LPY) == 0 && combo_partner_rank(H_LPY, H_HZX) == 0 && combo_partner_rank(H_HZX, H_WMQ) == 0 &&
                   combo_partner_rank(H_WMQ, H_FZX) == 0 && combo_partner_rank(H_FZX, H_QYD) == 0 && combo_partner_rank(H_LHX, H_QYD) == 99;
    check("combo: partner graph is fixed per character (no arbitrary chaining)", graphOk);
    // 风火轮转（黄梓轩→王明谦）：连携不继承慢放，余焰短促，不拖长时停/慢动作
    game_init(); start_stage(3, false, 3); g.state = GS_PLAY; g.closeDelay = 999.0f; g.waveSpawned = false;
    g.rosterCount = 2; g.roster[0] = H_HZX; g.roster[1] = H_WMQ; g.activeSlot = 0; g.active = H_HZX;
    g.heroes[H_HZX].hp = HEROES[H_HZX].maxHp; g.heroes[H_WMQ].hp = HEROES[H_WMQ].maxHp;
    g.slowmoT = 0.5f; g.timeZeroT = 0.0f; g.heroes[H_HZX].cd[1] = 0.0f; g.heroes[H_WMQ].cd[1] = 0.0f;
    g.comboHandoffT = 0.0f; g.comboChain.clear(); cast_skill(1);
    bool fireComboSwitch = g.active == H_WMQ && g.slowmoT == 0.0f && g.comboHandoffT > 0.25f && g.timeZeroT == 0.0f;
    bool shortFire = true; bool hasFire = false;
    for (auto& z : g.zones) if (z.kind == ZK_FIRESTORM) { hasFire = true; if (z.ttl > 2.45f) shortFire = false; }
    float clockFire = g.stageClock;
    for (int ci = 0; ci < 8; ci++) update_game(0.05f); // 0.4 秒：跨过 0.3 秒接力定格，进入正常实时
    float clockFire2 = g.stageClock;
    update_game(0.05f);
    bool realtimeAfter = (g.stageClock - clockFire2) > 0.045f && (clockFire2 - clockFire) > 0.02f;
    check("combo: 风火轮转 does not carry slow-mo; firestorm is short and realtime resumes", fireComboSwitch && hasFire && shortFire && realtimeAfter);
    game_init(); g.time = 3.0; start_stage(2, false, 0); g.closeDelay = 1.0f; g.state = GS_PLAY;
    layout_hits_offscreen();
    bool pa = click_action(HA_PAUSE, 0, true);
    check("hud: click pause button -> GS_PAUSE", pa && g.state == GS_PAUSE);
    layout_hits_offscreen();
    bool rs = click_action(HA_RESUME, 0, true);
    check("pause: click 继续战斗 -> GS_PLAY", rs && g.state == GS_PLAY);
    // 4. 重试节拍恢复共享生命快照
    float snapShared = g.snapSharedHp;
    g.dodgeIFrames = 0.0f; g.hurtInvuln = 0.0f; g.barrierT = 0.0f; g.heroes[g.active].invuln = 0.0f; g.heroes[g.active].shield = 0.0f;
    take_damage(37.0f, 0.0f, true);
    float hurtShared = g.sharedHp;
    g.state = GS_PAUSE; trigger_action(HA_RESTART_BEAT);
    check("retry: snapshot restores shared HP & forced hero", hurtShared < snapShared - 1.0f && fabsf(g.sharedHp - g.snapSharedHp) < 0.05f && g.active == H_QYD);
    // 5. 言灵演出点击跳过
    start_stage(0, false, 6); g.testMode = false;
    for (int i = 0; i < 14; i++) update_game(0.05f);
    layout_hits_offscreen();
    bool fxSkip = click_action(HA_CONTINUE, 0, true);
    update_game(1.0f / 60.0f);
    check("fx: click screen skips cinematic to next dialogue", fxSkip && g.state == GS_DIALOGUE && g.dlgId == DLG_PROLOGUE_END);
    // 6. 章节选择：标题菜单可进入，选择已解锁章节开始
    game_init(); g.save.unlockedStage = 3; g.save.cleared = false; g.state = GS_TITLE; g.menuIdx = 2; g.time = 1.0; layout_hits_offscreen();
    bool titleCh = click_action(HA_MENU_CHAPTERS, 0, false);
    bool onChapterScreen = (g.state == GS_CHAPTERS);
    g.chapterIdx = 2; layout_hits_offscreen();
    bool ch = click_action(HA_CHAPTER, 2, true);
    check("chapters: title menu opens chapter select; click unlocked chapter starts it", titleCh && onChapterScreen && ch && g.stageIdx == 2);
    // 7. 通关后李昀泽作为第八位可用角色加入（刘浩翔改为支援技能，不在轮换名单）
    game_init(); g.save.cleared = true; g.save.lyzUnlocked = true; g.save.unlockedStage = 6; start_stage(2, false, 0);
    check("roster: cleared save has 8 heroes incl. 李昀泽, no 刘浩翔", g.rosterCount == 8 && g.roster[7] == H_LYZ && !hero_usable(H_LHX));
    g.heroLocked = false; g.forcedHero = -1; g.switchCd = 0.0f; layout_hits_offscreen();
    bool ro8 = click_action(HA_ROSTER_OPEN, 0, false); layout_hits_offscreen();
    bool sw8 = click_action(HA_ROSTER_PICK, 7, true);
    check("roster8: popup 8th card switches to 李昀泽", ro8 && sw8 && g.active == H_LYZ && g.activeSlot == 7 && !g.rosterOpen);
    // 7a. 主线七人：曲以达瞬发连携只换到才盛杰，才盛杰同步 15 秒冷却，不能连续套娃到李佳铮
    g.save.cleared = false; g.save.lyzUnlocked = false;
    start_stage(2, false, 0); g.state = GS_PLAY; g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
    for (int i = 0; i < g.rosterCount; i++) if (g.roster[i] == H_QYD) { g.activeSlot = i; g.active = H_QYD; break; }
    g.heroLocked = false; g.forcedHero = H_QYD; // 曲以达只是剧情默认角色，连携后也必须真正换成才盛杰
    g.heroes[H_QYD].cd[1] = 0.0f; g.heroes[H_CSJ].cd[1] = 0.0f; g.comboAnimating = false; g.comboSelecting = false; cast_skill(1);
    bool qydToCsj = (g.active == H_CSJ && g.heroes[H_QYD].cd[1] >= 14.99f && g.heroes[H_CSJ].cd[1] >= 14.99f);
    cast_skill(1); // 才盛杰的连携已进入冷却，不能马上再套娃换到李佳铮
    bool noNest2 = (g.active == H_CSJ);
    check("combo: single pair QYD→CSJ, partner 15s cd, cannot nest CSJ→LJZ", qydToCsj && noNest2);
    // 7a1. 固定搭档不在场：连携技只能单人释放，不切换角色，仍进入 15 秒冷却
    { start_stage(2, false, 0); g.state = GS_PLAY; g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
      g.rosterCount = 1; g.roster[0] = H_WMQ; g.activeSlot = 0; g.active = H_WMQ; g.heroes[H_WMQ].cd[1] = 0.0f; g.comboChain.clear(); g.comboHandoffT = 0.0f;
      cast_skill(1);
      bool soloOk = g.active == H_WMQ && g.heroes[H_WMQ].cd[1] >= 14.99f && g.comboHandoffT == 0.0f && g.comboChain.size() == 1;
      check("combo: without partner it releases solo, no switch, 15s cd", soloOk);
    }
    // 7a1b. 李佳铮时间零：恢复专属时停，减缓敌人与弹幕 3.6 秒
    { start_stage(2, false, 0); g.state = GS_PLAY; g.heroLocked = false; g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
      g.rosterCount = 1; g.roster[0] = H_LJZ; g.activeSlot = 0; g.active = H_LJZ; g.heroes[H_LJZ].cd[0] = 0.0f;
      cast_skill(0);
      bool timeStopOk = g.timeZeroT > 3.4f && enemy_speed_scale() < 0.3f;
      check("skill: 李佳铮 时间零 restores his signature time-stop and enemy slow", timeStopOk);
    }
    // 7a2. 红光必杀闪避 QTE：随机敌人蓄力 0.8 秒；闪避成功慢放并无条件释放角色技能
    start_stage(2, false, 0); g.state = GS_PLAY; g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
    for (auto& e : g.enemies) e.spawnT = 0.0f;
    g.redQteActive = false; g.redQteCd = 0.0f; g.redQteT = 0.0f; g.slowmoT = 0.0f; g.sharedHp = g.sharedMaxHp; g.state = GS_PLAY;
    update_game(0.05f);
    bool qteStarted = g.redQteActive && g.redQteT > 0.70f && g.redQteEnemyId >= 0 && g.dodgeCd <= 0.0f;
    int qteHero = g.active; g.heroes[qteHero].cd[2] = 99.0f; g.heroes[qteHero].cd[0] = 99.0f; // 技能全在冷却也能无条件释放
    g.dodgeCd = 0.0f; g.dodging = false; float qteHp = g.sharedHp;
    if (qteStarted) trigger_action(HA_DODGE);
    bool qteSuccess = qteStarted && !g.redQteActive && fabsf(g.slowmoT - PERFECT_DODGE_SLOWMO) < 0.02f && g.heroes[qteHero].cd[2] < 90.0f && g.sharedHp == qteHp;
    float clockSlow = g.stageClock; update_game(0.05f); bool slowed = fabs((double)g.stageClock - (double)clockSlow) < 0.03 && g.stageClock > clockSlow;
    check("QTE: 0.8s red-light dodge triggers 0.5s slow-mo + free character skill", qteStarted && qteSuccess && slowed);
    // 7a2b. 完美闪避回复 12% 最大共享生命（满血不溢出），且不改变 0.5 秒慢放
    {
        game_init(); start_stage(2, false, 0); g.state = GS_PLAY; g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
        for (auto& e : g.enemies) e.spawnT = 0.0f;
        g.redQteActive = false; g.redQteCd = 0.0f; g.redQteT = 0.0f; g.slowmoT = 0.0f; g.sharedHp = g.sharedMaxHp * 0.5f; g.state = GS_PLAY;
        update_game(0.05f);
        bool qh = g.redQteActive; float healBefore = g.sharedHp, healMax = g.sharedMaxHp;
        g.dodgeCd = 0.0f; g.dodging = false; if (qh) trigger_action(HA_DODGE);
        bool healOk = qh && g.sharedHp > healBefore + healMax * 0.10f && g.sharedHp <= healBefore + healMax * 0.13f && fabsf(g.slowmoT - PERFECT_DODGE_SLOWMO) < 0.02f;
        check("QTE: perfect dodge heals 12% max shared HP without touching 0.5s slow-mo", healOk);
    }
    // 7a2c. Q 键一键快速轮换下一名可用角色
    {
        start_stage(2, false, 0); g.state = GS_PLAY; g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; g.switchCd = 0.0f;
        int beforeSwap = g.active; g.keyPressed[K_QUICK_SWAP] = true; update_game(0.05f); g.keyPressed[K_QUICK_SWAP] = false;
        check("switch: Q quick-swap key cycles to next usable hero", g.active != beforeSwap && g.activeSlot >= 0 && hero_usable(g.active));
    }
    // 7a3. 0.8 秒内没有闪避 → 必中红光裁决造成极高伤害
    game_init(); start_stage(2, false, 0); g.state = GS_PLAY; g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
    for (auto& e : g.enemies) e.spawnT = 0.0f;
    g.redQteActive = false; g.redQteCd = 0.0f; g.redQteT = 0.0f; g.slowmoT = 0.0f; g.sharedHp = g.sharedMaxHp; g.state = GS_PLAY;
    update_game(0.05f);
    bool qte2 = g.redQteActive; float hpBeforeMiss = g.sharedHp; float missMax = g.sharedMaxHp;
    if (qte2) { g.redQteT = 0.01f; update_game(0.05f); }
    bool qteMiss = qte2 && !g.redQteActive && g.sharedHp < hpBeforeMiss - missMax * 0.30f;
    check("QTE: failing to dodge in 0.8s takes unavoidable huge red-light damage", qteMiss);
    // 7b. 共享血条 / 刘浩翔独立支援技能（不切换角色；剧情不在场时不可用）
    start_stage(2, false, 0); g.state = GS_PLAY; g.heroLocked = false; g.forcedHero = -1;
    int actBefore = g.active; float hpBefore = g.sharedHp;
    trigger_action(HA_SUMMON_LIU);
    check("shared HP + Liu: summon does not switch active, creates guard with cooldown", g.sharedHp == g.sharedMaxHp && g.active == actBefore && g.liuSummonT > 0.0f && g.liuHp > 0.0f && g.liuSummonCd > 0.0f);
    g.liuSummonT = 0.0f; g.liuSummonCd = 0.0f; g.dodgeIFrames = 0.0f; g.hurtInvuln = 0.0f; g.heroes[g.active].invuln = 0.0f; g.heroes[g.active].shield = 0.0f; g.barrierT = 0.0f;
    take_damage(30.0f, 0.0f, true);
    check("shared HP: damage reduces one shared pool and syncs all heroes", g.sharedHp < hpBefore && fabsf(g.heroes[g.active].hp / HEROES[g.active].maxHp - g.sharedHp / g.sharedMaxHp) < 0.01f);
    check("Liu availability follows story casts", !stage_has_liu(0) && stage_has_liu(2) && stage_has_liu(3) && !stage_has_liu(5) && !stage_has_liu(6));
    game_init(); start_stage(0, false, 1); trigger_action(HA_SUMMON_LIU);
    check("Liu skill hidden/unavailable in prologue where he does not appear", g.liuSummonT == 0.0f);
    // 8. 段尾不再弹结算界面：短暂过渡后自动进入后续剧情
    game_init(); start_stage(0, false, (int)STAGES[0].beats.size() - 1);
    check("story: stage end goes straight to short transition", g.state == GS_CLEAR);
    for (int i = 0; i < 50; i++) update_game(1.0f / 60.0f);
    check("story: auto-continues into next segment", g.stageIdx == 1 && g.state != GS_CLEAR);
    // 9. 普攻/技能命中不再冻结逻辑时间（消除莫名慢放）
    game_init(); start_stage(0, false, 1); g.closeDelay = 0.0f; spawn_wave_now(W_TUTORIAL);
    for (int i = 0; i < 16; i++) { g.state = GS_PLAY; update_game(1.0f / 60.0f); }
    g.autoBot = true; bool hitstopSeen = false;
    for (int i = 0; i < 420 && g.state == GS_PLAY; i++) { update_game(1.0f / 60.0f); if (g.hitstop > 0.0001f) hitstopSeen = true; }
    check("combat: no hitstop slow-motion during attacks/skills", !hitstopSeen && g.hitstop == 0.0f);
    // 10. 自动存档：切后台/暂停的检查点写入，重新载入后精确续玩
    std::string tmpSave = std::string(getenv("TMPDIR") ? getenv("TMPDIR") : ".") + "/gouzu_test_save.cfg";
    std::remove(tmpSave.c_str()); setenv("GOUZU_SAVE", tmpSave.c_str(), 1);
    int ts = 2, tb = 0; for (int i = 0; i < (int)STAGES[2].beats.size(); i++) if (STAGES[2].beats[i].kind == BEAT_DIALOGUE) { tb = i; break; }
    game_init(); start_stage(ts, false, tb); bool dlgState = (g.state == GS_DIALOGUE);
    int expectLine = 0;
    if (dlgState) { expectLine = std::min(1, (int)DIALOGUES[g.dlgId].lines.size() - 1); g.dlgLine = expectLine; g.dlgChars = 9999.0f; g.dlgLineDone = true; }
    game_save_checkpoint();
    game_init();
    bool savedOk = g.save.hasResume && g.save.resumeStage == ts && g.save.resumeBeat == tb && g.save.resumeDlgLine == expectLine;
    trigger_action(HA_MENU_CONTINUE);
    bool resumeOk = (g.stageIdx == ts && g.beatIdx == tb && (!dlgState || (g.state == GS_DIALOGUE && g.dlgLine == expectLine)));
    check("save: checkpoint persists stage/beat/dialogue line across reload", savedOk && resumeOk);
    std::remove(tmpSave.c_str()); setenv("GOUZU_SAVE", "/dev/null", 1);
    // 11. 触屏动态摇杆（右侧区域）
    touch_joystick_begin(220.0f, 500.0f); touch_joystick_update(282.0f, 500.0f);
    bool joyRight = g.joyHeld && g.joyX > 0.9f && fabsf(g.joyY) < 0.05f;
    touch_joystick_update(220.0f, 500.0f);
    bool joyCenter = fabsf(g.joyX) < 0.01f && fabsf(g.joyY) < 0.01f;
    touch_joystick_update(400.0f, 500.0f);
    bool joyClamp = g.joyX <= 1.0001f && g.joyX > 0.9f;
    g.joyHeld = false; g.joyX = 0.0f; g.joyY = 0.0f;
    check("touch: dynamic joystick on left side deadzone/clamp works", joyRight && joyCenter && joyClamp);
    // 12. 动态战场尺寸 + 障碍/掩体 + 回血补给
    game_init(); start_stage(0, false, 1); float prologueW = g.arenaR - g.arenaL; int prologueRows = g.arenaRows;
    game_init(); start_stage(2, false, 0); float factoryW = g.arenaR - g.arenaL;
    bool variedArena = prologueW > factoryW + 20.0f && prologueRows == 12 && g.arenaRows == 10 && g.props.size() >= 4 && g.pickups.size() >= 2;
    float hp0 = g.sharedHp = g.sharedMaxHp * 0.40f; g.state = GS_PLAY; g.playerX = g.pickups[0].x; g.playerY = g.pickups[0].y;
    update_game(1.0f / 60.0f); bool pickupHeal = g.sharedHp > hp0 + 5.0f && g.pickups[0].taken;
    check("arena: per-scene sizes, obstacles/cover and healing pickups work", variedArena && pickupHeal);
    // 13. 清场后启动控制台 → 解锁出口 → 自行走到撤离点进入下一节拍
    game_init(); start_stage(2, false, 5); g.state = GS_PLAY; g.enemies.clear();
    g.beatClearPending = true; g.exitGateActive = true; g.exitGateOpen = false; g.exitMode = 2; g.consoleUsed = false;
    g.exitGateX = g.arenaR - 22.0f; g.exitGateY = (g.arenaT + g.arenaB) * 0.5f + 12.0f;
    for (auto& pr : g.props) if (pr.kind == 9) { g.playerX = pr.x + pr.w * 0.5f - 20.0f; g.playerY = pr.y + pr.h * 0.5f + 14.0f; break; }
    update_game(1.0f / 60.0f);
    bool consolePrompt = g.interactPrompt && g.interactPromptKind == 1;
    trigger_action(HA_INTERACT);
    bool consoleUnlocked = g.exitGateOpen && g.consoleUsed;
    int beatBefore = g.beatIdx; g.playerX = g.exitGateX; g.playerY = g.exitGateY;
    update_game(1.0f / 60.0f);
    bool advanced = g.beatIdx == beatBefore + 1;
    check("interaction: console unlocks exit, player walks out to advance", consolePrompt && consoleUnlocked && advanced);
    // 14. 三部曲与永久成长界面
    bool storyOk = STAGES.size() == 25 && !STAGES[7].hasCombat && STAGES[10].hasCombat && STAGES[23].hasCombat && STAGES[24].beats.size() >= 2;
    game_init();
    g.save.accOwned = (1u << 0) | (1u << 1);
    g.state = GS_TITLE; trigger_action(HA_MENU_EQUIP);
    bool eqOpen = g.state == GS_EQUIP;
    trigger_action(HA_EQUIP_SLOT, 0); trigger_action(HA_EQUIP_ITEM, 0);
    trigger_action(HA_EQUIP_SLOT, 1); trigger_action(HA_EQUIP_ITEM, 1);
    bool eqOk = g.state == GS_EQUIP && g.save.equipSlots[0] == 0 && g.save.equipSlots[1] == 1 && fabsf(equip_atk_mul() - 1.06f) < 0.001f && fabsf(equip_speed_mul() - 1.04f) < 0.001f;
    trigger_action(HA_EQUIP_UNEQUIP); bool uneqOk = g.save.equipSlots[1] == -1;
    trigger_action(HA_EQUIP_BACK); bool eqBack = g.state == GS_TITLE;
    check("equip: 3 shared slots, accessory stats apply and unequip", storyOk && eqOpen && eqOk && uneqOk && eqBack);
    // 15. 战后宝箱（饰品）与永久天赋球
    game_init();
    int bi = -1; for (int i = 0; i < (int)STAGES[9].beats.size(); i++) if (STAGES[9].beats[i].kind == BEAT_CHEST && STAGES[9].beats[i].chestKind == 0) { bi = i; break; }
    start_stage(9, false, bi);
    bool chestState = bi >= 0 && g.state == GS_CHEST && g.chestOpened == 0;
    layout_hits_offscreen();
    bool chestClick = click_action(HA_CHEST_OPEN, 0, false);
    bool chestReward = chestClick && g.chestOpened == 1 && accessory_owned(0) && g.chestRewardId == 0;
    trigger_action(HA_CHEST_SLOT, 0); bool chestSlot = g.save.equipSlots[0] == 0;
    trigger_action(HA_CHEST_TAKE); bool chestCont = g.state != GS_CHEST && g.beatIdx == bi + 1;
    check("chest: open after battle grants accessory and allows slot equip", chestState && chestReward && chestSlot && chestCont);
    game_init();
    int ti = -1; for (int i = 0; i < (int)STAGES[10].beats.size(); i++) if (STAGES[10].beats[i].kind == BEAT_CHEST && STAGES[10].beats[i].chestKind == 1) { ti = i; break; }
    start_stage(10, false, ti);
    bool talentState = ti >= 0 && g.state == GS_CHEST && g.chestOpened == 0;
    open_chest_now();
    bool talentOk = g.chestOpened == 1 && talent_lv(TAL_DODGE_CD) == 1 && talent_dodge_cd() < 0.97f;
    claim_chest_reward();
    check("talent orb: permanent dodge cooldown upgrade from chest", talentState && talentOk && g.state != GS_CHEST);
    // 16. 旧版第一部通关存档自动接续第二部
    std::string oldSave = std::string(getenv("TMPDIR") ? getenv("TMPDIR") : ".") + "/gouzu_old_save.cfg";
    { FILE* f = fopen(oldSave.c_str(), "w"); if (f) { fprintf(f, "version=2\nunlockedStage=6\ncleared=1\nlyzUnlocked=0\nscreenButtons=1\nresumeStage=6\nresumeBeat=0\nresumeDlgLine=0\nhasResume=0\n"); fclose(f); } }
    setenv("GOUZU_SAVE", oldSave.c_str(), 1); game_init();
    bool migrateOk = !g.save.cleared && g.save.lyzUnlocked && g.save.unlockedStage >= 7 && g.save.hasResume && g.save.resumeStage == 7;
    std::remove(oldSave.c_str()); setenv("GOUZU_SAVE", "/dev/null", 1);
    check("save: part 1 cleared save migrates to part 2 without losing Li Yunze", migrateOk);
    // 17. 12 张剧情 CG 全部可渲染并登记继续热区
    game_init(); bool cgRenderOk = true;
    for (int id = 0; id < CG_COUNT; id++) { g.state = GS_CG; g.cgId = id; g.cgT = 0.5f; layout_hits_offscreen(); if (g.hits.empty()) cgRenderOk = false; }
    check("cg: all 12 story CGs render and register continue hit", cgRenderOk);
    printf("UI TEST %s (pass=%d fail=%d)\n", fail == 0 ? "OK" : "FAILED", pass, fail);
    return fail == 0 ? 0 : 1;
}
static void print_help(const char* exe) {
    printf("狗族：工附晨曦 — 原生 2D 像素动作游戏\n");
    printf("用法: %s [选项]\n", exe);
    printf("  (无参数)        启动 GTK3 原生窗口\n");
    printf("  --shots DIR     渲染全部界面与演出截图到 DIR\n  --icon DIR      生成应用图标（传统/自适应）到 DIR\n");
    printf("  --selftest      自动通关三部曲全剧情逻辑测试\n  --uitest        界面点击 / 换人 / 装备 / 宝箱 / 存档迁移 交互测试\n");
    printf("  --help          显示本帮助\n");
    printf("键位: WASD/方向键 移动 · J 普攻 · U/I/O 技能 · 空格/Shift 闪避 · 1-9 切换角色\n");
    printf("      Q / Tab 快速轮换 · B 显示/隐藏屏幕按键 · Enter/F 确认/对话 · Esc/P 暂停 · F11 全屏\n     装备界面：←→切换槽位 · ↑↓选择饰品 · Enter装备 · Backspace卸下 · Esc返回\n");
}

int main(int argc, char** argv) {
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) { print_help(argv[0]); return 0; }
        if (!strcmp(argv[i], "--shots")) {
            setenv("GOUZU_SAVE", "/dev/null", 1);
            const char* dir = (i + 1 < argc) ? argv[i + 1] : "screenshots";
            register_fonts(); build_all_bg();
            return dump_shots(dir) ? 0 : 1;
        }
        if (!strcmp(argv[i], "--selftest")) return run_selftest();
        if (!strcmp(argv[i], "--uitest")) return run_uitest();
        if (!strcmp(argv[i], "--icon")) {
            register_fonts();
            render_icon_to_png((i + 1 < argc) ? argv[i + 1] : "apk_build/icons");
            return 0;
        }
    }
    return run_gui(argc, argv);
}
