// الكورة، البحث، الزلازل، وضع الضيف
#pragma once
#include <vector>
#include <atomic>
#include <cmath>
#include <string>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_log.h>
#include <esp_random.h>
#include <psa/crypto.h>
#include "settings.h"
#include "panel_info.h"

namespace panel {

// ---------- خانات المفاتيح: 10 لكل خدمة فى /<name>.txt ، والشغال فى /<name>_idx.txt ----------
constexpr int kKeySlots = 10;

inline std::vector<std::string> SlotKeys(const std::string& name) {
    std::string all = ReadText("/" + name + ".txt", 2200);
    std::vector<std::string> keys(kKeySlots);
    size_t a = 0;
    for (int i = 0; i < kKeySlots && a < all.size(); i++) {
        size_t b = all.find('\n', a);
        if (b == std::string::npos) b = all.size();
        for (size_t p = a; p < b; p++)
            if ((unsigned char)all[p] > ' ') keys[i] += all[p];
        a = b + 1;
    }
    return keys;
}

inline int SlotActive(const std::string& name) {
    int i = atoi(ReadText("/" + name + "_idx.txt", 8).c_str());
    return i >= 0 && i < kKeySlots ? i : 0;
}

inline bool SlotSet(const std::string& name, int slot, const std::string& v) {
    if ((name != "tavily" && name != "football" && name != "footdata" && name != "exa") || slot < 0 || slot >= kKeySlots || v.size() > 190) return false;
    for (unsigned char c : v)
        if (c <= ' ' || c > 126) return false;
    auto keys = SlotKeys(name);
    keys[slot] = v;
    std::string all;
    for (const auto& k : keys) all += k + "\n";
    return WriteText("/" + name + ".txt", all);
}

// ---------- API-Football بالمفاتيح؛ فاضى = ارجع لـ ESPN ----------
// طلب واحد بتقليب المفاتيح. blocked = الخطة المجانية مش فاتحة الطلب ده
inline std::string FootballGet(const std::string& query, bool& blocked) {
    blocked = false;
    auto keys = SlotKeys("football");
    int first = SlotActive("football");
    for (int step = 0; step < kKeySlots; step++) {
        int i = (first + step) % kKeySlots;
        if (keys[i].empty()) continue;
        auto http = Board::GetInstance().GetNetwork()->CreateHttp(3);
        http->SetTimeout(10000);
        http->SetHeader("x-apisports-key", keys[i]);
        if (!http->Open("GET", "https://v3.football.api-sports.io/fixtures?" + query)) return "";
        int status = http->GetStatusCode().value_or(0);
        std::string r;
        char b[512];
        int n;
        while (status == 200 && r.size() < 250000 && (n = http->Read(b, sizeof(b)).value_or(-1)) > 0) r.append(b, n);
        http->Close();
        bool bad_key = status == 401 || status == 403 || status == 429 || status == 499;
        if (status == 200) {
            cJSON* j = cJSON_Parse(r.c_str());
            if (!j) return "";
            cJSON* e = cJSON_GetObjectItem(j, "errors");
            bad_key = cJSON_GetObjectItem(e, "token") || cJSON_GetObjectItem(e, "requests") ||
                      cJSON_GetObjectItem(e, "rateLimit") || cJSON_GetObjectItem(e, "access");
            blocked = cJSON_GetObjectItem(e, "plan") != nullptr;
            bool ok = cJSON_GetArraySize(e) == 0;
            cJSON_Delete(j);
            if (ok) {
                if (i != first) WriteText("/football_idx.txt", std::to_string(i));
                return r;
            }
        }
        ESP_LOGW("panel_football", "key %d: HTTP=%d", i + 1, status);
        if (!bad_key) return "";
    }
    return "";
}

inline std::string ApiMatches(const std::string& league, const std::string& date) {
    const struct { const char* slug; int id; } ids[] = {
        {"egy.1", 233}, {"eng.1", 39}, {"esp.1", 140}, {"ita.1", 135}, {"ger.1", 78},
        {"fra.1", 61}, {"uefa.champions", 2}, {"ksa.1", 307}, {"caf.champions", 12}, {"fifa.world", 1}};
    int id = 0;
    for (const auto& x : ids)
        if (league == x.slug) id = x.id;
    if (!id) return "";
    std::string day = date;
    int year = 0, month = 0;
    if (day.size() != 8) {
        time_t t = Now();
        if (!t) return "";
        struct tm tm;
        localtime_r(&t, &tm);
        char d[16];
        strftime(d, sizeof(d), "%Y%m%d", &tm);
        day = d;
    }
    if (sscanf(day.c_str(), "%4d%2d", &year, &month) != 2) return "";
    std::string iso = day.substr(0, 4) + "-" + day.substr(4, 2) + "-" + day.substr(6, 2);
    static std::string blocked_season;      // مانضيعش طلبات على موسم مقفول
    std::string season = std::to_string(month >= 7 ? year : year - 1), r;
    bool blocked = false;
    if (season != blocked_season) {
        r = FootballGet("league=" + std::to_string(id) + "&season=" + season + "&date=" + iso +
                        "&timezone=Africa%2FCairo", blocked);
        if (blocked) blocked_season = season;
    }
    // الموسم مقفول فى المجانى: جرب الماتشات الشغالة دلوقتى
    if (r.empty() && season == blocked_season && date.empty())
        r = FootballGet("live=" + std::to_string(id) + "-" + std::to_string(id), blocked);
    cJSON* j = cJSON_Parse(r.c_str());
    if (!j) return "";
    std::string out;
    cJSON* m;
    cJSON_ArrayForEach(m, cJSON_GetObjectItem(j, "response")) {
        cJSON* fx = cJSON_GetObjectItem(m, "fixture");
        cJSON* teams = cJSON_GetObjectItem(m, "teams");
        cJSON* goals = cJSON_GetObjectItem(m, "goals");
        for (const char* side : {"home", "away"}) {
            cJSON* g = cJSON_GetObjectItem(goals, side);
            out += Str(cJSON_GetObjectItem(teams, side), "name") + " " +
                   (cJSON_IsNumber(g) ? std::to_string(g->valueint) : std::string("-")) + " | ";
        }
        out += Str(cJSON_GetObjectItem(fx, "status"), "long");
        out += " | UTC " + Str(fx, "date") + "\n";      // مع timezone القاهرة
        if (out.size() > 3000) break;
    }
    cJSON_Delete(j);
    return out;
}

// ---------- football-data.org للبطولات الأوروبية؛ فاضى = جرب المصدر اللى بعده ----------
inline std::string FdMatches(const std::string& league, const std::string& date) {
    const struct { const char* slug; const char* code; } codes[] = {
        {"eng.1", "PL"}, {"esp.1", "PD"}, {"ita.1", "SA"}, {"ger.1", "BL1"}, {"fra.1", "FL1"},
        {"uefa.champions", "CL"}, {"fifa.world", "WC"}, {"ned.1", "DED"}, {"por.1", "PPL"}, {"eng.2", "ELC"}};
    const char* code = nullptr;
    for (const auto& x : codes)
        if (league == x.slug) code = x.code;
    if (!code) return "";
    auto keys = SlotKeys("footdata");
    int first = SlotActive("footdata");
    time_t now = Now();
    struct tm tm = {};
    if (date.size() == 8) {
        int y = 0, m = 0, d = 0;
        if (sscanf(date.c_str(), "%4d%2d%2d", &y, &m, &d) != 3) return "";
        tm.tm_year = y - 1900; tm.tm_mon = m - 1; tm.tm_mday = d;
    } else {
        if (!now) return "";
        localtime_r(&now, &tm);
    }
    tm.tm_hour = 12; tm.tm_isdst = -1;
    char from[16], to[16];
    strftime(from, sizeof(from), "%Y-%m-%d", &tm);
    tm.tm_mday++;                               // dateTo لازم يكون اليوم اللى بعده
    mktime(&tm);
    strftime(to, sizeof(to), "%Y-%m-%d", &tm);

    for (int step = 0; step < kKeySlots; step++) {
        int i = (first + step) % kKeySlots;
        if (keys[i].empty()) continue;
        auto http = Board::GetInstance().GetNetwork()->CreateHttp(3);
        http->SetTimeout(10000);
        http->SetHeader("X-Auth-Token", keys[i]);
        if (!http->Open("GET", std::string("https://api.football-data.org/v4/competitions/") + code +
                                   "/matches?dateFrom=" + from + "&dateTo=" + to)) return "";
        int status = http->GetStatusCode().value_or(0);
        std::string r;
        char b[512];
        int n;
        while (status == 200 && r.size() < 250000 && (n = http->Read(b, sizeof(b)).value_or(-1)) > 0) r.append(b, n);
        http->Close();
        if (status != 200) {
            ESP_LOGW("panel_footdata", "key %d: HTTP=%d", i + 1, status);
            if (status == 400 || status == 401 || status == 429) continue;   // مفتاح غلط أو حده خلص
            return "";
        }
        if (i != first) WriteText("/footdata_idx.txt", std::to_string(i));
        cJSON* j = cJSON_Parse(r.c_str());
        if (!j) return "";
        std::string out;
        cJSON* m;
        cJSON_ArrayForEach(m, cJSON_GetObjectItem(j, "matches")) {
            std::string at = Str(m, "utcDate");
            if (at.rfind(from, 0) != 0) continue;
            cJSON* ft = cJSON_GetObjectItem(cJSON_GetObjectItem(m, "score"), "fullTime");
            for (const char* side : {"home", "away"}) {
                cJSON* g = cJSON_GetObjectItem(ft, side);
                out += Str(cJSON_GetObjectItem(m, side[0] == 'h' ? "homeTeam" : "awayTeam"), "name") + " " +
                       (cJSON_IsNumber(g) ? std::to_string(g->valueint) : std::string("-")) + " | ";
            }
            out += Str(m, "status") + " | UTC " + at + "\n";
            if (out.size() > 3000) break;
        }
        cJSON_Delete(j);
        return out;
    }
    return "";
}

// ---------- الكورة (API-Football لو فيه مفتاح، وإلا ESPN) ----------
inline std::string EspnMatches(const std::string& league, const std::string& date) {
    std::string url = "https://site.api.espn.com/apis/site/v2/sports/soccer/" + league + "/scoreboard";
    if (date.size() == 8) url += "?dates=" + date;
    std::string r = HttpGet(url, 400000);
    cJSON* j = cJSON_Parse(r.c_str());
    if (!j) return "مش قادر أجيب الماتشات";
    std::string out;
    cJSON* ev;
    cJSON_ArrayForEach(ev, cJSON_GetObjectItem(j, "events")) {
        cJSON* comp = cJSON_GetArrayItem(cJSON_GetObjectItem(ev, "competitions"), 0);
        cJSON* c;
        cJSON_ArrayForEach(c, cJSON_GetObjectItem(comp, "competitors")) {
            out += Str(cJSON_GetObjectItem(c, "team"), "displayName") + " " + Str(c, "score") + " | ";
        }
        out += Str(cJSON_GetObjectItem(cJSON_GetObjectItem(ev, "status"), "type"), "description");
        cJSON* ds = cJSON_GetObjectItem(comp, "details");     // أهداف وكروت
        if (cJSON* d = cJSON_GetArrayItem(ds, cJSON_GetArraySize(ds) - 1)) {
            cJSON* who = cJSON_GetArrayItem(cJSON_GetObjectItem(d, "athletesInvolved"), 0);
            out += " | آخر حدث: " + Str(cJSON_GetObjectItem(d, "type"), "text") + " " +
                   Str(cJSON_GetObjectItem(d, "clock"), "displayValue") + " " + Str(who, "displayName");
        }
        out += " | UTC " + Str(ev, "date") + "\n";
        if (out.size() > 3000) break;
    }
    cJSON_Delete(j);
    return out.empty() ? "مفيش ماتشات فى اليوم ده" : out;
}

// النتيجة من مصدر المفاتيح لو موجود، والأحداث من ESPN بس
inline std::string Matches(const std::string& league, const std::string& date) {
    std::string main = FdMatches(league, date);
    if (main.empty()) main = ApiMatches(league, date);
    std::string espn = EspnMatches(league, date);
    if (main.empty()) return espn;
    std::string events;
    for (size_t p = 0, e; (e = espn.find('\n', p)) != std::string::npos; p = e + 1) {
        std::string line = espn.substr(p, e - p + 1);
        if (line.find("آخر حدث") != std::string::npos) events += line;
    }
    return events.empty() ? main : main + "الأحداث (ESPN):\n" + events;
}

// ---------- بحث الويب (Tavily): لحد 10 مفاتيح، كل مفتاح فى سطر من /tavily.txt ----------
// رقم المفتاح الشغال فى /tavily_idx.txt عشان يفضل بعد فصل الكهربا
// status: كود رد السيرفر (0 = مفيش اتصال)
inline std::string TavilyPost(const std::string& key, const std::string& body, int& status) {
    auto http = Board::GetInstance().GetNetwork()->CreateHttp(3);
    http->SetTimeout(10000);
    http->SetHeader("Content-Type", "application/json");
    http->SetHeader("Authorization", "Bearer " + key);
    http->SetContent(std::string(body));
    std::string r;
    status = 0;
    if (http->Open("POST", "https://api.tavily.com/search")) {
        status = http->GetStatusCode().value_or(0);
        if (status == 200) {
            char b[512];
            int n;
            while (r.size() < 60000 && (n = http->Read(b, sizeof(b)).value_or(-1)) > 0) r.append(b, n);
        }
        http->Close();
    }
    return r;
}

inline std::string TavilySearch(const std::string& query) {
    auto keys = SlotKeys("tavily");
    bool any = false;
    for (const auto& k : keys) any |= !k.empty();
    if (!any) return "";

    cJSON* q = cJSON_CreateObject();
    cJSON_AddStringToObject(q, "query", query.c_str());
    cJSON_AddBoolToObject(q, "include_answer", true);
    cJSON_AddNumberToObject(q, "max_results", 3);
    char* body = cJSON_PrintUnformatted(q);
    cJSON_Delete(q);
    if (!body) return "";

    const std::string payload(body);
    cJSON_free(body);
    std::string r;
    int first = SlotActive("tavily");
    for (int step = 0; step < kKeySlots; step++) {
        int i = (first + step) % kKeySlots;        // بعد الأخير يرجع للأول
        if (keys[i].empty()) continue;
        int status = 0;
        r = TavilyPost(keys[i], payload, status);
        if (status == 200) {
            if (i != first) WriteText("/tavily_idx.txt", std::to_string(i));
            break;
        }
        ESP_LOGW("panel_search", "key %d failed: HTTP=%d", i + 1, status);
        // نقلب بس لو المشكلة فى المفتاح (غلط أو رصيده خلص)، مش لو النت فاصل
        if (status != 401 && status != 403 && status != 429 && status != 432 && status != 433)
            return "";
    }
    if (r.empty()) return "";
    cJSON* j = cJSON_Parse(r.c_str());
    if (!j) return "";
    std::string out = Str(j, "answer") + "\n";
    cJSON* x;
    cJSON_ArrayForEach(x, cJSON_GetObjectItem(j, "results")) {
        std::string c = Str(x, "content");
        size_t cut = c.size() > 600 ? 600 : c.size();
        while (cut && cut < c.size() && ((unsigned char)c[cut] & 0xC0) == 0x80) cut--;
        out += Str(x, "title") + ": " + c.substr(0, cut) + "\n";
    }
    cJSON_Delete(j);
    return out;
}

inline std::string ExaSearch(const std::string& query) {
    auto keys = SlotKeys("exa");
    cJSON* q = cJSON_CreateObject();
    cJSON_AddStringToObject(q, "query", query.c_str());
    cJSON_AddNumberToObject(q, "numResults", 3);
    cJSON_AddNumberToObject(cJSON_AddObjectToObject(cJSON_AddObjectToObject(q, "contents"), "text"),
                            "maxCharacters", 600);
    char* raw = cJSON_PrintUnformatted(q);
    cJSON_Delete(q);
    if (!raw) return "";
    const std::string payload(raw);
    cJSON_free(raw);
    int first = SlotActive("exa");
    for (int step = 0; step < kKeySlots; step++) {
        int i = (first + step) % kKeySlots;
        if (keys[i].empty()) continue;
        auto http = Board::GetInstance().GetNetwork()->CreateHttp(3);
        http->SetTimeout(10000);
        http->SetHeader("Content-Type", "application/json");
        http->SetHeader("x-api-key", keys[i]);
        http->SetContent(std::string(payload));
        if (!http->Open("POST", "https://api.exa.ai/search")) return "";
        int status = http->GetStatusCode().value_or(0);
        std::string r;
        char b[512];
        int n;
        while (status == 200 && r.size() < 60000 && (n = http->Read(b, sizeof(b)).value_or(-1)) > 0) r.append(b, n);
        http->Close();
        if (status != 200) {
            ESP_LOGW("panel_search", "exa key %d failed: HTTP=%d", i + 1, status);
            if (status == 401 || status == 402 || status == 403 || status == 429) continue;
            return "";
        }
        if (i != first) WriteText("/exa_idx.txt", std::to_string(i));
        cJSON* j = cJSON_Parse(r.c_str());
        std::string out;
        cJSON* x;
        cJSON_ArrayForEach(x, cJSON_GetObjectItem(j, "results"))
            out += Str(x, "title") + ": " + Str(x, "text") + "\n";
        cJSON_Delete(j);
        return out;
    }
    return "";
}

// Tavily الأول، ولو مش شغال Exa
inline std::string WebSearch(const std::string& query) {
    std::string out = TavilySearch(query);
    if (out.empty()) out = ExaSearch(query);
    return out.empty() ? "البحث مش شغال. راجع النت ومفاتيح Tavily أو Exa فى صفحة المفاتيح" : out;
}

// ---------- الزلازل (USGS): 300 كم من الشروق، 4 درجات فأكثر ----------
inline std::string Quakes(const char* feed, std::string* newest_id) {
    std::string r = HttpGet(std::string("https://earthquake.usgs.gov/earthquakes/feed/v1.0/summary/") + feed, 200000);
    cJSON* j = cJSON_Parse(r.c_str());
    if (!j) return "";
    std::string out;
    cJSON* f;
    cJSON_ArrayForEach(f, cJSON_GetObjectItem(j, "features")) {
        cJSON* p = cJSON_GetObjectItem(f, "properties");
        cJSON* xy = cJSON_GetObjectItem(cJSON_GetObjectItem(f, "geometry"), "coordinates");
        if (!p || cJSON_GetArraySize(xy) < 2) continue;
        const double R = 0.017453292519943295, lat = 30.12, lon = 31.60;
        double lo = cJSON_GetArrayItem(xy, 0)->valuedouble, la = cJSON_GetArrayItem(xy, 1)->valuedouble;
        double a = pow(sin((la - lat) * R / 2), 2) + cos(lat * R) * cos(la * R) * pow(sin((lo - lon) * R / 2), 2);
        double km = 12742 * asin(sqrt(a)), mag = Num(p, "mag");
        if (km > 300 || mag < 4.0) continue;
        if (newest_id && newest_id->empty()) *newest_id = Str(f, "id");
        char b[96];
        snprintf(b, sizeof(b), "قوة %.1f على بعد %.0f كم: ", mag, km);
        out += b + Str(p, "place") + " (" + Fmt((int64_t)(Num(p, "time") / 1000)) + ")\n";
        if (out.size() > 1500) break;
    }
    cJSON_Delete(j);
    return out.empty() ? "مفيش زلازل قريبة" : out;
}

// مهمة منفصلة عشان طلب النت ما يعطلش المفاتيح. التنبيه = رنة المنبه
inline void QuakeTask(void*) {
    std::string last;
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(5 * 60 * 1000));
        if (!Now()) continue;
        std::string id;
        Quakes("2.5_hour.geojson", &id);
        if (id.empty() || id == last) continue;
        last = id;
        ring_mode = 2;
        ring_left = 30;
    }
}

