// 狗族：工附晨曦 — 原生窗口入口（GTK3 + Cairo），支持自测 / 截图 / Broadway
#include "core.h"
#include "update_ui.h"
#ifdef GOUZU_RAID
#include "../raid/control.h"
#endif
#include <gtk/gtk.h>
#include <gdk/gdkkeysyms.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <string>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#include <imm.h>
#include <gdk/gdkwin32.h>
static int setenv(const char* name, const char* value, int overwrite) { (void)overwrite; return _putenv_s(name, value); }
#endif

#ifdef GOUZU_RAID
#include "../raid/desktop_http.h"
#include "../raid/desktop_stream.h"
#endif
#include "desktop_input.h"
static desktop_input::Controller desktopPad;
static double wheelFraction=0;
static guint32 lastWheel=0;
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
static bool touchscreen(GdkEvent* event){
    GdkDevice* source=gdk_event_get_source_device(event);
    return source&&gdk_device_get_source(source)==GDK_SOURCE_TOUCHSCREEN;
}
static gboolean on_mouse_button(GtkWidget*, GdkEventButton* ev, gpointer){
    if(ev->type!=GDK_BUTTON_PRESS&&ev->type!=GDK_BUTTON_RELEASE)return TRUE;
    bool down=ev->type==GDK_BUTTON_PRESS;
    double scale,dx,dy;
    widget_to_design(ev->x,ev->y,dx,dy,scale);
    // Always deliver releases, even when a drag ends outside the letterbox.
    if(down&&!in_design(dx,dy))return TRUE;
    if(ev->button==1&&touchscreen(reinterpret_cast<GdkEvent*>(ev))){
        if(down){
            touch_used();
            g.mouseX=dx;g.mouseY=dy;
            if(g.state==GS_PLAY&&!g.rosterOpen&&!g.comboSelecting&&!g.comboAnimating&&
               (g.save.screenButtons
#ifdef GOUZU_RAID
               ||raid::fighting()
#endif
               ) && dx<560&&dy>230){
                g.joyActive=true;
                touch_joystick_begin(dx,dy);
            }else dispatch_click(dx,dy);
        }else if(g.joyActive){
            g.joyActive=false;g.joyHeld=false;g.joyX=g.joyY=0;
        }
    }else{
        int i=desktop_input::mouse_index(ev->button);
        if(i>=0)mouse_button(i,down,dx,dy);
    }
    return TRUE;
}
static gboolean on_motion(GtkWidget*, GdkEventMotion* ev, gpointer){
    double scale,dx,dy;
    widget_to_design(ev->x,ev->y,dx,dy,scale);
    if(touchscreen(reinterpret_cast<GdkEvent*>(ev))){
        if(g.joyActive&&g.state==GS_PLAY)touch_joystick_update(dx,dy);
    }else if(in_design(dx,dy))mouse_move(dx,dy);
    return TRUE;
}
static gboolean on_scroll(GtkWidget*,GdkEventScroll* ev,gpointer){
    double scale,dx,dy;
    widget_to_design(ev->x,ev->y,dx,dy,scale);
    if(!in_design(dx,dy))return TRUE;
    double delta=ev->direction==GDK_SCROLL_SMOOTH?ev->delta_y:
                 ev->direction==GDK_SCROLL_UP?-1:ev->direction==GDK_SCROLL_DOWN?1:0;
    if(!delta)return TRUE;
    if(ev->time-lastWheel>250||wheelFraction*delta<0)wheelFraction=0;
    lastWheel=ev->time;
    wheelFraction+=delta;
    if(std::abs(wheelFraction)>=1){
        int button=wheelFraction<0?5:6;
        wheelFraction=std::fmod(wheelFraction,1.);
        mouse_button(button,true,dx,dy);
        mouse_button(button,false,dx,dy);
    }
    return TRUE;
}
static gboolean on_focus_out(GtkWidget*,GdkEventFocus*,gpointer){
    g_muteHeld=false;
    wheelFraction=0;
    release_inputs();
    desktopPad.poll(false);
    return FALSE;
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
    guint code=gdk_keyval_to_upper(kv);
    if(kv>=GDK_KEY_KP_0 && kv<=GDK_KEY_KP_9)code='0'+kv-GDK_KEY_KP_0;
#ifdef GOUZU_RAID
    if(raid::numberKey(kv==GDK_KEY_BackSpace?8:kv==GDK_KEY_Return||kv==GDK_KEY_KP_Enter?13:int(code),down))return;
#endif
    if(bind_input(kv==GDK_KEY_Escape?27:int(code),down))return;
    switch (kv) {
        case GDK_KEY_Left: set_key(K_LEFT, down); break;
        case GDK_KEY_Right: set_key(K_RIGHT, down); break;
        case GDK_KEY_Up: set_key(K_UP, down); break;
        case GDK_KEY_Down: set_key(K_DOWN, down); break;
        case GDK_KEY_Shift_L: case GDK_KEY_Shift_R: set_key(K_DODGE, down); break;
        case GDK_KEY_Return: case GDK_KEY_KP_Enter: set_key(K_CONFIRM, down); break;
        case GDK_KEY_BackSpace: set_key(K_BACKSPACE, down); break;
        case GDK_KEY_Escape: set_key(K_CANCEL, down); break;
        case GDK_KEY_Tab: case GDK_KEY_ISO_Left_Tab: set_key(K_TAB, down); break;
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
    desktopPad.poll(gtk_window_has_toplevel_focus(GTK_WINDOW(g_window)));
    update_game((float)dt);
    audio_sync_context();
    for (int i = 0; i < K_COUNT; i++) g.keyPressed[i] = false;
    if (g.quitRequested) { gtk_main_quit(); return FALSE; }
    if (g_area) gtk_widget_queue_draw(g_area);
    return TRUE;
}
static gboolean on_delete(GtkWidget* w, GdkEvent* ev, gpointer d) { (void)w; (void)ev; (void)d; g.quitRequested = true; return FALSE; }
static gboolean on_destroy(GtkWidget* w, gpointer d) { (void)w; (void)d; gtk_main_quit(); return FALSE; }

#ifdef _WIN32
#include "../windows/update.h"
#endif
static int run_gui(int argc, char** argv) {
#ifdef _WIN32
    ImmDisableIME(GetCurrentThreadId());
#endif
    gtk_init(&argc, &argv);
#ifdef GOUZU_RAID
    raid::post=raid::desktopPost;
    raid::openChannel=raid::desktopChannel;
    raid::copyClip=[](const std::string& s){
        gtk_clipboard_set_text(gtk_clipboard_get(GDK_SELECTION_CLIPBOARD),s.c_str(),-1);
        return true;
    };
    raid::pasteClip=[](){
        auto* text=gtk_clipboard_wait_for_text(gtk_clipboard_get(GDK_SELECTION_CLIPBOARD));
        std::string s=text&&strlen(text)<6200?text:"";g_free(text);return s;
    };
#endif
    register_fonts();
    game_init();
    if(!desktopPad.init())g_warning("SDL controller initialization failed: %s",SDL_GetError());
    build_all_bg();
    audio_init();
    audio_sync_context();
    g_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(g_window), u8"狗族");
    gtk_window_set_default_size(GTK_WINDOW(g_window), 1280, 720);
    gtk_window_set_resizable(GTK_WINDOW(g_window), TRUE);
    g_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(g_area, 640, 360);
    gtk_widget_set_can_focus(g_area, TRUE);
    gtk_widget_add_events(g_area, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK | GDK_POINTER_MOTION_MASK | GDK_BUTTON_MOTION_MASK | GDK_KEY_PRESS_MASK | GDK_KEY_RELEASE_MASK);
    gtk_container_add(GTK_CONTAINER(g_window), g_area);
    g_signal_connect(g_window, "delete-event", G_CALLBACK(on_delete), nullptr);
    g_signal_connect(g_window, "destroy", G_CALLBACK(on_destroy), nullptr);
    g_signal_connect(g_window, "focus-out-event", G_CALLBACK(on_focus_out), nullptr);
    g_signal_connect(g_area, "scroll-event", G_CALLBACK(on_scroll), nullptr);
    g_signal_connect(g_window, "key-press-event", G_CALLBACK(on_key_press), nullptr);
    g_signal_connect(g_window, "key-release-event", G_CALLBACK(on_key_release), nullptr);
    g_signal_connect(g_area, "draw", G_CALLBACK(on_draw), nullptr);
    g_signal_connect(g_area, "button-press-event", G_CALLBACK(on_mouse_button), nullptr);
    g_signal_connect(g_area, "button-release-event", G_CALLBACK(on_mouse_button), nullptr);
    g_signal_connect(g_area, "motion-notify-event", G_CALLBACK(on_motion), nullptr);
    gtk_widget_set_events(g_window, gtk_widget_get_events(g_window) | GDK_KEY_PRESS_MASK | GDK_KEY_RELEASE_MASK);
    gtk_widget_show_all(g_window);
#ifdef _WIN32
    HWND gameWindow=static_cast<HWND>(GDK_WINDOW_HWND(gtk_widget_get_window(g_window)));
    ImmAssociateContextEx(gameWindow,nullptr,IACE_CHILDREN);
    appUpdate::manual=update35::begin;
    update35::begin();
#endif
    gtk_widget_grab_focus(g_area);
    g_lastTick = g_get_monotonic_time();
    g_timeout_add(16, on_tick, nullptr);
    gtk_main();
#ifdef GOUZU_RAID
    raid::match.end();
#endif
    desktopPad.shutdown();
    game_save_checkpoint();
#ifdef _WIN32
    update35::launch();
#endif
    audio_shutdown();
    return 0;
}

