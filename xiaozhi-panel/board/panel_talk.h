// أسلوب الحوار: يستنى ثانيتين سكوت قبل ما يرد، و«خلاص» أو 5 ثوانى سكوت تنهى الحوار
#pragma once
#include <atomic>
#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>
#include <esp_log.h>
#include <esp_timer.h>

namespace panel {

constexpr int kEndOfSpeechMs = 2000;    // سكوت بعد كلامك = خلصت
constexpr int kNoSpeechMs = 5000;       // متكلمتش = الحوار انتهى
constexpr int kLessonSilenceMs = 15000; // فى الدرس مهلة أطول
// الدوشة (كذا صوت مع بعض): مفيش سكتات بين الكلام. عدّل الرقمين حسب المكان
constexpr int kNoiseFloor = 300;        // أقل مستوى يتحسب دوشة
constexpr int kNoiseRatio = 35;         // ٪ أوطى مستوى من أعلى مستوى. قلله = أشد
constexpr int kMaxSpeechMs = 15000;     // كلام متواصل من غير سكتة = دوشة

inline std::atomic<int> mic_level{0};
inline void LevelTap(const int16_t* d, int n) {
    if (n <= 0) return;
    long long sum = 0;
    for (int i = 0; i < n; i++) sum += abs(d[i]);
    mic_level = (int)(sum / n);
}

inline bool IsCrowd(std::vector<int> v) {
    if (v.size() < 10) return false;
    std::sort(v.begin(), v.end());
    int low = v[v.size() / 10], high = v[v.size() * 9 / 10];
    ESP_LOGI("talk", "noise low=%d high=%d", low, high);
    return low > kNoiseFloor && low * 100 > high * kNoiseRatio;
}

inline std::atomic<bool> talk_end{false};
inline std::atomic<bool> talk_bye{false};   // المستخدم قال خلاص
inline std::atomic<bool> open_talk{false};  // الحوار المفتوح: ما يقفلش بالسكوت
constexpr int kOpenRecycleMs = 30000;       // فى المفتوح: نجدد الاستماع كل 30 ثانية سكوت

// «شغل الحوار المفتوح» / «اقفل الحوار المفتوح»
inline void CheckOpenTalk(const std::string& s) {
    bool hit = false;
    for (const char* w : {"الحوار المفتوح", "حوار مفتوح", "المحادثة المفتوحة", "محادثة مفتوحة"})
        if (s.find(w) != std::string::npos) hit = true;
    if (!hit) return;
    bool off = false;
    for (const char* w : {"اقفل", "إقفل", "قفل", "وقف", "الغي", "إلغي", "اطفي", "إطفي", "انهي", "إنهي", "بطل"})
        if (s.find(w) != std::string::npos) off = true;
    open_talk = !off;
    if (off) talk_bye = true;           // القفل ينهى الحوار الحالى كمان
}

// لأى صيغة تانية المساعد يفهمها
inline void RegisterTalk() {
    AddGuarded("self.info.open_talk",
        "الحوار المفتوح: on=true لما المستخدم يطلب نفضل نتكلم من غير ما تقفل، وfalse لما يطلب ترجع للوضع العادى.",
        PropertyList({Property("on", kPropertyTypeBoolean)}), [](const PropertyList& p) -> ReturnValue {
            open_talk = p["on"].value<bool>();
            return std::string(open_talk ? "الحوار المفتوح اشتغل" : "الحوار المفتوح اتقفل");
        });
}

// جملة قصيرة معناها إنهاء الحوار
inline bool IsGoodbye(const std::string& text) {
    std::string s = text;
    for (const char* p : {".", "،", ",", "!", "؟", "?", "。"}) {
        size_t at;
        while ((at = s.find(p)) != std::string::npos) s.erase(at, strlen(p));
    }
    while (!s.empty() && s.back() == ' ') s.pop_back();
    while (!s.empty() && s.front() == ' ') s.erase(0, 1);
    for (const char* w : {"خلاص", "خلاص كده", "خلاص شكرا", "كفاية", "كفايه", "كفاية كده", "بس كده", "شكرا", "شكراً",
                          "مع السلامة", "مع السلامه", "سلام", "يلا سلام", "باي", "باي باي", "انتهينا", "اسكت",
                          "تصبح على خير", "تصبحي على خير", "تصبح علي خير", "تصبحوا على خير", "خلاص تصبح على خير",
                          "اقفل الحوار", "انهي الحوار", "روح نام", "روح استريح"})
        if (s == w) return true;
    return false;
}

inline void TalkTask(void*) {
    auto& app = Application::GetInstance();
    enum { kNothing, kWaitReply, kReply } phase = kNothing;
    bool listening = false, heard = false, sent = false;
    bool active = false;                // حوار مفتوح شغال
    int64_t idle_since = 0;
    int64_t since = 0, last_voice = 0;
    std::vector<int> levels;
    size_t spoken = 0;                  // عدد العينات لحد آخر كلام
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(100));
        int64_t now = esp_timer_get_time() / 1000;
        auto ds = app.GetDeviceState();
        int call = sip::state;
        if (wake_recording || (call != sip::kIdle && call != sip::kRingIn)) { phase = kNothing; listening = false; continue; }
        bool special = lesson::kind != lesson::kNone || call == sip::kRingIn;
        if (talk_bye.exchange(false)) { active = false; phase = kNothing; talk_end = true; since = now; }
        if (!open_talk) active = false;
        if (ds != kDeviceStateIdle) idle_since = 0;
        else if (!idle_since) idle_since = now;

