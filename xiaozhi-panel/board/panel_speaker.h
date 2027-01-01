// التعرف على المتكلم على اللوحة (تجريبى). البصمات فى /voices.json
#pragma once
#include <mutex>
#include <string>
#include <vector>
#include <esp_heap_caps.h>
#include <esp_log.h>
#include "application.h"
#include "panel_people.h"
#include "panel_voiceprint.h"

namespace panel {

constexpr int kVoiceMax = 16000 * 6;    // آخر 6 ثوانى كلام
inline std::mutex voice_buf_mtx;
inline int16_t* voice_buf = nullptr;
inline int voice_pos = 0, voice_len = 0;

// من مهمة المايك: نحتفظ بكلام المحادثة الحالية بس
inline void SpeakerTap(const int16_t* d, int n) {
    auto state = Application::GetInstance().GetDeviceState();
    std::lock_guard<std::mutex> l(voice_buf_mtx);
    if (state == kDeviceStateIdle) { voice_pos = voice_len = 0; return; }
    if (state != kDeviceStateListening) return;
    if (!voice_buf) voice_buf = (int16_t*)heap_caps_malloc(kVoiceMax * 2, MALLOC_CAP_SPIRAM);
    if (!voice_buf) return;
    for (int i = 0; i < n; i++) {
        voice_buf[voice_pos] = d[i];
        voice_pos = (voice_pos + 1) % kVoiceMax;
    }
    voice_len = std::min(voice_len + n, kVoiceMax);
}

inline std::vector<float> CurrentPrint() {
    std::vector<int16_t> pcm;
    {
        std::lock_guard<std::mutex> l(voice_buf_mtx);
        pcm.resize(voice_len);
        for (int i = 0; i < voice_len; i++) pcm[i] = voice_buf[(voice_pos - voice_len + i + kVoiceMax) % kVoiceMax];
    }
    return vp::Print(pcm.data(), pcm.size());
}

inline std::string EnrollVoice(const std::string& name) {
    if (!sd_ok) return "الكارت مش شغال";
    if (PersonKey(name).empty()) return "الاسم ناقص";
    auto print = CurrentPrint();
    if (print.empty()) return "الكلام قصير. خليه يقول جملة أطول وجرب تانى";
    struct stat st;
    cJSON* doc = LoadJson("/voices.json");
    if (!doc && stat(Path("/voices.json").c_str(), &st) == 0) return "ملف الأصوات تالف";
    if (!doc) doc = cJSON_CreateObject();
    cJSON *list = nullptr, *o;
    cJSON_ArrayForEach(o, doc)
        if (PersonKey(o->string) == PersonKey(name)) list = o;
    if (!list && cJSON_GetArraySize(doc) >= 10) { cJSON_Delete(doc); return "مفيش مساحة"; }
    if (!list) list = cJSON_AddArrayToObject(doc, name.c_str());
    if (cJSON_GetArraySize(list) >= 5) cJSON_DeleteItemFromArray(list, 0);
    cJSON_AddItemToArray(list, cJSON_CreateFloatArray(print.data(), print.size()));
    int count = cJSON_GetArraySize(list);
    bool ok = SaveJson("/voices.json", doc);
    cJSON_Delete(doc);
    return ok ? "اتسجلت عينة رقم " + std::to_string(count) : std::string("فشل الحفظ");
}

inline std::string WhoIsSpeaking() {
    auto print = CurrentPrint();
    if (print.empty()) return "الكلام قصير، اطلب منه جملة أطول";
    cJSON* doc = LoadJson("/voices.json");
    std::string best;
    float d1 = 1e9f, d2 = 1e9f;
    cJSON *o, *sample;
    cJSON_ArrayForEach(o, doc) {
        float d = 1e9f;
        cJSON_ArrayForEach(sample, o) {
            std::vector<float> v;
            cJSON* x;
            cJSON_ArrayForEach(x, sample) v.push_back((float)x->valuedouble);
            if (v.size() == vp::DIM) d = std::min(d, vp::Distance(print, v));
        }
        if (d < d1) { d2 = d1; d1 = d; best = o->string; }
        else if (d < d2) d2 = d;
    }
    cJSON_Delete(doc);
    ESP_LOGI("panel_voice", "speaker: best=%s d1=%.3f d2=%.3f", best.c_str(), d1, d2);
    // بعيد عن كل البصمات، أو قريب من اتنين: منخمنش
    if (best.empty() || d1 > 0.7f || d2 - d1 < 0.08f)
        return "صوت مش معروف. اسأله: اسمك إيه؟ وبعد ما يرد استدعى memory.voice_enroll باسمه";
    return "المتكلم غالبا " + best + ". بياناته: " + People(1, best, "");
}

inline void RegisterSpeaker() {
    AddGuarded("self.memory.voice_who",
        "اعرف مين المتكلم من صوته. استدعيها لما يقول: أنا مين، أو يطلب حاجة تخصه، أو فى أول طلب شخصى.",
        PropertyList(), [](const PropertyList&) -> ReturnValue { return WhoIsSpeaking(); });
    AddGuarded("self.memory.voice_enroll",
        "تسجيل صوت المتكلم باسمه. استدعيها بعد ما يقول اسمه لو صوته مش معروف، أو لو قال سجل صوتى.",
        PropertyList({Property("name", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue { return EnrollVoice(p["name"].value<std::string>()); });
}

}  // namespace panel
