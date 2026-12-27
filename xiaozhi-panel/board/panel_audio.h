// مستويات صوت منفصلة، مكان رنين المنبه، وضبط المايك التفصيلى (/audio.json) — كله من صفحة الويب
#pragma once
#include <atomic>
#include <cstdlib>
#include <string>
#include <vector>
#include <esp_timer.h>
#include "panel_sd.h"

namespace panel {

inline std::atomic<int> vol_media{100}, vol_alarm{100}, vol_call{100};   // ٪ من صوت السماعة
inline std::atomic<int> alarm_to{0};                                     // 0 الاتنين، 1 اللوحة، 2 الموبايل
inline std::atomic<int> call_mic{100}, mic_gate{0};
inline std::atomic<bool> mic_agc{false}, mic_hp{false};
inline std::atomic<int64_t> app_seen{0};                                 // آخر مرة التطبيق سأل /api/status

inline void ApplyAudio(cJSON* j) {
    auto get = [j](const char* k, int lo, int hi, int def) {
        cJSON* v = cJSON_GetObjectItem(j, k);
        if (!cJSON_IsNumber(v)) return def;
        double d = v->valuedouble;
        return d < lo ? lo : d > hi ? hi : (int)d;
    };
    vol_media = get("media", 0, 100, vol_media);
    vol_alarm = get("alarm", 10, 100, vol_alarm);     // المنبه ما يتكتمش خالص
    vol_call = get("call", 10, 100, vol_call);
    alarm_to = get("alarm_to", 0, 2, alarm_to);
    call_mic = get("call_mic", 50, 400, call_mic);
    mic_gate = get("gate", 0, 2000, mic_gate);
    mic_agc = get("agc", 0, 1, mic_agc) != 0;
    mic_hp = get("hp", 0, 1, mic_hp) != 0;
}

inline cJSON* AudioJson() {
    cJSON* j = cJSON_CreateObject();
    cJSON_AddNumberToObject(j, "media", vol_media);
    cJSON_AddNumberToObject(j, "alarm", vol_alarm);
    cJSON_AddNumberToObject(j, "call", vol_call);
    cJSON_AddNumberToObject(j, "alarm_to", alarm_to);
    cJSON_AddNumberToObject(j, "call_mic", call_mic);
    cJSON_AddNumberToObject(j, "gate", mic_gate);
    cJSON_AddNumberToObject(j, "agc", mic_agc);
    cJSON_AddNumberToObject(j, "hp", mic_hp);
    return j;
}

inline void LoadAudio() {
    if (cJSON* j = LoadJson("/audio.json")) {
        ApplyAudio(j);
        cJSON_Delete(j);
    }
}

inline int16_t Clip(float v) { return v > 32767 ? 32767 : v < -32768 ? -32768 : (int16_t)v; }

inline void Scale(int16_t* d, int n, int percent) {
    if (percent == 100) return;
    for (int i = 0; i < n; i++) d[i] = Clip(d[i] * percent / 100.0f);
}

// فلتر الهمهمة ثم التكبير التلقائى ثم البوابة. كله مقفول افتراضيا
inline void ProcessMic(int16_t* d, int n) {
    if (n <= 0) return;
    if (mic_hp) {
        static float x1 = 0, y1 = 0;
        for (int i = 0; i < n; i++) {
            float y = 0.96f * (y1 + d[i] - x1);
            x1 = d[i];
            y1 = y;
            d[i] = Clip(y);
        }
    }
    int gate = mic_gate, peak = 0;
    long long sum = 0;
    for (int i = 0; i < n; i++) {
        int a = abs(d[i]);
        sum += a;
        if (a > peak) peak = a;
    }
    bool quiet = gate > 0 && sum / n < gate;
    if (mic_agc) {
        static float g = 1;
        if (!quiet && peak > 200) {
            float want = 12000.0f / peak;
            want = want < 1 ? 1 : want > 6 ? 6 : want;
            g += (want - g) * (want < g ? 0.5f : 0.05f);   // ينزل بسرعة ويطلع بالراحة
        }
        for (int i = 0; i < n; i++) d[i] = Clip(d[i] * g);
    }
    if (quiet)
        for (int i = 0; i < n; i++) d[i] /= 8;
}

}  // namespace panel
