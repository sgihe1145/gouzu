#pragma once
#include "music_scene.h"
#include <atomic>
#include <mutex>
#include <thread>
#include <cstdlib>

bool g_audioMuted = false;
namespace {
constexpr int SR=score::rate;
constexpr int FRAMES=512;
constexpr float TAU=score::tau;
std::thread g_thread;
std::atomic<bool> g_run{false},g_muteReq{false};
std::atomic<uint32_t> context{0};
struct Ev {int type;float vol;};
std::mutex g_mtx;
std::vector<Ev> g_queue;
struct Voice {int type;double age,len;float vol;};
struct Synth {
    score::Player music;
    int fxId=-1;
    float previous=0;
    std::vector<Voice> voices;
    Synth(){voices.reserve(20);}
};
static inline float clampf01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
static inline float hz(float midi) { return 440.0f * powf(2.0f, (midi - 69.0f) / 12.0f); }
static inline float hashNoise(uint32_t x) {
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return (float)(int32_t)x * (1.0f / 2147483648.0f);
}
static inline float sawWave(float ph) { float x = ph - floorf(ph); return 2.0f * x - 1.0f; }
static inline float triWave(float ph) { float x = ph - floorf(ph); return 4.0f * fabsf(x - 0.5f) - 1.0f; }
static inline float envAD(float ph, float atk, float dec) {
    if (ph < 0.0f) return 0.0f; float a = ph < atk ? ph / atk : 1.0f; return a * expf(-ph * dec);
}


static float voiceLength(int type) {
    switch (type) {
        case SFX_UI: return 0.06f; case SFX_ATTACK: return 0.11f; case SFX_SKILL: return 0.30f; case SFX_DODGE: return 0.14f;
        case SFX_SWITCH: return 0.20f; case SFX_HURT: return 0.20f; case SFX_KILL: return 0.10f; case SFX_BOSS_DOWN: return 1.00f;
        case SFX_EDGE:case SFX_THUD:case SFX_GLASS:case SFX_CRACK:case SFX_CALL:return .24f;
        case SFX_CLEAR: return 0.78f; case SFX_GAMEOVER: return 0.95f; case SFX_BLIP: return 0.04f; case SFX_BOOM: return 0.75f;
        default: return 0.1f;
    }
}
static float voiceSample(const Voice& v) {
    float a = (float)v.age; float n = hashNoise((uint32_t)(v.age * SR) * 2654435761u + (uint32_t)v.type * 7919u);
    switch (v.type) {
        case SFX_UI: { float e = expf(-a * 34.0f); return (sinf(TAU * 1320.0f * a) * 0.7f + sinf(TAU * 1980.0f * a) * 0.3f) * e * 0.55f; }
        case SFX_ATTACK: { float e = expf(-a * 38.0f); float sw = sinf(TAU * (920.0f - 4800.0f * a > 180.0f ? 920.0f - 4800.0f * a : 180.0f) * a); return (n * 0.45f + sw * 0.35f) * e; }
        case SFX_SKILL: { float ph = a / 0.30f; float f = 280.0f * powf(2.0f, ph * 2.7f); float e = envAD(a, 0.025f, 4.5f); return (sinf(TAU * f * a) * 0.55f + sawWave(f * a) * 0.22f + n * 0.08f * (1.0f - ph)) * e; }
        case SFX_DODGE: { float e = expf(-a * 24.0f); return (n * 0.5f + sinf(TAU * (420.0f - 1800.0f * a > 120.0f ? 420.0f - 1800.0f * a : 120.0f) * a) * 0.2f) * e; }
        case SFX_SWITCH: { float f = a < 0.09f ? 660.0f : 990.0f; float loc = a < 0.09f ? a : a - 0.09f; float e = envAD(loc, 0.006f, 16.0f); return (sinf(TAU * f * a) * 0.55f + triWave(f * a) * 0.2f) * e; }
        case SFX_HURT: { float e = expf(-a * 18.0f); float f = 170.0f * expf(-a * 5.0f) + 48.0f; return (sinf(TAU * f * a) * 0.7f + triWave(f * a) * 0.2f + n * 0.35f * expf(-a * 26.0f)) * e; }
        case SFX_KILL: { float e = expf(-a * 34.0f); return (sinf(TAU * 560.0f * a) * 0.4f + n * 0.55f) * e; }
        case SFX_BOSS_DOWN: { float e = expf(-a * 2.6f); float f = 100.0f * expf(-a * 1.8f) + 30.0f; float shimmer = sinf(TAU * (620.0f + 280.0f * sinf(a * 9.0f)) * a) * 0.18f * expf(-a * 4.0f); return (sinf(TAU * f * a) * 0.65f + n * 0.25f * expf(-a * 3.5f) + shimmer) * e; }
        case SFX_CLEAR: {
            static const float notes[4] = { hz(74), hz(81), hz(76), hz(78) };
            int idx = (int)(a / 0.13f); if (idx > 3) idx = 3; float loc = a - idx * 0.13f; float e = envAD(loc, 0.008f, 9.0f); float f = notes[idx];
            return (sinf(TAU * f * a) * 0.5f + triWave(f * a) * 0.24f + sinf(TAU * f * 0.5f * a) * 0.2f) * e;
        }
        case SFX_GAMEOVER: {
            static const float notes[4] = { hz(57), hz(53), hz(52), hz(50) };
            int idx = (int)(a / 0.17f); if (idx > 3) idx = 3; float loc = a - idx * 0.17f; float e = envAD(loc, 0.01f, 5.5f); float f = notes[idx];
            return (sinf(TAU * f * a) * 0.45f + sawWave(f * 0.5f * a) * 0.15f) * e;
        }
        case SFX_BLIP: { float e = expf(-a * 55.0f); return triWave(900.0f * a) * 0.5f * e; }
        case SFX_EDGE:return .27f*(n+.45f*sinf(TAU*(1240-3300*a)*a))*expf(-48*a);
        case SFX_THUD:return (.38f*sinf(TAU*a*(71+129*expf(-62*a)))+.19f*n*expf(-81*a))*expf(-22*a);
        case SFX_GLASS:return (.18f*sinf(TAU*a*1291)+.09f*sinf(TAU*a*2122)+.13f*n*expf(-75*a))*expf(-23*a);
        case SFX_CRACK:return (.29f*n*expf(-49*a)+.35f*sinf(TAU*a*(95+73*expf(-48*a)))+.1f*sinf(TAU*734*a))*expf(-15*a);
        case SFX_CALL:return .27f*sinf(TAU*970*a)*expf(-28*a)+(a>.078f?.29f*sinf(TAU*1430*(a-.078f))*expf(-22*(a-.078f)):0.f);
        case SFX_BOOM: { float e = expf(-a * 3.2f); float f = 86.0f * expf(-a * 2.2f) + 27.0f; return (sinf(TAU * f * a) * 0.75f + n * 0.32f * expf(-a * 5.0f)) * e; }
        default: return 0.0f;
    }
}

void mixBlock(Synth& sy,int16_t* buf){
    uint32_t bits=context.load();
    score::Mix mix{score::Cue(bits&31),int((bits>>5)&3),bool(bits&128)};
    sy.music.select(mix);
    int fx=int((bits>>8)&255)-1;
    float progress=(bits>>16)/65535.f;
    auto add=[&](int id,float gain){
        if(sy.voices.size()<20)sy.voices.push_back({id,0,voiceLength(id),gain});
    };
    {
        std::lock_guard<std::mutex> lk(g_mtx);
        for(auto& ev:g_queue)add(ev.type,ev.vol);
        g_queue.clear();
    }
    if(fx>=0&&fx==sy.fxId&&((sy.previous<.40f&&progress>=.40f)||(sy.previous<.67f&&progress>=.67f)))
        add(SFX_BOOM,.85f);
    sy.fxId=fx;sy.previous=progress;
    for(int i=0;i<FRAMES;i++){
        auto v=sy.music.sample(mix.heat);
        float effects=0;
        for(size_t j=0;j<sy.voices.size();){
            auto& effect=sy.voices[j];
            effects+=voiceSample(effect)*effect.vol*.62f;
            effect.age+=1.0/SR;
            if(effect.age>=effect.len){effect=sy.voices.back();sy.voices.pop_back();}
            else ++j;
        }
        auto pcm=[&](float x){
            return int16_t(32767*std::clamp(score::limit(x+effects),-1.f,1.f));
        };
        buf[i*2]=pcm(v.l);buf[i*2+1]=pcm(v.r);
    }
}
} // namespace

