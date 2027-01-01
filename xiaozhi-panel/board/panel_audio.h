// مستويات صوت منفصلة، مكان رنين المنبه، وضبط المايك التفصيلى (/audio.json) — كله من صفحة الويب
#pragma once
#include <atomic>
#include <cstdlib>
#include <string>
#include <vector>
#include <esp_timer.h>
#include "panel_sd.h"
#include "panel_echo.h"

namespace panel {

inline std::atomic<int> vol_media{55}, vol_alarm{100}, vol_call{100};   // ٪ من صوت السماعة
inline std::atomic<int> alarm_to{0};                                     // 0 الاتنين، 1 اللوحة، 2 الموبايل
// vol_media = أصوات وتسجيلات. الباقى كل واحد لوحده، وكلهم ٪ من الصوت العام
inline std::atomic<int> vol_chat{100}, vol_quran{55}, vol_radio{55}, vol_shaarawy{55};
// ٣ بروفايلات مايك مستقلة: محادثة، نداء (كلمة الإيقاظ)، مكالمات. كل ميزة ليها زر تشغيل لوحدها
struct MicProfile {
    std::atomic<int> on{0};
    std::atomic<int> aec{0}, aec_ms{40}, aec_len{256}, aec_sup{50};
    std::atomic<int> half{1};                  // الكتم النصفى فى المكالمة
    std::atomic<int> gain_on{1}, gain{100};
    std::atomic<int> gate_on{0}, gate{300}, cut{12};
    std::atomic<int> hp{0}, hp_k{96};
    std::atomic<int> lp{0}, lp_k{60};
    std::atomic<int> agc{0}, agc_to{12000}, agc_max{6};
    std::atomic<int> lim{0}, lim_to{28000};
    std::atomic<int> peak{0};
};
inline MicProfile mp_chat, mp_wake, mp_call{1};     // المكالمات شغالة من الأصل زى الأول
inline std::atomic<int> rings{5};
inline std::atomic<int> ring_gap{3};
inline std::atomic<int> ring_max{45};
inline std::atomic<int> auto_ans{0};
inline std::atomic<int64_t> app_seen{0};                                 // آخر مرة التطبيق سأل /api/status

inline void ApplyAudio(cJSON* j) {
    auto get = [j](const char* k, int lo, int hi, int def) {
        cJSON* v = cJSON_GetObjectItem(j, k);
        if (!cJSON_IsNumber(v)) return def;
        double d = v->valuedouble;
        return d < lo ? lo : d > hi ? hi : (int)d;
    };
    vol_media = get("media", 0, 100, vol_media);
    vol_chat = get("v_chat", 10, 100, vol_chat);       // المساعد ما يتكتمش خالص
    vol_quran = get("v_quran", 0, 100, vol_quran);
    vol_radio = get("v_radio", 0, 100, vol_radio);
    vol_shaarawy = get("v_shaarawy", 0, 100, vol_shaarawy);
    vol_alarm = get("alarm", 10, 100, vol_alarm);     // المنبه ما يتكتمش خالص
    vol_call = get("call", 10, 100, vol_call);
    alarm_to = get("alarm_to", 0, 2, alarm_to);
    auto prof = [&get, j](MicProfile& p, const std::string& x, const char* on, const char* gain) {
        auto one = [&](std::atomic<int>& v, const char* k, int lo, int hi) { v = get((x + k).c_str(), lo, hi, v); };
        p.on = get(on, 0, 1, p.on);
        p.gain = get(gain, 50, 400, p.gain);
        one(p.gain_on, "gain_on", 0, 1);
        one(p.aec, "aec", 0, 1);
        one(p.aec_ms, "aec_ms", 0, 200);
        one(p.aec_len, "aec_len", 128, 512);
        one(p.aec_sup, "aec_sup", 0, 90);
        one(p.half, "half", 0, 1);
        one(p.gate_on, "gate_on", 0, 1);
        // ملف إعدادات قديم: البوابة كانت بتشتغل لما قيمتها أكبر من صفر
        cJSON* old = cJSON_GetObjectItem(j, (x + "gate").c_str());
        if (cJSON_IsNumber(old) && !cJSON_GetObjectItem(j, (x + "gate_on").c_str())) p.gate_on = old->valuedouble > 0;
        if (cJSON_IsNumber(old) && old->valuedouble > 0) one(p.gate, "gate", 25, 2000);
        one(p.cut, "cut", 0, 100);
        one(p.hp, "hp", 0, 1);
        one(p.hp_k, "hp_k", 80, 99);
        one(p.lp, "lp", 0, 1);
        one(p.lp_k, "lp_k", 20, 90);
        one(p.agc, "agc", 0, 1);
        one(p.agc_to, "agc_to", 4000, 28000);
        one(p.agc_max, "agc_max", 1, 12);
        one(p.lim, "lim", 0, 1);
        one(p.lim_to, "lim_to", 8000, 32000);
    };
    prof(mp_chat, "", "chat", "gain");
    prof(mp_wake, "w_", "w_on", "w_gain");
    prof(mp_call, "c_", "c_on", "call_mic");
    rings = get("rings", 0, 10, rings);
    ring_gap = get("ring_gap", 2, 15, ring_gap);
    ring_max = get("ring_max", 15, 120, ring_max);
    auto_ans = get("auto_ans", 0, 30, auto_ans);
}

inline cJSON* AudioJson() {
    cJSON* j = cJSON_CreateObject();
    cJSON_AddNumberToObject(j, "media", vol_media);
    cJSON_AddNumberToObject(j, "v_chat", vol_chat);
    cJSON_AddNumberToObject(j, "v_quran", vol_quran);
    cJSON_AddNumberToObject(j, "v_radio", vol_radio);
    cJSON_AddNumberToObject(j, "v_shaarawy", vol_shaarawy);
    cJSON_AddNumberToObject(j, "alarm", vol_alarm);
    cJSON_AddNumberToObject(j, "call", vol_call);
    cJSON_AddNumberToObject(j, "alarm_to", alarm_to);
    auto prof = [j](MicProfile& p, const std::string& x, const char* on, const char* gain, const char* peak) {
        auto one = [&](const char* k, int v) { cJSON_AddNumberToObject(j, (x + k).c_str(), v); };
        cJSON_AddNumberToObject(j, on, p.on);
        cJSON_AddNumberToObject(j, gain, p.gain);
        one("gain_on", p.gain_on);
        one("aec", p.aec); one("aec_ms", p.aec_ms); one("aec_len", p.aec_len); one("aec_sup", p.aec_sup);
        one("half", p.half);
        one("gate_on", p.gate_on); one("gate", p.gate); one("cut", p.cut);
        one("hp", p.hp); one("hp_k", p.hp_k);
        one("lp", p.lp); one("lp_k", p.lp_k);
        one("agc", p.agc); one("agc_to", p.agc_to); one("agc_max", p.agc_max);
        one("lim", p.lim); one("lim_to", p.lim_to);
        cJSON_AddNumberToObject(j, peak, p.peak.exchange(0));   // أعلى مستوى من آخر قراءة
    };
    prof(mp_chat, "", "chat", "gain", "peak");
    prof(mp_wake, "w_", "w_on", "w_gain", "w_peak");
    prof(mp_call, "c_", "c_on", "call_mic", "c_peak");
    cJSON_AddNumberToObject(j, "echo_db", (int)echo.removed_db);
    cJSON_AddNumberToObject(j, "rings", rings);
    cJSON_AddNumberToObject(j, "ring_gap", ring_gap);
    cJSON_AddNumberToObject(j, "ring_max", ring_max);
    cJSON_AddNumberToObject(j, "auto_ans", auto_ans);
    return j;
}

inline void LoadAudio() {
    if (cJSON* j = LoadJson("/audio.json")) {
        // ملف قديم من غير إعدادات للنداء: انسخ إعدادات المحادثة عشان السلوك ما يتغيرش
        if (!cJSON_GetObjectItem(j, "w_on")) {
            const char* keys[][2] = {{"chat", "w_on"}, {"gain", "w_gain"}, {"gate", "w_gate"}, {"cut", "w_cut"},
                {"hp", "w_hp"}, {"hp_k", "w_hp_k"}, {"agc", "w_agc"}, {"agc_to", "w_agc_to"}, {"agc_max", "w_agc_max"}};
            for (auto& k : keys)
                if (cJSON* v = cJSON_GetObjectItem(j, k[0]); cJSON_IsNumber(v)) cJSON_AddNumberToObject(j, k[1], v->valuedouble);
        }
        // ملف قديم: القرآن والإذاعة والشعراوى ياخدوا مستوى media المحفوظ
        if (cJSON* v = cJSON_GetObjectItem(j, "media"); cJSON_IsNumber(v))
            for (const char* k : {"v_quran", "v_radio", "v_shaarawy"})
                if (!cJSON_GetObjectItem(j, k)) cJSON_AddNumberToObject(j, k, v->valuedouble);
        ApplyAudio(j);
        cJSON_Delete(j);
    }
}

inline int16_t Clip(float v) { return v > 32767 ? 32767 : v < -32768 ? -32768 : (int16_t)v; }

inline void Scale(int16_t* d, int n, int percent) {
    if (percent == 100) return;
    for (int i = 0; i < n; i++) d[i] = Clip(d[i] * percent / 100.0f);
}

// الترتيب: تكبير، فلتر الهمهمة، فلتر الوشوشة، تكبير تلقائى، بوابة، محدد الذروة
struct MicState { float x1 = 0, y1 = 0, low = 0, g = 1; };

inline void ProcessMic(int16_t* d, int n, MicProfile& p, MicState& st) {
    if (n <= 0) return;
    if (p.on) {
        if (p.aec) echo.Process(d, n, p.aec_len, p.aec_sup);   // قبل أى تكبير أو فلتر
        if (p.gain_on) Scale(d, n, p.gain);
        if (p.hp) {
            float k = p.hp_k / 100.0f;
            for (int i = 0; i < n; i++) {
                float y = k * (st.y1 + d[i] - st.x1);
                st.x1 = d[i];
                st.y1 = y;
                d[i] = Clip(y);
            }
        }
        if (p.lp) {
            float a = p.lp_k / 100.0f;
            for (int i = 0; i < n; i++) {
                st.low += a * (d[i] - st.low);
                d[i] = Clip(st.low);
            }
        }
        int peak = 0;
        long long sum = 0;
        for (int i = 0; i < n; i++) {
            int v = abs(d[i]);
            sum += v;
            if (v > peak) peak = v;
        }
        bool quiet = p.gate_on && sum / n < p.gate;
        if (p.agc) {
            if (!quiet && peak > 200) {
                float want = (float)p.agc_to / peak;
                float top = p.agc_max;
                want = want < 1 ? 1 : want > top ? top : want;
                st.g += (want - st.g) * (want < st.g ? 0.5f : 0.05f);   // ينزل بسرعة ويطلع بالراحة
            }
            for (int i = 0; i < n; i++) d[i] = Clip(d[i] * st.g);
        }
        if (quiet) Scale(d, n, p.cut);
        if (p.lim) {
            int top = p.lim_to;
            for (int i = 0; i < n; i++) d[i] = d[i] > top ? top : d[i] < -top ? -top : d[i];
        }
    }
    int m = p.peak;
    for (int i = 0; i < n; i++)
        if (abs(d[i]) > m) m = abs(d[i]);
    p.peak = m;
}

// بيتنادى مع كل صوت رايح للسماعة
inline void EchoRef(const int16_t* d, int n, MicProfile& p) {
    if (p.on && p.aec) echo.Push(d, n, p.aec_ms);
}

inline void CallMic(int16_t* d, int n) {
    static MicState st;
    ProcessMic(d, n, mp_call, st);
}

// idle = مستنى كلمة النداء، غير كده محادثة
inline void ChatMic(int16_t* d, int n, bool idle) {
    static MicState chat, wake;
    ProcessMic(d, n, idle ? mp_wake : mp_chat, idle ? wake : chat);
}

}  // namespace panel
