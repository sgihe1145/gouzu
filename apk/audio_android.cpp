// 狗族：工附晨曦 — Android 程序化合成音频（AAudio）
#include "core.h"
#include <aaudio/AAudio.h>
#include <android/log.h>
#include "game_audio.h"
#include <unistd.h>

namespace {
AAudioStream* g_stream = nullptr;
std::atomic<bool> g_suspended{ false };

static bool write_frames(const int16_t* data, int frames) {
    if (!g_stream) return false;
    int32_t total = 0;
    while (total < frames) {
        int32_t n = AAudioStream_write(g_stream, data + total * 2, frames - total, 500000000LL);
        if (n <= 0) return false;
        total += n;
    }
    return true;
}
static void audioLoop() {
    std::vector<int16_t> buf(FRAMES * 2);
    Synth sy;
    while (g_run.load()) {
        if (g_suspended.load()) {
            usleep(20000);
            continue;
        }
        if (g_muteReq.load()) {
            std::fill(buf.begin(), buf.end(), 0);
            if (!write_frames(buf.data(), FRAMES)) break;
            continue;
        }
        mixBlock(sy,buf.data());
        if (!write_frames(buf.data(), FRAMES)) {
            __android_log_print(ANDROID_LOG_WARN, "gouzu-audio", "AAudioStream_write failed");
            break;
        }
    }
}
} // namespace

void audio_init() {
    if (g_thread.joinable()) return;
    const char* dis = getenv("GOUZU_AUDIO");
    if (dis && std::string(dis) == "0") return;
    AAudioStreamBuilder* builder = nullptr;
    if (AAudio_createStreamBuilder(&builder) != AAUDIO_OK || !builder) { __android_log_print(ANDROID_LOG_WARN, "gouzu-audio", "builder failed"); return; }
    AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setPerformanceMode(builder, AAUDIO_PERFORMANCE_MODE_NONE);
    AAudioStreamBuilder_setSharingMode(builder, AAUDIO_SHARING_MODE_SHARED);
    AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_I16);
    AAudioStreamBuilder_setSampleRate(builder, SR);
    AAudioStreamBuilder_setChannelCount(builder, 2);
    aaudio_result_t r = AAudioStreamBuilder_openStream(builder, &g_stream);
    AAudioStreamBuilder_delete(builder);
    if (r != AAUDIO_OK || !g_stream) { __android_log_print(ANDROID_LOG_WARN, "gouzu-audio", "openStream failed %d", (int)r); g_stream = nullptr; return; }
    if (AAudioStream_requestStart(g_stream) != AAUDIO_OK) { __android_log_print(ANDROID_LOG_WARN, "gouzu-audio", "requestStart failed"); AAudioStream_close(g_stream); g_stream = nullptr; return; }
    g_muteReq.store(g_audioMuted);
    g_run.store(true);
    g_thread = std::thread(audioLoop);
    __android_log_print(ANDROID_LOG_INFO, "gouzu-audio", "AAudio stream started %d Hz", AAudioStream_getSampleRate(g_stream));
}
void audio_shutdown() {
    if (g_thread.joinable()) { g_run.store(false); g_thread.join(); }
    if (g_stream) { AAudioStream_requestStop(g_stream); AAudioStream_close(g_stream); g_stream = nullptr; }
}
void audio_set_suspended(bool suspended) {
    g_suspended.store(suspended);
}
