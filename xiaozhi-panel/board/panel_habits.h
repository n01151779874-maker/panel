// عادات الاستخدام (عدّ محلى للأجهزة بالساعة) + تفسير آية ومعانى كلماتها
#pragma once
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include "panel_tools.h"

namespace panel {

inline std::mutex hab_mtx;
inline uint8_t hab[kCh][2][24] = {};      // [القناة][0 قفل / 1 شغل][الساعة]
inline bool hab_on = true, hab_dirty = false;

inline void SaveHabits() {                // نادِها وانت ماسك hab_mtx
    if (FILE* f = fopen(Path("/habits.bin").c_str(), "wb")) {
        bool ok = fwrite(&hab_on, 1, 1, f) == 1 && fwrite(hab, sizeof(hab), 1, f) == 1;
        ok = fclose(f) == 0 && ok;
        if (ok) hab_dirty = false;
    }
}

inline void LoadHabits() {
    std::lock_guard<std::mutex> l(hab_mtx);
    if (FILE* f = fopen(Path("/habits.bin").c_str(), "rb")) {
        uint8_t on = 1;
        static uint8_t tmp[sizeof(hab)];
        if (fread(&on, 1, 1, f) == 1 && fread(tmp, sizeof(tmp), 1, f) == 1) {
            hab_on = on != 0;
            memcpy(hab, tmp, sizeof(hab));
        }
        fclose(f);
    }
}

// مرة كل ثانية: أى تغيير فى حالة جهاز (صوت، مفتاح، صفحة، جدولة) يتعد
inline void TickHabits() {
    static bool prev[kCh], ready = false;
    static int since = 0;
    time_t t = (time_t)Now();
    if (!t) return;
    struct tm tm;
    localtime_r(&t, &tm);
    std::lock_guard<std::mutex> l(hab_mtx);
    for (int i = 0; i < kCh; i++) {
        bool on = ch_on[i];
        if (ready && on != prev[i] && hab_on && !guest_on) {
            uint8_t* h = hab[i][on];
            if (h[tm.tm_hour] >= 250)
                for (int k = 0; k < 24; k++) h[k] /= 2;
            h[tm.tm_hour]++;
            hab_dirty = true;
        }
        prev[i] = on;
    }
    ready = true;
    if (++since >= 600) {                 // حفظ كل 10 دقايق لو فيه جديد
        since = 0;
        if (hab_dirty) SaveHabits();
    }
}

// العادة المؤكدة: 6 مرات على الأقل ونصهم فى نفس الساعتين
inline std::string HabitReport() {
    std::lock_guard<std::mutex> l(hab_mtx);
    std::string out;
    for (int i = 0; i < kCh; i++)
        for (int on = 0; on < 2; on++) {
            int total = 0, best = 0, at = 0;
            for (int k = 0; k < 24; k++) {
                total += hab[i][on][k];
                int s = hab[i][on][k] + hab[i][on][(k + 1) % 24];
                if (s > best) { best = s; at = k; }
            }
            if (total < 6 || best * 2 < total) continue;
            out += std::string(on ? "بيشغل " : "بيقفل ") + ch_name[i] + " غالبا بين الساعة " +
                   std::to_string(at) + " و" + std::to_string((at + 2) % 24) + " (" +
                   std::to_string(total) + " مرة)\n";
        }
    return out.empty() ? std::string("لسه مفيش عادة ثابتة") : out;
}

inline void RegisterHabits() {
    LoadHabits();
    AddGuarded("self.habits",
        "عادات تشغيل الأجهزة. action: show (لاحظت إيه)، clear (امسح عاداتى)، off (وقف التعلم)، on (شغله).",
        PropertyList({Property("action", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue {
            std::string a = p["action"].value<std::string>();
            if (a == "show") return HabitReport();
            std::lock_guard<std::mutex> l(hab_mtx);
            if (a == "clear") memset(hab, 0, sizeof(hab));
            else if (a == "off") hab_on = false;
            else if (a == "on") hab_on = true;
            else return std::string("action غير معروف");
            SaveHabits();
            return std::string("تمام");
        });
    AddGuarded("self.quran.explain",
        "لما المستخدم يطلب تفسير أو شرح آية أو معانى كلماتها (مش تفسير الشعراوى الصوتى). بيرجع نص الآية الصحيح.",
        PropertyList({Property("surah", kPropertyTypeInteger, 1, 114), Property("ayah", kPropertyTypeInteger, 1, 286)}),
        [](const PropertyList& p) -> ReturnValue {
            std::string url = "https://api.alquran.cloud/v1/ayah/" + std::to_string(p["surah"].value<int>()) +
                              ":" + std::to_string(p["ayah"].value<int>()) + "/quran-simple";
            std::string body = HttpGet(url, 8192), text;
            if (cJSON* j = cJSON_Parse(body.c_str())) {
                cJSON* v = cJSON_GetObjectItem(cJSON_GetObjectItem(j, "data"), "text");
                if (cJSON_IsString(v)) text = v->valuestring;
                cJSON_Delete(j);
            }
            if (text.empty()) return std::string("مقدرتش أجيب نص الآية، اتأكد من رقمها ومن النت");
            return "نص الآية: " + text +
                   "\nاشرحها باختصار فى 3 إلى 5 جمل، أو اذكر معانى الكلمات لو ده المطلوب. "
                   "متجزمش بسبب نزول أو حكم فقهى لو مش متأكد، ووضح إن التفصيل فى كتب التفسير.";
        });
}

}  // namespace panel
