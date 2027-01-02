// مواقيت الصلاة (حساب داخلى)، الطقس، الأخبار
#pragma once
#include <vector>
#include <cmath>
#include <ctime>
#include <string>
#include "board.h"
#include "panel_reminders.h"

namespace panel {

// نفس معادلة المشروع القديم: الفجر 19.5 والعشاء 17.5، القاهرة
inline double PrayerHour(int Y, int M, int D, double tz, int which) {
    const double R = 0.017453292519943295, lat = 30.0444, lon = 31.2357;
    static const double portion[6] = {5.0 / 24, 6.0 / 24, .5, 15.0 / 24, .75, 19.0 / 24};
    if (M <= 2) { Y--; M += 12; }
    int A = Y / 100, B = 2 - A + A / 4;
    double jd0 = floor(365.25 * (Y + 4716)) + floor(30.6001 * (M + 1)) + D + B - 1524.5 - lon / 360;
    auto fix = [](double a, double m) { a = fmod(a, m); return a < 0 ? a + m : a; };
    double d = jd0 + portion[which] - 2451545.0;
    double g = fix(357.529 + 0.98560028 * d, 360), q = fix(280.459 + 0.98564736 * d, 360);
    double L = fix(q + 1.915 * sin(g * R) + 0.020 * sin(2 * g * R), 360), e = 23.439 - 0.00000036 * d;
    double eqt = q / 15 - fix(atan2(cos(e * R) * sin(L * R), cos(L * R)) / R / 15, 24);
    if (eqt > 12) eqt -= 24;
    if (eqt < -12) eqt += 24;
    double decl = asin(sin(e * R) * sin(L * R)) / R, noon = 12 - eqt + tz - lon / 15;
    if (which == 2) return noon;
    double alt;
    if (which == 0) alt = -19.5;
    else if (which == 5) alt = -17.5;
    else if (which == 3) alt = atan(1 / (1 + tan(fabs(lat - decl) * R))) / R;
    else alt = -0.833;
    double t = acos((sin(alt * R) - sin(lat * R) * sin(decl * R)) / (cos(lat * R) * cos(decl * R))) / R / 15;
    return which < 2 ? noon - t : noon + t;
}

// وقت الصلاة epoch بعد days يوم من النهارده
inline int64_t PrayerEpoch(int days, int which) {
    time_t t = Now() + days * 86400;
    struct tm tm;
    localtime_r(&t, &tm);
    tm.tm_hour = 12; tm.tm_min = 0; tm.tm_sec = 0; tm.tm_isdst = -1;
    time_t noon = mktime(&tm);
    double tz = tm.tm_isdst > 0 ? 3 : 2;
    double h = PrayerHour(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tz, which);
    return noon - 12 * 3600 + (int64_t)llround(h * 60) * 60;
}

inline std::string HttpGet(const std::string& url, size_t max) {
    auto http = Board::GetInstance().GetNetwork()->CreateHttp(3);
    http->SetTimeout(10000);
    http->SetHeader("User-Agent", "ESP32-Panel");
    std::string out;
    if (!http->Open("GET", url)) return out;
    if (http->GetStatusCode() == 200) {
        char b[512];
        int n;
        while (out.size() < max && (n = http->Read(b, sizeof(b)).value_or(-1)) > 0) out.append(b, n);
    }
    http->Close();
    return out;
}

inline std::string Weather() {      // مدينة الشروق
    std::string r = HttpGet("https://api.open-meteo.com/v1/forecast?latitude=30.12&longitude=31.60"
        "&current=temperature_2m,apparent_temperature,wind_speed_10m"
        "&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max"
        "&forecast_days=1&timezone=Africa%2FCairo", 4000);
    return r.empty() ? "مش قادر أجيب الطقس" : r;
}

// أول count عناوين من أى تغذية RSS، بعد تخطى from
inline std::string Headlines(const std::string& url, int from, int count) {
    std::string x = HttpGet(url, 60000), out;
    int i = 0;
    for (size_t p = 0; (p = x.find("<item>", p)) != std::string::npos && i < from + count; p++) {
        size_t a = x.find("<title>", p), b = x.find("</title>", p);
        if (a == std::string::npos || b == std::string::npos) break;
        if (i++ < from) continue;
        std::string t = x.substr(a + 7, b - a - 7);
        size_t c = t.find("<![CDATA["), e = t.rfind("]]>");
        if (c != std::string::npos && e != std::string::npos && e >= c + 9) t = t.substr(c + 9, e - c - 9);
        out += "- " + t + "\n";
    }
    return out;
}

// نفس القسم من كذا مصدر؛ المصدر اللى مش راد بيتساب
inline std::string MixedNews(const std::string& section, int from) {
    const std::string y = "https://www.youm7.com/rss/SectionRss?SectionID=", rt = "https://arabic.rt.com/rss/";
    struct Src { const char* name; std::string url; };
    std::vector<Src> list;
    if (section == "mix_economy")
        list = {{"اليوم السابع (محلى)", y + "297"}, {"RT عربى", rt + "business/"}};
    else if (section == "mix_sports")
        list = {{"اليوم السابع (محلى)", y + "298"}, {"RT عربى", rt + "sport/"}};
    else
        list = {{"اليوم السابع (محلى)", y + "319"},
                {"سكاى نيوز عربية", "https://www.skynewsarabia.com/rss.xml"},
                {"فرانس 24", "https://www.france24.com/ar/rss"},
                {"BBC عربى", "https://feeds.bbci.co.uk/arabic/rss.xml"}};
    std::vector<std::vector<std::string>> all;
    for (const auto& src : list) {
        std::string t = Headlines(src.url, from, 8);
        std::vector<std::string> lines;
        for (size_t p = 0, e; (e = t.find('\n', p)) != std::string::npos; p = e + 1)
            lines.push_back(t.substr(p, e - p + 1));
        all.push_back(lines);
    }
    // 8 عناوين موزعين بالدور، ولو مصدر مش راد الباقى يكمل مكانه
    std::vector<std::string> picked(list.size());
    for (size_t row = 0, total = 0; row < 8 && total < 8; row++)
        for (size_t i = 0; i < all.size() && total < 8; i++)
            if (row < all[i].size()) { picked[i] += all[i][row]; total++; }
    std::string out;
    for (size_t i = 0; i < list.size(); i++)
        if (!picked[i].empty()) out += std::string(list[i].name) + ":\n" + picked[i];
    return out.empty() ? "مفيش عناوين" : out;
}

inline std::string News(const std::string& section, int from) {
    if (section.rfind("mix_", 0) == 0) return MixedNews(section, from);
    const char* one = section == "skynews" ? "https://www.skynewsarabia.com/rss.xml" :
                      section == "france24" ? "https://www.france24.com/ar/rss" :
                      section == "rt" ? "https://arabic.rt.com/rss/" : nullptr;
    if (one) {
        std::string t = Headlines(one, from, 10);
        return t.empty() ? "مفيش عناوين" : t;
    }
    std::string id = section == "accidents" ? "203" : section == "governorates" ? "296" :
                     section == "sports" ? "298" : section == "economy" ? "297" : "65";
    std::string url = "https://www.youm7.com/rss/SectionRss?SectionID=" + id;
    if (section == "bbc") url = "https://feeds.bbci.co.uk/arabic/rss.xml";
    bool culture = section == "culture", jsport = section == "aj_sports", jegypt = section == "aj_egypt";
    if (section == "aljazeera" || culture || jsport || jegypt) url = "https://www.aljazeera.net/aljazeerarss/a7c186be-1baa-4bd4-9d80-a84db769f779/73d0e1b4-532f-45ef-b135-bfdff8b8cab9";
    std::string x = HttpGet(url, 80000), out;
    int i = 0;
    for (size_t p = 0; (p = x.find("<item>", p)) != std::string::npos && i < from + 10; p++) {
        if (culture || jsport || jegypt) {       // نفس فلترة المشروع القديم
            size_t end = x.find("</item>", p);
            std::string item = x.substr(p, end == std::string::npos ? end : end - p), link, title;
            auto tag = [&item](const std::string& t) {
                size_t s = item.find("<" + t + ">"), e = item.find("</" + t + ">");
                return s == std::string::npos || e == std::string::npos ? std::string()
                       : item.substr(s + t.size() + 2, e - s - t.size() - 2);
            };
            link = tag("link");
            title = tag("title");
            auto in = [](const std::string& s, const char* w) { return s.find(w) != std::string::npos; };
            bool ok = culture ? in(link, "/culture/") || in(link, "/arts/") || in(link, "/turath/")
                    : jsport ? in(link, "/sport/")
                    : in(link, "/egypt") || in(title, "مصر") || in(title, "القاهرة");
            if (!ok) continue;
        }
        if (i++ < from) continue;
        size_t a = x.find("<title>", p), b = x.find("</title>", p);
        if (a == std::string::npos || b == std::string::npos) break;
        std::string t = x.substr(a + 7, b - a - 7);
        if (t.rfind("<![CDATA[", 0) == 0 && t.size() > 12) t = t.substr(9, t.size() - 12);
        out += std::to_string(i) + ". " + t + "\n";
    }
    if (out.empty() && from == 0 && (jsport || jegypt))
        return "مفيش فى الجزيرة دلوقتى، دى من اليوم السابع:\n" + News(jsport ? "sports" : "urgent", 0);
    return out.empty() ? "مفيش عناوين" : out;
}

}  // namespace panel
