// 狗族：工附晨曦 — Windows waveOut backend
#include "core.h"
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <array>
#include "game_audio.h"

namespace {
HWAVEOUT g_wave = nullptr;
HANDLE g_waveEvent = nullptr;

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
        mixBlock(sy,buf.data());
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
void audio_set_suspended(bool suspended) { (void)suspended; }
