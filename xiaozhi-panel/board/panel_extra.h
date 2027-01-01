// الكورة، البحث، الزلازل، وضع الضيف
#pragma once
#include <atomic>
#include <cmath>
#include <string>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_random.h>
#include <psa/crypto.h>
#include "settings.h"
#include "panel_info.h"

namespace panel {

// ---------- الكورة (ESPN، من غير مفتاح) ----------
inline std::string Matches(const std::string& league, const std::string& date) {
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

// ---------- بحث الويب (Tavily، المفتاح فى /tavily.txt على الكارت) ----------
inline std::string WebSearch(const std::string& query) {
    std::string key = ReadText("/tavily.txt", 200);
    while (!key.empty() && (unsigned char)key.back() <= ' ') key.pop_back();
    if (key.empty()) return "البحث محتاج مفتاح Tavily فى ملف tavily.txt على الكارت";

    cJSON* q = cJSON_CreateObject();
    cJSON_AddStringToObject(q, "query", query.c_str());
    cJSON_AddBoolToObject(q, "include_answer", true);
    cJSON_AddNumberToObject(q, "max_results", 3);
    char* body = cJSON_PrintUnformatted(q);
    cJSON_Delete(q);
    if (!body) return "فشل البحث";

    auto http = Board::GetInstance().GetNetwork()->CreateHttp(3);
    http->SetTimeout(10000);
    http->SetHeader("Content-Type", "application/json");
    http->SetHeader("Authorization", "Bearer " + key);
    http->SetContent(std::string(body));
    cJSON_free(body);
    std::string r;
    if (http->Open("POST", "https://api.tavily.com/search")) {
        if (http->GetStatusCode() == 200) {
            char b[512];
            int n;
            while (r.size() < 60000 && (n = http->Read(b, sizeof(b)).value_or(-1)) > 0) r.append(b, n);
        }
        http->Close();
    }
    cJSON* j = cJSON_Parse(r.c_str());
    if (!j) return "فشل البحث";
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
