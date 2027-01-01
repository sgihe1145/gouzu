// 狗族：工附晨曦 — Android NativeActivity 原生入口（EGL/GLES1 显示 + 触控 + 音频）
#include "core.h"
#include "update_ui.h"
#ifdef GOUZU_RAID
#include "../raid/control.h"
#endif
#include <android/native_activity.h>
#include <android/native_window.h>
#include <android/input.h>
#include <android/keycodes.h>
#include <android/looper.h>
#include <android/log.h>
#include <android/asset_manager.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <string>
#include <vector>
#include <mutex>
#include <map>
#include <thread>
#include <atomic>
#include <unistd.h>
#include <sys/stat.h>
#include <time.h>

#define LOG_TAG "gouzu"
#define ALOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define ALOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)
// 内部渲染分辨率：16:9，1280×720 设计稿整体缩放 0.75；像素场景 480×360 正好 2 倍整数放大
static const int RENDER_W = 1280, RENDER_H = 720;

// ============================ 最小 EGL / GLES1 声明 ============================
typedef void* EGLDisplay; typedef void* EGLConfig; typedef void* EGLSurface; typedef void* EGLContext;
typedef int EGLint; typedef unsigned int EGLBoolean; typedef unsigned int EGLenum; typedef void* EGLNativeDisplayType;
typedef ANativeWindow* EGLNativeWindowType;
extern "C" {
EGLDisplay eglGetDisplay(EGLNativeDisplayType);
EGLBoolean eglInitialize(EGLDisplay, EGLint*, EGLint*);
EGLBoolean eglChooseConfig(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*);
EGLBoolean eglGetConfigAttrib(EGLDisplay, EGLConfig, EGLint, EGLint*);
EGLSurface eglCreateWindowSurface(EGLDisplay, EGLConfig, EGLNativeWindowType, const EGLint*);
EGLContext eglCreateContext(EGLDisplay, EGLConfig, EGLContext, const EGLint*);
EGLBoolean eglDestroySurface(EGLDisplay, EGLSurface);
EGLBoolean eglDestroyContext(EGLDisplay, EGLContext);
EGLBoolean eglMakeCurrent(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
EGLBoolean eglSwapBuffers(EGLDisplay, EGLSurface);
EGLBoolean eglBindAPI(EGLenum);
EGLint eglGetError(void);
EGLBoolean eglTerminate(EGLDisplay);
}
static const EGLint EGL_DEFAULT_DISPLAY_ = 0;
static const EGLenum EGL_OPENGL_ES_API_ = 0x30A0;
static const EGLint EGL_OPENGL_ES_BIT_ = 0x0001, EGL_WINDOW_BIT_ = 0x0004, EGL_RENDERABLE_TYPE_ = 0x3040, EGL_SURFACE_TYPE_ = 0x3033;
static const EGLint EGL_RED_SIZE_ = 0x3024, EGL_GREEN_SIZE_ = 0x3023, EGL_BLUE_SIZE_ = 0x3022, EGL_ALPHA_SIZE_ = 0x3021, EGL_NONE_ = 0x3038;
static const EGLint EGL_CONTEXT_CLIENT_VERSION_ = 0x3098, EGL_NATIVE_VISUAL_ID_ = 0x302E;

typedef unsigned int GLenum; typedef unsigned char GLboolean; typedef unsigned int GLbitfield; typedef int GLint; typedef int GLsizei;
typedef unsigned char GLubyte; typedef float GLfloat; typedef float GLclampf; typedef unsigned int GLuint;
extern "C" {
void glViewport(GLint, GLint, GLsizei, GLsizei);
void glClearColor(GLclampf, GLclampf, GLclampf, GLclampf);
void glClear(GLbitfield);
void glGenTextures(GLsizei, GLuint*);
void glBindTexture(GLenum, GLuint);
void glTexParameteri(GLenum, GLenum, GLint);
void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
void glTexSubImage2D(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void*);
void glPixelStorei(GLenum, GLint);
void glEnable(GLenum); void glDisable(GLenum);
void glEnableClientState(GLenum); void glDisableClientState(GLenum);
void glVertexPointer(GLint, GLenum, GLsizei, const void*);
void glTexCoordPointer(GLint, GLenum, GLsizei, const void*);
void glDrawArrays(GLenum, GLint, GLsizei);
void glMatrixMode(GLenum); void glLoadIdentity(void);
void glOrthof(GLfloat, GLfloat, GLfloat, GLfloat, GLfloat, GLfloat);
void glColor4f(GLfloat, GLfloat, GLfloat, GLfloat);
void glTexEnvi(GLenum, GLenum, GLint);
const GLubyte* glGetString(GLenum);
}
static const GLbitfield GL_COLOR_BUFFER_BIT_ = 0x4000;
static const GLenum GL_TEXTURE_2D_ = 0x0DE1, GL_RGBA_ = 0x1908, GL_UNSIGNED_BYTE_ = 0x1401, GL_BGRA_EXT_ = 0x80E1;
static const GLenum GL_TEXTURE_MIN_FILTER_ = 0x2801, GL_TEXTURE_MAG_FILTER_ = 0x2800, GL_LINEAR_ = 0x2601, GL_CLAMP_TO_EDGE_ = 0x812F;
static const GLenum GL_UNPACK_ALIGNMENT_ = 0x0CF5, GL_VERTEX_ARRAY_ = 0x8074, GL_TEXTURE_COORD_ARRAY_ = 0x8078;
static const GLenum GL_PROJECTION_ = 0x1701, GL_MODELVIEW_ = 0x1700, GL_TRIANGLE_STRIP_ = 0x0005;
static const GLenum GL_TEXTURE_ENV_ = 0x2300, GL_TEXTURE_ENV_MODE_ = 0x2200, GL_REPLACE_ = 0x1E01, GL_EXTENSIONS_ = 0x1F03;

// ============================ 应用状态 ============================
static ANativeActivity* g_activity = nullptr;
#ifdef GOUZU_RAID
static std::string raid_java(const char* text,const char* payload=nullptr,const char* action="raidClipboard"){
    auto* vm=g_activity->vm;
    JNIEnv* env=nullptr;
    bool attach=vm->GetEnv((void**)&env,JNI_VERSION_1_6)!=JNI_OK;
    if(attach&&vm->AttachCurrentThread(&env,nullptr)!=JNI_OK)return {};
    std::string out;
    if(env->PushLocalFrame(8)==JNI_OK){
        auto obj=g_activity->clazz;
        auto cls=env->GetObjectClass(obj);
        auto method=payload?env->GetMethodID(cls,"roomPost","(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;"):
            env->GetMethodID(cls,action,"(Ljava/lang/String;)Ljava/lang/String;");
        if(method){
            auto param=text?env->NewStringUTF(text):nullptr;
            auto str=(jstring)(payload?env->CallObjectMethod(obj,method,param,env->NewStringUTF(payload)):
                env->CallObjectMethod(obj,method,param));
            if(!env->ExceptionCheck()&&str){
                auto* bytes=env->GetStringUTFChars(str,nullptr);
                if(bytes){out=bytes;env->ReleaseStringUTFChars(str,bytes);}
            }
        }
        env->PopLocalFrame(nullptr);
    }
    if(env->ExceptionCheck())env->ExceptionClear();
    if(attach)vm->DetachCurrentThread();
    return out;
}
extern "C" JNIEXPORT void JNICALL
Java_com_gouzu_chenxi_story_StoryActivity_updateStatus(JNIEnv*,jclass,jint status){
    appUpdate::status=status;
}
static std::mutex channelLock;
static int channelId=0;
static raid::Channel latestChannel;
static raid::Channel getChannel(int id){
    std::lock_guard<std::mutex> guard(channelLock);
    return id==channelId?latestChannel:nullptr;
}
extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_gouzu_chenxi_story_RaidSocket_outgoing(JNIEnv* env,jclass,jint id){
    auto s=getChannel(id);
    if(!s||s->failed)return nullptr;
    auto b=s->take(false);
    if(b.empty()&&s->closed)return nullptr;
    auto data=env->NewByteArray(b.size());
    if(data&&!b.empty())env->SetByteArrayRegion(data,0,b.size(),reinterpret_cast<const jbyte*>(b.data()));
    return data;
}
extern "C" JNIEXPORT void JNICALL
Java_com_gouzu_chenxi_story_RaidSocket_incoming(JNIEnv* env,jclass,jint id,jbyteArray data){
    auto s=getChannel(id);if(!s)return;
    if(!data||env->GetArrayLength(data)>1200){s->failed=true;return;}
    raid::Bytes b(env->GetArrayLength(data));
    env->GetByteArrayRegion(data,0,b.size(),reinterpret_cast<jbyte*>(b.data()));
    s->receive(std::move(b));
}
static void androidChannel(raid::Channel s,const std::string& origin){
    if(origin.rfind("https://",0)!=0){s->failed=true;return;}
    int id;
    {
        std::lock_guard<std::mutex> guard(channelLock);
        latestChannel=s;id=++channelId;
    }
    auto url="wss"+origin.substr(5);
    if(raid_java(url.c_str(),std::to_string(id).c_str())!="ok")s->failed=true;
}
#endif
static std::mutex g_frameMtx;
static std::mutex g_inMtx;
static ANativeWindow* g_window = nullptr;
static int g_winGen = 0;
static AInputQueue* g_inputQueue = nullptr;
static std::atomic<bool> g_running{ false };
static std::atomic<bool> g_appPaused{ false };
static std::thread g_renderThread;
static EGLDisplay g_dpy = nullptr; static EGLSurface g_surf = nullptr; static EGLContext g_ctx = nullptr;
static bool g_eglReady = false;
static GLuint g_tex = 0; static bool g_useBgra = false;
static uint8_t* g_rgbaBuf = nullptr;
static float g_vpX = 0, g_vpY = 0, g_vpW = 1280, g_vpH = 720; // 设计坐标映射参考的视口（屏幕像素）
static int g_screenW = 1, g_screenH = 1;

struct TouchMsg { int action; int pointerId; float x, y; };
static std::atomic<bool> titleReady{false};
extern "C" JNIEXPORT jboolean JNICALL
Java_com_gouzu_chenxi_story_StoryActivity_titleReady(JNIEnv*,jclass) {
    return titleReady.load()?JNI_TRUE:JNI_FALSE;
}
static int android_binding(int code){
    if(code>=AKEYCODE_A&&code<=AKEYCODE_Z)return 'A'+code-AKEYCODE_A;
    if(code>=AKEYCODE_0&&code<=AKEYCODE_9)return '0'+code-AKEYCODE_0;
    switch(code){
        case AKEYCODE_SPACE:return ' ';
        case AKEYCODE_MINUS:return '-';
        case AKEYCODE_EQUALS:return '=';
        case AKEYCODE_LEFT_BRACKET:return '[';
        case AKEYCODE_RIGHT_BRACKET:return ']';
        case AKEYCODE_SLASH:return '/';
        case AKEYCODE_COMMA:return ',';
        case AKEYCODE_PERIOD:return '.';
        case AKEYCODE_SEMICOLON:return ';';
        case AKEYCODE_APOSTROPHE:return 39;
        default:return 0;
    }
}
static int g_joyId = -1;
static bool g_holdBasic[16] = { false };

static double now_sec() { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec + ts.tv_nsec * 1e-9; }

// ============================ 资源与字体 ============================
static bool extract_asset(AAssetManager* mgr, const char* name, const std::string& dest) {
    if (!mgr) return false;
    AAsset* a = AAssetManager_open(mgr, name, AASSET_MODE_BUFFER);
    if (!a) { ALOGE("asset missing: %s", name); return false; }
    FILE* f = fopen(dest.c_str(), "wb");
    if (!f) { AAsset_close(a); ALOGE("cannot write %s", dest.c_str()); return false; }
    char buf[65536]; int n;
    while ((n = AAsset_read(a, buf, sizeof(buf))) > 0) { if (fwrite(buf, 1, (size_t)n, f) != (size_t)n) break; }
    fclose(f); AAsset_close(a);
    return true;
}
static void setup_environment(ANativeActivity* a) {
    const char* dir = a->internalDataPath;
    if (!dir) { ALOGE("internalDataPath is null"); return; }
    std::string base(dir); mkdir(base.c_str(), 0700);
    std::string cache = base + "/fc-cache"; mkdir(cache.c_str(), 0700);
    std::string font = base + "/HarmonyOSHans.ttf";
    struct stat st;
    if (stat(font.c_str(), &st) != 0 || st.st_size < 1000000) extract_asset(a->assetManager, "HarmonyOSHans.ttf", font);
    std::string conf = base + "/fonts.conf";
    {
        FILE* f = fopen(conf.c_str(), "w");
        if (f) {
            fprintf(f, "<?xml version=\"1.0\"?>\n<!DOCTYPE fontconfig SYSTEM \"fonts.dtd\">\n<fontconfig>\n  <dir>%s</dir>\n  <cachedir>%s</cachedir>\n  <config><rescan><int>0</int></rescan></config>\n</fontconfig>\n", base.c_str(), cache.c_str());
            fclose(f);
        }
    }
    setenv("FONTCONFIG_FILE", conf.c_str(), 1);
    setenv("GOUZU_FONT_PATH", font.c_str(), 1);
    setenv("HOME", base.c_str(), 1);
    setenv("XDG_CACHE_HOME", cache.c_str(), 1);
    setenv("GOUZU_AUDIO", "1", 1);
    // 存档必须写入应用私有目录（相对路径在 Android 下不可写，会导致退出丢档）
    std::string saveFile = base + "/save.cfg";
    setenv("GOUZU_SAVE", saveFile.c_str(), 1);
    ALOGI("save path %s", saveFile.c_str());
}

// ============================ 触控映射 ============================
static bool to_design(float sx, float sy, float& dx, float& dy) {
    if (g_vpW <= 1 || g_vpH <= 1) return false;
    dx = (sx - g_vpX) / g_vpW * DESIGN_W;
    dy = (sy - g_vpY) / g_vpH * DESIGN_H;
    return dx >= 0 && dy >= 0 && dx <= DESIGN_W && dy <= DESIGN_H;
}
static bool dispatch_click_design(float dx, float dy) {
    for (int i = (int)g.hits.size() - 1; i >= 0; i--) {
        const UIHit& h = g.hits[i];
        bool hitIt = false;
        if (h.circle) { float ddx = dx - h.x, ddy = dy - h.y; hitIt = (ddx * ddx + ddy * ddy <= h.w * h.w); }
        else hitIt = (dx >= h.x && dx <= h.x + h.w && dy >= h.y && dy <= h.y + h.h);
        if (!hitIt) continue;
        g.mouseX=dx;g.mouseY=dy;
        bool basic = (h.action == HA_BASIC);
        trigger_action(h.action, h.arg);
        return basic;
    }
    return false;
}
static void handle_touch(const TouchMsg& m) {
    float dx = 0, dy = 0;
    bool inside = to_design(m.x, m.y, dx, dy);
    int act = m.action & AMOTION_EVENT_ACTION_MASK;
    int pid = m.pointerId;
    if (act == AMOTION_EVENT_ACTION_DOWN || act == AMOTION_EVENT_ACTION_POINTER_DOWN) {
        if (!inside) return;
        touch_used();
        if (g.state == GS_PLAY && !g.rosterOpen && !g.comboSelecting && !g.comboAnimating && (g.save.screenButtons
#ifdef GOUZU_RAID
               ||raid::fighting()
#endif
               ) && g_joyId < 0 && dx < 560.0f && dy > 230.0f) {
            g_joyId = pid; touch_joystick_begin(dx, dy);
        } else {
            bool basic = dispatch_click_design(dx, dy);
            if (basic && pid >= 0 && pid < 16) g_holdBasic[pid] = true;
        }
    } else if (act == AMOTION_EVENT_ACTION_MOVE) {
        if (pid == g_joyId && g.state == GS_PLAY && !g.rosterOpen && !g.comboSelecting && !g.comboAnimating && g.joyHeld) {
            // 动态摇杆：以按下点为圆心，手指滑出设计区域仍持续响应
            touch_joystick_update(dx, dy);
        }
    } else if (act == AMOTION_EVENT_ACTION_UP || act == AMOTION_EVENT_ACTION_POINTER_UP || act == AMOTION_EVENT_ACTION_CANCEL) {
        if (pid == g_joyId) { g_joyId = -1; g.joyHeld = false; g.joyX = 0.0f; g.joyY = 0.0f; }
        if (pid >= 0 && pid < 16) g_holdBasic[pid] = false;
    }
}
#include "android_input.h"

using android_input::Kind;
using android_input::Event;

// InputManager and the NativeActivity input queue run on the main looper.
// Keep a device catalogue there so a D-pad key with source KEYBOARD can
// still be distinguished from an actual keyboard arrow.
static std::map<int,bool> g_padDevices;
extern "C" JNIEXPORT void JNICALL
Java_com_gouzu_chenxi_story_StoryActivity_deviceChange(JNIEnv*,jclass,jint id,jboolean pad,jboolean useRx){
    if(pad)g_padDevices[id]=useRx;
    else g_padDevices.erase(id);
    std::lock_guard<std::mutex> lk(g_inMtx);
    android_input::messages.push_back({pad?Kind::Added:Kind::Removed,id});
}
static void process_input_messages() {
    std::vector<Event> batch;
    { std::lock_guard<std::mutex> lk(g_inMtx); batch.swap(android_input::messages); }
    for(const auto& m:batch){
        switch(m.kind){
            case Kind::Touch:handle_touch({m.action,m.code,m.x,m.y});continue;
            case Kind::Added:case Kind::Removed:android_input::device(m);continue;
            case Kind::PadMotion:case Kind::PadKey:android_input::pad(m);continue;
            case Kind::Mouse:case Kind::MouseKey:android_input::mouse(m);continue;
            case Kind::Key:break;
        }
        bool down=m.action==AKEY_EVENT_ACTION_DOWN;
        int kc=m.code;
        if(kc==AKEYCODE_BACK || kc==AKEYCODE_ESCAPE){
            if(!down)continue;
            if(g.editMode)control_action(4);
            else if(g.state==GS_TITLE || g.state==GS_CREDITS){
                if(g_activity)ANativeActivity_finish(g_activity);
            }else g.keyPressed[K_CANCEL]=true;
            continue;
        }
#ifdef GOUZU_RAID
        if(raid::numberKey(kc==AKEYCODE_DEL?8:kc==AKEYCODE_ENTER?13:android_binding(kc),down))continue;
#endif
        if(int code=android_binding(kc)){bind_input(code,down);continue;}
        int k=kc==AKEYCODE_DPAD_LEFT?K_LEFT:kc==AKEYCODE_DPAD_RIGHT?K_RIGHT:
            kc==AKEYCODE_DPAD_UP?K_UP:kc==AKEYCODE_DPAD_DOWN?K_DOWN:
            kc==AKEYCODE_TAB?K_TAB:kc==AKEYCODE_SHIFT_LEFT||kc==AKEYCODE_SHIFT_RIGHT?K_DODGE:K_CONFIRM;
        if(down&&!g.keyDown[k])g.keyPressed[k]=true;
        g.keyDown[k]=down;
    }
    // 按住普攻按钮连发
    if (g.state == GS_PLAY && !g.rosterOpen && !g.comboSelecting && !g.comboAnimating) {
        for (int i = 0; i < 16; i++) if (g_holdBasic[i]) {
#ifdef GOUZU_RAID
            if(raid::active)g.keyPressed[K_ATTACK]=true;
            else
#endif
                basic_attack();
            break;
        }
    }
}
static int32_t input_looper_cb(int fd, int events, void* data) {
    (void)fd; (void)events; (void)data;
    AInputQueue* q = g_inputQueue; if (!q) return 1;
    AInputEvent* ev = nullptr;
    while (AInputQueue_getEvent(q, &ev) >= 0) {
        if (AInputQueue_preDispatchEvent(q, ev)) continue;
        int handled=0;
        const int device=AInputEvent_getDeviceId(ev);
        const int source=AInputEvent_getSource(ev);
        auto is=[source](int mask){return (source&mask)==mask;};
        auto descriptor=g_padDevices.find(device);
        auto send=[&](const Event& m){
            std::lock_guard<std::mutex> lk(g_inMtx);
            android_input::messages.push_back(m);
        };
        if(AInputEvent_getType(ev)==AINPUT_EVENT_TYPE_MOTION){
            const int raw=AMotionEvent_getAction(ev);
            const int action=raw&AMOTION_EVENT_ACTION_MASK;
            const size_t count=AMotionEvent_getPointerCount(ev);
            if(is(AINPUT_SOURCE_JOYSTICK)){
                Event m{Kind::PadMotion,device,action};
                if(count){
                    auto axis=[ev](int a){return AMotionEvent_getAxisValue(ev,a,0);};
                    bool useRx=descriptor!=g_padDevices.end() && descriptor->second;
                    m.x=axis(AMOTION_EVENT_AXIS_X);m.y=axis(AMOTION_EVENT_AXIS_Y);
                    m.rx=axis(useRx?AMOTION_EVENT_AXIS_RX:AMOTION_EVENT_AXIS_Z);
                    m.ry=axis(useRx?AMOTION_EVENT_AXIS_RY:AMOTION_EVENT_AXIS_RZ);
                    m.lt=std::max(axis(AMOTION_EVENT_AXIS_LTRIGGER),axis(AMOTION_EVENT_AXIS_BRAKE));
                    m.rt=std::max(axis(AMOTION_EVENT_AXIS_RTRIGGER),axis(AMOTION_EVENT_AXIS_GAS));
                    m.hatX=axis(AMOTION_EVENT_AXIS_HAT_X);m.hatY=axis(AMOTION_EVENT_AXIS_HAT_Y);
                }
                send(m);handled=1;
            }else if(is(AINPUT_SOURCE_MOUSE)){
                Event m{Kind::Mouse,device,action,AMotionEvent_getButtonState(ev)};
                if(count){
                    m.x=AMotionEvent_getX(ev,0);m.y=AMotionEvent_getY(ev,0);
                    if(action==AMOTION_EVENT_ACTION_SCROLL)m.scroll=AMotionEvent_getAxisValue(ev,AMOTION_EVENT_AXIS_VSCROLL,0);
                }
                send(m);handled=1;
            }else if(is(AINPUT_SOURCE_TOUCHSCREEN)||is(AINPUT_SOURCE_STYLUS)){
                size_t first=(raw&AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)>>AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
                const bool all=action==AMOTION_EVENT_ACTION_MOVE||action==AMOTION_EVENT_ACTION_CANCEL;
                for(size_t i=all?0:first;i<count && (all||i==first);i++)
                    send({Kind::Touch,device,action,AMotionEvent_getPointerId(ev,i),AMotionEvent_getX(ev,i),AMotionEvent_getY(ev,i)});
                handled=1;
            }
        }else if(AInputEvent_getType(ev)==AINPUT_EVENT_TYPE_KEY){
            int kc=AKeyEvent_getKeyCode(ev),act=AKeyEvent_getAction(ev);
            int pad=android_input::pad_key(kc,descriptor!=g_padDevices.end()||is(AINPUT_SOURCE_GAMEPAD)||is(AINPUT_SOURCE_JOYSTICK));
            bool side=is(AINPUT_SOURCE_MOUSE)&&(kc==AKEYCODE_BACK||kc==AKEYCODE_FORWARD);
            if(pad>=0||side||android_binding(kc)||kc==AKEYCODE_BACK||kc==AKEYCODE_ESCAPE||
                 kc==AKEYCODE_ENTER||kc==AKEYCODE_TAB||kc==AKEYCODE_SHIFT_LEFT||
                 kc==AKEYCODE_SHIFT_RIGHT||(kc>=AKEYCODE_DPAD_UP&&kc<=AKEYCODE_DPAD_CENTER)){
                handled=1;
                if(act==AKEY_EVENT_ACTION_UP || (act==AKEY_EVENT_ACTION_DOWN && !AKeyEvent_getRepeatCount(ev))){
                    if(side)send({Kind::MouseKey,device,act,kc==AKEYCODE_BACK?3:4});
                    else if(pad>=0)send({Kind::PadKey,device,act,pad});
                    else send({Kind::Key,device,act,kc});
                }
            }
        }
        AInputQueue_finishEvent(q, ev, handled);
    }
    return 1;
}

// ============================ EGL / GLES ============================
static void destroy_egl() {
    if (g_dpy) {
        if (g_surf) eglDestroySurface(g_dpy, g_surf);
        if (g_ctx) eglDestroyContext(g_dpy, g_ctx);
        eglMakeCurrent(g_dpy, nullptr, nullptr, nullptr);
    }
    g_surf = nullptr; g_ctx = nullptr; g_dpy = nullptr; g_eglReady = false; g_tex = 0;
}
static bool init_egl(ANativeWindow* win) {
    g_dpy = eglGetDisplay((EGLNativeDisplayType)EGL_DEFAULT_DISPLAY_);
    if (!g_dpy) { ALOGE("eglGetDisplay failed"); return false; }
    EGLint maj = 0, min = 0;
    if (!eglInitialize(g_dpy, &maj, &min)) { ALOGE("eglInitialize failed 0x%x", eglGetError()); g_dpy = nullptr; return false; }
    eglBindAPI(EGL_OPENGL_ES_API_);
    EGLConfig cfg = nullptr; EGLint num = 0;
    EGLint cfgAttrs[] = {
        EGL_RENDERABLE_TYPE_, EGL_OPENGL_ES_BIT_, EGL_SURFACE_TYPE_, EGL_WINDOW_BIT_,
        EGL_RED_SIZE_, 8, EGL_GREEN_SIZE_, 8, EGL_BLUE_SIZE_, 8, EGL_ALPHA_SIZE_, 8, EGL_NONE_
    };
    if (!eglChooseConfig(g_dpy, cfgAttrs, &cfg, 1, &num) || num < 1) {
        // 回退：不要求 alpha
        EGLint cfgAttrs2[] = { EGL_RENDERABLE_TYPE_, EGL_OPENGL_ES_BIT_, EGL_SURFACE_TYPE_, EGL_WINDOW_BIT_, EGL_RED_SIZE_, 8, EGL_GREEN_SIZE_, 8, EGL_BLUE_SIZE_, 8, EGL_NONE_ };
        if (!eglChooseConfig(g_dpy, cfgAttrs2, &cfg, 1, &num) || num < 1) { ALOGE("eglChooseConfig failed"); eglTerminate(g_dpy); g_dpy = nullptr; return false; }
    }
    EGLint visual = 0;
    if (eglGetConfigAttrib(g_dpy, cfg, EGL_NATIVE_VISUAL_ID_, &visual) && visual > 0) ANativeWindow_setBuffersGeometry(win, 0, 0, visual);
    g_surf = eglCreateWindowSurface(g_dpy, cfg, win, nullptr);
    if (!g_surf) { ALOGE("eglCreateWindowSurface failed 0x%x", eglGetError()); eglTerminate(g_dpy); g_dpy = nullptr; return false; }
    EGLint ctxAttrs[] = { EGL_CONTEXT_CLIENT_VERSION_, 1, EGL_NONE_ };
    g_ctx = eglCreateContext(g_dpy, cfg, nullptr, ctxAttrs);
    if (!g_ctx) { ALOGE("eglCreateContext failed 0x%x", eglGetError()); eglDestroySurface(g_dpy, g_surf); g_surf = nullptr; eglTerminate(g_dpy); g_dpy = nullptr; return false; }
    if (!eglMakeCurrent(g_dpy, g_surf, g_surf, g_ctx)) { ALOGE("eglMakeCurrent failed 0x%x", eglGetError()); return false; }
    const char* ext = (const char*)glGetString(GL_EXTENSIONS_);
    bool extBgra = ext && strstr(ext, "GL_EXT_texture_format_BGRA8888") != nullptr;
    g_useBgra = false; // 固定走 CPU RGBA 转换，避免部分 GLES1 驱动 BGRA 内部格式不兼容
    ALOGI("ext BGRA=%d, forced RGBA path", (int)extBgra);
    glGenTextures(1, &g_tex); glBindTexture(GL_TEXTURE_2D_, g_tex);
    glTexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MIN_FILTER_, GL_LINEAR_);
    glTexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MAG_FILTER_, GL_LINEAR_);
    glTexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MIN_FILTER_, GL_LINEAR_);
    glPixelStorei(GL_UNPACK_ALIGNMENT_, 1);
    glTexImage2D(GL_TEXTURE_2D_, 0, GL_RGBA_, RENDER_W, RENDER_H, 0, g_useBgra ? GL_BGRA_EXT_ : GL_RGBA_, GL_UNSIGNED_BYTE_, nullptr);
    glDisable(0x0B71); // GL_DEPTH_TEST
    glDisable(0x0BE2); // GL_BLEND
    g_eglReady = true;
    ALOGI("EGL ready %d.%d, renderer=%s, bgra=%d", (int)maj, (int)min, glGetString(0x1F01) ? (const char*)glGetString(0x1F01) : "?", (int)g_useBgra);
    return true;
}
static double g_profConvert = 0, g_profUpload = 0, g_profSwap = 0;
static void upload_and_draw(cairo_surface_t* surf, int ww, int hh) {
    cairo_surface_flush(surf);
    const uint8_t* src = cairo_image_surface_get_data(surf);
    int stride = cairo_image_surface_get_stride(surf);
    glBindTexture(GL_TEXTURE_2D_, g_tex);
    double _t0 = now_sec();
    if (g_useBgra) {
        if (stride == RENDER_W * 4) glTexSubImage2D(GL_TEXTURE_2D_, 0, 0, 0, RENDER_W, RENDER_H, GL_BGRA_EXT_, GL_UNSIGNED_BYTE_, src);
        else { for (int y = 0; y < RENDER_H; y++) glTexSubImage2D(GL_TEXTURE_2D_, 0, 0, y, RENDER_W, 1, GL_BGRA_EXT_, GL_UNSIGNED_BYTE_, src + (size_t)y * stride); }
    } else {
        if (!g_rgbaBuf) g_rgbaBuf = (uint8_t*)malloc((size_t)RENDER_W * RENDER_H * 4);
        for (int y = 0; y < RENDER_H; y++) {
            const uint8_t* s = src + (size_t)y * stride; uint8_t* d = g_rgbaBuf + (size_t)y * RENDER_W * 4;
            for (int x = 0; x < RENDER_W; x++) { d[x * 4 + 0] = s[x * 4 + 2]; d[x * 4 + 1] = s[x * 4 + 1]; d[x * 4 + 2] = s[x * 4 + 0]; d[x * 4 + 3] = s[x * 4 + 3]; }
        }
        glTexSubImage2D(GL_TEXTURE_2D_, 0, 0, 0, RENDER_W, RENDER_H, GL_RGBA_, GL_UNSIGNED_BYTE_, g_rgbaBuf);
    }
    double _t1 = now_sec(); g_profConvert = _t1 - _t0;

    // 计算 16:9 等比视口（Android 屏幕通常更长，左右/上下黑边）
    int vw = ww, vh = (int)((float)ww * DESIGN_H / DESIGN_W);
    if (vh > hh) { vh = hh; vw = (int)((float)hh * DESIGN_W / DESIGN_H); }
    int vx = (ww - vw) / 2, vy = (hh - vh) / 2;
    g_vpX = (float)vx; g_vpY = (float)vy; g_vpW = (float)vw; g_vpH = (float)vh; g_screenW = ww; g_screenH = hh;
    glViewport(0, 0, ww, hh);
    glClearColor(0.008f, 0.012f, 0.025f, 1.0f); glClear(GL_COLOR_BUFFER_BIT_);
    glViewport(vx, vy, vw, vh);
    glMatrixMode(GL_PROJECTION_); glLoadIdentity(); glOrthof(0.0f, 1.0f, 0.0f, 1.0f, -1.0f, 1.0f);
    glMatrixMode(GL_MODELVIEW_); glLoadIdentity();
    glEnable(GL_TEXTURE_2D_); glBindTexture(GL_TEXTURE_2D_, g_tex);
    glTexEnvi(GL_TEXTURE_ENV_, GL_TEXTURE_ENV_MODE_, GL_REPLACE_);
    glColor4f(1, 1, 1, 1);
    static const GLfloat verts[] = { 0, 0, 1, 0, 0, 1, 1, 1 };
    static const GLfloat texc[] = { 0, 1, 1, 1, 0, 0, 1, 0 };
    glEnableClientState(GL_VERTEX_ARRAY_); glEnableClientState(GL_TEXTURE_COORD_ARRAY_);
    glVertexPointer(2, 0x1406 /*GL_FLOAT*/, 0, verts); glTexCoordPointer(2, 0x1406, 0, texc);
    glDrawArrays(GL_TRIANGLE_STRIP_, 0, 4);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY_); glDisableClientState(GL_VERTEX_ARRAY_);
    glDisable(GL_TEXTURE_2D_);
    double _t2 = now_sec(); g_profUpload = _t2 - _t1;
    eglSwapBuffers(g_dpy, g_surf);
    g_profSwap = now_sec() - _t2;
}

