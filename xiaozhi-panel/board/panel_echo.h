// ملغى الصدى: بياخد الصوت الرايح للسماعة كمرجع ويطرح صداه من المايك (NLMS بفلترين)
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <esp_timer.h>

namespace panel {

class EchoCanceller {
    static constexpr int kQ = 5600, kMax = 512;       // مخزن 350ms، وفلتر لحد 32ms
    std::mutex mtx;
    int16_t q[kQ] = {};
    int head = 0, count = 0, phase = 0, prev = 0;
    int64_t last_push = 0, last_pop = 0;
    float x[2 * kMax] = {}, fg[kMax] = {}, bg[kMax] = {};
    int pos = 0, taps = 256, tail = 0;
    float energy = 0;

    void Put(int16_t v) {
        if (count == kQ) { head = (head + 1) % kQ; count--; }
        q[(head + count++) % kQ] = v;
    }

public:
    float removed_db = 0;      // قد إيه اتشال من الصدى (للقياس فى الصفحة)

    // صوت السماعة 24k بيتحول 16k زى المايك
    void Push(const int16_t* d, int n, int delay_ms) {
        std::lock_guard<std::mutex> l(mtx);
        int64_t now = esp_timer_get_time();
        if (now - last_pop > 300000) count = 0;       // المايك واقف: ما نخزنش صوت قديم
        if (!count && now - last_push > 100000)
            for (int i = 0; i < delay_ms * 16; i++) Put(0);
        last_push = now;
        for (int i = 0; i < n; i++) {                 // كل ٣ عينات تطلع ٢
            if (phase == 0) Put(d[i]);
            else if (phase == 2) Put((int16_t)((prev + d[i]) / 2));
            prev = d[i];
            phase = (phase + 1) % 3;
        }
    }

    void Process(int16_t* d, int n, int want_taps, int suppress) {
        std::lock_guard<std::mutex> l(mtx);
        last_pop = esp_timer_get_time();
        want_taps = std::clamp(want_taps, 128, kMax);
        if (want_taps != taps) {
            taps = want_taps;
            memset(x, 0, sizeof(x)); memset(fg, 0, sizeof(fg)); memset(bg, 0, sizeof(bg));
            pos = tail = 0; energy = 0;
        }
        float e_mic = 1, e_fg = 1, e_bg = 1, e_est = 0;
        bool active = false;
        for (int i = 0; i < n; i++) {
            float r = 0;
            if (count) { r = q[head] / 32768.0f; head = (head + 1) % kQ; count--; }
            if (std::fabs(r) > 0.003f) tail = taps + 1600;
            if (!tail) continue;                      // السماعة ساكتة: المايك زى ما هو
            tail--;
            active = true;
            pos = pos ? pos - 1 : taps - 1;
            float old = x[pos];
            x[pos] = x[pos + taps] = r;               // نسختين عشان القراءة تبقى متصلة
            energy += r * r - old * old;
            if (energy < 0) energy = 0;
            const float* h = x + pos;
            float y = 0, z = 0;
            for (int k = 0; k < taps; k++) { y += fg[k] * h[k]; z += bg[k] * h[k]; }
            float m = d[i] / 32768.0f, out = m - y, err = m - z;
            float step = 0.3f * err / (energy + 0.01f);
            for (int k = 0; k < taps; k++) bg[k] += step * h[k];
            e_mic += (float)d[i] * d[i];
            float o = std::clamp(out * 32768.0f, -32768.0f, 32767.0f);
            e_fg += o * o;
            e_bg += err * err * 32768.0f * 32768.0f;
            e_est += y * y * 32768.0f * 32768.0f;
            d[i] = (int16_t)o;
        }
        if (!active) return;
        // الفلتر الخلفى بيتعلم باستمرار، وبننقله للأمامى لما يبقى أحسن فعلا (حماية وقت الكلام المزدوج)
        if (e_bg < e_fg * 0.8f && e_bg < e_mic) memcpy(fg, bg, sizeof(fg));
        else if (e_bg > e_mic * 4) memcpy(bg, fg, sizeof(bg));
        if (e_fg > e_mic * 2) memset(fg, 0, sizeof(fg));   // الفلتر باظ
        removed_db = 10 * std::log10(e_mic / e_fg);
        if (suppress > 0 && e_est > e_fg * 2)              // الباقى غالبا صدى: وطيه
            for (int i = 0; i < n; i++) d[i] = (int16_t)(d[i] * (100 - suppress) / 100);
    }
};

inline EchoCanceller echo;

}  // namespace panel
