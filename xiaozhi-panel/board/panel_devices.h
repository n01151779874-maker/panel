// 15 قناة + 3 مفاتيح حائط، بنفس /config.json و /state.json
#pragma once
#include <mutex>
#include <string>
#include "panel_sd.h"

namespace panel {

constexpr int kCh = 15;
constexpr int kPin[kCh] = {10, 21, 47, 7, 8, 9, 14, 38, 39, 40, 1, 2, 42, 41, 48};
inline int sw_pin[5] = {3, 45, 46, -1, -1};        // أطراف الإحساس لقنوات 11..15 (-1 = من غير)
constexpr int kSense[] = {-1, 3, 45, 46, 43, 44, 19, 20};
inline std::string ch_name[kCh] = {"النور", "المروحة", "التكييف", "التلفزيون", "باب العمارة",
    "باب الشقة", "الغلاية", "السخان", "الراديو", "المضخة", "نور الصالة", "نور الأوضة",
    "نور المطبخ", "نور الحمام", "نور البلكونة"};
inline int ch_pin[kCh];
inline bool ch_on[kCh] = {};
inline uint32_t off_at[kCh] = {};   // ثوانى متبقية للمؤقت
inline bool timer_target[kCh] = {};
inline std::recursive_mutex dev_mtx;

inline bool Risky(int pin) { return pin == 8 || pin == 9 || pin == 14 || pin == 15; }

inline void SaveState() {
    cJSON* j = cJSON_CreateObject();
    for (int i = 0; i < kCh; i++)
        cJSON_AddNumberToObject(j, std::to_string(ch_pin[i]).c_str(), ch_on[i]);
    SaveJson("/state.json", j);
    cJSON_Delete(j);
}

inline void SetCh(int i, bool on, bool save = true) {
    std::lock_guard<std::recursive_mutex> l(dev_mtx);
    ch_on[i] = on;
    gpio_set_level((gpio_num_t)ch_pin[i], on);      // RELAY_ACTIVE_LOW = false
    if (save) SaveState();
}

inline void InitDevices() {
    for (int i = 0; i < kCh; i++) ch_pin[i] = kPin[i];
    if (cJSON* cfg = LoadJson("/config.json")) {
        cJSON* arr = cJSON_GetObjectItem(cfg, "commands");
        for (int i = 0; i < kCh && i < cJSON_GetArraySize(arr); i++) {
            cJSON* c = cJSON_GetArrayItem(arr, i);
            cJSON* n = cJSON_GetObjectItem(c, "name");
            cJSON* p = cJSON_GetObjectItem(c, "pin");
            if (cJSON_IsString(n) && n->valuestring[0]) ch_name[i] = n->valuestring;
            // أول 10 قنوات: الطرف ممكن يتغير من الملف، بس من نفس القايمة ومن غير تكرار
            if (cJSON_IsNumber(p)) {
                for (int k = 0; k < kCh; k++)
                    if (kPin[k] == p->valueint) ch_pin[i] = p->valueint;
            }
        }
        cJSON* sw = cJSON_GetObjectItem(cfg, "sense");
        for (int k = 0; k < 5 && k < cJSON_GetArraySize(sw); k++) {
            cJSON* v = cJSON_GetArrayItem(sw, k);
            for (int a : kSense)
                if (cJSON_IsNumber(v) && a == v->valueint) sw_pin[k] = a;
        }
        cJSON_Delete(cfg);
    }
    for (int i = 0; i < kCh; i++)
        for (int k = 0; k < i; k++)
            if (ch_pin[i] == ch_pin[k]) {           // تكرار: ارجع للأرجل الأصلية
                for (int m = 0; m < kCh; m++) ch_pin[m] = kPin[m];
                i = kCh; break;
            }
    for (int i = 0; i < kCh; i++) {
        gpio_num_t g = (gpio_num_t)ch_pin[i];
        gpio_reset_pin(g);
        gpio_set_level(g, 0);
        gpio_set_direction(g, GPIO_MODE_OUTPUT);
    }
    if (cJSON* st = LoadJson("/state.json")) {
        for (int i = 0; i < kCh; i++) {
            cJSON* v = cJSON_GetObjectItem(st, std::to_string(ch_pin[i]).c_str());
            if (cJSON_IsNumber(v) && v->valueint && !Risky(ch_pin[i])) SetCh(i, true, false);
        }
        cJSON_Delete(st);
    }
    for (int k = 0; k < 5; k++) {
        if (sw_pin[k] < 0) continue;
        gpio_reset_pin((gpio_num_t)sw_pin[k]);
        gpio_set_direction((gpio_num_t)sw_pin[k], GPIO_MODE_INPUT);
        gpio_set_pull_mode((gpio_num_t)sw_pin[k], GPIO_PULLUP_ONLY);
    }
}

// كل 50ms: أى تغيير فى مفتاح الحائط يعكس الريلاى
inline void PollSwitches() {
    static int stable[5] = {-1, -1, -1, -1, -1}, last[5] = {-1, -1, -1, -1, -1};
    for (int k = 0; k < 5; k++) {
        if (sw_pin[k] < 0) continue;
        int v = gpio_get_level((gpio_num_t)sw_pin[k]);
        if (v == last[k] && v != stable[k]) {
            if (stable[k] >= 0) SetCh(10 + k, !ch_on[10 + k]);
            stable[k] = v;
        }
        last[k] = v;
    }
}

inline void TickTimers() {      // مرة كل ثانية
    std::lock_guard<std::recursive_mutex> l(dev_mtx);
    for (int i = 0; i < kCh; i++)
        if (off_at[i] && --off_at[i] == 0) SetCh(i, timer_target[i]);
}

}  // namespace panel
