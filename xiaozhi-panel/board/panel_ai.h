// أدوات المساعد الإضافية: سجل الجمل، اختصارات الأوامر، وضع التفكير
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

}  // namespace panel