// ============================ 渲染主循环 ============================
static void render_thread_main() {
    cairo_surface_t* surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, RENDER_W, RENDER_H);
    double prev = now_sec();
    double perfLast = prev, perfCycle = 0.0, perfDraw = 0.0; int perfFrames = 0;
    double perfUpdate = 0.0, perfCairo = 0.0, perfConvert = 0.0, perfUp = 0.0, perfSwap = 0.0;
    double perfRp[6] = {0,0,0,0,0,0};
    while (g_running.load()) {
        if (g_appPaused.load()) {
            // 切到后台：暂停逻辑刷新，若窗口已销毁则释放 EGL，等待恢复
            { std::lock_guard<std::mutex> lk(g_frameMtx); if (!g_window && g_eglReady) destroy_egl(); }
            prev = now_sec(); perfLast = prev; perfCycle = perfDraw = perfFrames = 0;
            usleep(20000);
            continue;
        }
        ANativeWindow* win = nullptr; int gen = 0;
        { std::lock_guard<std::mutex> lk(g_frameMtx); win = g_window; gen = g_winGen; }
        if (!win) { if (g_eglReady) destroy_egl(); usleep(12000); prev = now_sec(); continue; }
        std::unique_lock<std::mutex> lk(g_frameMtx);
        if (!g_window || g_winGen != gen) { lk.unlock(); continue; }
        if (!g_eglReady) {
            if (!init_egl(win)) { lk.unlock(); usleep(50000); continue; }
        }
        double now = now_sec(); float dt = (float)(now - prev); prev = now;
        if (dt <= 0.0001f || dt > 0.08f) dt = 1.0f / 60.0f;
        double tp0 = now_sec();
        process_input_messages();
        update_game(dt);
        titleReady.store(g.state==GS_TITLE&&!g.editMode);
        double tp1 = now_sec();
        audio_sync_context();
        for (int i = 0; i < K_COUNT; i++) g.keyPressed[i] = false;
        cairo_t* cr = cairo_create(surf);
        cairo_save(cr);
        cairo_scale(cr, (double)RENDER_W / DESIGN_W, (double)RENDER_H / DESIGN_H);
        render_design(cr, g.time);
        cairo_restore(cr);
        cairo_destroy(cr);
        double tp2 = now_sec();
        static int frameNo = 0; frameNo++;
        if (frameNo == 1 || frameNo % 180 == 0) {
            cairo_surface_flush(surf);
            const uint32_t* pix = (const uint32_t*)cairo_image_surface_get_data(surf);
            int st = cairo_image_surface_get_stride(surf) / 4;
            ALOGI("frame=%d t=%.2f state=%d cairo corner=%08x center=%08x size=%dx%d", frameNo, g.time, (int)g.state, pix[20 * st + 20], pix[(RENDER_H / 2) * st + RENDER_W / 2], cairo_image_surface_get_width(surf), cairo_image_surface_get_height(surf));
        }
        int ww = ANativeWindow_getWidth(win), hh = ANativeWindow_getHeight(win);
        if (ww > 0 && hh > 0) upload_and_draw(surf, ww, hh);
        static int glLog = 0;
        if (glLog < 3) { glLog++; unsigned err = (unsigned)eglGetError(); ALOGI("after draw glerr=0x%x", err); }
        lk.unlock();
        double frameDone = now_sec();
        double spent = frameDone - now;
        double cyc = frameDone - perfLast; perfLast = frameDone;
        if (cyc > 0.001 && cyc < 0.5) {
            perfCycle += cyc; perfDraw += spent; perfFrames++;
            perfUpdate += tp1 - tp0; perfCairo += tp2 - tp1;
            perfConvert += g_profConvert; perfUp += g_profUpload; perfSwap += g_profSwap;
            for (int ri = 0; ri < 6; ri++) perfRp[ri] += g_rprof[ri];
        }
        if (perfFrames >= 120) {
            ALOGI("perf: %.1f fps, cycle %.1f ms | update %.1f cairo %.1f convert %.1f upload %.1f swap %.1f | state=%d", perfFrames / perfCycle, perfCycle / perfFrames * 1000.0,
                  perfUpdate / perfFrames * 1000.0, perfCairo / perfFrames * 1000.0, perfConvert / perfFrames * 1000.0, perfUp / perfFrames * 1000.0, perfSwap / perfFrames * 1000.0, (int)g.state);
            ALOGI("perf-r: scene %.1f scale %.1f vign %.1f overlay %.1f | state=%d", perfRp[1]/perfFrames, perfRp[2]/perfFrames, perfRp[3]/perfFrames, perfRp[4]/perfFrames, (int)g.state);
            perfCycle = 0.0; perfDraw = 0.0; perfFrames = 0; perfUpdate = perfCairo = perfConvert = perfUp = perfSwap = 0.0; for (int ri = 0; ri < 6; ri++) perfRp[ri] = 0.0;
        }
        double wait = 1.0 / 60.0 - spent;
        if (wait > 0.001) usleep((useconds_t)(wait * 1e6));
    }
    destroy_egl(); if (g_rgbaBuf) { free(g_rgbaBuf); g_rgbaBuf = nullptr; }
    cairo_surface_destroy(surf);
}

