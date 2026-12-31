// سجل الحوار على الكارت (/talk.tsv) ويتمسح القديم بعد عدد أيام فى ساعة محددة (/history.json)
#pragma once
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <deque>
#include <mutex>
#include <string>
#include "panel_tools.h"

namespace panel {

struct HistLine { int64_t t; std::string s; bool guest; };   // كلام الضيف يعيش يوم واحد
inline std::mutex hist_mtx;
inline std::deque<HistLine> hist;
inline size_t hist_bytes = 0;
inline bool hist_dirty = false;
inline int hist_days = 3, hist_hour = 3, hist_min = 0;      // الافتراضى: 3 أيام، الساعة 3 الفجر

inline void HistoryPushLocked(int64_t t, std::string s, bool guest) {
    hist_bytes += s.size();
    hist.push_back({t, std::move(s), guest});
    while (hist_bytes > 8000 && hist.size() > 1) {
        hist_bytes -= hist.front().s.size();
        hist.pop_front();
    }
}

inline void HistoryAdd(const char* who, const char* text) {
    if (!text || !*text) return;
    std::string line = std::string(who) + ": " + text;
    for (char& c : line)
        if (c == '\n' || c == '\r' || c == '\t') c = ' ';
    if (line.size() > 600) {
        size_t cut = 600;
        while (cut && ((unsigned char)line[cut] & 0xC0) == 0x80) cut--;
        line.resize(cut);
    }
    std::lock_guard<std::mutex> l(hist_mtx);
    HistoryPushLocked(Now(), std::move(line), guest_on);
    hist_dirty = true;
}

inline void HistoryLoad() {
    if (cJSON* j = LoadJson("/history.json")) {
        int d = (int)Num(j, "days"), h = (int)Num(j, "hour"), m = (int)Num(j, "minute");
        cJSON_Delete(j);
        if (d >= 1 && d <= 30) hist_days = d;
        if (h >= 0 && h < 24) hist_hour = h;
        if (m >= 0 && m < 60) hist_min = m;
    }
    FILE* f = fopen(Path("/talk.tsv").c_str(), "rb");
    if (!f) return;
    std::lock_guard<std::mutex> l(hist_mtx);
    std::deque<HistLine> fresh;                 // اللى اتقال قبل التحميل
    fresh.swap(hist);
    hist_bytes = 0;
    char b[800];
    while (fgets(b, sizeof(b), f)) {
        char* tab = strchr(b, '\t');
        if (!tab) continue;
        bool guest = tab[1] == '1';
        char* text = strchr(tab + 1, '\t');
        if (!text) continue;
        std::string s = text + 1;
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
        HistoryPushLocked(atoll(b), s, guest);
    }
    fclose(f);
    for (auto& x : fresh) HistoryPushLocked(x.t, x.s, x.guest);
}

// مرة كل ثانية من PanelTask
inline void HistoryTick() {
    static bool loaded = false;
    if (!sd_ok) return;
    if (!loaded) { loaded = true; HistoryLoad(); }
    std::lock_guard<std::mutex> l(hist_mtx);
    int64_t now = Now();
    if (now) {
        time_t tt = now;
        struct tm tm;
        localtime_r(&tt, &tm);
        int64_t since_at = (tm.tm_hour - hist_hour) * 3600 + (tm.tm_min - hist_min) * 60 + tm.tm_sec;
        if (since_at < 0) since_at += 86400;
        int64_t cutoff = now - since_at - (int64_t)hist_days * 86400;   // آخر ميعاد مسح ناقص المدة
        for (auto& x : hist)
            if (!x.t) x.t = now;
        while (!hist.empty() && hist.front().t < cutoff) {
            hist_bytes -= hist.front().s.size();
            hist.pop_front();
            hist_dirty = true;
        }
        for (auto it = hist.begin(); it != hist.end();) {     // الضيف: 24 ساعة
            if (it->guest && now - it->t > 86400) {
                hist_bytes -= it->s.size();
                it = hist.erase(it);
                hist_dirty = true;
            } else ++it;
        }
    }
    if (!hist_dirty) return;
    if (FILE* f = fopen(Path("/talk.tsv").c_str(), "wb")) {
        bool ok = true;
        for (auto& x : hist) ok = fprintf(f, "%lld\t%d\t%s\n", (long long)x.t, x.guest ? 1 : 0, x.s.c_str()) > 0 && ok;
        ok = fclose(f) == 0 && ok;
        if (ok) hist_dirty = false;
    }
}

inline void RegisterHistory() {
    AddGuarded("self.info.chat_history",
        "آخر حوار دار مع المستخدم. استدعيها لما يقول: كمّل، كمّل كلامنا، كنا بنقول إيه، أو يشير لحاجة من الكلام اللى فات، "
        "وبعدين كمل الموضوع من مكان ما وقفتوا.",
        PropertyList(), [](const PropertyList&) -> ReturnValue {
            std::lock_guard<std::mutex> l(hist_mtx);
            std::string out;
            for (auto& x : hist)
                if (!guest_on || x.guest) out += x.s + "\n";       // الضيف يشوف كلام الضيوف بس
            return out.empty() ? std::string("مفيش حوار سابق") : out;
        });
    AddGuarded("self.chat.history_keep",
        "مدة الاحتفاظ بسجل الحوار وميعاد المسح. days من 1 لـ 30، hour من 0 لـ 23 بتوقيت القاهرة، minute.",
        PropertyList({Property("days", kPropertyTypeInteger, 1, 30), Property("hour", kPropertyTypeInteger, 0, 23),
                      Property("minute", kPropertyTypeInteger, 0, 0, 59)}),
        [](const PropertyList& p) -> ReturnValue {
            cJSON* j = cJSON_CreateObject();
            {
                std::lock_guard<std::mutex> l(hist_mtx);
                hist_days = p["days"].value<int>();
                hist_hour = p["hour"].value<int>();
                hist_min = p["minute"].value<int>();
                cJSON_AddNumberToObject(j, "days", hist_days);
                cJSON_AddNumberToObject(j, "hour", hist_hour);
                cJSON_AddNumberToObject(j, "minute", hist_min);
            }
            SaveJson("/history.json", j);
            cJSON_Delete(j);
            return std::string("تمام، اتظبط");
        });
    AddGuarded("self.chat.history_clear", "مسح سجل الحوار كله دلوقتى. المستخدم قال: امسح الحوار.",
        PropertyList(), [](const PropertyList&) -> ReturnValue {
            std::lock_guard<std::mutex> l(hist_mtx);
            hist.clear();
            hist_bytes = 0;
            hist_dirty = true;
            return std::string("اتمسح");
        });
}

}  // namespace panel
