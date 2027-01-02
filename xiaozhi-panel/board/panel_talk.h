// قفل المحادثة بعد سكوت 6 ثوانى بس. باقى أسلوب الحوار على سيرفر xiaozhi.me
#pragma once
#include <string>
#include <esp_timer.h>

namespace panel {

// إعدادات النداء والحوار تتحفظ لوحدها على الكارت (/settings.json) وترجع بعد مسح الفلاش
// (باسورد الضيف مش بيتكتب على الكارت)
inline void SettingsTick() {
    static bool loaded = false;
    static std::string last;
    if (!sd_ok) return;
    const char* texts[] = {"wake_name2", "wake_word2"};
    const char* nums[] = {"wake_th2", "wake_idle2"};
    if (!loaded) {
        loaded = true;
        if (cJSON* j = LoadJson("/settings.json")) {
            Settings s("panel", true);
            for (const char* k : texts) {          // الموجود جوه اللوحة له الأولوية
                cJSON* v = cJSON_GetObjectItem(j, k);
                if (cJSON_IsString(v) && s.GetString(k, "").empty()) s.SetString(k, v->valuestring);
            }
            for (const char* k : nums) {
                cJSON* v = cJSON_GetObjectItem(j, k);
                if (cJSON_IsNumber(v) && s.GetInt(k, -1) == -1) s.SetInt(k, v->valueint);
            }
            cJSON_Delete(j);
                int n = s.GetInt("wake_idle2", 6);
            if (n >= 5 && n <= 60) talk_idle_ms = n * 1000;
        }
    }
    cJSON* j = cJSON_CreateObject();
    {
        Settings s("panel", false);
        for (const char* k : texts) {
            std::string v = s.GetString(k, "");
            if (!v.empty()) cJSON_AddStringToObject(j, k, v.c_str());
        }
        for (const char* k : nums) {
            int v = s.GetInt(k, -1);
            if (v != -1) cJSON_AddNumberToObject(j, k, v);
        }
    }
    char* out = cJSON_PrintUnformatted(j);
    if (out && last != out && SaveJson("/settings.json", j)) last = out;    // نكتب لما يتغير بس
    if (out) cJSON_free(out);
    cJSON_Delete(j);
}

inline void TalkTask(void*) {
    auto& app = Application::GetInstance();
    {
        Settings s("panel", false);
        int n = s.GetInt("wake_idle2", 6);
        if (n >= 5 && n <= 60) talk_idle_ms = n * 1000;
    }
    bool listening = false;
    int64_t last = 0, start = 0;
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(100));
        int64_t now = esp_timer_get_time() / 1000;
        auto ds = app.GetDeviceState();
        if (ds != kDeviceStateListening || sip::state != sip::kIdle || lesson::kind != lesson::kNone) {
            listening = false;
            continue;
        }
        // كاشف الصوت ممكن يفضل شغال بسبب الدوشة، فبيمد المهلة 20 ثانية بس بالكتير
        if (!listening) {
            listening = true;
            start = last = now;
        } else if (app.IsVoiceDetected() && now - start < 20000) {
            last = now;
        } else if (now - last >= talk_idle_ms) {
            last = now;
            ESP_LOGI("panel_talk", "silence timeout %d ms, closing", talk_idle_ms.load());
            app.Schedule([]() {
                auto& a = Application::GetInstance();
                if (a.GetDeviceState() == kDeviceStateListening) a.ToggleChatState();
            });
        }
    }
}

}  // namespace panel