void audio_sync_context(){
    static_assert(score::Count<=32&&FX_COUNT<255);
    auto mix=score::sceneMix(g);
    // Continue the same phrase quietly through pause and its equipment menu.
    if(g.state==GS_CLEAR){
        // Short automatic chapter fades keep the outgoing harmony.
        context.fetch_and(127u);
    }else if(g.state==GS_PAUSE||(g.state==GS_EQUIP&&g.equipFrom==1)){
        context.fetch_or(128u);
    }else{
        uint32_t next=unsigned(mix.cue)|(unsigned(mix.heat)<<5)|(unsigned(mix.duck)<<7);
        if(g.state==GS_FX){
            auto progress=clampf01(g.fxT/std::max(.05f,g.fxDur));
            next|=unsigned(g.fxId+1)<<8;
            next|=uint32_t(progress*65535)<<16;
        }
        context.store(next);
    }
    g_muteReq.store(g_audioMuted);
}
void audio_sfx(int id) {
    if (!g_run.load() || g_muteReq.load()) return;
    std::lock_guard<std::mutex> lk(g_mtx);
    if (g_queue.size() < 24) g_queue.push_back({ id, id == SFX_BLIP ? 0.55f : (id == SFX_UI ? 0.7f : (id == SFX_BOSS_DOWN ? 1.0f : 0.85f)) });
}
void audio_toggle_mute() {
    g_audioMuted = !g_audioMuted; g_muteReq.store(g_audioMuted);
    if (getenv("GOUZU_AUDIO_TRACE")) fprintf(stderr, "[audio] muted=%d\n", (int)g_audioMuted);
}
