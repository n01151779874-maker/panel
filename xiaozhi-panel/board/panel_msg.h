// إيميل + متابعة ماتش + حساسية المايك + تحديث من صفحة الويب
#pragma once
#include "application.h"
#include "panel_player.h"
#include <atomic>
#include <mutex>
#include <string>
#include <esp_tls.h>
#include <esp_crt_bundle.h>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include <esp_http_server.h>
#include "panel_tools.h"

namespace panel {

// ---------- إيميل (Gmail SMTP على 465) ----------
inline std::string B64(const std::string& s) {
    static const char* t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string o;
    for (size_t i = 0; i < s.size(); i += 3) {
        uint32_t v = (uint8_t)s[i] << 16;
        if (i + 1 < s.size()) v |= (uint8_t)s[i + 1] << 8;
        if (i + 2 < s.size()) v |= (uint8_t)s[i + 2];
        o += t[v >> 18 & 63];
        o += t[v >> 12 & 63];
        o += i + 1 < s.size() ? t[v >> 6 & 63] : '=';
        o += i + 2 < s.size() ? t[v & 63] : '=';
    }
    return o;
}

inline bool TlsSend(esp_tls_t* tls, const std::string& s) {
    size_t off = 0;
    while (off < s.size()) {
        int n = esp_tls_conn_write(tls, s.data() + off, s.size() - off);
        if (n == ESP_TLS_ERR_SSL_WANT_READ || n == ESP_TLS_ERR_SSL_WANT_WRITE) continue;
        if (n <= 0) return false;
        off += n;
    }
    return true;
}

// يقرا الرد لآخر سطر ويرجع الكود
inline int SmtpReply(esp_tls_t* tls) {
    std::string line;
    for (int i = 0; i < 2000; i++) {
        char c;
        int n = esp_tls_conn_read(tls, &c, 1);
        if (n == ESP_TLS_ERR_SSL_WANT_READ || n == ESP_TLS_ERR_SSL_WANT_WRITE) continue;
        if (n <= 0) return -1;
        if (c != '\n') { line += c; continue; }
        if (line.size() >= 4 && line[3] == ' ') return atoi(line.substr(0, 3).c_str());
        line.clear();
    }
    return -1;
}

inline std::string SendEmail(const std::string& name, const std::string& text) {
    std::string user, pass, to;
    if (cJSON* j = LoadJson("/smtp.json")) {
        user = Str(j, "user");
        pass = Str(j, "pass");
        cJSON_Delete(j);
    }
    if (user.empty() || pass.empty()) return "ملف smtp.json مش متظبط على الكارت";
    if (cJSON* j = LoadJson("/contacts.json")) {
        cJSON* c;
        cJSON_ArrayForEach(c, j) {
            if (Str(c, "n") == name) to = Str(c, "e");
        }
        cJSON_Delete(j);
    }
    if (to.find('@') == std::string::npos || to.find_first_of("\r\n<> ") != std::string::npos)
        return "الاسم ده ملوش إيميل فى contacts.json";

    esp_tls_t* tls = esp_tls_init();
    if (!tls) return "مفيش ذاكرة كفاية";
    esp_tls_cfg_t cfg = {};
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
    cfg.timeout_ms = 15000;
    const char* host = "smtp.gmail.com";
    bool ok = esp_tls_conn_new_sync(host, strlen(host), 465, &cfg, tls) == 1 && SmtpReply(tls) == 220;
    auto cmd = [&](const std::string& s, int want) {
        ok = ok && TlsSend(tls, s + "\r\n") && SmtpReply(tls) == want;
    };
    cmd("EHLO panel", 250);
    cmd("AUTH LOGIN", 334);
    cmd(B64(user), 334);
    cmd(B64(pass), 235);
    cmd("MAIL FROM:<" + user + ">", 250);
    cmd("RCPT TO:<" + to + ">", 250);
    cmd("DATA", 354);
    std::string body = B64(text), wrapped;
    for (size_t i = 0; i < body.size(); i += 76) wrapped += body.substr(i, 76) + "\r\n";
    cmd("From: <" + user + ">\r\nTo: <" + to + ">\r\nSubject: =?UTF-8?B?" + B64("رسالة من البيت") +
        "?=\r\nMIME-Version: 1.0\r\nContent-Type: text/plain; charset=UTF-8\r\n"
        "Content-Transfer-Encoding: base64\r\n\r\n" + wrapped + ".", 250);
    esp_tls_conn_destroy(tls);
    return ok ? "اتبعت" : "الإرسال فشل";
}

// ---------- متابعة ماتش ----------
inline std::mutex match_mtx;
inline std::string follow_league, follow_team, follow_last;

inline void MatchTask(void*) {
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(60 * 1000));
        std::string league, team;
        {
            std::lock_guard<std::mutex> l(match_mtx);
            league = follow_league;
            team = follow_team;
        }
        if (team.empty() || !Now()) continue;
        // المتابعة من ESPN عشان الأحداث ومن غير ما تصرف المفاتيح
        std::string all = EspnMatches(league, ""), line;
        size_t at = all.find(team);
        if (at == std::string::npos) {
            all = Matches(league, "");
            at = all.find(team);
        }
        if (at == std::string::npos) continue;
        size_t from = all.rfind('\n', at);
        from = from == std::string::npos ? 0 : from + 1;
        line = all.substr(from, all.find('\n', at) - from);
        line = line.substr(0, line.rfind(" | UTC "));        // الفريقين والنتيجة والحالة
        {
            std::lock_guard<std::mutex> l(match_mtx);
            if (team != follow_team) continue;
            bool changed = !follow_last.empty() && line != follow_last;
            follow_last = line;
            if (!changed) continue;
        }
        // نقول الجديد بصوت المساعد، بعد ما يخلص أى كلام أو صوت شغال (أقصى 5 دقايق)
        auto& app = Application::GetInstance();
        for (int i = 0; i < 300 && (playing || ring_left > 0 || app.GetDeviceState() != kDeviceStateIdle); i++)
            vTaskDelay(pdMS_TO_TICKS(1000));
        if (playing || ring_left > 0 || app.GetDeviceState() != kDeviceStateIdle) continue;
        app.WakeWordInvoke("ده تحديث من الجهاز للماتش اللى بنتابعه. قوله للمستخدم بالعربى باختصار: النتيجة "
                           "وآخر حدث لو موجود. متنفذش أى أمر. البيانات: " + line);
    }
}