        if (ds == kDeviceStateListening) {
            if (!listening || wake_mute) {       // المهلة تبدأ بعد رد النداء
                listening = true;
                if (open_talk) active = true;
                heard = sent = false;
                talk_end = false;
                levels.clear();
                spoken = 0;
                since = now;
                phase = kNothing;
                continue;
            }
            if (sent) continue;
            if (levels.size() < 600) levels.push_back(mic_level);
            if (app.IsVoiceDetected()) { heard = true; last_voice = now; spoken = levels.size(); }
            bool paused = heard && now - last_voice >= kEndOfSpeechMs;
            bool endless = heard && now - since > (special ? 60000 : kMaxSpeechMs);
            bool crowd = (paused || endless) && !special &&
                         (endless || IsCrowd(std::vector<int>(levels.begin(), levels.begin() + spoken)));
            if (crowd) {                        // دوشة: نقفل من غير ما نبعت للسيرفر يرد
                sent = true;
                app.Schedule([]() {
                    auto& a = Application::GetInstance();
                    if (a.GetDeviceState() == kDeviceStateListening) a.ToggleChatState();
                });
            } else if (paused || endless) {
                sent = true;
                phase = kWaitReply;
                since = now;
                app.Schedule([]() { Application::GetInstance().StopListening(); });
            } else if (!heard && now - since >= (special ? kLessonSilenceMs : open_talk ? kOpenRecycleMs : kNoSpeechMs)) {
                sent = true;                     // سكوت: نقف من غير ما نقطع الاتصال (الكلام اللى فات يفضل)
                talk_end = true;                 // ولو السيرفر رد على السكوت نسكته
                since = now;
                app.Schedule([]() { Application::GetInstance().StopListening(); });
            }
            continue;
        }
        listening = false;

        if (ds == kDeviceStateSpeaking) {
            if (talk_end.exchange(false) && !special) {
                phase = kNothing;
                app.Schedule([]() { Application::GetInstance().AbortSpeaking(kAbortReasonNone); });
            } else if (phase == kWaitReply || special) {
                phase = kReply;
            }
        } else if (ds == kDeviceStateIdle) {
            if (now - since > 8000) talk_end = false;   // ما نسكتش تنبيه جاى بعدين
            if (phase == kReply) {               // خلص رده: نفتح المايك تانى
                phase = kNothing;
                // القرآن بيفتح المايك بنفسه بعد الآية، والصوت الشغال ما نسمعوش
                bool keep = PanelKeepListening();
                if ((keep || open_talk) && !playing && lesson::kind != lesson::kQuran)
                    app.Schedule([]() {
                        auto& a = Application::GetInstance();
                        if (a.GetDeviceState() == kDeviceStateIdle) a.StartListening();
                    });
            } else if (phase == kWaitReply && now - since > 15000) {
                phase = kNothing;                // مفيش رد من السيرفر
            }
            // المفتوح: لو وقف لأى سبب غير «خلاص» نفتح المايك تانى
            if (active && phase == kNothing && now - idle_since > 4000 && !playing &&
                lesson::kind != lesson::kQuran) {
                idle_since = now;
                app.Schedule([]() {
                    auto& a = Application::GetInstance();
                    if (a.GetDeviceState() == kDeviceStateIdle) a.StartListening();
                });
            }
        }
    }
}

}  // namespace panel
