// تسجيل رسالة صوتية من نفس مايك الشريحة: بناخد نسخة من AudioCodec::Read
#pragma once
#include <atomic>
#include <cstring>
#include <mutex>
#include <string>
#include <esp_heap_caps.h>
#include "application.h"
#include "assets/lang_config.h"
#include "config.h"
#include "panel_reminders.h"

namespace panel {

inline std::mutex rec_mtx;
inline int16_t* rec_buf = nullptr;
inline size_t rec_cap = 0, rec_len = 0;
inline std::atomic<int> rec_state{0};     // 0 فاضى، 1 مستنى، 2 بيسجل
inline std::string rec_title;
inline std::atomic<bool> rec_stop{false};   // إيقاف من صفحة الويب
inline int rec_secs = 0, rec_ticks = 0;

// بتتنادى من مهمة الصوت: نسخ فى PSRAM بس، من غير كتابة على الكارت
inline int16_t* test_buf = nullptr;      // اختبار المايك من الصفحة (محمى بـ rec_mtx)
inline size_t test_cap = 0, test_len = 0;
inline std::atomic<bool> test_on{false};   // عشان مهمة الصوت ما تستناش القفل وقت حفظ تسجيل

inline void RecTap(const int16_t* d, int n) {
    if (test_on && n > 0) {
        std::lock_guard<std::mutex> l(rec_mtx);
        if (test_buf && test_len < test_cap) {
            size_t k = (size_t)n < test_cap - test_len ? (size_t)n : test_cap - test_len;
            memcpy(test_buf + test_len, d, k * 2);
            test_len += k;
        }
    }
    if (rec_state != 2 || n <= 0) return;
    std::lock_guard<std::mutex> l(rec_mtx);
    if (!rec_buf) return;
    size_t k = (size_t)n < rec_cap - rec_len ? (size_t)n : rec_cap - rec_len;
    memcpy(rec_buf + rec_len, d, k * 2);
    rec_len += k;
}

inline std::string RecStart(const std::string& title, int secs) {
    if (!sd_ok) return "مفيش كارت";
    if (rec_state) return "فيه تسجيل شغال";
    std::lock_guard<std::mutex> l(rec_mtx);
    rec_cap = (size_t)secs * AUDIO_INPUT_SAMPLE_RATE;
    rec_buf = (int16_t*)heap_caps_malloc(rec_cap * 2, MALLOC_CAP_SPIRAM);
    if (!rec_buf) return "مفيش ذاكرة كفاية";
    rec_len = 0; rec_ticks = 0; rec_secs = secs; rec_title = title;
    rec_stop = false;
    rec_state = 1;
    return "قول للمستخدم: اتكلم بعد الرنة. لا تقول أى حاجة تانية";
}

inline bool RecSave() {
    std::lock_guard<std::mutex> l(rec_mtx);
    rec_state = 0;
    bool ok = false;
    mkdir(Path("/rec").c_str(), 0775);
    int id = rec_len ? AddItem(1, 0, rec_title, false, 0) : 0;
    FILE* f = id ? fopen(Path("/rec/m" + std::to_string(id) + ".wav").c_str(), "wb") : nullptr;
    if (f) {
        uint32_t data = rec_len * 2, rate = AUDIO_INPUT_SAMPLE_RATE;
        uint8_t h[44] = {'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,1,0,
                         0,0,0,0,0,0,0,0,2,0,16,0,'d','a','t','a',0,0,0,0};
        auto put = [&h](int at, uint32_t v) { for (int i = 0; i < 4; i++) h[at + i] = v >> (8 * i); };
        put(4, data + 36); put(24, rate); put(28, rate * 2); put(40, data);
        ok = fwrite(h, 1, 44, f) == 44 && fwrite(rec_buf, 1, data, f) == data;
        ok = (fclose(f) == 0) && ok;
    }
    if (id && !ok) Delete(id);
    heap_caps_free(rec_buf);
    rec_buf = nullptr;
    return ok;
}

inline void RecBeep(bool ok) {
    Application::GetInstance().Schedule([ok]() {
        Application::GetInstance().PlaySound(ok ? Lang::Sounds::OGG_SUCCESS : Lang::Sounds::OGG_EXCLAMATION);
    });
}

// مرة كل ثانية من PanelTask
inline void TickRecord() {
    if (!rec_state) return;
    auto& app = Application::GetInstance();
    auto st = app.GetDeviceState();
    rec_ticks++;
    if (rec_state == 1) {
        // نستنى المساعد يخلص كلامه ونقفل المحادثة عشان ردوده ما تتسجلش
        if (st == kDeviceStateListening) app.ToggleChatState();
        if (st == kDeviceStateIdle) { RecBeep(true); rec_state = 2; rec_ticks = 0; }
        else if (rec_ticks > 30) {             // المساعد ما سكتش: نلغى
            std::lock_guard<std::mutex> l(rec_mtx);
            heap_caps_free(rec_buf);
            rec_buf = nullptr;
            rec_state = 0;
            RecBeep(false);
        }
        return;
    }
    bool full;
    { std::lock_guard<std::mutex> l(rec_mtx); full = rec_len >= rec_cap; }
    if (full || rec_stop.exchange(false) || rec_ticks > rec_secs + 5) RecBeep(RecSave());
}

}  // namespace panel
