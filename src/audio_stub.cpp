// 无音频后端占位（用于 Windows 构建；游戏逻辑与音效调用保持有效）
#include "core.h"
bool g_audioMuted = false;
void audio_init() {}
void audio_shutdown() {}
void audio_sync_context() {}
void audio_sfx(int id) { (void)id; }
void audio_toggle_mute() { g_audioMuted = !g_audioMuted; }
void audio_set_suspended(bool suspended) { (void)suspended; }