// ============================ NativeActivity 生命周期 ============================
static void cb_onStart(ANativeActivity* a) { (void)a; ALOGI("onStart"); }
static void clear_inputs_locked(){
    // Keep hotplug changes even if a controller was removed in the background.
    {
        std::lock_guard<std::mutex> lk(g_inMtx);
        auto& q=android_input::messages;
        q.erase(std::remove_if(q.begin(),q.end(),[](const Event& e){
            return e.kind!=Kind::Added && e.kind!=Kind::Removed;
        }),q.end());
    }
    android_input::buttons=android_input::axes=android_input::mouseMask=android_input::mouseKeys=0;
    android_input::wheel=0;
    g_joyId=-1;
    std::fill_n(g_holdBasic,16,false);
    g.joyHeld=false; g.joyX=g.joyY=0;
    release_inputs();
}
static void save_progress_locked(){
    std::lock_guard<std::mutex> lk(g_frameMtx);
    clear_inputs_locked();
    game_save_checkpoint();
}
static void cb_onResume(ANativeActivity* a) {
    (void)a;
    g_appPaused.store(false);
    audio_set_suspended(false);
    ALOGI("onResume");
}
static void cb_onPause(ANativeActivity* a) {
    (void)a;
    g_appPaused.store(true);
    audio_set_suspended(true);
    save_progress_locked();
    ALOGI("onPause: progress checkpoint saved");
}
static void cb_onStop(ANativeActivity* a) {
    (void)a;
    g_appPaused.store(true);
    audio_set_suspended(true);
    save_progress_locked();
    ALOGI("onStop: progress checkpoint saved");
}
static void* cb_onSave(ANativeActivity* a, size_t* len) { (void)a; if (len) *len = 0; return nullptr; }
static void cb_onWindowFocus(ANativeActivity*, int f) {
    if(!f){
        std::lock_guard<std::mutex> lk(g_frameMtx);
        clear_inputs_locked();
    }
}
static void cb_onWindowCreated(ANativeActivity* a, ANativeWindow* w) {
    (void)a; ANativeWindow_acquire(w);
    std::lock_guard<std::mutex> lk(g_frameMtx); g_window = w; g_winGen++;
    ALOGI("window created %dx%d", ANativeWindow_getWidth(w), ANativeWindow_getHeight(w));
}
static void cb_onWindowResized(ANativeActivity* a, ANativeWindow* w) { (void)a; (void)w; }
static void cb_onWindowRedraw(ANativeActivity* a, ANativeWindow* w) { (void)a; (void)w; }
static void cb_onWindowDestroyed(ANativeActivity* a, ANativeWindow* w) {
    (void)a;
    ANativeWindow* old = nullptr;
    { std::lock_guard<std::mutex> lk(g_frameMtx); old = g_window; g_window = nullptr; g_winGen++; }
    if (old) ANativeWindow_release(old);
    (void)w;
    ALOGI("window destroyed");
}
static void cb_onInputCreated(ANativeActivity* a, AInputQueue* q) {
    (void)a;
    g_inputQueue = q;
    ALooper* looper = ALooper_forThread();
    if (!looper) looper = ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS);
    AInputQueue_attachLooper(q, looper, ALOOPER_POLL_CALLBACK, input_looper_cb, nullptr);
    ALOGI("input queue attached, looper=%p", (void*)looper);
}
static void cb_onInputDestroyed(ANativeActivity* a, AInputQueue* q) {
    (void)a;
    if (q) AInputQueue_detachLooper(q);
    g_inputQueue = nullptr;
    std::lock_guard<std::mutex> lk(g_frameMtx);
    clear_inputs_locked();
}
static void cb_onConfiguration(ANativeActivity* a) { (void)a; }
static void cb_onLowMemory(ANativeActivity* a) { (void)a; }
static void cb_onContentRect(ANativeActivity* a, const ARect* r) { (void)a; (void)r; }
static void cb_onDestroy(ANativeActivity* a) {
    titleReady.store(false);
    (void)a;
    ALOGI("destroy");
    save_progress_locked();
    g_running.store(false);
    if (g_renderThread.joinable()) g_renderThread.join();
#ifdef GOUZU_RAID
    if(raid::active)raid::close();
    raid::http.stop();
#endif
    android_input::controllers.clear();
    android_input::padId=android_input::mouseId=-1;
    g_padDevices.clear();
    android_input::messages.clear();
    audio_shutdown();
    invalidate_bg_cache();
}
static ANativeActivityCallbacks g_callbacks = {
    cb_onStart, cb_onResume, cb_onSave, cb_onPause, cb_onStop, cb_onDestroy,
    cb_onWindowFocus, cb_onWindowCreated, cb_onWindowResized, cb_onWindowRedraw, cb_onWindowDestroyed,
    cb_onInputCreated, cb_onInputDestroyed, cb_onContentRect, cb_onConfiguration, cb_onLowMemory
};

extern "C" __attribute__((visibility("default"))) void ANativeActivity_onCreate(ANativeActivity* activity, void* savedState, size_t savedStateSize) {
    (void)savedState; (void)savedStateSize;
    g_activity = activity;
#ifdef GOUZU_RAID
    appUpdate::manual=[](){raid_java(nullptr,nullptr,"manualUpdate");};
    raid::openChannel=androidChannel;
    raid::post=[](const std::string& url,const std::string& payload){return raid_java(url.c_str(),payload.c_str());};
    raid::copyClip=[](const std::string& s){return raid_java(s.c_str())=="ok";};
    raid::pasteClip=[](){return raid_java(nullptr);};
#endif
    // 注意：callbacks 结构由框架分配并持有其指针，必须在原结构上拷入回调，不能替换指针
    if (activity->callbacks) *activity->callbacks = g_callbacks;
    else activity->callbacks = &g_callbacks;
    ALOGI("ANativeActivity_onCreate");
    setup_environment(activity);
    register_fonts();
    game_init();
    build_all_bg();
    audio_init();
    audio_sync_context();
    g_running.store(true);
    g_renderThread = std::thread(render_thread_main);
}
