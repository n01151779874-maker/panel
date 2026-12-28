// رد النداء المحلى: /wake/1.wav .. 18.wav بصوت المساعد
#pragma once
#include <atomic>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <esp_random.h>
#include "panel_tools.h"

namespace panel {

inline const char* const kWakeWords[] = {"نعم", "أيوة", "عيونى", "اؤمرنى", "تحت أمرك", "أفندم", "اتفضل", "معاك",
                                         "سامعك", "قول يا فندم", "خدامك",
                                         "قول", "قولى", "نعمين", "يا نعم", "أنا هنا", "تكلم", "أى نعم"};
inline constexpr int kWakeCount = sizeof(kWakeWords) / sizeof(kWakeWords[0]);
inline std::atomic<bool> wake_mute{false}, wake_capture{false}, wake_busy{false}, wake_recording{false};
inline std::mutex wake_mtx;
inline std::vector<int16_t> wake_pcm;

inline std::string WakeFile(int i) { return Path(("/wake/" + std::to_string(i + 1) + ".wav").c_str()); }

// من PanelCodec::Write وقت التسجيل
inline void WakeTap(const int16_t* d, int n) {
    if (!wake_capture) return;
    std::lock_guard<std::mutex> l(wake_mtx);
    if (wake_pcm.size() < AUDIO_OUTPUT_SAMPLE_RATE * 5) wake_pcm.insert(wake_pcm.end(), d, d + n);
}

inline void WakePlayTask(void*) {
    int start = esp_random() % kWakeCount;
    for (int k = 0; k < kWakeCount; k++) {
        FILE* f = sd_ok ? fopen(WakeFile((start + k) % kWakeCount).c_str(), "rb") : nullptr;
        if (!f) continue;
        fseek(f, 44, SEEK_SET);
        auto codec = Board::GetInstance().GetAudioCodec();
        if (!codec->output_enabled()) codec->EnableOutput(true);
        std::vector<int16_t> b(480);
        size_t n;
        while ((n = fread(b.data(), 2, 480, f)) > 0) {
            b.resize(n);
            codec->OutputData(b);
            b.resize(480);
        }
        fclose(f);
        vTaskDelay(pdMS_TO_TICKS(250));      // آخر العينات تخرج من السماعة
        break;
    }
    wake_mute = false;
    wake_busy = false;
    vTaskDelete(nullptr);
}

inline void WakeReply() {
    if (wake_busy.exchange(true)) return;
    wake_mute = true;                        // المايك يسمع صمت لحد ما الرد يخلص
    if (xTaskCreate(WakePlayTask, "wake", 6144, nullptr, 4, nullptr) != pdPASS) wake_mute = wake_busy = false;
}

inline bool WakeSave(int i) {
    std::lock_guard<std::mutex> l(wake_mtx);
    if (wake_pcm.size() < AUDIO_OUTPUT_SAMPLE_RATE / 5) return false;
    mkdir(Path("/wake").c_str(), 0775);
    FILE* f = fopen(WakeFile(i).c_str(), "wb");
    if (!f) return false;
    uint32_t data = wake_pcm.size() * 2, rate = AUDIO_OUTPUT_SAMPLE_RATE;
    uint32_t h[11] = {0x46464952, 36 + data, 0x45564157, 0x20746d66, 16, 0x00010001, rate, rate * 2,
                      0x00100002, 0x61746164, data};
    bool ok = fwrite(h, 1, 44, f) == 44 && fwrite(wake_pcm.data(), 1, data, f) == data;
    return fclose(f) == 0 && ok;
}

// يخلى المساعد يقول كل كلمة ويسجل صوته على الكارت
inline void WakeRecordTask(void*) {
    auto& app = Application::GetInstance();
    auto toggle = []() { Application::GetInstance().ToggleChatState(); };
    auto wait_idle = [&]() {
        for (int t = 0; t < 300; t++) {
            auto s = app.GetDeviceState();
            if (s == kDeviceStateIdle) return true;
            if (s == kDeviceStateListening && t % 20 == 10) app.Schedule(toggle);
            vTaskDelay(pdMS_TO_TICKS(100));
        }
        return false;
    };
    vTaskDelay(pdMS_TO_TICKS(4000));         // المساعد يخلص رده على الأمر
    for (int i = 0; i < kWakeCount; i++) {
        if (!wait_idle()) break;
        app.WakeWordInvoke(std::string("قول كلمة واحدة بس من غير أى زيادة: ") + kWakeWords[i]);
        int t = 0;
        while (app.GetDeviceState() != kDeviceStateSpeaking && ++t < 1500) vTaskDelay(pdMS_TO_TICKS(10));
        if (t >= 1500) continue;
        { std::lock_guard<std::mutex> l(wake_mtx); wake_pcm.clear(); }
        wake_capture = true;
        while (app.GetDeviceState() == kDeviceStateSpeaking) vTaskDelay(pdMS_TO_TICKS(50));
        wake_capture = false;
        WakeSave(i);
    }
    wait_idle();
    {
        std::lock_guard<std::mutex> l(wake_mtx);
        std::vector<int16_t>().swap(wake_pcm);
    }
    wake_recording = false;
    vTaskDelete(nullptr);
}

inline void RegisterWake() {
    AddGuarded("self.wake.record_replies",
        "تسجيل ردود النداء على الكارت. المستخدم قال: سجل ردود النداء. رد بكلمة حاضر بس.",
        PropertyList(), [](const PropertyList&) -> ReturnValue {
            if (!sd_ok) return std::string("مفيش كارت SD");
            if (!wake_recording.exchange(true) &&
                xTaskCreate(WakeRecordTask, "wakerec", 8192, nullptr, 3, nullptr) != pdPASS)
                wake_recording = false;
            return std::string("هيبدأ التسجيل بعد ما تخلص كلامك");
        });
}

}  // namespace panel
