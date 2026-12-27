#pragma once

// 《松枝上的铜铃》：第一部尾声。八小节，三拍子，左手分解和弦与铜铃交替。
// 与音频后端无关，使用各端已有的 hz、envAD 和 TAU。
static void renderChimes(double seconds, float& left, float& right) {
    static const int bass[] = {50, 47, 43, 45, 42, 43, 45, 50};
    static const int third[] = {4, 3, 4, 4, 3, 4, 4, 4};
    static const int bells[8][6] = {
        {0, 78, 81, 0, 76, 0}, {74, 0, 0, 73, 74, 0},
        {71, 0, 78, 0, 0, 76}, {73, 0, 0, 0, 0, 0},
        {0, 73, 78, 0, 81, 0}, {83, 0, 81, 0, 79, 78},
        {76, 0, 0, 69, 73, 0}, {74, 0, 0, 0, 0, 0}
    };
    constexpr double eighth = 30.0 / 72.0;
    double step = seconds / eighth;
    int index = (int)step;
    left = right = 0.0f;
    // 保留前一小节的衰减尾音，音符相位从各自的起点计算。
    for (int i = 0; i < 7 && i <= index; ++i) {
        int n = index - i, bar = n / 6 % 8, pos = n % 6;
        float age = (float)((step - n) * eighth);
        if (pos % 2 == 0) {
            int note = bass[bar] + (pos == 0 ? 0 : pos == 2 ? 7 : 12 + third[bar]);
            float p = TAU * hz(note) * age;
            float v = (sinf(p) + 0.24f * sinf(p * 2.003f)) * envAD(age, 0.025f, 2.4f);
            left += 0.095f * v;
            right += 0.074f * v;
        }
        if (int note = bells[bar][pos]) {
            float p = TAU * hz(note) * age;
            float v = envAD(age, 0.008f, 2.1f) * (sinf(p) + 0.3f * sinf(p * 2.71f) * expf(-5 * age));
            left += 0.085f * v;
            right += 0.105f * v;
        }
    }
}