// ============================ 自测 / 截图 ============================
static int run_selftest(bool accelerated = true) {
    setenv("GOUZU_SAVE", "/dev/null", 1);
    game_init(); g.autoBot = true; g.testMode = accelerated;
    g.save = SaveData();
    printf("== 狗族：工附晨曦 · 自动通关测试 ==\n");
    bool allOk = true;
    for (int stage = 0; stage < (int)STAGES.size(); stage++) {
        start_stage(stage, false, 0);
        g.autoBot = true; g.testMode = accelerated;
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
            printf("  position=(%.1f,%.1f) input=(%.2f,%.2f) passage=%d exit=%.1f active=%d open=%d prompt=%d\n",g.playerX,g.playerY,g.joyX,g.joyY,g.route.passage,g.exitGateX,g.exitGateActive,g.exitGateOpen,g.interactPromptKind);
            for(auto &p:g.props)printf("prop%d %.1f %.1f %.1f %.1f\n",p.kind,p.x,p.y,p.w,p.h);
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
#ifdef GOUZU_RAID
    {
        raid::online=false;
        auto old=g.save;
        g.save.hasResume=true;g.save.resumeStage=6;g.save.resumeBeat=5;
        bool entered=click_action(HA_RAID,raid::Open);
        check("raid: title opens party menu",entered&&raid::active&&g.state==GS_HELP);
        layout_hits_offscreen();click_action(HA_RAID,raid::CreateRoom);layout_hits_offscreen();
        check("raid: solo launch blocked",click_action(HA_RAID,raid::Start)&&!raid::fighting());
        layout_hits_offscreen();click_action(HA_RAID,raid::Pick+4);
        check("raid: local seat can change hero",raid::room&&raid::room->team[0]==4);
        if(raid::room){
            auto& r=*raid::room;r.team[1]=1;r.peers[1].last=raid::nowMs();
            layout_hits_offscreen();click_action(HA_RAID,raid::Start);
            check("raid: eligible team can launch",r.fight&&g.state==GS_PLAY);
            layout_hits_offscreen();click_action(HA_DODGE,0);
            check("raid: HUD dispatches dodge",g.keyPressed[K_DODGE]);
            r.world.assist=2;layout_hits_offscreen();click_action(HA_SKILL,2);
            check("raid: ultimate input mapped",g.keyPressed[K_S3]);
            layout_hits_offscreen();click_action(HA_SKILL,1);
            check("raid: chain input mapped",g.keyPressed[K_S2]);
            auto savedControls=g.save.controls;
            std::swap(g.save.controls.pad[1],g.save.controls.pad[3]);
            r.world.chapter=1;r.world.detailed=true;r.world.hp=r.world.maximum=500;
            layout_hits_offscreen();
            int found=0;
            for(auto& hit:g.hits){
                int n=hit.action==HA_BASIC?0:hit.action==HA_DODGE?4:hit.action==HA_SKILL?hit.arg+1:-1;
                if(n>=0&&n<=4&&hit.circle&&hit.x==g.save.controls.pad[n].x&&hit.y==g.save.controls.pad[n].y)found|=1<<n;
            }
            check("raid: J U I O dodge follow the saved story layout",found==31);
            g.save.controls=savedControls;
            game_save_checkpoint();raid::action(raid::Leave);raid::action(raid::Leave);
            check("raid: party kept on return",!r.fight&&r.count()==2);
        }
        raid::close();
        check("raid: preserve campaign checkpoint",g.state==GS_TITLE&&g.save.hasResume&&g.save.resumeStage==6&&g.save.resumeBeat==5);
        g.save=old;start_title();layout_hits_offscreen();
        raid::online=true;click_action(HA_RAID,raid::Open);layout_hits_offscreen();
        click_action(HA_RAID,raid::JoinRoom);layout_hits_offscreen();
        for(int k:{1,2,3,4,5,6,7})click_action(HA_RAID,raid::Digit+k);
        check("rooms: keypad holds six digits",raid::digits=="123456");
        raid::numberKey(8,true);raid::numberKey('0',true);
        check("rooms: keyboard number and delete",raid::digits=="123450");
        raid::action(raid::Leave);raid::close();layout_hits_offscreen();
        auto oldEndpoint=raid::endpoint;
        auto oldOpen=raid::openChannel;
        auto oldPost=raid::post;
        raid::endpoint.set(GOUZU_ROOMS_DEFAULT);
        raid::openChannel=[](raid::Channel,const std::string&){}; // hung handshake
        raid::post=[](const std::string&,const std::string&){return std::string{};};
        raid::action(raid::Open);
        raid::action(raid::CreateRoom);
        auto first=raid::match.channel;
        auto firstToken=raid::match.token;
        check("rooms: Beijing relay first, no automatic UDP by default",
            !raid::preferDirect&&raid::match.routeIndex==raid::Beijing);
        raid::match.lastPacket-=raid::dialLimit+1;
        raid::update(.016f);
        raid::match.retryAt=raid::nowMs()-1;
        raid::update(.016f);
        check("rooms: stalled dial rotates and discards old socket",first&&first->closed&&
            raid::match.channel!=first&&raid::relayOrigin(raid::match.routeIndex)==GOUZU_ROOMS_CLOUD&&
            firstToken!=raid::match.token);
        raid::match.created-=raid::openLimit+1;
        if(raid::match.channel)raid::match.channel->error=12007;
        raid::update(.016f);
        check("rooms: opening ends with visible network code",!raid::match.active()&&
            raid::message.find("12007")!=std::string::npos&&raid::noticeUntil>raid::nowMs());
        auto packet=[](const std::string& text){raid::match.channel->receive(raid::Bytes(text.begin(),text.end()));};
        raid::match.begin("123456");
        packet("ERR MISSING");raid::update(.016f);
        check("rooms: missing local number searches Cloudflare",raid::match.routeIndex==raid::Cloud);
        packet("OK 123456 1");raid::update(.016f);
        auto savedKey=raid::match.token;
        raid::match.advance(true);
        check("rooms: Cloudflare resume keeps seat and key",raid::room&&raid::match.routeIndex==raid::Gate&&
            raid::match.token==savedKey&&raid::match.code=="123456");
        raid::match.end();raid::room.reset();raid::preferredRoute=raid::Beijing;
        raid::match.begin("-");
        packet("OK 654321 0");raid::update(.016f);
        savedKey=raid::match.token;
        raid::match.advance(true);
        check("rooms: Beijing resume never crosses services",raid::room&&!raid::room->autoDirect&&
            raid::match.routeIndex==raid::Beijing&&raid::match.token==savedKey);
        raid::match.end();raid::room.reset();
        raid::match.begin("123456");
        packet("ERR MISSING");raid::update(.016f);
        packet("ERR MISSING");raid::update(.016f);
        check("rooms: stop after two missing replies",!raid::match.active()&&raid::message.find("未找到")!=std::string::npos);
        raid::endpoint.set("https://custom.example");
        check("rooms: custom relay stays isolated",raid::relayOrigin(1)==raid::endpoint.origin);
        raid::close();raid::endpoint=oldEndpoint;raid::post=oldPost;raid::openChannel=oldOpen;
        layout_hits_offscreen();
    }
#endif
    bool clicked = click_action(HA_MENU_START, 0, false);
    check("title: click 开始故事 starts prologue", clicked && g.stageIdx == 0 && g.state == GS_DIALOGUE);
    // 2. 对话推进
    layout_hits_offscreen();
    int li0 = g.dlgLine; bool hadDlg = click_action(HA_DIALOGUE_ADVANCE, 0, false);
    click_action(HA_DIALOGUE_ADVANCE, 0, false);
    check("dialogue: full-screen click advances lines", hadDlg && (g.dlgLine > li0 || g.dlgLineDone));
    update_game(.04f);layout_hits_offscreen();
    float chars=g.dlgChars,scene=g.sceneT,elapsed=g.beatT;
    int savedLine=g.dlgLine;
    bool stoppedReading=click_action(HA_PAUSE,0);
    for(int frame=0;frame<8;frame++)update_game(.05f);
    layout_hits_offscreen();
    check("dialogue: pause freezes typing, stage and current line",stoppedReading && g.state==GS_PAUSE &&
          g.dlgLine==savedLine && chars==g.dlgChars && scene==g.sceneT && elapsed==g.beatT &&
          g.save.resumeDlgLine==savedLine && !click_action(HA_DIALOGUE_ADVANCE,0));
    bool resumedReading=click_action(HA_RESUME,0);
    check("dialogue: resume returns to unfinished line",resumedReading && g.state==GS_DIALOGUE && g.dlgChars==chars);
    g.keyPressed[K_CANCEL]=true;update_game(.02f);g.keyPressed[K_CANCEL]=false;
    bool pausedByKey=g.state==GS_PAUSE;
    g.keyPressed[K_CANCEL]=true;update_game(.02f);g.keyPressed[K_CANCEL]=false;
    check("dialogue: keyboard pause toggles without advancing",pausedByKey && g.state==GS_DIALOGUE && g.dlgLine==savedLine);
    trigger_action(HA_PAUSE);layout_hits_offscreen();click_action(HA_BACK_TITLE,0);trigger_action(HA_MENU_CONTINUE);
    check("dialogue: pause to title keeps checkpoint",g.state==GS_DIALOGUE && savedLine>0 && g.dlgLine==savedLine);
    // 3. 战斗 HUD / 剧情锁定 / 简洁换人 / 技能与连携 / 暂停
    g.autoBot = false; g.testMode = false; start_stage(0, false, 1); g.closeDelay = 0.0f; spawn_wave_now(W_TUTORIAL);
    for (int i = 0; i < 8; i++) update_game(1.0f / 60.0f);
    g.state = GS_PLAY; g.switchCd = 0.0f; g.hitstop = 0.0f;
    check("tutorial: prologue first battle shows tutorial and defaults to 曲以达 (not locked)", !g.tutorialDone && !g.heroLocked && g.active == H_QYD);
    layout_hits_offscreen();
    UIHit nextHit{}, oHit{};
    bool foundNext=false, foundO=false;
    for(const auto& h:g.hits){
        if(h.action==HA_NEXT_HERO){nextHit=h;foundNext=true;}
        if(h.action==HA_SKILL&&h.arg==2){oHit=h;foundO=true;}
    }
    bool nextPosition=foundNext && foundO && !nextHit.circle && oHit.circle &&
        fabs(nextHit.x-1087.5f)<.01f && fabs(nextHit.y-334.f)<.01f &&
        fabs(nextHit.w-167.f)<.01f && fabs(nextHit.h-72.f)<.01f &&
        fabs(nextHit.x+nextHit.w/2-oHit.x)<.01f &&
        fabs(oHit.x-1171.f)<.01f && fabs(oHit.y-466.f)<.01f &&
        nextHit.y+nextHit.h<oHit.y-oHit.w &&
        nextHit.x>=0 && nextHit.y>=0 && nextHit.x+nextHit.w<=DESIGN_W &&
        nextHit.y+nextHit.h<=DESIGN_H;
    check("hud: quick swap centered above O skill with separated on-screen hit areas",nextPosition);
    bool overlap=false;
    for(const auto& h:g.hits){
        if(h.action!=HA_SKILL && h.action!=HA_BASIC && h.action!=HA_DODGE &&
           h.action!=HA_SUMMON_LIU && h.action!=HA_ROSTER_OPEN && h.action!=HA_PAUSE)continue;
        float l=h.circle?h.x-h.w:h.x,r=h.circle?h.x+h.w:h.x+h.w;
        float t=h.circle?h.y-h.w:h.y,b=h.circle?h.y+h.w:h.y+h.h;
        if(nextHit.x<r && nextHit.x+nextHit.w>l && nextHit.y<b && nextHit.y+nextHit.h>t)overlap=true;
    }
    check("hud: relocated quick swap does not overlap other touch controls",foundNext && !overlap);
    bool nextOk=click_action(HA_NEXT_HERO,0) && g.active==H_LYZ && !g.rosterOpen && g.quickCd==4;
    float nextClock=g.stageClock;update_game(.04f);layout_hits_offscreen();
    check("hud: early tap blocked without stopping time",nextOk && g.stageClock>nextClock &&
          click_action(HA_NEXT_HERO,0) && g.active==H_LYZ);
    float wait=g.quickCd;
    trigger_action(HA_PAUSE);update_game(.2f);
    check("hud: quick timer pauses",g.state==GS_PAUSE && g.quickCd==wait);
    trigger_action(HA_RESUME);
    for(int k=0;k<240;k++)update_game(1.f/60);
    layout_hits_offscreen();
    check("hud: swap wraps after four seconds",g.quickCd<=0 && click_action(HA_NEXT_HERO,0) && g.active==H_QYD && !g.rosterOpen);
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
    // A roster switch enters a short dodge. Wait for its attack lock to expire,
    // then check the actual shot, not leftover enemy bullets or the previous skill.
    for(int k=0;k<45&&g.dodging;k++)update_game(1.f/60);
    g.heroes[H_LYZ].atkCd=0;g.fxs.clear();g.projs.clear();
    layout_hits_offscreen();
    bool ba = click_action(HA_BASIC, 0, true);
    bool hasImpact = false; for (auto& fx : g.fxs) if (fx.kind == FXK_IMPACT) hasImpact = true;
    check("hud: click basic attack triggers cooldown/projectile & impact star", ba && g.heroes[H_LYZ].atkCd>0 && !g.projs.empty() && g.projs.back().hero==H_LYZ && hasImpact);
    // 连携攻击：瞬发单次换人（不套娃、不停帧、不慢放），双方进入 15 秒冷却
    g.heroes[H_LYZ].cd[1] = 0.0f; g.heroes[H_QYD].cd[1] = 0.0f; g.switchCd = 0.0f; g.slowmoT = 0.0f; layout_hits_offscreen();
    float clockCombo = g.stageClock;
    bool comboStart = click_action(HA_SKILL, 1, true);
    bool instantSwitch = g.active == H_QYD && g.heroes[H_LYZ].cd[1] >= 14.99f && g.heroes[H_QYD].cd[1] >= 14.99f && !g.comboSelecting && !g.comboAnimating && g.slowmoT == 0.0f && g.comboHandoffT > 0.25f && g.comboHandoffFrom == H_LYZ && g.comboHandoffTo == H_QYD;
    bool frozenInHandoff = fabs((double)g.stageClock - (double)clockCombo) < 0.0001;
    for (int ci = 0; ci < 4; ci++) update_game(0.05f); // 0.2s：仍在 0.3s 换人演出内
    layout_hits_offscreen();
    check("combo: no accidental quick swap during handoff",!click_action(HA_NEXT_HERO,0) && g.active==H_QYD);
    bool stillHandoff = g.comboHandoffT > 0.0f && fabs((double)g.stageClock - (double)clockCombo) < 0.02;
    for (int ci = 0; ci < 4; ci++) update_game(0.05f); // 演出结束，时间继续流动
    check("combo: incoming hero has landing cue with control restored",g.relayLanding>0 && g.comboHandoffT==0 && g.active==H_QYD);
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
    bool qteStarted = g.redQteActive && g.redQteT > 0.70f && g.redQteEnemyId >= 0 && g.stamina >= DODGE_COST;
    int qteHero = g.active; g.heroes[qteHero].cd[2] = 99.0f; g.heroes[qteHero].cd[0] = 99.0f; // 技能全在冷却也能无条件释放
    g.stamina = MAX_STAMINA; g.dodging = false; float qteHp = g.sharedHp;
    if (qteStarted) trigger_action(HA_DODGE);
    bool qteSuccess = qteStarted && !g.redQteActive && fabsf(g.slowmoT - PERFECT_DODGE_SLOWMO) < 0.02f && g.heroes[qteHero].cd[2] < 90.0f && g.sharedHp == qteHp;
    float clockSlow = g.stageClock; update_game(0.05f); bool slowed = fabs((double)g.stageClock - (double)clockSlow) < 0.03 && g.stageClock > clockSlow;
    check("QTE: 0.8s red-light dodge triggers 0.5s slow-mo + free character skill", qteStarted && qteSuccess && slowed);
    // 7a2b. 完美闪避回复 8% 最大共享生命（满血不溢出），且不改变 0.5 秒慢放
    {
        game_init(); start_stage(2, false, 0); g.state = GS_PLAY; g.heroLocked = false; g.forcedHero = -1; g.closeDelay = 0.0f; spawn_wave_now(W_MERC_OUTER);
        for (auto& e : g.enemies) e.spawnT = 0.0f;
        g.redQteActive = false; g.redQteCd = 0.0f; g.redQteT = 0.0f; g.slowmoT = 0.0f; g.sharedHp = g.sharedMaxHp * 0.5f; g.state = GS_PLAY;
        update_game(0.05f);
        bool qh = g.redQteActive; float healBefore = g.sharedHp, healMax = g.sharedMaxHp;
        g.stamina = MAX_STAMINA; g.dodging = false; if (qh) trigger_action(HA_DODGE);
        bool healOk = qh && fabsf(g.sharedHp - healBefore - healMax * .08f)<.01f && fabsf(g.slowmoT - PERFECT_DODGE_SLOWMO) < 0.02f;
        check("QTE: perfect dodge heals 8% max shared HP without touching 0.5s slow-mo", healOk);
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
    g.save.orbs[H_LJZ]=11;g.save.crests[H_LJZ]=5;g.save.orbPath[H_LJZ]=2;
    write_save(g.save);SaveData awardSave;load_save(awardSave);
    check("save: raid growth coexists with dialogue checkpoint",awardSave.orbs[H_LJZ]==11&&
          awardSave.crests[H_LJZ]==5&&awardSave.orbPath[H_LJZ]==2&&awardSave.resumeStage==ts&&awardSave.resumeBeat==tb);
    g.state=GS_EQUIP;g.training=false;layout_hits_offscreen();
    bool trainUI=click_action(HA_TRAIN,0);
    layout_hits_offscreen();
    trainUI=trainUI&&click_action(HA_INVEST,TAL_HP);
    SaveData progress;load_save(progress);
    check("training: click, save and keep checkpoint",trainUI&&progress.trained[TAL_HP]==1&&
          progress.resumeBeat==tb&&progress.orbs[H_LJZ]==11);
    g.save.unlockedStage=32;
    for(int i=0;i<8;i++)trigger_action(HA_INVEST,TAL_HP);
    int beforeRefund=g.save.unspent();grant_talent(TAL_HP);
    bool refunded=g.save.unspent()==beforeRefund+1&&talent_lv(TAL_HP)==5;
    float ratio=g.sharedHp/g.sharedMaxHp;
    trigger_action(HA_INVEST,TAL_COUNT);
    check("training: rank cap, chest refund and respec preserve HP fraction",refunded&&talent_lv(TAL_HP)==1&&
        g.save.unspent()==g.save.budget()&&fabsf(g.sharedHp/g.sharedMaxHp-ratio)<.001f);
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
    game_init(); start_stage(2, false, 6); g.arenaR=g.route.finish; g.state = GS_PLAY; g.enemies.clear();
    g.beatClearPending = true; g.exitGateActive = true; g.exitGateOpen = false; g.exitMode = 2; g.consoleUsed = false;
    g.exitGateX = g.arenaR - 22.0f; g.exitGateY = (g.arenaT + g.arenaB) * 0.5f + 12.0f;
    g.playerX=g.arenaL+20; g.playerY=206;
    update_game(1.f/60);
    check("interaction: remote console cannot be activated", g.interactPromptKind==0 && !g.exitGateOpen);
    for (auto& pr : g.props) if (pr.kind == 9) { g.playerX = pr.x + pr.w * 0.5f - 20.0f; g.playerY = pr.y + pr.h * 0.5f + 14.0f; break; }
    update_game(1.0f / 60.0f);
    bool consolePrompt = g.interactPrompt && g.interactPromptKind == 1;
    trigger_action(HA_INTERACT);
    bool consoleUnlocked = g.exitGateOpen && g.consoleUsed;
    int beatBefore = g.beatIdx; g.playerX = g.exitGateX; g.playerY = g.exitGateY;
    update_game(1.0f / 60.0f);
    bool advanced = g.beatIdx == beatBefore + 1;
    check("interaction: console unlocks exit, player walks out to advance", consolePrompt && consoleUnlocked && advanced);
    // 实际路段触发与推进。清场本身不能提前发出下一波。
    game_init();start_stage(2,false,0);
    spawn_wave_now(W_MERC_OUTER);g.enemies.clear();
    g.playerX=g.route.next-98;g.playerY=206;
    for(int i=0;i<85;i++)update_game(1.f/60);
    bool waiting=g.route.passage&&g.waveStep==0&&g.enemies.empty();
    spawn_enemy(ET_SNIPER,g.playerX+90,206);
    g.playerX=g.route.next;update_game(1.f/60);
    bool blocked=!g.route.passage&&g.waveStep==0;
    g.enemies.clear();
    spawn_enemy(ET_MERC,g.playerX-60,206);
    update_game(1.f/60);
    check("route: wait for travel, block sniper, carry a pursuer across the threshold",
          waiting&&blocked&&g.waveStep==1&&g.enemies.size()>1&&g.route.voiceT>0);
    start_stage(2,false,1);
    for(int i=0;i<120;i++)update_game(1.f/60);
    bool stopped=g.route.walkIn&&g.state==GS_PLAY;
    float corridorHp=g.sharedHp;
    g.keyDown[K_RIGHT]=true;
    for(int i=0;i<380&&g.state==GS_PLAY;i++)update_game(1.f/60);
    g.keyDown[K_RIGHT]=false;
    check("tunnel: corner, not elapsed time, starts dialogue without damage",
          stopped&&g.state==GS_DIALOGUE&&g.dlgId==DLG_TUNNEL_DESCEND&&g.dlgLine==1&&g.sharedHp==corridorHp);
    g.save.resumeStage=2;g.save.resumeBeat=1;g.save.resumeDlgLine=3;g.save.hasResume=true;
    g.state=GS_TITLE;trigger_action(HA_MENU_CONTINUE);
    check("tunnel: resume dialogue without walking twice",g.state==GS_DIALOGUE&&g.dlgLine==3&&!g.route.walkIn);
    start_stage(2,false,0);g.enemies.clear();g.props.clear();
    g.active=H_QYD;g.playerX=510;g.playerY=206;
    cast_skill(0);
    bool blades=g.projs.size()==3;
    for(auto& proj:g.projs)blades &= proj.parries==1;
    for(int i=0;i<6;i++){
        Projectile p{};p.fromPlayer=false;p.x=527;p.y=206;p.vx=-10;p.radius=5;
        p.kind=i==4?PK_ENEMY_SNIPER:PK_ENEMY_BULLET;
        if(i==5)p.homing=2;
        add_projectile(p);
    }
    update_projectiles(.012f);
    int left=0,protectedShots=0;
    for(auto& proj:g.projs)if(!proj.fromPlayer&&!proj.dead){
        ++left;
        if(proj.kind==PK_ENEMY_SNIPER||proj.homing>0)++protectedShots;
    }
    check("wind: each blade severs one bullet, never sniper or homing shots",blades&&left==3&&protectedShots==2);
    start_stage(2,false,0);g.active=H_CSJ;g.playerX=510;g.playerY=206;
    Enemy& marked=spawn_enemy(ET_HEAVY,565,206);marked.spawnT=0;marked.markT=2;marked.hp=marked.maxHp=1000;
    cast_skill(0);float cooldown=g.heroes[H_CSJ].cd[0];float first=g.playerX;
    bool ready=g.story.recastT>1.3f;cast_skill(0);float second=g.playerX;cast_skill(0);
    check("marked dash: one follow-up only, no reset of original cooldown",
          ready&&cooldown>0&&g.heroes[H_CSJ].cd[0]==cooldown&&first!=second&&second==g.playerX&&g.story.recastT==0);
    // 14. 三部曲与永久成长界面
    bool storyOk = STAGES.size() == MANOR+8 && !STAGES[PART_TWO].hasCombat && STAGES[PART_TWO + 3].hasCombat && STAGES[MANOR+6].hasCombat && STAGES.back().beats.size() >= 2;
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
    int bi = -1; for (int i = 0; i < (int)STAGES[PART_TWO + 2].beats.size(); i++) if (STAGES[PART_TWO + 2].beats[i].kind == BEAT_CHEST && STAGES[PART_TWO + 2].beats[i].chestKind == 0) { bi = i; break; }
    start_stage(PART_TWO + 2, false, bi);
    bool chestState = bi >= 0 && g.state == GS_CHEST && g.chestOpened == 0;
    layout_hits_offscreen();
    bool chestClick = click_action(HA_CHEST_OPEN, 0, false);
    bool chestReward = chestClick && g.chestOpened == 1 && accessory_owned(0) && g.chestRewardId == 0;
    trigger_action(HA_CHEST_SLOT, 0); bool chestSlot = g.save.equipSlots[0] == 0;
    trigger_action(HA_CHEST_TAKE); bool chestCont = g.state != GS_CHEST && g.beatIdx == bi + 1;
    check("chest: open after battle grants accessory and allows slot equip", chestState && chestReward && chestSlot && chestCont);
    game_init();
    int ti = -1; for (int i = 0; i < (int)STAGES[PART_TWO + 3].beats.size(); i++) if (STAGES[PART_TWO + 3].beats[i].kind == BEAT_CHEST && STAGES[PART_TWO + 3].beats[i].chestKind == 1) { ti = i; break; }
    start_stage(PART_TWO + 3, false, ti);
    bool talentState = ti >= 0 && g.state == GS_CHEST && g.chestOpened == 0;
    open_chest_now();
    bool talentOk = g.chestOpened == 1 && talent_lv(TAL_DODGE_CD) == 1 && stamina_rate() > 25.f;
    claim_chest_reward();
    check("talent orb: permanent stamina recovery upgrade from chest", talentState && talentOk && g.state != GS_CHEST);
    // 16. 旧版第一部通关存档自动接续神犬之渊
    std::string oldSave = std::string(getenv("TMPDIR") ? getenv("TMPDIR") : ".") + "/gouzu_old_save.cfg";
    { FILE* f = fopen(oldSave.c_str(), "w"); if (f) { fprintf(f, "version=2\nunlockedStage=6\ncleared=1\nlyzUnlocked=0\nscreenButtons=1\nresumeStage=6\nresumeBeat=0\nresumeDlgLine=0\nhasResume=0\n"); fclose(f); } }
    setenv("GOUZU_SAVE", oldSave.c_str(), 1); game_init();
    bool migrateOk = !g.save.cleared && g.save.lyzUnlocked && g.save.unlockedStage >= 7 && g.save.hasResume && g.save.resumeStage == 7;
    std::remove(oldSave.c_str()); setenv("GOUZU_SAVE", "/dev/null", 1);
    check("save: part 1 cleared save migrates to interlude without losing Li Yunze", migrateOk);
    // 新篇插入后，旧版第三部续玩位置、装备和已领取宝箱不能漂移。
    { FILE* f = fopen(oldSave.c_str(),"w");
      if (f) { fprintf(f,"version=3\nunlockedStage=24\nhasResume=1\nresumeStage=17\nresumeBeat=0\nresumeDlgLine=1\naccOwned=16\nequip0=4\nclaimedChests=260\ntalent0=2\n"); fclose(f); } }
    setenv("GOUZU_SAVE",oldSave.c_str(),1);
    game_init();
    bool migrated = g.save.version==6 && g.save.resumeStage==MANOR && g.save.unlockedStage==MANOR+7 &&
        g.save.resumeDlgLine==1 && g.save.equipSlots[0]==4 && accessory_owned(ACC_BELL) &&
        g.save.claimedChests==260 && g.save.talentLv[0]==2;
    write_save(g.save); game_init();
    check("save: v3 resume shifts once; gear, talents and chest bits survive",migrated && g.save.resumeStage==MANOR);
    trigger_action(HA_MENU_EQUIP);
    game_save_checkpoint(); game_init();
    check("save: closing equipment from title preserves dialogue", g.save.hasResume && g.save.resumeStage==MANOR && g.save.resumeDlgLine==1);
    { FILE* f=fopen(oldSave.c_str(),"w");
      if(f) {fprintf(f,"version=4\nunlockedStage=30\nhasResume=1\nresumeStage=27\nresumeBeat=4\nclaimedChests=512\n");fclose(f);} }
    game_init(); game_save_checkpoint(); game_init();
    check("save: v4 resumes at the original glacier boss exactly once",g.save.version==6 && g.save.resumeStage==SNOWLINE && g.save.resumeBeat==4 && g.save.claimedChests==512 && g.save.unlockedStage==MANOR+7);
    auto oldScene=[&](int st,int beat,int line,int dest,int pos){
        FILE* f=fopen(oldSave.c_str(),"w");
        if(!f)return false;
        fprintf(f,"version=5\nunlockedStage=34\nhasResume=1\nresumeStage=%d\nresumeBeat=%d\nresumeDlgLine=%d\nclaimedChests=512\n",st,beat,line);
        fclose(f); game_init();write_save(g.save);game_init();
        return g.save.resumeStage==st && g.save.resumeBeat==dest && g.save.resumeDlgLine==pos && g.save.claimedChests==512;
    };
    check("save: auction and pre-dawn split once",oldScene(PART_TWO+1,3,18,4,0) && oldScene(PART_TWO+1,4,0,5,0));
    check("save: keep atrium battle, chest and end",oldScene(TOWERS+1,1,0,1,0) && oldScene(TOWERS+1,3,0,4,0) && oldScene(TOWERS+1,4,0,5,0));
    check("save: reset revised corridor only",oldScene(TOWERS+3,0,16,0,0) && oldScene(MANOR,0,2,0,2));
    std::remove(oldSave.c_str()); setenv("GOUZU_SAVE","/dev/null",1);
    game_init(); g.save.unlockedStage=MANOR+7;
    trigger_action(HA_MENU_CHAPTERS); layout_hits_offscreen();
    bool paged=true;
    for(int tries=0; g.chapterScroll>INTERLUDE && tries<6; ++tries) {
        paged=click_action(HA_CHAPTER_PAGE,-8) && paged;
        layout_hits_offscreen();
    }
    layout_hits_offscreen();
    check("chapters: reach interlude by touch from endgame",paged && click_action(HA_CHAPTER,INTERLUDE) && g.stageIdx==INTERLUDE);
    game_init(); start_stage(6,false,(int)STAGES[6].beats.size()-1);
    bool bell = g.newKeepsake==ACC_BELL && accessory_owned(ACC_BELL);
    trigger_action(HA_CONTINUE);
    bool flow = g.stageIdx==INTERLUDE && !can_summon_liu();
    for (int i=INTERLUDE;i<PART_TWO;++i) {
        flow = flow && g.stageIdx==i && STAGES[i].id==i;
        for (const auto& b:STAGES[i].beats) if (b.kind==BEAT_DIALOGUE)
            flow = flow && b.dialogueId>=0 && b.dialogueId<(int)DIALOGUES.size() && !DIALOGUES[b.dialogueId].lines.empty();
        finish_stage(); trigger_action(HA_CONTINUE);
    }
    check("story: cemetery through six interlude chapters to flight",bell && flow && g.stageIdx==PART_TWO);
    game_init(); start_stage(INTERLUDE+1,false,1);
    bool absent = !can_summon_liu();
    start_stage(INTERLUDE+3,false,1);
    check("Liu: no guard until rescue; available again at bridge",absent && can_summon_liu());
    spawn_boss_phase(BOSS_HUO);
    Enemy& huo = g.enemies.front(); huo.spawnT=0; huo.attackCd=0;
    update_enemy(huo,0.01f); float locked=huo.aimY;
    g.playerY-=50; g.timeZeroT=1; update_enemy(huo,0.1f);
    check("resonance: lane stays locked, windup respects time zero",huo.act==0 && huo.aimY==locked && huo.actT<0.03f);
    g.timeZeroT=0; update_enemy(huo,0.71f);
    check("resonance: dodge outside lane avoids strike",huo.act==-1 && g.sharedHp==g.sharedMaxHp && !g.projs.empty());
    g.overclockT=5;
    Projectile shot; shot.fromPlayer=false; shot.x=g.playerX-60; shot.y=g.playerY; shot.vx=150;
    bool incoming = fabsf(predicted_impact(shot)-0.4f)<0.001f;
    shot.vx=-150; bool outgoing=predicted_impact(shot)==0;
    shot.vx=150; shot.homing=2;
    check("Tianyan: predict incoming straight shots only",incoming && outgoing && predicted_impact(shot)==0);

    game_init(); start_stage(2,false,0); g.closeDelay=10; g.props.clear();
    g.active=H_QYD; g.playerX=550; g.playerY=210;
    Enemy& dummy=spawn_enemy(ET_HEAVY,570,210); dummy.spawnT=0;
    grant_accessory(ACC_EARPIECE); equip_accessory_slot(0,ACC_EARPIECE);
    cast_skill(0); update_projectiles(0.01f);
    check("sonar: centre blade marks a surviving foe",g.projs.size()==3 && dummy.markT>1.7f);
    grant_accessory(ACC_BRACER); equip_accessory_slot(1,ACC_BRACER);
    g.active=H_CSJ; g.stamina=10; cast_skill(0);
    check("bracer: hit refunds 12 stamina",fabsf(g.stamina-22)<0.001f);
    g.playerX=dummy.x-12; g.playerY=dummy.y; g.active=H_LJZ; g.timeZeroT=0.02f;
    basic_attack(); float hpAfter=dummy.hp;
    bool cut=dummy.timeCuts==1; update_game(0.03f);
    check("time zero: stored cut resolves when time resumes",cut && dummy.timeCuts==0 && dummy.hp<hpAfter);
    game_init(); start_stage(INTERLUDE+4,false,1);
    grant_accessory(ACC_EMBER); equip_accessory_slot(0,ACC_EMBER);
    Enemy& foe=spawn_enemy(ET_HEAVY,600,200); foe.spawnT=0;
    spawn_enemy(ET_REN,601,200,0,true).spawnT=0;
    Zone eye; eye.kind=ZK_WIND_EYE; eye.x=600; eye.y=200; eye.radius=80; eye.fromPlayer=true; eye.age=1.3f;
    add_zone(eye); trigger_fire_synergy();
    check("firestorm: charged wind slows, ember stuns only non-boss",g.enemies[0].stunT>0 && g.enemies[0].slowT>0 && g.enemies[1].stunT==0);
    game_init(); start_stage(2,false,0); g.props.clear(); g.active=H_QYD;
    grant_accessory(ACC_BELL); equip_accessory_slot(0,ACC_BELL);
    shot.homing=0; shot.vx=0; shot.x=g.playerX+60; shot.y=g.playerY; add_projectile(shot);
    shot.x+=50; add_projectile(shot);
    g.redQteActive=true; g.redQteT=0.4f; trigger_action(HA_DODGE);
    check("bell: perfect dodge clears near shots only",g.projs.size()>=2 && g.projs[0].dead && !g.projs[1].dead);
    game_init(); start_stage(2,false,0); g.props.clear(); g.liuSummonT=2; g.liuHp=150;
    g.liuX=600; g.liuY=200; g.liuGuardR=100;
    shot.x=680; shot.y=200; add_projectile(shot); shot.x=730; add_projectile(shot);
    update_projectiles(0.01f);
    check("guard: only inside shots are blocked and arm a counter",g.projs.size()==1 && g.projs[0].x==730 && g.riposteT>0);
    // 后续主线与技能进化
    game_init(); start_stage(PART_THREE-1,false,0);
    bool route=true;
    for(int st=PART_THREE;st<=MANOR;st++){
        finish_stage();
        route=route && g.save.hasResume && g.save.resumeStage==st;
        trigger_action(HA_CONTINUE);
        route=route && g.stageIdx==st && STAGES[st].id==st && g.beatIdx==0 && g.state==GS_DIALOGUE;
        bool inParty=false;
        for(int i=0;i<g.rosterCount;i++) if(g.roster[i]==H_FZX) inParty=true;
        route=route && inParty==(st==MANOR) && hero_usable(H_FZX)==inParty;
    }
    check("main story: skybridge to rescue to Zhang; Fan rejoins at the cellar",route);
    game_init(); start_stage(ALLEY,false,1); g.props.clear();
    cast_skill(0); g.projs.clear();
    Projectile bullet; bullet.fromPlayer=false; bullet.x=g.playerX+45; bullet.y=g.playerY;
    bullet.vx=-120; bullet.kind=PK_ENEMY_BULLET;
    for(int i=0;i<6;i++)add_projectile(bullet);
    update_projectiles(.01f);
    int returned=0;
    for(auto& p:g.projs) if(p.fromPlayer && p.hero==H_LPY && p.vx>0) returned++;
    check("pure land: turns five shots, lets the sixth through",g.active==H_LPY && returned==5 && g.story.deflections==0 && g.projs.size()==6);
    start_stage(2,false,6);cast_skill(0);
    check("replay: before serum restores Judgement",g.story.pureT==0 && HEROES[H_LPY].skills[0].name==u8"审判·折射");
    start_stage(TOWERS,false,1);g.props.clear();g.closeDelay=3;
    auto& target=spawn_enemy(ET_HEAVY,g.playerX+90,g.playerY);
    target.spawnT=0; target.hp=target.maxHp=350;
    cast_skill(0);
    for(int i=0;i<42;i++){
        if(i==22)for(int j=0;j<3;j++){
            Projectile p{};p.kind=PK_ENEMY_BULLET;p.fromPlayer=false;p.x=g.story.bladeX;p.y=g.story.bladeY;
            add_projectile(p);
        }
        update_game(1.f/60);
    }
    int surviving=0;
    for(auto& p:g.projs)if(!p.fromPlayer&&!p.dead&&p.kind==PK_ENEMY_BULLET)++surviving;
    check("Murasame: return cuts at most two ordinary bullets",g.story.bladeParries==0&&surviving==1);
    check("Murasame: blade returns through target and banks a cut",g.story.bladeT<=0 && target.bladePass==2 && target.timeCuts>=1);
    g.story.sweepT=.5f; g.story.sweepX=g.playerX; g.story.sweepY=g.playerY;
    update_game(.05f);
    check("tower laser: time zero slows its warning",g.story.sweepT>.48f && g.story.sweepT<.5f);
    start_stage(PART_THREE,false,3);spawn_wave_now(W_SPILLWAY);
    cast_skill(0);
    bool blood=g.story.bloodUsed && g.story.bloodT>3 && !g.enemies.empty() && g.enemies[0].stunT>0;
    g.story.bloodT=0;cast_skill_hero(H_QYD,0);
    check("spillway: one blood burst per fight",blood && g.story.bloodT==0);
    start_stage(PART_TWO+8,false,1);spawn_boss_phase(BOSS_BLIND_BEAST);
    check("blind beast: start with ball, wind next",g.active==H_LPY && g.roster[next_hero_slot()]==H_HZX);
    trigger_action(HA_NEXT_HERO);
    g.enemies[0].spawnT=0;cast_skill(0);update_zones(.02f);
    check("blind beast: ash exposes armour",g.enemies[0].openingT>0);
    auto hitBy=[](int hero){
        auto& boss=g.enemies[0];boss.spawnT=0;
        Projectile p;p.hero=hero;p.x=boss.x;p.y=boss.y;p.dmg=10;
        add_projectile(p);update_projectiles(.01f);
    };
    start_stage(MANOR+1,false,1);g.props.clear();spawn_boss_phase(BOSS_ZHANG_CAVE);
    for(int i=0;i<4;i++)hitBy(H_QYD);
    bool mirror=g.enemies[0].mirrorCount==4 && g.enemies[0].openingT==0;
    hitBy(H_LJZ);
    check("mirror: changing attacker breaks a read",mirror && g.enemies[0].openingT>0);
    start_stage(MANOR+6,false,1);g.props.clear();spawn_boss_phase(BOSS_LINLI_2);
    hitBy(H_CSJ); bool covered=g.enemies[0].feeders==3 && !g.enemies[0].exposed;
    hitBy(H_LPY);g.story.sweepT=.5f;
    hitBy(H_CSJ);
    check("Indra: one cut still conducts",covered && g.enemies[0].gridLive() && !g.enemies[0].duel.broken);
    hitBy(H_CSJ);hitBy(H_CSJ);
    check("Indra: two severed, no third cut",g.enemies[0].feeders==1 && g.story.sweepT==0 && g.enemies[0].duel.broken);
    bool snow=HEROES[H_CSJ].skills[2].name==u8"刹那·十二倍音速";
    start_stage(0,false,0);
    check("Shana: snowline title restored on replay",snow && HEROES[H_CSJ].skills[2].name==u8"三十二倍音速");
    bool arrivals=true;
    int walks=0;
    for(auto& stage:STAGES)for(int i=0;i<int(stage.beats.size());++i){
        if(stage.beats[i].kind!=BEAT_DIALOGUE)continue;
        start_stage(stage.id,false,i);
        if(!g.route.walkIn)continue;
        ++walks; float start=g.playerX,hp=g.sharedHp;
        update_game(.04f);arrivals &= g.playerX==start && g.state==GS_PLAY;
        g.keyDown[K_RIGHT]=true;
        for(int j=0;j<440&&g.route.walkIn;j++)update_game(1.f/60);
        g.keyDown[K_RIGHT]=false;
        arrivals &= g.state==GS_DIALOGUE && g.sharedHp==hp && g.dlgId==stage.beats[i].dialogueId;
        g.state=GS_TITLE;trigger_action(HA_MENU_CONTINUE);
        arrivals &= g.state==GS_DIALOGUE && !g.route.walkIn;
    }
    check("six playable approaches: no auto-walk, right reaches scene, resume without retracing",arrivals&&walks==6);
    bool cycles=true;
    for(int st:{TOWERS+4,TOWERS+5,SNOWLINE,MANOR+5,MANOR+6}){
        game_init();start_stage(st,false,st==SNOWLINE?4:st==MANOR+5?2:1);
        unsigned used=0;int original=g.active;
        for(int i=0;i<g.rosterCount;i++){
            unsigned bit=1u<<g.active;cycles &= !(used&bit);used|=bit;
            g.quickCd=0;int next=g.roster[next_hero_slot()];trigger_action(HA_NEXT_HERO);
            cycles &= g.active==next && g.quickCd==4;
        }
        cycles &= original==g.active && g.roster[0]==H_QYD && g.roster[1]==H_CSJ;
    }
    check("boss quick cycles match portrait, cover roster, preserve number keys",cycles);
    // 17. 12 张剧情 CG 全部可渲染并登记继续热区
    game_init(); bool cgRenderOk = true;
    for (int id = 0; id < CG_COUNT; id++) { g.state = GS_CG; g.cgId = id; g.cgT = 0.5f; layout_hits_offscreen(); if (g.hits.empty()) cgRenderOk = false; }
    check("cg: all 12 story CGs render and register continue hit", cgRenderOk);
    game_init();start_stage(MANOR+5,false,2);
    for(int i=0;i<85;++i)update_game(1.f/60);
    bool loss=false,catchUp=false,reset=false;int lossBoss=-1;
    for(auto& e:g.enemies)if(e.alive&&e.boss){
        e.spawnT=0;
        lossBoss=e.id;
        float before=e.hp;
        damage_enemy_ignore_iframe(e,40,0xffffff,false);
        damage_enemy_ignore_iframe(e,60,0xffffff,false);
        loss=e.hp<before && e.lossHp==before && e.lossHold>0;
        break;
    }
    for(int i=0;i<24;i++)update_game(.05f);
    for(auto& now:g.enemies)if(now.id==lossBoss)catchUp=now.lossHp<=now.hp+.01f;
    check("boss: damage trails accumulate, then catch up",loss && catchUp);
    start_stage(MANOR+6,false,1);
    for(int i=0;i<85;i++)update_game(1.f/60);
    for(auto& e:g.enemies)if(e.boss)reset=e.lossHp==0 && e.lossHold==0;
    check("boss: new phase has no stale white bar",reset);
    auto prepareFight=[](int stage=2){
        game_init();start_stage(stage,false,0);
        g.state=GS_PLAY;g.heroLocked=false;g.forcedHero=-1;g.closeDelay=99;
        g.props.clear();g.enemies.clear();g.projs.clear();g.zones.clear();
        g.playerX=ARENA_X;g.playerY=206;g.switchCd=0;g.story={};
    };
    {
        prepareFight();
        auto& rush=spawn_enemy(ET_MUTANT,500,206);rush.spawnT=0;
        update_enemy(rush,.01f);float fixed=rush.aimX,life=g.sharedHp;
        g.playerY+=80;
        for(int k=0;k<65;k++)update_enemy(rush,1.f/60);
        check("enemy: dodge committed rush laterally",rush.recover>0&&fabsf(fixed-rush.x)<.1f&&g.sharedHp==life);
        prepareFight(TOWERS);
        auto& tank=spawn_enemy(ET_HEAVY,568,206);tank.spawnT=0;
        update_enemy(tank,.01f);
        bool guarded=tank.guard>0;
        damage_enemy(tank,10,false,0,0,0,false,g.active);
        float front=tank.maxHp-tank.hp;
        g.playerX=548;
        damage_enemy(tank,10,false,0,0,0,false,g.active);
        check("enemy: flank breaks shield and interrupts slam",guarded&&tank.maxHp-tank.hp>3*front&&tank.stunT>0&&!tank.guard);
        auto& warder=spawn_enemy(ET_POISON,618,206);warder.spawnT=0;
        update_enemy(warder,.01f);
        bool linking=warder.stance==5;
        damage_enemy(warder,3,false,0,0,0,false,g.active);
        check("enemy: interrupt ally ward",linking&&warder.stunT>0&&warder.stance==0);
        prepareFight(TOWERS);
        auto& captain=spawn_enemy(ET_REDSCARF,566,206,1);captain.spawnT=0;
        update_enemy(captain,.01f);update_enemy(captain,.5f);
        check("enemy: late second slash keeps initial facing",captain.stance==6&&captain.dirX>.95f);
        prepareFight();g.active=H_QYD;
        g.save.trained[TAL_DODGE_IFRAME]=2;g.save.equipSlots[0]=ACC_WHISTLE;
        do_dodge();take_damage(12,g.playerX);
        bool primed=g.story.echoT>0&&cur_hero().strikeT>0;
        g.dodging=false;g.dodgeIFrames=0;cur_hero().atkCd=0;basic_attack();
        check("growth: dodge counter consumed exactly once",primed&&g.story.echoT==0&&cur_hero().strikeT==0&&!g.projs.empty());
        g.save.equipSlots[0]=ACC_ICE;g.sharedHp=g.sharedMaxHp*.34f;
        life=g.sharedHp;take_damage(5,500,true);
        check("gear: low HP shield absorbs and starts lockout",life==g.sharedHp&&cur_hero().iceCd>29);
        prepareFight();g.active=H_LPY;g.save.equipSlots[0]=ACC_CRYSTAL;cur_hero().cd[0]=5;
        auto& dummy=spawn_enemy(ET_HEAVY,634,206);dummy.spawnT=0;
        for(int j=0;j<5;j++)damage_enemy(dummy,3,true,0,0,0,false,g.active);
        check("gear: burst of crits refunds U only once",fabsf(cur_hero().cd[0]-4.2f)<.001f);
    }
    prepareFight();
    {
        auto& victim=spawn_enemy(ET_HEAVY,625,206);victim.spawnT=0;
        damage_enemy(victim,8,false,0,0,0,false,g.active);
        auto& hit=cur_hero().touch;
        int seq=hit.serial;
        damage_enemy(victim,8,false,0,0,0,false,g.active);
        bool merged=hit.serial==seq;
        damage_enemy(victim,8,true,0,0,0,false,g.active);
        check("contact: same-frame hits merge and crit takes priority without blocking input",merged&&hit.weight==2&&hit.serial!=seq&&g.hitstop==0);
        trigger_action(HA_SHAKE);bool low=g.save.shakeScale()>0&&g.save.shakeScale()<.5f;
        trigger_action(HA_SHAKE);check("contact: reduced and disabled camera",low&&!g.save.shakeScale());
    }
    for(int phase:{BOSS_REN_1,BOSS_REN_2,BOSS_REN_3,BOSS_REN_4,BOSS_ZHANG_CAVE,BOSS_ZHANG_GLACIER,BOSS_LINLI_1,BOSS_LINLI_2}){
        prepareFight();spawn_boss_phase(phase);
        auto& e=g.enemies.front();e.spawnT=0;e.attackCd=1;e.barrageCd=0;
        update_boss(e,.01f);float lock=e.score.angle;
        bool warned=e.score.shape&&e.score.left>.55f;
        g.playerY+=62;
        for(int k=0;k<25;k++)update_boss(e,1.f/60);
        bool stable=e.score.angle==lock&&g.projs.empty();
        for(int k=0;k<150&&e.score.shape;k++)update_boss(e,1.f/60);
        check("score: tell, fixed line, punish, no simultaneous main move",warned&&stable&&e.recover>0&&e.act<0);
    }
    prepareFight();spawn_boss_phase(BOSS_REN_1);
    {
        auto& e=g.enemies.front();e.spawnT=0;g.texts.clear();
        float before=e.hp;
        for(int i=0;i<8;i++)damage_enemy(e,6,i==3,0,0,0xffffff,false,g.active);
        check("numbers: crit groups eight hits at actual HP loss",g.texts.size()==1&&
              g.texts[0].kind==N_CRIT&&fabs(g.texts[0].amount-before+e.hp)<.01);
        g.sharedHp=g.sharedMaxHp-6;heal_active(20);
        check("numbers: healing excludes excess",g.texts.size()==2&&g.texts.back().kind==N_HEAL&&g.texts.back().amount==6);
    }
    auto sendTestRound=[](float distance){
        Projectile p;p.kind=PK_ENEMY_BULLET;p.fromPlayer=false;p.ttl=5;
        p.x=g.playerX+distance;p.y=g.playerY;p.vx=-300;p.dmg=7;
        add_projectile(p);
    };
    prepareFight();
    int caster=g.active; cast_skill(2); trigger_action(HA_NEXT_HERO);layout_hits_offscreen();
    check("ultimate: retains caster during swap",g.active!=caster && g.story.ultimateT>0 && g.story.ultimateHero==caster);
    bool framed=true;int shots=0;
    for(auto& stage:STAGES)for(int n=0;n<int(stage.beats.size());++n){
        auto& b=stage.beats[n];
        if(b.kind!=BEAT_DIALOGUE) continue;
        start_stage(stage.id,false,n);
        if(g.route.walkIn){
            g.autoBot=true;
            for(int step=0;step<480&&g.route.walkIn;step++)update_game(1.f/60);
            g.autoBot=false;
        }
        auto& lines=DIALOGUES[b.dialogueId].lines;
        for(int j=0;j<int(lines.size());j++)if(lines[j].shot!=Shot::Wide){
            g.dlgLine=j;g.dlgChars=999;g.beatT=.86f;
            layout_hits_offscreen();
            bool advance=false;
            for(const auto& h:g.hits)advance|=h.action==HA_DIALOGUE_ADVANCE;
            framed &= advance && g.state==GS_DIALOGUE && g.dlgId==b.dialogueId;
            shots++;
        }
    }
    printf("  cutaways checked: %d\n",shots);
    check("story: cutaways render and can advance",framed && shots>0);
    bool gated=true,visible=true;
    for(int phase=0;phase<BOSS_COUNT;phase++){
        prepareFight();spawn_boss_phase(phase);
        auto& e=g.enemies.back();e.spawnT=0;
        float cap=boss_floor(e);
        damage_enemy_ignore_iframe(e,e.maxHp*5,0xffffff,false);
        bool script=phase==BOSS_REMNANT||phase==BOSS_LINLI_2||phase==BOSS_REN_4;
        gated&=script?(cap>0&&e.alive&&fabsf(e.hp-cap)<.05f):(cap==0 && !e.alive);
        visible&=boss_cue(e).tip[0]!=0;
        layout_hits_offscreen();
    }
    check("guard: only three story transitions prevent lethal damage",gated);
    check("guard: all phases render and have a pause hint",visible);
    prepareFight();spawn_boss_phase(BOSS_REN_2);
    auto& flame=g.enemies.back();flame.spawnT=0;flame.duel.age=3.59f;
    update_game(.03f);bool missed=!flame.duel.broken&&flame.duel.age<1;
    g.playerX=g.arenaL+42;g.playerY=206;flame.duel.age=3.59f;g.hitstop=0;update_game(.03f);
    check("furnace: only cover breaks the white flame",missed&&flame.duel.broken&&boss_floor(flame)==0);
    prepareFight();spawn_boss_phase(BOSS_REMNANT);
    auto& rem=g.enemies.back();rem.spawnT=0;rem.hp*=.7f;
    g.timeZeroT=3.6f;update_game(.03f);
    bool ticking=rem.duel.step==1&&rem.duel.window>=2.9f;
    rem.duel.window=.01f;update_game(.03f);
    check("remnant: missed tether rewinds, then resets",ticking&&!rem.duel.step&&rem.hp>.77f*rem.maxHp&&!rem.duel.broken);
    prepareFight();grant_accessory(ACC_GUARD);equip_accessory_slot(0,ACC_GUARD);
    take_damage(9999,g.playerX+20,true);bool aliveOnce=g.story.saved&&g.sharedHp>0;
    g.hurtInvuln=0;take_damage(9999,g.playerX+20,true);
    check("guard charm: no second rescue in one fight",aliveOnce&&g.sharedHp<=0);
    prepareFight();grant_accessory(ACC_H145);equip_accessory_slot(0,ACC_H145);
    g.redQteActive=true;g.redQteT=.4f;trigger_action(HA_DODGE);
    check("flight watch: perfect dodge grants sight",g.sonarT>=1.59f);
    prepareFight();grant_accessory(ACC_OWL);equip_accessory_slot(0,ACC_OWL);
    spawn_boss_phase(BOSS_WYVERN);g.enemies[0].spawnT=0;
    g.enemies[0].x=g.playerX+81;g.enemies[0].y=g.playerY;
    sendTestRound(18);trigger_action(HA_NEXT_HERO);
    check("owl: timed entry marks counter target, four seconds still apply",g.enemies[0].markT>=1.79f && g.quickCd==4.f);
    prepareFight(ALLEY);grant_accessory(ACC_PURE);equip_accessory_slot(0,ACC_PURE);
    g.active=H_LPY;cast_skill(0);g.projs.clear();
    float fullCd=g.heroes[H_LPY].cd[0];
    for(int j=0;j<4;j++)sendTestRound(44+j);
    update_projectiles(.01f);
    bool noRefund=g.heroes[H_LPY].cd[0]==fullCd;
    sendTestRound(44);sendTestRound(45);update_projectiles(.01f);
    check("pure wrist: fifth reflection only",noRefund && fullCd>1.2f && fabsf(g.heroes[H_LPY].cd[0]-fullCd+1.2f)<.001f);
    prepareFight();g.timeZeroT=3;
    for(int j=0;j<7;j++)sendTestRound(72+j*3);
    update_projectiles(.01f);
    int held=0;for(auto& p:g.projs)held+=p.suspended;
    g.timeZeroT=0;update_projectiles(.03f);
    check("time zero: six suspended, released along original path",held==6&&!g.projs.empty()&&!g.projs[0].suspended&&g.projs[0].x<g.playerX+72);
    prepareFight(ALLEY);g.active=H_LPY;
    grant_accessory(ACC_FEATHER);equip_accessory_slot(0,ACC_FEATHER);
    cast_skill(0);g.projs.clear();
    for(int j=0;j<5;j++)sendTestRound(45+j);
    update_projectiles(.01f);bool caught=g.story.caught==5;
    update_game(.02f);int returnCount=0;
    for(const auto& p:g.projs)if(p.fromPlayer&&p.hero==H_LPY&&!p.dead)++returnCount;
    check("sanctuary: fifth catch releases all five",caught&&g.story.caught==0&&returnCount==5);
    prepareFight(ALLEY);g.active=H_LJZ;
    grant_accessory(ACC_SHEATH);equip_accessory_slot(0,ACC_SHEATH);
    cast_skill(0);for(int j=0;j<29;j++)update_game(1.f/60);
    bool waited=g.story.bladeHold>0&&!g.story.bladeReturning;
    cast_skill(0);
    check("sheathed blade: hold and recall despite cooldown",waited&&g.story.recalling&&g.story.bladeReturning);
    // 300 * 0.52 = 156 px/s. At 24 px impact is still over 140 ms away.
    prepareFight();sendTestRound(24);trigger_action(HA_NEXT_HERO);
    check("switch: slowed round outside 140ms cannot trigger",g.quickCd>0 && g.story.counterT==0);
    prepareFight();sendTestRound(18);trigger_action(HA_NEXT_HERO);
    check("switch: oncoming bullet triggers counter",g.story.counterT>0&&g.story.counterCd>3);
    prepareFight();sendTestRound(18);g.projs[0].vy=450;trigger_action(HA_NEXT_HERO);
    check("switch: passing shot cannot trigger counter",g.story.counterT==0);
    prepareFight();g.state=GS_EQUIP;
    for(int j=0;j<ACC_COUNT;j++)grant_accessory(j);
    g.equipSel=ACC_COUNT-1;layout_hits_offscreen();
    int displayed=0;
    for(auto& h:g.hits)if(h.action==HA_EQUIP_ITEM&&h.y+h.h<522)displayed++;
    check("equipment: all items fit above details",displayed==ACC_COUNT);
    prepareFight();g.active=H_QYD;grant_accessory(ACC_MIRROR);equip_accessory_slot(0,ACC_MIRROR);
    g.redQteActive=true;g.redQteT=.45f;do_dodge();
    bool armed=g.story.echoT>2.9f;
    g.dodging=false;g.projs.clear();
    for(int j=0;j<2;j++){cur_hero().atkCd=0;basic_attack();}
    int images=0;
    for(auto& p:g.projs)images+=p.kind==PK_BLOOD_BLADE;
    check("prism: perfect dodge adds exactly one follow-up",armed&&images==1&&g.story.echoT==0);
    prepareFight();g.sceneId=SC_IRON_ALLEY;g.active=H_QYD;
    grant_accessory(ACC_THUNDER);equip_accessory_slot(0,ACC_THUNDER);
    for(int j=1;j<=2;j++)spawn_enemy(ET_MERC,g.playerX+65*j,206).spawnT=0;
    auto& arcTarget=g.enemies.back();float dryHp=arcTarget.hp;
    basic_attack();float wetHp=arcTarget.hp;cur_hero().atkCd=0;basic_attack();
    check("arc: rain chains once to a second target, then cools down",wetHp<dryHp&&arcTarget.hp==wetHp&&g.story.arcCd>1.7f);
    prepareFight();g.active=H_HZX;cast_skill(0);
    if(!g.zones.empty()){
        Projectile spark;spark.fromPlayer=true;spark.kind=PK_EMBER;spark.x=g.zones[0].x;spark.y=g.zones[0].y;
        spark.ttl=1;spark.hero=H_LYZ;add_projectile(spark);update_projectiles(.01f);
    }
    check("elements: passing ember ignites wind eye",!g.zones.empty()&&g.zones[0].kind==ZK_FIRESTORM);
    prepareFight();spawn_boss_phase(BOSS_HUO);
    auto& ruler=g.enemies.back();ruler.spawnT=0;ruler.act=0;ruler.actT=.52f;ruler.windupT=.7f;
    ruler.x=g.playerX+36;ruler.y=g.playerY;
    damage_enemy(ruler,5,false,0,0,0xffffff,false,H_CSJ);
    bool rulerBreak=ruler.duel.broken&&ruler.act==-1;
    ruler.act=1;ruler.actT=.47f;ruler.windupT=.7f;
    damage_enemy(ruler,5,false,0,0,0xffffff,false,H_LPY);
    check("ruler: slash cancels howl, well-timed return interrupts next swing",rulerBreak&&ruler.act==-1&&ruler.duel.interruptCd>0);
    prepareFight();g.active=H_CSJ;spawn_boss_phase(BOSS_REN_1);
    auto& crown=g.enemies.back();crown.spawnT=0;crown.x=g.playerX+45;crown.y=g.playerY;crown.duel.age=1;
    basic_attack();bool stillArmored=!crown.duel.broken;
    cast_skill(0);
    check("sovereignty: a normal hit cannot replace the Shana dash",stillArmored&&crown.duel.broken);
    // Trigger real controls and serialize settings through a legacy v6 file.
    setenv("GOUZU_SAVE",oldSave.c_str(),1);
    {FILE* f=fopen(oldSave.c_str(),"w");
     if(f){fprintf(f,"version=6\nunlockedStage=23\nresumeStage=17\nresumeBeat=2\nresumeDlgLine=1\nhasResume=1\nclaimedChests=260\naccOwned=16\nequip0=4\ntalent0=2\n");fclose(f);}}
    game_init();layout_hits_offscreen();
    bool opened=click_action(HA_BIND,0);
    trigger_action(HA_BIND,1);layout_hits_offscreen();
    click_action(HA_BIND,14);bind_input('U',true);bind_input('U',false);
    bool exchanged=opened&&g.draft.keys[4]=='U'&&g.draft.keys[5]=='J';
    trigger_action(HA_BIND,2);layout_hits_offscreen();
    click_action(HA_BIND,14);g.mouseX=1167;g.mouseY=602;trigger_action(HA_BIND,6);
    bool rejected=g.padError&&g.draft.pad[4].x==922;
    g.mouseX=820;g.mouseY=560;trigger_action(HA_BIND,6);trigger_action(HA_BIND,3);
    game_init();
    check("controls: legacy v6 retains bookmark, rewards and loadout",
        g.save.unlockedStage==23&&g.save.resumeStage==17&&g.save.resumeBeat==2&&
        g.save.resumeDlgLine==1&&g.save.hasResume&&g.save.claimedChests==260&&
        g.save.equipSlots[0]==4&&g.save.talentLv[0]==2);
    handle_keyval(GDK_KEY_u,true);handle_keyval(GDK_KEY_u,false);
    check("controls: swap colliding bindings, persist and release",exchanged&&g.keyPressed[K_ATTACK]&&!g.keyDown[K_ATTACK]&&!g.keyPressed[K_S1]);
    check("controls: reject overlaps, reload touch positions",rejected&&g.save.controls.validPad()&&g.save.controls.pad[4].x==820);
    trigger_action(HA_BIND,0);trigger_action(HA_BIND,1);trigger_action(HA_BIND,5);trigger_action(HA_BIND,4);
    check("controls: cancelling reset keeps custom key",key_name(K_ATTACK)=="U");
    write_save(g.save);std::remove(oldSave.c_str());game_init();
    check("save: fallback copy still resumes v6",g.save.resumeStage==17&&g.save.hasResume&&key_name(K_ATTACK)=="U");
    std::remove((oldSave+".bak").c_str());std::remove((tmpSave+".bak").c_str());
    setenv("GOUZU_SAVE","/dev/null",1);
    prepareFight();
    for(int i=0;i<3;i++){do_dodge();for(int j=0;j<5;j++)update_game(.05f);}
    do_dodge();
    check("stamina: three immediate dodges then exhausted",g.stamina<10&&!g.dodging);
    float energy=g.stamina;trigger_action(HA_PAUSE);update_game(.05f);
    check("stamina: no recovery on pause",g.stamina==energy);
    trigger_action(HA_RESUME);for(int j=0;j<26;j++)update_game(.05f);do_dodge();
    check("stamina: recovery enables new dodge",g.dodging&&g.stamina<15);
    prepareFight();g.rosterCount=2;g.activeSlot=0;g.active=g.roster[0]=H_QYD;g.roster[1]=H_CSJ;
    g.stamina=0;g.keyDown[K_RIGHT]=true;trigger_action(HA_NEXT_HERO);
    check("swap: empty bar allows directional entry dodge",g.active==H_CSJ&&g.dodging&&g.dodgeVX>0&&g.dodgeIFrames>0&&g.stamina==0);
    g.dodging=false;g.dodgeIFrames=0;switch_hero(1,true);
    check("swap: selecting current hero cannot dodge",!g.dodging&&!g.dodgeIFrames);
    g.keyDown[K_RIGHT]=false;g.switchCd=0;switch_hero(0,true);
    check("swap: no direction preserves position and stamina",g.dodging&&g.dodgeVX==0&&g.dodgeVY==0&&g.stamina==0);
    g.dodging=false;g.dodgeIFrames=0;cast_skill(1);
    check("swap: linked entry dodges without cost",g.active==H_CSJ&&g.dodging&&g.stamina==0);
    prepareFight();g.active=H_QYD;
    auto& dummy35=spawn_enemy(ET_HEAVY,g.playerX+33,g.playerY);
    dummy35.spawnT=0;dummy35.hp=dummy35.maxHp=500;
    basic_attack();g.heroes[H_QYD].atkCd=0;basic_attack();
    bool charged=g.story.wind==2;g.heroes[H_QYD].atkCd=0;basic_attack();
    check("wind: two hits arm the next cross cut",charged&&!g.story.wind);
    prepareFight();g.active=H_FZX;
    auto& scan=spawn_enemy(ET_HEAVY,g.playerX+30,g.playerY);
    scan.hp=scan.maxHp=500;scan.spawnT=0;
    for(int i=0;i<3;i++){g.heroes[H_FZX].atkCd=0;basic_attack();update_projectiles(.035f);}
    check("scan: three data bolts reveal target and jam shooter",scan.scanT>2.7f&&scan.shootCd>=.6f&&scan.slowT>0);
    prepareFight(TOWERS);g.active=H_LJZ;cast_skill(0);update_game(.05f);
    cast_skill(0);bool early=g.story.recalling&&g.story.bladeReturning;
    for(int i=0;i<9;++i)update_game(.05f);
    bool catchReady=g.story.catchT>1;basic_attack();
    check("blade: manual recall without sheath enables next strike",early&&catchReady&&g.story.catchT==0);
    prepareFight(TOWERS);g.active=H_LPY;cast_skill(0);
    bullet.x=g.playerX+45;bullet.y=g.playerY;
    for(int j=0;j<5;j++)add_projectile(bullet);
    update_projectiles(.01f);bool pressurized=g.story.pressure==5;g.projs.clear();cast_skill(2);
    check("serum: five parries power and widen railgun",pressurized&&!g.story.pressure&&!g.projs.empty()&&g.projs.back().radius==27&&g.projs.back().explodeR>0);
    game_init();start_stage(0,false,1);g.closeDelay=0;spawn_wave_now(W_TUTORIAL);
    g.tutorialStep=4;g.tutorialT=1;g.redQteCd=0;for(auto& e:g.enemies)e.spawnT=0;
    update_game(.03f);bool coachedRed=g.redQteActive&&g.redQteT>1;
    trigger_action(HA_DODGE);
    check("coach: practice red flash responds to real dodge",coachedRed&&g.tutPerfect&&g.slowmoT>0);
    layout_hits_offscreen();click_action(HA_TUTOR_SKIP,0);
    check("coach: player can dismiss without exiting combat",g.tutorialDone&&g.state==GS_PLAY);
#ifdef _WIN32
    bool validTag=false;
    check("release: compare numbers and reject unrelated tags",
        update35::release("{\"tag_name\":\"v4.2\"}",validTag)=="v4.2" && validTag &&
        update35::release("{\"tag_name\":\"v3.5\"}",validTag).empty() && validTag &&
        update35::release("{\"tag_name\":\"v4.0/..\"}",validTag).empty() && !validTag);
    check("release: only the stable tag for our repository",
        update35::published(R"({"draft": false, "prerelease":false})") &&
        !update35::published(R"({"draft":true,"prerelease":false})") &&
        !update35::published(R"({"draft":false,"prerelease":true})") &&
        !update35::published(R"({"tag_name":"v4.2"})") &&
        update35::redirectedTag(L"https://github.com/sgihe1145/gouzu/releases/tag/v4.2")=="v4.2" &&
        update35::redirectedTag(L"https://other.example/sgihe1145/gouzu/releases/tag/v4.2").empty() &&
        update35::redirectedTag(L"https://github.com/sgihe1145/gouzu/releases/tag/v4.0/evil").empty());
    check("release: package digest matches standard SHA256",
        update35::checksum("abc")=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
#endif
#include "device_checks.h"
    printf("UI TEST %s (pass=%d fail=%d)\n", fail == 0 ? "OK" : "FAILED", pass, fail);
    return fail == 0 ? 0 : 1;
}
static void print_help(const char* exe) {
    printf("狗族：工附晨曦 — 原生 2D 动作游戏\n");
    printf("用法: %s [选项]\n", exe);
    printf("  (无参数)        启动 GTK3 原生窗口\n");
    printf("  --shots DIR     渲染全部界面与演出截图到 DIR\n  --icon DIR      生成应用图标（传统/自适应）到 DIR\n");
    printf("  --balance-test  正常伤害倍率自动通关测试\n  --selftest      自动通关三部曲全剧情逻辑测试\n  --uitest        界面点击 / 换人 / 装备 / 宝箱 / 存档迁移 交互测试\n");
    printf("  --help          显示本帮助\n");
    printf("键位: WASD/方向键 移动 · J 普攻 · U/I/O 技能 · 空格/Shift 闪避 · 1-9 切换角色\n");
    printf("      Q / Tab 快速轮换 · B 显示/隐藏屏幕按键 · Enter/F 确认/对话 · Esc/P 暂停 · F11 全屏\n     装备界面：←→切换槽位 · ↑↓选择饰品 · Enter装备 · Backspace卸下 · Esc返回\n");
}

int main(int argc, char** argv) {
#ifdef _WIN32
    if(!getenv("GOUZU_FONT_PATH")) _putenv_s("GOUZU_FONT_PATH","HarmonyOSHans.ttf");
    // GTK's Windows backend does not see fonts registered with Fontconfig.
    // Set process variables too, since GTK may use a different C runtime.
    g_setenv("PANGOCAIRO_BACKEND","fc",TRUE);
    g_setenv("FONTCONFIG_PATH","etc/fonts",TRUE);
    g_setenv("FONTCONFIG_FILE","fonts.conf",TRUE);
    _putenv_s("PANGOCAIRO_BACKEND","fc");
    _putenv_s("FONTCONFIG_PATH","etc/fonts");
    _putenv_s("FONTCONFIG_FILE","fonts.conf");
#endif
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) { print_help(argv[0]); return 0; }
        if (!strcmp(argv[i], "--shots")) {
            setenv("GOUZU_SAVE", "/dev/null", 1);
            const char* dir = (i + 1 < argc) ? argv[i + 1] : "screenshots";
            register_fonts(); build_all_bg();
            return dump_shots(dir) ? 0 : 1;
        }
        if (!strcmp(argv[i], "--balance-test")) return run_selftest(false);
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
