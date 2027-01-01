// حساب بصمة الصوت (MFCC) من غير أى اعتماد على ESP
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace panel::vp {

constexpr int N = 512, HOP = 256, BANDS = 26, CEPS = 13, DIM = CEPS * 2;
constexpr float PI = 3.14159265f;

inline void Fft(std::vector<float>& re, std::vector<float>& im) {
    for (int i = 1, j = 0; i < N; i++) {
        int bit = N >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { std::swap(re[i], re[j]); std::swap(im[i], im[j]); }
    }
    for (int len = 2; len <= N; len <<= 1) {
        float a = -2 * PI / len, wr = cosf(a), wi = sinf(a);
        for (int i = 0; i < N; i += len) {
            float cr = 1, ci = 0;
            for (int k = 0; k < len / 2; k++) {
                int p = i + k, q = p + len / 2;
                float tr = re[q] * cr - im[q] * ci, ti = re[q] * ci + im[q] * cr;
                re[q] = re[p] - tr; im[q] = im[p] - ti;
                re[p] += tr; im[p] += ti;
                float t = cr * wr - ci * wi;
                ci = cr * wi + ci * wr;
                cr = t;
            }
        }
    }
}

// متوسط وانحراف معاملات MFCC للأجزاء اللى فيها كلام؛ فاضى لو الكلام أقل من ثانية تقريبا
inline std::vector<float> Print(const int16_t* s, int n) {
    std::vector<float> energy;
    for (int at = 0; at + N <= n; at += HOP) {
        float e = 0;
        for (int i = 0; i < N; i++) e += (float)s[at + i] * s[at + i];
        energy.push_back(e / N);
    }
    if (energy.empty()) return {};
    float mean_e = 0;
    for (float e : energy) mean_e += e / energy.size();
    float gate = std::max(mean_e * 0.3f, 10000.0f);

    auto mel = [](float f) { return 2595 * log10f(1 + f / 700); };
    float edge[BANDS + 2];
    for (int i = 0; i < BANDS + 2; i++) {
        float m = mel(100) + (mel(7000) - mel(100)) * i / (BANDS + 1);
        edge[i] = 700 * (powf(10, m / 2595) - 1) * N / 16000;
    }

    std::vector<float> re(N), im(N), sum(CEPS, 0), sq(CEPS, 0);
    int used = 0;
    for (size_t f = 0; f < energy.size(); f++) {
        if (energy[f] < gate) continue;
        const int16_t* x = s + f * HOP;
        for (int i = 0; i < N; i++) {
            float v = x[i] - (i ? 0.97f * x[i - 1] : 0);
            re[i] = v * (0.54f - 0.46f * cosf(2 * PI * i / (N - 1)));
            im[i] = 0;
        }
        Fft(re, im);
        float band[BANDS];
        for (int b = 0; b < BANDS; b++) {
            float e = 1;
            for (int k = (int)edge[b]; k <= (int)edge[b + 2]; k++) {
                float w = k < edge[b + 1] ? (k - edge[b]) / (edge[b + 1] - edge[b])
                                          : (edge[b + 2] - k) / (edge[b + 2] - edge[b + 1]);
                if (w > 0) e += w * (re[k] * re[k] + im[k] * im[k]);
            }
            band[b] = logf(e);
        }
        for (int c = 0; c < CEPS; c++) {
            float v = 0;
            for (int b = 0; b < BANDS; b++) v += band[b] * cosf(PI * (c + 1) * (b + 0.5f) / BANDS);
            v *= sqrtf(2.0f / BANDS);
            sum[c] += v;
            sq[c] += v * v;
        }
        used++;
    }
    if (used < 60) return {};
    std::vector<float> out(DIM);
    for (int c = 0; c < CEPS; c++) {
        out[c] = sum[c] / used;
        out[c + CEPS] = sqrtf(std::max(0.0f, sq[c] / used - out[c] * out[c]));
    }
    return out;
}

inline float Distance(const std::vector<float>& a, const std::vector<float>& b) {
    float d = 0;
    for (int i = 0; i < DIM; i++) {
        float x = (a[i] - b[i]) / (1 + 10.0f / (i % CEPS + 3));
        d += x * x;
    }
    return sqrtf(d / DIM);
}

}  // namespace panel::vp
