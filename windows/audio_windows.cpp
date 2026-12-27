// 狗族：工附晨曦 — Windows waveOut backend; original synthesizer unchanged
#include "core.h"
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <array>
#include <thread>
#include <atomic>
#include <mutex>
#include <vector>
#include <cmath>
#include <cstdlib>

bool g_audioMuted = false;

namespace {
constexpr int SR = 44100;
constexpr int FRAMES = 512;
constexpr float TAU = 6.28318530718f;
enum AudioMode { AM_TITLE = 0, AM_STORY, AM_BATTLE, AM_BOSS, AM_FX, AM_WARM, AM_CHIMES };

HWAVEOUT g_wave = nullptr;
HANDLE g_waveEvent = nullptr;
std::thread g_thread;
std::atomic<bool> g_run{ false };
std::atomic<int> g_mode{ AM_TITLE };
std::atomic<int> g_stage{ 0 };
std::atomic<int> g_fxId{ -1 };
std::atomic<float> g_fxProg{ 0.0f };
std::atomic<bool> g_muteReq{ false };

struct Ev { int type; float vol; };
std::mutex g_mtx;
std::vector<Ev> g_queue;

struct Voice { int type; double age; double len; float vol; };
struct Synth {
    double t = 0.0;
    int lastMode = -1;
    double modeT = 0.0;
    double fxProgPrev = 0.0;
    std::vector<Voice> voices;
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
#include "chimes.h"

static float voiceLength(int type) {
    switch (type) {
        case SFX_UI: return 0.06f; case SFX_ATTACK: return 0.11f; case SFX_SKILL: return 0.30f; case SFX_DODGE: return 0.14f;
        case SFX_SWITCH: return 0.20f; case SFX_HURT: return 0.20f; case SFX_KILL: return 0.10f; case SFX_BOSS_DOWN: return 1.00f;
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
            static const float notes[4] = { 523.25f, 659.25f, 783.99f, 1046.5f };
            int idx = (int)(a / 0.13f); if (idx > 3) idx = 3; float loc = a - idx * 0.13f; float e = envAD(loc, 0.008f, 9.0f); float f = notes[idx];
            return (sinf(TAU * f * a) * 0.5f + triWave(f * a) * 0.24f + sinf(TAU * f * 0.5f * a) * 0.2f) * e;
        }
        case SFX_GAMEOVER: {
            static const float notes[4] = { 440.0f, 392.0f, 329.63f, 293.66f };
            int idx = (int)(a / 0.17f); if (idx > 3) idx = 3; float loc = a - idx * 0.17f; float e = envAD(loc, 0.01f, 5.5f); float f = notes[idx];
            return (sinf(TAU * f * a) * 0.45f + sawWave(f * 0.5f * a) * 0.15f) * e;
        }
        case SFX_BLIP: { float e = expf(-a * 55.0f); return triWave(900.0f * a) * 0.5f * e; }
        case SFX_BOOM: { float e = expf(-a * 3.2f); float f = 86.0f * expf(-a * 2.2f) + 27.0f; return (sinf(TAU * f * a) * 0.75f + n * 0.32f * expf(-a * 5.0f)) * e; }
        default: return 0.0f;
    }
}
// 和弦进行（每小节 4 拍）
static const int ROOTS[6][4] = {
    { 45, 41, 48, 43 }, // TITLE: Am F C G
    { 45, 41, 48, 43 }, // STORY
    { 40, 43, 45, 38 }, // BATTLE: Em G Am D
    { 38, 38, 36, 41 }, // BOSS: Dm Dm Cm F
    { 33, 33, 34, 33 }, // FX drone
    { 48, 55, 57, 53 }  // WARM: C G Am F
};
static const int THIRDS[6][4] = {
    { 3, 4, 4, 4 }, { 3, 4, 4, 4 }, { 3, 4, 3, 4 }, { 3, 3, 3, 4 }, { 3, 4, 0, 3 }, { 4, 4, 3, 4 }
};
static const int ARP_SOFT[16] = { 0, 1, 2, 3, 2, 1, 0, -1, 0, 1, 2, 3, 2, 1, 0, -1 };
static const int ARP_WARM[16] = { 0, 1, 2, 3, 2, 1, 0, 2, 0, 1, 2, 3, 2, 1, 2, 1 };
static const int ARP_BATTLE[16] = { 3, 2, 1, 2, 3, 2, 1, 2, 3, 2, 1, 2, 3, 4, 3, 2 };
static const int ARP_BOSS[16] = { 0, 0, 3, 0, 1, 0, 3, 2, 0, 0, 3, 0, 2, 1, 3, 2 };
static float arpFreq(int root, int third, int degree) {
    float base = (float)(root + 24);
    switch (degree) {
        case 0: return hz(base);
        case 1: return hz(base + third);
        case 2: return hz(base + 7);
        case 3: return hz(base + 12);
        case 4: return hz(base + 12 + third);
        default: return hz(base);
    }
}
static inline bool stepHit(int step, const int* pat, int n) { for (int i = 0; i < n; i++) if (pat[i] == step) return true; return false; }
static const int K_BATTLE[4] = { 0, 4, 8, 12 };
static const int K_BOSS[6] = { 0, 2, 6, 8, 10, 14 };
static const int S_SNARE[2] = { 4, 12 };

static void renderBgmSample(Synth& sy, float& outL, float& outR, int mode, int stageIdx, int fxId, float fxProg, uint32_t frame) {
    if (mode == AM_CHIMES) { renderChimes(sy.modeT, outL, outR); return; }
    double mt = sy.modeT;
    float L = 0.0f, R = 0.0f;
    float tone = 1.0f;
    if (mode == AM_TITLE) tone = 0.92f; else if (mode == AM_BOSS) tone = 0.95f;
    (void)stageIdx; (void)fxId;
    if (mode == AM_FX) {
        // 演出氛围：低频长音 + 噪声涌动 + 随进度增强的张力
        float prog = clampf01(fxProg);
        float base = 36.83f; // D1
        float drone = sinf(TAU * base * (float)mt) * 0.5f + sinf(TAU * base * 1.5f * (float)mt + 0.3f) * 0.28f + sawWave(base * 2.0f * (float)mt) * 0.10f;
        float e = 0.15f + 0.17f * prog;
        float n = hashNoise(frame * 2654435761u + 17u);
        // 简单低通（用一拍延迟平均）
        static float lp = 0.0f; lp += (n - lp) * (0.02f + 0.12f * prog);
        float swell = 0.12f + 0.22f * prog + 0.10f * sinf((float)mt * (1.2f + prog * 3.0f));
        float lead = sinf(TAU * hz(81.0f + (float)((int)(mt * 0.7) % 4) * 2.0f) * (float)mt) * 0.10f * (0.4f + 0.6f * prog) * (0.5f + 0.5f * sinf((float)mt * 0.8f));
        outL = (drone * e + lp * swell + lead) * 0.80f;
        outR = (sinf(TAU * base * 1.005f * (float)mt + 0.8f) * 0.5f * e + lp * swell * 0.9f - lead * 0.7f) * 0.80f;
        // 冲击音：由上层跨阈值检测生成
        return;
    }
    float bpm = 84.0f, padAmp = 0.10f, leadAmp = 0.12f, bassAmp = 0.12f, leadDec = 3.0f;
    bool drums = false;
    switch (mode) {
        case AM_TITLE: bpm = 72; padAmp = 0.115f; leadAmp = 0.105f; bassAmp = 0.075f; leadDec = 2.2f; break;
        case AM_STORY: bpm = 84; padAmp = 0.11f; leadAmp = 0.115f; bassAmp = 0.085f; leadDec = 2.7f; break;
        case AM_BATTLE: bpm = 132; padAmp = 0.045f; leadAmp = 0.135f; bassAmp = 0.20f; leadDec = 7.0f; drums = true; break;
        case AM_BOSS: bpm = 148; padAmp = 0.05f; leadAmp = 0.14f; bassAmp = 0.22f; leadDec = 7.5f; drums = true; break;
        case AM_WARM: bpm = 76; padAmp = 0.125f; leadAmp = 0.10f; bassAmp = 0.075f; leadDec = 2.5f; break;
        default: break;
    }
    double beat = mt * (bpm / 60.0);
    int bar = ((int)floor(beat / 4.0)) & 3;
    int root = ROOTS[mode][bar]; int third = THIRDS[mode][bar];
    float rootF = hz((float)root);
    double beatInBar = beat - floor(beat / 4.0) * 4.0;
    double stepPos = beatInBar * 4.0; // 0..16
    int step = (int)floor(stepPos) & 15; float sph = (float)(stepPos - floor(stepPos));
    float bt = (float)mt;
    // ---------- Pad 和弦 ----------
    {
        float f1 = hz((float)(root + 12)), f2 = hz((float)(root + 12 + third)), f3 = hz((float)(root + 19));
        float det = 1.0f + 0.0025f * sinf(bt * 0.6f);
        float p = sinf(TAU * f1 * det * (float)mt) * 0.36f + sinf(TAU * f2 * det * (float)mt + 0.4f) * 0.30f + sinf(TAU * f3 * (1.0f / det) * (float)mt + 0.9f) * 0.26f;
        float ae = padAmp * (0.72f + 0.28f * sinf(bt * 0.35f));
        float ps = p * ae;
        L += ps * 0.95f; R += ps * 1.0f;
        // 低声部
        float bassNote = 0.0f;
        if (mode == AM_BATTLE || mode == AM_BOSS) {
            float bph = (float)fmod(beat * 2.0 + (mode == AM_BOSS ? 0.5 : 0.0), 1.0);
            // 八分音符脉冲
            float e = envAD((float)fmod(stepPos * 0.5, 1.0), 0.03f, 5.0f);
            int n = (mode == AM_BOSS) ? (root + ((step % 4 == 2) ? 12 : 0)) : (root + ((step % 8 == 6) ? 7 : 0));
            float bfreq = hz((float)n);
            bassNote = (sinf(TAU * bfreq * (float)mt) * 0.62f + sawWave(bfreq * (float)mt) * 0.24f + triWave(bfreq * 0.5f * (float)mt) * 0.25f) * bassAmp * e;
            (void)bph;
        } else {
            // 缓慢根音，1、3 拍
            float e = envAD((float)fmod(beat, 2.0) * 0.5f, 0.08f, 2.2f);
            bassNote = sinf(TAU * rootF * 0.5f * (float)mt) * bassAmp * e;
        }
        L += bassNote * 0.9f; R += bassNote;
    }
    // ---------- 琶音主旋律 ----------
    {
        const int* pat = ARP_SOFT; int deg = pat[step];
        if (mode == AM_WARM) pat = ARP_WARM;
        else if (mode == AM_BATTLE) pat = ARP_BATTLE;
        else if (mode == AM_BOSS) pat = ARP_BOSS;
        deg = pat[step];
        if (deg >= 0) {
            float f = arpFreq(root, third, deg);
            if (mode == AM_BATTLE || mode == AM_BOSS) {
                // 加八度亮点
                float e = envAD(sph, 0.04f, leadDec);
                float w = sinf(TAU * f * (float)mt) * 0.58f + sawWave(f * (float)mt) * 0.22f + triWave(f * 2.0f * (float)mt) * 0.10f;
                // 战斗模式每 2 小节切换到高八度
                float la = leadAmp * e * (mode == AM_BOSS ? 0.95f : 0.90f);
                L += w * la * 0.88f; R += w * la * 1.0f;
            } else {
                float e = envAD(sph, 0.05f, leadDec);
                float w = sinf(TAU * f * (float)mt) * 0.72f + triWave(f * (float)mt) * 0.18f + sinf(TAU * f * 2.002f * (float)mt) * 0.10f;
                float la = leadAmp * e;
                float pan = 0.5f + 0.25f * sinf(bt * 0.7f + (float)step * 0.5f);
                L += w * la * (1.1f - pan * 0.35f); R += w * la * (0.75f + pan * 0.35f);
            }
        }
    }
    // ---------- 鼓组 ----------
    if (drums) {
        uint32_t nz = frame * 2654435761u + 12345u;
        float noise = hashNoise(nz);
        if (stepHit(step, (mode == AM_BOSS ? K_BOSS : K_BATTLE), (mode == AM_BOSS ? 6 : 4))) {
            float f = 118.0f * expf(-sph * 16.0f) + 42.0f; // 冲激下滑
            float loc = sph / 4.0f; // 16分音符内更快
            float e = expf(-sph * 9.0f);
            float kick = sinf(TAU * f * ((float)mt) * 0.18f) * 0.30f * e;
            L += kick; R += kick;
            (void)loc;
        }
        if (stepHit(step, S_SNARE, 2)) {
            float e = expf(-sph * 11.0f);
            float sn = (noise * 0.17f + sinf(TAU * 185.0f * (float)mt) * 0.08f) * e;
            L += sn * 0.95f; R += sn * 1.05f;
        }
        // hi-hat：反拍轻噪声
        if (step % 2 == 1 || mode == AM_BOSS) {
            float e = expf(-sph * 30.0f);
            float hat = noise * 0.040f * e * (step % 2 == 0 ? 0.7f : 1.0f);
            L += hat * 0.7f; R += hat * 1.1f;
        }
    }
    // 标题/故事/墓园的雨声与微风
    if (mode == AM_TITLE || mode == AM_STORY || mode == AM_WARM) {
        float n = hashNoise(frame * 2246822519u + 99u);
        static float lp2 = 0.0f;
        lp2 += (n - lp2) * 0.015f;
        float rain = lp2 * (mode == AM_TITLE ? 0.16f : 0.07f);
        L += rain; R += rain * 0.92f;
        // 稀疏风铃
        float bellPh = (float)(beatInBar);
        if (mode != AM_STORY && (int)(beat) % 4 == 2) {
            float f = hz((float)(root + 36 + ((int)(beat * 2) % 3) * 3));
            float e = envAD(fmodf(bellPh, 1.0f), 0.02f, 5.5f);
            float bell = sinf(TAU * f * (float)mt) * 0.052f * e;
            L += bell * 0.85f; R += bell * 1.0f;
        }
    }
    outL = L * 0.95f * tone; outR = R * 0.95f * tone;
}

static void audioLoop() {
    constexpr size_t BUFFER_COUNT = 4;
    struct Block {
        std::array<int16_t, FRAMES * 2> samples{};
        WAVEHDR header{};
    };
    std::array<Block, BUFFER_COUNT> blocks{};
    size_t prepared = 0;
    for (; prepared < blocks.size(); ++prepared) {
        Block& b = blocks[prepared];
        b.header.lpData = reinterpret_cast<LPSTR>(b.samples.data());
        b.header.dwBufferLength = static_cast<DWORD>(b.samples.size() * sizeof(int16_t));
        if (waveOutPrepareHeader(g_wave, &b.header, sizeof(b.header)) != MMSYSERR_NOERROR) break;
    }
    Synth sy;
    size_t index = 0;
    while (g_run.load() && prepared == blocks.size()) {
        Block& b = blocks[index];
        while ((b.header.dwFlags & WHDR_INQUEUE) && g_run.load()) {
            WaitForSingleObject(g_waveEvent, 20);
        }
        if (!g_run.load()) break;
        auto& buf = b.samples;
        auto submit = [&]() {
            const MMRESULT result = waveOutWrite(g_wave, &b.header, sizeof(b.header));
            if (result != MMSYSERR_NOERROR) {
                if (getenv("GOUZU_AUDIO_TRACE")) fprintf(stderr, "[audio] waveOutWrite failed: %u\n", (unsigned)result);
                return false;
            }
            index = (index + 1) % blocks.size();
            return true;
        };
        if (g_muteReq.load()) {
            std::fill(buf.begin(), buf.end(), 0);
            if (!submit()) break;
            continue;
        }
        int mode = g_mode.load(); int stageIdx = g_stage.load(); int fxId = g_fxId.load(); float fxProg = g_fxProg.load();
        if (mode != sy.lastMode) { sy.lastMode = mode; sy.modeT = 0.0; sy.fxProgPrev = fxProg; }
        // 吸取音效事件
        {
            std::lock_guard<std::mutex> lk(g_mtx);
            for (auto& ev : g_queue) {
                if (sy.voices.size() >= 20) break;
                Voice v; v.type = ev.type; v.age = 0.0; v.len = voiceLength(ev.type); v.vol = ev.vol;
                sy.voices.push_back(v);
            }
            g_queue.clear();
        }
        // FX 冲击音：进度跨过阈值或模式切入
        if (mode == AM_FX) {
            if ((sy.fxProgPrev < 0.40f && fxProg >= 0.40f) || (sy.fxProgPrev < 0.67f && fxProg >= 0.67f)) {
                if (sy.voices.size() < 20) { Voice v; v.type = SFX_BOOM; v.age = 0.0; v.len = voiceLength(SFX_BOOM); v.vol = 0.85f; sy.voices.push_back(v); }
            }
            sy.fxProgPrev = fxProg;
        }
        for (int i = 0; i < FRAMES; i++) {
            float sl = 0.0f, sr = 0.0f;
            renderBgmSample(sy, sl, sr, mode, stageIdx, fxId, fxProg, (uint32_t)(sy.t * SR));
            // 音效声部
            for (auto& v : sy.voices) {
                if (v.age < v.len) {
                    float s = voiceSample(v) * v.vol * 0.62f;
                    sl += s; sr += s;
                    v.age += 1.0 / SR;
                }
            }
            if (!sy.voices.empty()) {
                sy.voices.erase(std::remove_if(sy.voices.begin(), sy.voices.end(), [](const Voice& v) { return v.age >= v.len; }), sy.voices.end());
            }
            // 柔和削波
            float a = sy.modeT > 0.1 ? 1.0f : (float)(sy.modeT * 10.0);
            sl *= a; sr *= a;
            sl = sl / (1.0f + fabsf(sl) * 0.65f); sr = sr / (1.0f + fabsf(sr) * 0.65f);
            buf[i * 2] = (int16_t)(clampf01(sl * 0.5f + 0.5f) * 65535.0f - 32768.0f);
            buf[i * 2 + 1] = (int16_t)(clampf01(sr * 0.5f + 0.5f) * 65535.0f - 32768.0f);
            sy.t += 1.0 / SR; sy.modeT += 1.0 / SR;
        }
        if (!submit()) break;
    }
    // Return every queued buffer before destroying its storage.
    waveOutReset(g_wave);
    for (size_t i = 0; i < prepared; ++i)
        waveOutUnprepareHeader(g_wave, &blocks[i].header, sizeof(blocks[i].header));
    g_run.store(false);
}
} // namespace

