// جدولة دائمة (/schedule.json): أجهزة، منبه، تسجيل، إذاعة، مسح تلقائى — بالساعة أو بالصلاة
// + قوايم المهام والمشتريات (/lists.json)
#pragma once
#include <mutex>
#include <string>
#include "panel_devices.h"
#include "panel_info.h"
#include "panel_media.h"

namespace panel {

inline std::mutex sch_mtx;
inline cJSON* sch_doc = nullptr;
inline bool sch_broken = false;      // ملف موجود ومش مقروء: ما نكتبش فوقه

inline void InitSched() {
    sch_doc = LoadJson("/schedule.json");
    struct stat st;
    if (!sch_doc) {
        sch_broken = stat(Path("/schedule.json").c_str(), &st) == 0;
        sch_doc = cJSON_CreateObject();
    }
    if (!cJSON_GetObjectItem(sch_doc, "s")) cJSON_AddItemToObject(sch_doc, "s", cJSON_CreateArray());
}

// أول ميعاد بعد after: بالساعة (h:m) أو بالصلاة (prayer >= 0) زائد offset دقيقة
inline int64_t NextAt(int64_t after, int h, int m, int prayer, int offset, int week = 0) {
    int64_t now = Now();
    int first = (int)((after - now) / 86400) - 1;
    for (int k = first; k < first + 12; k++) {
        int64_t due;
        if (prayer >= 0) {
            due = PrayerEpoch(k, prayer) + offset * 60;
        } else {
            time_t t = now;
            struct tm tm;
            localtime_r(&t, &tm);
            tm.tm_mday += k; tm.tm_hour = h; tm.tm_min = m; tm.tm_sec = 0; tm.tm_isdst = -1;
            due = mktime(&tm);
        }
        if (due <= after) continue;
        if (week) {                     // bit0 = الأحد ... bit6 = السبت
            time_t d = due;
            struct tm w;
            localtime_r(&d, &w);
            if (!(week & (1 << w.tm_wday))) continue;
        }
        return due;
    }
    return 0;
}

inline std::string ItemTitle(int id) {
    std::lock_guard<std::recursive_mutex> l(rem_mtx);
    cJSON* o;
    cJSON_ArrayForEach(o, Items()) if ((int)Num(o, "i") == id) return Str(o, "t");
    return "";
}

// date فاضى أو YYYY-MM-DD. days: 1 مرة واحدة، 0 كل يوم على طول، N لمدة N يوم
inline std::string SchedAdd(const std::string& action, int target, const std::string& arg,
                            int h, int m, int prayer, int offset, const std::string& date, int days, int week = 0) {
    if (!sd_ok || sch_broken) return "فشل: الكارت أو ملف الجدول فيه مشكلة";
    if (!Now()) return "الساعة لسه ما اتظبطتش";
    if (prayer < 0 && h < 0) return "فشل: محتاج ساعة أو صلاة";
    int64_t after = Now();
    if (!date.empty()) {
        struct tm tm = {};
        if (sscanf(date.c_str(), "%d-%d-%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday) != 3)
            return "فشل: صيغة التاريخ غلط";
        tm.tm_year -= 1900; tm.tm_mon -= 1; tm.tm_isdst = -1;
        int64_t start = mktime(&tm);
        if (start + 86400 <= Now()) return "فشل: التاريخ فات";
        if (start - 1 > after) after = start - 1;
    }
    int64_t due = NextAt(after, h, m, prayer, offset, week);
    if (!due) return "فشل: الميعاد غلط";

    std::lock_guard<std::mutex> l(sch_mtx);
    cJSON* arr = cJSON_GetObjectItem(sch_doc, "s");
    if (cJSON_GetArraySize(arr) >= 40) return "فشل: الجدول مليان";
    int id = 0;
    cJSON* o;
    cJSON_ArrayForEach(o, arr) if (Num(o, "i") > id) id = (int)Num(o, "i");
    o = cJSON_CreateObject();
    SetNum(o, "i", ++id);
    cJSON_AddStringToObject(o, "a", action.c_str());
    SetNum(o, "t", target);
    cJSON_AddStringToObject(o, "x", arg.c_str());
    SetNum(o, "d", (double)due);
    SetNum(o, "h", h);
    SetNum(o, "mi", m);
    SetNum(o, "pr", prayer);
    SetNum(o, "o", offset);
    if (week) SetNum(o, "w", week);
    SetNum(o, "e", days ? (double)(due + (days - 1) * 86400LL + 43200) : 0);
    cJSON_AddItemToArray(arr, o);
    if (!SaveJson("/schedule.json", sch_doc)) {
        cJSON_DeleteItemFromArray(arr, cJSON_GetArraySize(arr) - 1);
        return "فشل الحفظ";
    }
    return "اتجدول برقم " + std::to_string(id) + "، أول مرة " + Fmt(due);
}

inline std::string SchedList() {
    std::lock_guard<std::mutex> l(sch_mtx);
    std::string s;
    cJSON* o;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(sch_doc, "s")) {
        std::string a = Str(o, "a");
        int t = (int)Num(o, "t");
        s += "#" + std::to_string((int)Num(o, "i")) + " ";
        if (a == "on" || a == "off") s += (a == "on" ? "تشغيل " : "إطفاء ") + ch_name[t];
        else if (a == "rec") s += "تسجيل: " + Str(o, "x");
        else if (a == "radio") s += "إذاعة قرآن " + Str(o, "x");
        else if (a == "delete") s += "مسح تلقائى: " + Str(o, "x");
        else s += "منبه: " + Str(o, "x");
        s += " @ " + Fmt((int64_t)Num(o, "d"));
        double e = Num(o, "e");
        int w = (int)Num(o, "w") & 0x7F;
        if (w) {
            static const char* const day[] = {"الأحد", "الاثنين", "الثلاثاء", "الأربعاء", "الخميس", "الجمعة", "السبت"};
            s += " (أيام:";
            for (int k = 0; k < 7; k++) if (w & (1 << k)) s += std::string(" ") + day[k];
            s += ")";
        } else if (!e) s += " (كل يوم)";
        else if (e - Num(o, "d") > 86400) s += " (يوميا لحد " + Fmt((int64_t)e).substr(0, 10) + ")";
        s += "\n";
    }
    return s.empty() ? "مفيش حاجة مجدولة" : s;
}

inline bool SchedDelete(int id) {
    std::lock_guard<std::mutex> l(sch_mtx);
    cJSON* arr = cJSON_GetObjectItem(sch_doc, "s");
    for (int i = 0; i < cJSON_GetArraySize(arr); i++) {
        if ((int)Num(cJSON_GetArrayItem(arr, i), "i") != id) continue;
        cJSON_DeleteItemFromArray(arr, i);
        return SaveJson("/schedule.json", sch_doc);
    }
    return false;
}

inline void SchedRun(cJSON* o) {
    std::string a = Str(o, "a"), x = Str(o, "x");
    int t = (int)Num(o, "t");
    if ((a == "on" || a == "off") && t >= 0 && t < kCh) {
        std::lock_guard<std::recursive_mutex> l(dev_mtx);
        off_at[t] = 0;
        SetCh(t, a == "on");
    } else if (a == "rec") {
        if (ItemTitle(t) == x) Play("/rec/m" + std::to_string(t) + ".wav");
    } else if (a == "radio") {
        PlayRadio(x);
    } else if (a == "delete") {
        if (ItemTitle(t) == x) Delete(t);      // الأرقام ممكن تتكرر بعد المسح
    } else if (a == "ring" || a == "remind") {
        ring_mode = a == "ring" ? 0 : 1;
        ring_left = 300;
        ring_say = x;
    }
}

// مرة كل ثانية
inline void TickSched() {
    std::lock_guard<std::mutex> l(sch_mtx);
    int64_t now = Now();
    if (!now || !sch_doc) return;
    cJSON* arr = cJSON_GetObjectItem(sch_doc, "s");
    bool changed = false;
    for (int i = cJSON_GetArraySize(arr) - 1; i >= 0; i--) {
        cJSON* o = cJSON_GetArrayItem(arr, i);
        int64_t due = (int64_t)Num(o, "d");
        if (now < due) continue;
        std::string a = Str(o, "a");
        // لو النور كان قاطع: الإطفاء والمسح يتنفذوا متأخر، والباقى لأ بعد 10 دقايق
        if (now - due < 600 || a == "off" || a == "delete") SchedRun(o);
        int64_t next = NextAt(now, (int)Num(o, "h"), (int)Num(o, "mi"), (int)Num(o, "pr"), (int)Num(o, "o"), (int)Num(o, "w") & 0x7F);
        int64_t end = (int64_t)Num(o, "e");
        if (!next || (end && next > end)) cJSON_DeleteItemFromArray(arr, i);
        else SetNum(o, "d", (double)next);
        changed = true;
    }
    if (changed) SaveJson("/schedule.json", sch_doc);
}

// ---------- قوايم ----------
inline std::mutex list_mtx;

inline cJSON* FindList(cJSON* doc, const std::string& name) {
    cJSON* c;
    cJSON_ArrayForEach(c, doc) if (Norm(c->string) == Norm(name)) return c;
    return nullptr;
}

// op: 0 عرض ، 1 إضافة ، 2 مسح عنصر (أو القايمة كلها لو item فاضى)
inline std::string ListOp(int op, const std::string& name, const std::string& item) {
    std::lock_guard<std::mutex> l(list_mtx);
    if (!sd_ok) return "مفيش كارت";
    cJSON* doc = LoadJson("/lists.json");
    struct stat st;
    if (!doc && stat(Path("/lists.json").c_str(), &st) == 0) return "ملف القوايم بايظ";
    if (!doc) doc = cJSON_CreateObject();
    cJSON* arr = name.empty() ? nullptr : FindList(doc, name);
    std::string out;
    bool save = false;
    if (op == 0) {
        cJSON* c;
        cJSON_ArrayForEach(c, doc) {
            if (arr && c != arr) continue;
            out += std::string(c->string) + ":\n";
            cJSON* v;
            cJSON_ArrayForEach(v, c) if (cJSON_IsString(v)) out += "- " + std::string(v->valuestring) + "\n";
        }
        if (out.empty() || (!name.empty() && !arr)) out = "القايمة فاضية";
    } else if (op == 1) {
        if (name.empty() || item.empty() || item.size() > 200) out = "فشل";
        else {
            if (!arr) { arr = cJSON_CreateArray(); cJSON_AddItemToObject(doc, name.c_str(), arr); }
            if (cJSON_GetArraySize(arr) >= 60) out = "القايمة مليانة";
            else { cJSON_AddItemToArray(arr, cJSON_CreateString(item.c_str())); save = true; out = "اتضاف"; }
        }
    } else if (arr) {
        if (item.empty()) {
            cJSON_Delete(cJSON_DetachItemViaPointer(doc, arr));
            save = true;
        } else {
            for (int i = 0; i < cJSON_GetArraySize(arr); i++) {
                cJSON* v = cJSON_GetArrayItem(arr, i);
                if (!cJSON_IsString(v) || Norm(v->valuestring).find(Norm(item)) == std::string::npos) continue;
                cJSON_DeleteItemFromArray(arr, i);
                save = true;
                break;
            }
        }
        out = save ? "اتمسح" : "مش لاقيه";
    } else {
        out = "مش لاقى القايمة";
    }
    if (save && !SaveJson("/lists.json", doc)) out = "فشل الحفظ";
    cJSON_Delete(doc);
    return out;
}

}  // namespace panel
