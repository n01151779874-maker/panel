// تذكيرات ومنبهات وملاحظات بنفس /reminders.json و /rec/nID.txt
#pragma once
#include <ctime>
#include <mutex>
#include <string>
#include <sys/time.h>
#include <esp_netif_sntp.h>
#include <esp_timer.h>
#include "panel_sd.h"

namespace panel {

inline std::recursive_mutex rem_mtx;
inline cJSON* rem_doc = nullptr;          // بنحتفظ بالملف كله عشان مفيش حقل يضيع
inline int64_t epoch_base = 0;            // وقت NTP ناقص وقت التشغيل
inline int ring_mode = 2;                 // 0 منبه ، 1 تذكير بالصوت ، 2 يتقال وبعدين يرن
inline int ring_left = 0;                 // ثوانى الرنين المتبقية

// الرنة الحالية زى ما تطبيق الموبايل بيشوفها (/api/status)
inline std::mutex fired_mtx;
inline int fired_id = 0;                  // 0 = مفيش رنين
inline std::string fired_text;

// وقتنا المستقل، مش بيتأثر لو سيرفر xiaozhi غيّر ساعة النظام
inline int64_t Now() { return epoch_base ? epoch_base + esp_timer_get_time() / 1000000 : 0; }

inline void OnSntp(struct timeval* tv) { epoch_base = tv->tv_sec - esp_timer_get_time() / 1000000; }

inline void StartClock() {
    setenv("TZ", "EET-2EEST,M4.5.5/0,M10.5.4/24", 1);   // القاهرة
    tzset();
    esp_sntp_config_t c = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    c.sync_cb = OnSntp;
    esp_netif_sntp_init(&c);
}

inline double Num(cJSON* o, const char* k) {
    cJSON* v = cJSON_GetObjectItem(o, k);
    return cJSON_IsNumber(v) ? v->valuedouble : 0;
}
inline std::string Str(cJSON* o, const char* k) {
    cJSON* v = cJSON_GetObjectItem(o, k);
    return cJSON_IsString(v) ? v->valuestring : "";
}
inline void SetNum(cJSON* o, const char* k, double n) {
    if (cJSON_GetObjectItem(o, k)) cJSON_ReplaceItemInObject(o, k, cJSON_CreateNumber(n));
    else cJSON_AddNumberToObject(o, k, n);
}
inline cJSON* Items() { return cJSON_GetObjectItem(rem_doc, "r"); }

inline void InitReminders() {
    rem_doc = LoadJson("/reminders.json");
    // ملف موجود ومش مقروء: ما نكتبش فوقه
    struct stat st;
    if (!rem_doc && stat(Path("/reminders.json").c_str(), &st) == 0) sd_ok = false;
    if (!rem_doc) rem_doc = cJSON_CreateObject();
    if (!Items()) cJSON_AddItemToObject(rem_doc, "r", cJSON_CreateArray());
}

inline std::string Fmt(int64_t t) {
    time_t tt = t;
    struct tm tm;
    localtime_r(&tt, &tm);
    char b[32];
    strftime(b, sizeof(b), "%Y-%m-%d %H:%M", &tm);
    return b;
}

inline std::string ring_say;             // نص التنبيه الحالى (كله من مهمة panel)

inline std::string Cut(const std::string& text) {
    std::string t = text.substr(0, 120);
    while (t.size() && text.size() > t.size() && ((unsigned char)text[t.size()] & 0xC0) == 0x80) t.pop_back();
    return t;
}

// kind: 0 تذكير/منبه ، 1 تسجيل ، 2 ملاحظة ، 3 ذاكرة. يرجع الرقم أو 0 لو فشل
inline int AddItem(int kind, int64_t due, const std::string& text, bool alarm, uint32_t rep, int days = 0) {
    std::lock_guard<std::recursive_mutex> l(rem_mtx);
    if (!sd_ok || cJSON_GetArraySize(Items()) >= 48) return 0;
    int id = 0;
    cJSON* o;
    cJSON_ArrayForEach(o, Items()) if (Num(o, "i") > id) id = (int)Num(o, "i");
    id++;
    o = cJSON_CreateObject();
    SetNum(o, "i", id);
    SetNum(o, "k", kind);
    SetNum(o, "s", kind == 2 ? 2 : 0);
    SetNum(o, "d", (double)due);
    SetNum(o, "u", 0);
    std::string t = Cut(text);
    cJSON_AddStringToObject(o, "t", t.c_str());
    if (alarm) SetNum(o, "m", 1);
    if (rep) SetNum(o, "p", rep);
    if (rep && days) SetNum(o, "e", (double)due + days * 86400.0);     // نهاية الكورس، نفس حقل المشروع القديم
    cJSON_AddItemToArray(Items(), o);
    return SaveJson("/reminders.json", rem_doc) ? id : 0;
}

inline std::string ListItems(int kind) {
    std::lock_guard<std::recursive_mutex> l(rem_mtx);
    std::string s;
    cJSON* o;
    cJSON_ArrayForEach(o, Items()) {
        if ((int)Num(o, "k") != kind) continue;
        s += "#" + std::to_string((int)Num(o, "i")) + " " + Str(o, "t");
        if (kind == 0 && Num(o, "d") > 0) s += " @ " + Fmt((int64_t)Num(o, "d"));
        if (Num(o, "p") > 0) s += " (متكرر)";
        s += "\n";
    }
    return s.empty() ? "مفيش حاجة محفوظة" : s;
}

inline bool Delete(int id) {
    std::lock_guard<std::recursive_mutex> l(rem_mtx);
    for (int i = 0; i < cJSON_GetArraySize(Items()); i++) {
        cJSON* o = cJSON_GetArrayItem(Items(), i);
        if ((int)Num(o, "i") != id) continue;
        int kind = (int)Num(o, "k");
        cJSON_DeleteItemFromArray(Items(), i);
        if (!SaveJson("/reminders.json", rem_doc)) return false;
        if (kind == 2) remove(Path("/rec/n" + std::to_string(id) + ".txt").c_str());
        if (kind == 1) remove(Path("/rec/m" + std::to_string(id) + ".wav").c_str());
        return true;
    }
    return false;
}

// مرة كل ثانية: يشغل اللى ميعاده جه، ويحرك المتكرر للموعد الجاى
inline void TickReminders() {
    std::lock_guard<std::recursive_mutex> l(rem_mtx);
    int64_t now = Now();
    if (!now || !rem_doc) return;
    bool changed = false;
    cJSON* o;
    cJSON_ArrayForEach(o, Items()) {
        int64_t due = (int64_t)Num(o, "d");
        if ((int)Num(o, "k") != 0 || !due || now < due) continue;
        uint32_t rep = (uint32_t)Num(o, "p");
        int dow = (int)Num(o, "w") & 0x7F;   // قيمة غلط كانت ممكن تعمل لفة لا نهائية
        if ((int)Num(o, "s") != 0 && !rep) continue;
        if (now - due < 600) { ring_left = 300; ring_say = Str(o, "t"); ring_mode = Num(o, "m") ? 0 : 1; }     // فات أكتر من 10 دقايق: ما يرنش متأخر
        if (rep) {
            do {
                due += rep;
                time_t t = due;
                struct tm tm;
                localtime_r(&t, &tm);
                if (rep != 86400 || !dow || (dow & (1 << tm.tm_wday))) { if (due > now) break; }
            } while (true);
            SetNum(o, "d", (double)due);
            if (Num(o, "e") > 0 && due >= (int64_t)Num(o, "e")) { SetNum(o, "p", 0); SetNum(o, "s", 1); }
        } else {
            SetNum(o, "s", 1);
        }
        changed = true;
    }
    if (changed) SaveJson("/reminders.json", rem_doc);
}

}  // namespace panel