// ---------- حساسية المايك ----------
inline std::atomic<int> mic_gain{100};

inline void ApplyGain(int16_t* d, int n) {
    int g = mic_gain;
    if (g == 100) return;
    for (int i = 0; i < n; i++) {
        int v = d[i] * g / 100;
        d[i] = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
    }
}

inline void RegisterMore() {
    if (cJSON* j = LoadJson("/mic.json")) {
        int g = (int)Num(j, "percent");
        if (g >= 50 && g <= 400) mic_gain = g;
        cJSON_Delete(j);
    }
    AddGuarded("self.msg.email",
        "إرسال إيميل لاسم من جهات الاتصال. لازم تقرا الرسالة للمستخدم وتاخد موافقته قبل الإرسال.",
        PropertyList({Property("name", kPropertyTypeString), Property("text", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue {
            return SendEmail(p["name"].value<std::string>(), p["text"].value<std::string>());
        });
    AddGuarded("self.match.follow",
        "متابعة ماتش والتنبيه عند أى تغيير. league زى egy.1 أو eng.1. team = اسم الفريق بالإنجليزى زى Al Ahly. "
        "team فاضى لإيقاف المتابعة.",
        PropertyList({Property("league", kPropertyTypeString), Property("team", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue {
            std::lock_guard<std::mutex> l(match_mtx);
            follow_league = p["league"].value<std::string>();
            follow_team = p["team"].value<std::string>();
            follow_last.clear();
            return true;
        });
    AddGuarded("self.match.status", "نتيجة الماتش اللى بنتابعه.", PropertyList(),
        [](const PropertyList&) -> ReturnValue {
            std::lock_guard<std::mutex> l(match_mtx);
            return follow_last.empty() ? std::string("لسه مفيش نتيجة") : follow_last;
        });
    AddGuarded("self.mic.set_gain", "حساسية المايك بالنسبة المئوية. 100 العادى.",
        PropertyList({Property("percent", kPropertyTypeInteger, 50, 400)}),
        [](const PropertyList& p) -> ReturnValue {
            int g = p["percent"].value<int>();
            mic_gain = g;
            return WriteText("/mic.json", "{\"percent\":" + std::to_string(g) + "}");
        });
    xTaskCreate(MatchTask, "match", 8192, nullptr, 2, nullptr);
}

}  // namespace panel
