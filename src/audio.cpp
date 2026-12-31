// 狗族：工附晨曦 — 程序化合成音频（PulseAudio simple，可选；无服务时自动静音）
#include "core.h"
#include <pulse/simple.h>
#include <pulse/error.h>
#include "game_audio.h"

namespace {
pa_simple* g_pa = nullptr;

static void audioLoop() {
    std::vector<int16_t> buf(FRAMES * 2);
    Synth sy;
    int err = 0;
    while (g_run.load()) {
        if (g_muteReq.load()) {
            std::fill(buf.begin(), buf.end(), 0);
            if (pa_simple_write(g_pa, buf.data(), buf.size() * sizeof(int16_t), &err) < 0) break;
            continue;
        }
        mixBlock(sy,buf.data());
        if (pa_simple_write(g_pa, buf.data(), buf.size() * sizeof(int16_t), &err) < 0) {
            if (getenv("GOUZU_AUDIO_TRACE")) fprintf(stderr, "[audio] write error: %s\n", pa_strerror(err));
            break;
        }
    }
}
} // namespace

void audio_init() {
    if (g_thread.joinable()) return;
    const char* dis = getenv("GOUZU_AUDIO");
    if (dis && std::string(dis) == "0") { if (getenv("GOUZU_AUDIO_TRACE")) fprintf(stderr, "[audio] disabled by GOUZU_AUDIO=0\n"); return; }
    pa_sample_spec ss; ss.format = PA_SAMPLE_S16LE; ss.rate = SR; ss.channels = 2;
    int err = 0;
    g_pa = pa_simple_new(nullptr, "gouzu", PA_STREAM_PLAYBACK, nullptr, "gouzu-bgm", &ss, nullptr, nullptr, &err);
    if (!g_pa) {
        fprintf(stderr, "[audio] 未检测到可用的 PulseAudio 服务（%s），将以静音模式运行。\n", pa_strerror(err));
        return;
    }
    g_muteReq.store(g_audioMuted);
    g_run.store(true);
    g_thread = std::thread(audioLoop);
    if (getenv("GOUZU_AUDIO_TRACE")) fprintf(stderr, "[audio] PulseAudio stream started: 44100 Hz stereo\n");
}
void audio_shutdown() {
    if (g_thread.joinable()) { g_run.store(false); g_thread.join(); }
    if (g_pa) { pa_simple_drain(g_pa, nullptr); pa_simple_free(g_pa); g_pa = nullptr; }
}
void audio_set_suspended(bool suspended) { (void)suspended; }
