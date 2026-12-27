// أدوات المساعد الإضافية: سجل الجمل، اختصارات الأوامر، وضع التفكير
// + عميل LLM لصفحة الويب (/llm.json = {"url":"https://.../chat/completions","key":"..","model":".."})
#pragma once
#include <mutex>
#include <string>
#include <sys/stat.h>
#include "board.h"
#include "panel_reminders.h"

namespace panel {

inline std::mutex log_mtx, alias_mtx;

// ---------- سجل الجمل المسموعة (/sentences.tsv) — مقفول لحد ما تشغله ----------
inline bool log_on = false;
inline void InitAi() { log_on = ReadText("/sentlog.txt", 4).rfind("1", 0) == 0; }
inline bool SetLog(bool on) {
    log_on = on;
    return WriteText("/sentlog.txt", on ? "1" : "0");
}
inline void LogSentence(const char* text) {
    if (!log_on || !sd_ok || !text || !*text) return;
    std::lock_guard<std::mutex> l(log_mtx);
    std::string p = Path("/sentences.tsv");
    struct stat st;
    if (stat(p.c_str(), &st) == 0 && st.st_size > 64 * 1024) {     // نسخة قديمة واحدة
        std::string old = Path("/sentences.old.tsv");
        remove(old.c_str());
        rename(p.c_str(), old.c_str());
    }
    if (FILE* f = fopen(p.c_str(), "a")) {
        fprintf(f, "%s\t%s\n", Now() ? Fmt(Now()).c_str() : "-", text);
        fclose(f);
    }
}

// ---------- اختصارات الأوامر (/aliases.json = {"نور الدنيا":"شغل نور الصالة"}) ----------
inline std::string AliasText() {
    std::lock_guard<std::mutex> l(alias_mtx);
    cJSON* j = LoadJson("/aliases.json");
    std::string s;
    cJSON* v;
    cJSON_ArrayForEach(v, j) if (cJSON_IsString(v)) s += "«" + std::string(v->string) + "» = " + v->valuestring + "\n";
    cJSON_Delete(j);
    return s;
}
// meaning فاضى = مسح
inline bool SetAlias(const std::string& phrase, const std::string& meaning) {
    if (phrase.empty() || phrase.size() > 100 || meaning.size() > 200 || !sd_ok) return false;
    std::lock_guard<std::mutex> l(alias_mtx);
    cJSON* j = LoadJson("/aliases.json");
    struct stat st;
    if (!j && stat(Path("/aliases.json").c_str(), &st) == 0) return false;    // ملف بايظ
    if (!j) j = cJSON_CreateObject();
    cJSON_DeleteItemFromObject(j, phrase.c_str());
    bool ok = cJSON_GetArraySize(j) < 30;
    if (ok && !meaning.empty()) cJSON_AddStringToObject(j, phrase.c_str(), meaning.c_str());
    ok = ok && SaveJson("/aliases.json", j);
    cJSON_Delete(j);
    return ok;
}

// ---------- LLM ----------
inline std::string HttpPostJson(const std::string& url, const std::string& header, const std::string& value,
                                std::string body, const std::string& revision = "") {
    auto http = Board::GetInstance().GetNetwork()->CreateHttp(3);
    http->SetTimeout(30000);
    http->SetHeader("Content-Type", "application/json");
    http->SetHeader(header, value);
    if (!revision.empty()) http->SetHeader("Api-Revision", revision);
    http->SetContent(std::move(body));
    std::string r;
    if (http->Open("POST", url)) {
        if (http->GetStatusCode() == 200) {
            char b[512];
            int n;
            while (r.size() < 40000 && (n = http->Read(b, sizeof(b)).value_or(-1)) > 0) r.append(b, n);
        }
        http->Close();
    }
    return r;
}

// hist = [{"r":"u"|"a","t":".."}] آخر 6 رسايل
inline std::string Llm(const std::string& system, cJSON* hist, const std::string& user) {
    cJSON* cfg = LoadJson("/llm.json");
    std::string url = Str(cfg, "url"), key = Str(cfg, "key"), model = Str(cfg, "model");
    cJSON_Delete(cfg);
    if (url.rfind("https://", 0) != 0 || key.empty() || model.empty()) return "";

    cJSON* q = cJSON_CreateObject();
    cJSON_AddStringToObject(q, "model", model.c_str());
    cJSON_AddNumberToObject(q, "max_tokens", 1400);
    cJSON* m = cJSON_AddArrayToObject(q, "messages");
    auto add = [m](const char* role, const std::string& text) {
        cJSON* o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "role", role);
        cJSON_AddStringToObject(o, "content", text.c_str());
        cJSON_AddItemToArray(m, o);
    };
    add("system", system);
    int n = cJSON_IsArray(hist) ? cJSON_GetArraySize(hist) : 0;
    for (int i = n > 6 ? n - 6 : 0; i < n; i++) {
        cJSON* h = cJSON_GetArrayItem(hist, i);
        std::string t = Str(h, "t");
        if (!t.empty() && t.size() <= 1500) add(Str(h, "r") == "u" ? "user" : "assistant", t);
    }
    add("user", user);
    char* body = cJSON_PrintUnformatted(q);
    cJSON_Delete(q);
    if (!body) return "";
    std::string payload = body;
    cJSON_free(body);
    std::string r = HttpPostJson(url, "Authorization", "Bearer " + key, std::move(payload));

    cJSON* j = cJSON_Parse(r.c_str());
    cJSON* c = cJSON_GetArrayItem(cJSON_GetObjectItem(j, "choices"), 0);
    std::string out = Str(cJSON_GetObjectItem(c, "message"), "content");
    cJSON_Delete(j);
    size_t end = out.find("</think>");
    if (end != std::string::npos) out.erase(0, end + 8);
    return out;
}

}  // namespace panel
