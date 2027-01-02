// قرآن، إذاعات، شعراوى، أصوات حيوانات، تسجيلاتك — من نفس ملفات الكارت
#pragma once
#include <algorithm>
#include "panel_catalog.h"
#include <cstdlib>
#include <mutex>
#include <sys/stat.h>
#include <string>
#include <vector>
#include <esp_random.h>
#include "panel_player.h"
#include "panel_reminders.h"

namespace panel {

inline std::string Norm(std::string s) {
    const char* rep[][2] = {{"أ", "ا"}, {"إ", "ا"}, {"آ", "ا"}, {"ة", "ه"}, {"ى", "ي"}};
    for (auto& r : rep)
        for (size_t p; (p = s.find(r[0])) != std::string::npos;) s.replace(p, strlen(r[0]), r[1]);
    return s;
}

inline std::mutex user_stt_mtx;
inline std::string last_user_stt;

inline void RememberUserStt(const char* text) {
    std::lock_guard<std::mutex> lock(user_stt_mtx);
    last_user_stt = text ? text : "";
}

inline std::string ExplicitRadioCountry(const std::string& utterance) {
    std::string s = Norm(utterance);
    bool cairo = s.find("قاهر") != std::string::npos || s.find("مصر") != std::string::npos ||
                 s.find("cairo") != std::string::npos;
    bool saudi = s.find("سعود") != std::string::npos || s.find("مكه") != std::string::npos ||
                 s.find("رياض") != std::string::npos;
    bool algeria = s.find("جزائر") != std::string::npos;
    if ((int)cairo + (int)saudi + (int)algeria != 1) return "";
    if (cairo) return "القاهرة";
    if (saudi) return "السعودية";
    return "الجزائر";
}

inline bool RadioCountryWasExplicit(const std::string& country) {
    std::string spoken;
    {
        std::lock_guard<std::mutex> lock(user_stt_mtx);
        spoken = ExplicitRadioCountry(last_user_stt);
    }
    std::string requested = Norm(country);
    if (spoken == "القاهرة") return requested.find("قاهر") != std::string::npos || requested.find("مصر") != std::string::npos || requested.find("cairo") != std::string::npos;
    if (spoken == "السعودية") return requested.find("سعود") != std::string::npos || requested.find("مكه") != std::string::npos || requested.find("رياض") != std::string::npos;
    if (spoken == "الجزائر") return requested.find("جزائر") != std::string::npos;
    return false;
}

inline std::string Between(const std::string& s, size_t from, const std::string& a, char end) {
    size_t p = s.find(a, from);
    if (p == std::string::npos) return "";
    p += a.size();
    size_t e = s.find(end, p);
    return e == std::string::npos ? "" : s.substr(p, e - p);
}

// من /www/quran_catalog.js
inline std::string PlayQuran(const std::string& reciter, int surah) {
    std::string cat = ReadText("/www/quran_catalog.js", 200000);
    if (cat.empty()) cat = QURAN_CATALOG;
    if (cat.empty()) return "مش لاقى فهرس القراء على الكارت";
    // من غير مسافات: "عبد الباسط" = "عبدالباسط"
    auto key = [](const std::string& t) {
        std::string k = Norm(t);
        k.erase(std::remove(k.begin(), k.end(), ' '), k.end());
        return k;
    };
    std::string want = key(reciter), others;
    int found = 0;
    for (int exact = 1; exact >= 0; exact--)
    for (size_t p = 0; (p = cat.find("\",\"letter\":", p)) != std::string::npos; p++) {
        size_t a = cat.rfind("\"name\":\"", p);
        if (a == std::string::npos) continue;
        std::string name = cat.substr(a + 8, p - a - 8);
        if (exact ? key(name) != want : key(name).find(want) == std::string::npos) continue;
        size_t next = cat.find("\",\"letter\":", p + 1);
        for (size_t m = p; (m = cat.find("\"server\":\"", m)) != std::string::npos && m < next; m++) {
            std::string list = "," + Between(cat, m, "\"surah_list\":\"", '"') + ",";
            if (list.find("," + std::to_string(surah) + ",") == std::string::npos) continue;
            std::string server = Between(cat, m, "\"server\":\"", '"');
            for (size_t q; (q = server.find("\\/")) != std::string::npos;) server.erase(q, 1);
            char num[8];
            snprintf(num, sizeof(num), "%03d", surah);
            Play(server + num + ".mp3", false, kQuran);
            return "هيبدأ بصوت " + name;
        }
        if (++found > 5) break;
        others += name + "، ";
    }
    return "مش لاقى القارئ أو السورة دى. " + others;
}

inline std::string PlayRadio(const std::string& country) {
    std::string c = Norm(country);
    auto has = [&](const char* k) { return c.find(k) != std::string::npos; };
    if (has("جزائر")) Play("http://webradio1.tda.dz:8001/Coran_64K.mp3", false, kRadio, true);
    else if (has("سعود") || has("مكه") || has("رياض")) Play("https://stream.radiojar.com/0tpy1h0kxtzuv", false, kRadio, true);
    else if (has("قاهر") || has("مصر") || has("cairo"))
        Play("https://stream.radiojar.com/8s5u5tpdtwzuv", false, kRadio, true);      // القاهرة
    else return "اختار إذاعة القرآن من القاهرة أو السعودية أو الجزائر";
    return "الإذاعة هتبدأ";
}

inline int sh_line = -1;    // آخر حلقة شعراوى

inline std::vector<std::string> Lines(const std::string& p, size_t max) {
    std::string all = ReadText(p, max);
    std::vector<std::string> v;
    for (size_t a = 0, b; a < all.size(); a = b + 1) {
        b = all.find('\n', a);
        if (b == std::string::npos) b = all.size();
        std::string l = all.substr(a, b - a);
        if (!l.empty() && l.back() == '\r') l.pop_back();
        v.push_back(l);
    }
    return v;
}

inline bool PlayShaarawyLine(const std::string& l) {
    size_t u = l.find("http");
    if (u == std::string::npos) return false;
    Play(l.substr(u), false, kShaarawy);
    return true;
}

// /shaarawy.tsv : سورة، من آية، إلى آية، رابط
inline std::string Shaarawy(int surah, int ayah, int part) {
    auto v = Lines("/shaarawy.tsv", 600000);
    std::vector<int> hit;
    for (size_t i = 0; i < v.size(); i++) {
        int s = 0, a = 0, b = 0;
        if (sscanf(v[i].c_str(), "%d\t%d\t%d", &s, &a, &b) != 3 || s != surah) continue;
        if (!ayah || (a <= ayah && ayah <= b)) hit.push_back(i);
    }
    // سور قصيرة حلقاتها من غير أرقام آيات (0): هات حلقات السورة
    if (hit.empty() && ayah)
        for (size_t i = 0; i < v.size(); i++) {
            int s = 0, a = 0, b = 0;
            if (sscanf(v[i].c_str(), "%d\t%d\t%d", &s, &a, &b) == 3 && s == surah && b == 0) hit.push_back(i);
        }
    if (hit.empty()) return v.empty() ? "ملف shaarawy.tsv مش موجود على الكارت" : "مش لاقى حلقة للسورة أو الآية دى";
    if (part < 1 && hit.size() > 1) {    // كذا حلقة: اسأل قبل ما تشغل
        std::string q = "فيه " + std::to_string(hit.size()) + " حلقة. ";
        for (size_t i = 0; i < hit.size() && i < 6; i++) {
            int s = 0, a = 0, b = 0;
            sscanf(v[hit[i]].c_str(), "%d\t%d\t%d", &s, &a, &b);
            q += "رقم " + std::to_string(i + 1);
            if (b) q += " (آيات " + std::to_string(a) + " لـ " + std::to_string(b) + ")";
            q += "، ";
        }
        return q + "لسه مشغلتش حاجة. اسأل المستخدم: تحب تشغل الأولى ولا التانية ولا رقم كام؟ وبعدين استدعى الأداة بـ part";
    }
    if (part < 1) part = 1;
    if (part > (int)hit.size()) part = hit.size();
    sh_line = hit[part - 1];
    PlayShaarawyLine(v[sh_line]);
    return "هتبدأ الحلقة " + std::to_string(part) + " من " + std::to_string(hit.size());
}

inline std::string ShaarawyNext() {
    auto v = Lines("/shaarawy.tsv", 600000);
    if (sh_line < 0 || sh_line + 1 >= (int)v.size() || !PlayShaarawyLine(v[sh_line + 1])) return "مفيش حلقة تالية";
    sh_line++;
    return "الحلقة التالية";
}

// /animals/animals.txt : كلمات|كلمات <TAB> ملف,ملف  (مع فلتر credits.csv زى القديم)
inline std::string PlayAnimal(const std::string& animal) {
    std::string want = Norm(animal), credits = ReadText("/animals/credits.csv", 300000);
    if (want.rfind("صوت ", 0) == 0) want.erase(0, strlen("صوت "));
    if (want.rfind("ال", 0) == 0) want.erase(0, strlen("ال"));
    if (credits.empty()) return "ملف مصادر الأصوات مش موجود على الكارت";
    // استبعاد عناوين المصادر المعروفة غير المطابقة؛ هذا الفلتر يحمي البطاقات القديمة أيضًا.
    const char* bad[] = {"human", "voice", "imitat", "mimic", "actor", "spoken", "speech",
                         "person", "people", "تقليد", "بشر", "انسان", "شخص",
                         "robot tiger", "xuebaobizui", "kangaroo australia accent",
                         "strange gorilla", "hare_hare", "hare krishna", "moaning space walrus",
                         "moaningspacewalrus",
                         "killer whales melody", "chargingpenguin", "piranha rampe",
                         "piranha_rampe", "barbery domestic dolphin", "sound effect humpback whale",
                         "motorcycle", "hydraulic", "mantra", "midi"};
    auto lines = Lines("/animals/animals.txt", 100000);
    for (int exact = 1; exact >= 0; exact--)
    for (const auto& l : lines) {
        size_t tab = l.find('\t');
        if (tab == std::string::npos) continue;
        std::string keys = "|" + Norm(l.substr(0, tab)) + "|";
        if (exact) {
            if (keys.find("|" + want + "|") == std::string::npos) continue;
        } else {
            // كلمة كاملة بس: "ليل" ما تطابقش "الثاليل"
            std::string words = keys;
            for (size_t p = 0; (p = words.find('|', p)) != std::string::npos; p += 3) words.replace(p, 1, " | ");
            if (words.find(" " + want + " ") == std::string::npos &&
                words.find(" ال" + want + " ") == std::string::npos) continue;
        }
        std::vector<std::string> ok;
        std::string files = l.substr(tab + 1) + ",";
        for (size_t a = 0, b; (b = files.find(',', a)) != std::string::npos; a = b + 1) {
            std::string f = files.substr(a, b - a);
            size_t c = credits.find(f);
            if (f.empty() || f.find("..") != std::string::npos || c == std::string::npos) continue;
            size_t s = credits.rfind('\n', c), e = credits.find('\n', c);
            s = s == std::string::npos ? 0 : s + 1;
            std::string row = credits.substr(s, e - s);
            for (auto& ch : row) ch = tolower((unsigned char)ch);
            // الروابط فيها "freesound.org/people/" فكانت كلمة people بترفض أغلب الملفات
            for (size_t h; (h = row.find("http")) != std::string::npos;) {
                size_t end = row.find(',', h);
                row.erase(h, end == std::string::npos ? std::string::npos : end - h);
            }
            bool safe = true;
            for (auto k : bad) if (row.find(k) != std::string::npos) safe = false;
            struct stat st;
            bool here = sd_ok && stat(Path("/animals/" + f).c_str(), &st) == 0 && st.st_size > 0;
            if (!here) ESP_LOGW("panel_stream", "animal file missing on SD: /animals/%s", f.c_str());
            if (safe && here) ok.push_back(f);
        }
        if (!ok.empty()) {
            Play("/animals/" + ok[esp_random() % ok.size()]);
            return "هتسمع الصوت دلوقتى";
        }
    }
    return "مفيش تسجيل للحيوان ده على الكارت";
}

}  // namespace panel