// ---------- وضع الضيف (الباسورد متخزن مشفر فى NVS) ----------
inline std::atomic<bool> guest_on{false};

inline void InitGuest() {
    psa_crypto_init();
    Settings s("panel", false);
    guest_on = s.GetInt("guest", 0) != 0;
}

inline std::string PassHash(const std::string& salt, const std::string& pass) {
    std::string in = salt + pass;
    uint8_t h[32];
    size_t n = 0;
    if (psa_hash_compute(PSA_ALG_SHA_256, (const uint8_t*)in.data(), in.size(), h, sizeof(h), &n) != PSA_SUCCESS)
        return "";
    char hex[65];
    for (int i = 0; i < 32; i++) snprintf(hex + 2 * i, 3, "%02x", h[i]);
    return hex;
}

inline bool ValidPass(const std::string& p) {
    return p.size() >= 4 && p.size() <= 8 && p.find_first_not_of("0123456789") == std::string::npos;
}

inline std::string GuestOn(const std::string& pass) {
    if (guest_on) return "وضع الضيف شغال بالفعل";
    Settings s("panel", true);
    bool first = !ValidPass(pass) && s.GetString("hash", "").empty();
    std::string use = first ? std::string("1234") : pass;   // أول مرة من غير باسورد: 1234
    if (ValidPass(use)) {
        std::string salt = std::to_string(esp_random());
        std::string h = PassHash(salt, use);
        if (h.empty()) return "فشل حفظ الباسورد";
        s.SetString("salt", salt);
        s.SetString("hash", h);
    }
    s.SetInt("guest", 1);
    guest_on = true;
    return first ? "وضع الضيف اشتغل، وباسورد الإلغاء 1234. قول للمستخدم يغيره" : "وضع الضيف اشتغل";
}

inline std::string GuestOff(const std::string& pass) {
    static int fails = 0;
    static int64_t locked_until = 0;
    if (!guest_on) return "وضع الضيف مقفول أصلا";
    int64_t up = esp_timer_get_time() / 1000000;
    if (up < locked_until) return "محاولات كتير، استنى دقيقة";
    Settings s("panel", true);
    std::string h = PassHash(s.GetString("salt", ""), pass);
    if (h.empty() || h != s.GetString("hash", "")) {
        if (++fails >= 3) { fails = 0; locked_until = up + 60; }
        return "الباسورد غلط";
    }
    fails = 0;
    s.SetInt("guest", 0);
    guest_on = false;
    return "تم إلغاء وضع الضيف";
}

}  // namespace panel
