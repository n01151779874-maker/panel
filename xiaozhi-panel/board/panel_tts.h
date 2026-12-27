// نطق نص التذكير: صوت من Hakim TTS بيتحفظ على الكارت وقت الإضافة، فيشتغل وقت التنبيه حتى من غير نت
// المفاتيح فى /hakim.txt (مفتاح فى كل سطر لحد 10). اسم الصوت اختيارى فى /hakimvoice.txt
#pragma once
#include <cstring>
#include <mutex>
#include <string>
#include <vector>
#include <strings.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "board.h"
#include "panel_reminders.h"

namespace panel {

inline std::mutex tts_mtx;
inline std::vector<std::string> tts_queue;

inline std::string SayPath(const std::string& text) {
    uint32_t h = 2166136261u;
    for (unsigned char c : Cut(text)) h = (h ^ c) * 16777619u;
    char b[24];
    snprintf(b, sizeof(b), "/say/%08x.wav", (unsigned)h);
    return b;
}

inline bool Exists(const std::string& p) {
    struct stat st;
    return sd_ok && stat(Path(p).c_str(), &st) == 0;
}

inline void SayLater(const std::string& text) {
    std::lock_guard<std::mutex> l(tts_mtx);
    if (!text.empty() && tts_queue.size() < 8) tts_queue.push_back(Cut(text));
}

inline std::string Trim(std::string s) {
    while (!s.empty() && (unsigned char)s.back() <= ' ') s.pop_back();
    while (!s.empty() && (unsigned char)s.front() <= ' ') s.erase(0, 1);
    return s;
}

// الاسم القصير (omar) بيتحول لـ id من قايمة أصوات الحساب
inline std::string VoiceId(const std::string& want, const std::string& key) {
    if (want.size() >= 20) return want;
    auto http = Board::GetInstance().GetNetwork()->CreateHttp(3);
    http->SetTimeout(10000);
    http->SetHeader("Authorization", "Bearer " + key);
    std::string r, id = want;
    if (!http->Open("GET", "https://api.tryhakim.ai/v1/audio/voices")) return id;
    if (http->GetStatusCode() == 200) {
        char b[512];
        int n;
        while (r.size() < 100000 && (n = http->Read(b, sizeof(b)).value_or(-1)) > 0) r.append(b, n);
    }
    http->Close();
    cJSON* j = cJSON_Parse(r.c_str());
    cJSON* arr = j;
    for (const char* k : {"data", "voices", "items"})
        if (cJSON_GetObjectItem(j, k)) arr = cJSON_GetObjectItem(j, k);
    cJSON* v;
    cJSON_ArrayForEach(v, arr) {
        std::string slug = Str(v, "slug"), found = Str(v, "id");
        if (!found.empty() && strncasecmp(slug.c_str(), want.c_str(), want.size()) == 0) { id = found; break; }
    }
    cJSON_Delete(j);
    return id;
}

inline void WavHeader(FILE* f, uint32_t data, uint32_t rate) {
    uint8_t h[44] = {'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,1,0,
                     0,0,0,0,0,0,0,0,2,0,16,0,'d','a','t','a',0,0,0,0};
    auto put = [&h](int at, uint32_t x) { for (int i = 0; i < 4; i++) h[at + i] = x >> (8 * i); };
    put(4, data + 36); put(24, rate); put(28, rate * 2); put(40, data);
    fseek(f, 0, SEEK_SET);
    fwrite(h, 1, 44, f);
}

// يرجع كود HTTP، أو 0 لو فشل من غير رد
inline int TtsFetch(const std::string& text, const std::string& key, const std::string& voice) {
    cJSON* q = cJSON_CreateObject();
    cJSON_AddStringToObject(q, "model", "hakim-fast-v1");
    cJSON_AddStringToObject(q, "input", ("تذكير: " + text).c_str());
    cJSON_AddStringToObject(q, "voice", VoiceId(voice, key).c_str());
    cJSON_AddStringToObject(q, "response_format", "pcm");     // 16-bit مونو 24kHz
    char* body = cJSON_PrintUnformatted(q);
    cJSON_Delete(q);
    if (!body) return 0;
    auto http = Board::GetInstance().GetNetwork()->CreateHttp(3);
    http->SetTimeout(15000);
    http->SetHeader("Content-Type", "application/json");
    http->SetHeader("Authorization", "Bearer " + key);
    http->SetContent(std::string(body));
    cJSON_free(body);
    if (!http->Open("POST", "https://api.tryhakim.ai/v1/audio/speech")) return 0;
    int code = http->GetStatusCode().value_or(0);
    if (code == 200) {
        mkdir(Path("/say").c_str(), 0775);
        std::string dst = Path(SayPath(text)), part = dst + ".part";
        FILE* f = fopen(part.c_str(), "wb");
        if (f) {
            WavHeader(f, 0, 24000);
            char b[1024];
            int n;
            uint32_t data = 0;
            while (data < 1500000 && (n = http->Read(b, sizeof(b)).value_or(-1)) > 0) {
                if (fwrite(b, 1, n, f) != (size_t)n) { n = -1; break; }
                data += n;
            }
            bool ok = n == 0 && data > 4800;
            if (ok) WavHeader(f, data & ~1u, 24000);
            ok = fclose(f) == 0 && ok;
            if (!ok || rename(part.c_str(), dst.c_str()) != 0) remove(part.c_str());
        }
    }
    http->Close();
    return code;
}

inline void TtsTask(void*) {
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        std::string text;
        {
            std::lock_guard<std::mutex> l(tts_mtx);
            if (tts_queue.empty()) continue;
            text = tts_queue.front();
            tts_queue.erase(tts_queue.begin());
        }
        if (!sd_ok || Exists(SayPath(text))) continue;
        std::string keys = ReadText("/hakim.txt", 1500) + "\n";
        std::string voice = Trim(ReadText("/hakimvoice.txt", 80));
        if (voice.empty()) voice = "omar";
        int tried = 0;
        for (size_t a = 0, b; (b = keys.find('\n', a)) != std::string::npos && tried < 10; a = b + 1) {
            std::string key = Trim(keys.substr(a, b - a));
            if (key.empty()) continue;
            tried++;
            int code = TtsFetch(text, key, voice);
            if (code != 401 && code != 402 && code != 403 && code != 429) break;   // غير كده مش بسبب المفتاح
        }
    }
}

}  // namespace panel