void audio_init() {
    if (g_thread.joinable()) return;
    const char* dis = getenv("GOUZU_AUDIO");
    if (dis && std::string(dis) == "0") { if (getenv("GOUZU_AUDIO_TRACE")) fprintf(stderr, "[audio] disabled by GOUZU_AUDIO=0\n"); return; }
    g_waveEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!g_waveEvent) return;
    WAVEFORMATEX fmt{};
    fmt.wFormatTag = WAVE_FORMAT_PCM;
    fmt.nChannels = 2;
    fmt.nSamplesPerSec = SR;
    fmt.wBitsPerSample = 16;
    fmt.nBlockAlign = fmt.nChannels * fmt.wBitsPerSample / 8;
    fmt.nAvgBytesPerSec = fmt.nSamplesPerSec * fmt.nBlockAlign;
    const MMRESULT result = waveOutOpen(&g_wave, WAVE_MAPPER, &fmt,
                                        reinterpret_cast<DWORD_PTR>(g_waveEvent), 0, CALLBACK_EVENT);
    if (result != MMSYSERR_NOERROR) {
        if (getenv("GOUZU_AUDIO_TRACE")) fprintf(stderr, "[audio] waveOutOpen failed: %u\n", (unsigned)result);
        CloseHandle(g_waveEvent);
        g_waveEvent = nullptr;
        g_wave = nullptr;
        return;
    }
    g_muteReq.store(g_audioMuted);
    g_run.store(true);
    try {
        g_thread = std::thread(audioLoop);
    } catch (...) {
        g_run.store(false);
        waveOutClose(g_wave);
        CloseHandle(g_waveEvent);
        g_wave = nullptr;
        g_waveEvent = nullptr;
        return;
    }
    if (getenv("GOUZU_AUDIO_TRACE")) fprintf(stderr, "[audio] waveOut stream started: 44100 Hz stereo\n");
}
void audio_shutdown() {
    if (g_thread.joinable()) {
        g_run.store(false);
        if (g_waveEvent) SetEvent(g_waveEvent);
        g_thread.join();
    }
    if (g_wave) { waveOutClose(g_wave); g_wave = nullptr; }
    if (g_waveEvent) { CloseHandle(g_waveEvent); g_waveEvent = nullptr; }
}
void audio_sync_context() {
    int mode = AM_STORY;
    switch (g.state) {
        case GS_TITLE: mode = AM_TITLE; break;
        case GS_CHAPTERS: case GS_HELP: mode = AM_STORY; break;
        case GS_DIALOGUE: case GS_PAUSE: case GS_GAMEOVER: case GS_CLEAR: mode = AM_STORY; break;
        case GS_ENDING: case GS_CREDITS: mode = AM_WARM; break;
        case GS_FX: mode = AM_FX; break;
        case GS_PLAY: {
            bool boss = g.bossActive;
            for (auto& e : g.enemies) if (e.alive && e.boss) { boss = true; break; }
            mode = boss ? AM_BOSS : AM_BATTLE;
            break;
        }
        default: mode = AM_STORY; break;
    }
    if (g.state == GS_DIALOGUE && g.stageIdx == 6) mode = AM_CHIMES;
    g_mode.store(mode); g_stage.store(g.stageIdx);
    g_fxProg.store(g.state == GS_FX ? clampf01(g.fxT / std::max(0.05f, g.fxDur)) : 0.0f);
    g_fxId.store(g.state == GS_FX ? g.fxId : -1);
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

void audio_set_suspended(bool suspended) { (void)suspended; }
