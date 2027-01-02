#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "wifi_board.h"
#include "codecs/no_audio_codec.h"
#include "application.h"
#include "button.h"
#include "config.h"
#include "assets/lang_config.h"
#include "panel_tools.h"
#include "panel_people.h"
#include "panel_speaker.h"
#include "panel_web.h"
#include <esp_wifi.h>
#include <esp_system.h>
#include <mdns.h>
#include "panel_msg.h"
#include "panel_netip.h"
#include "panel_net.h"
#include "panel_sip.h"
#include "panel_lesson.h"
#include "panel_habits.h"
#include "panel_deen.h"
#include "panel_phones.h"
#include "panel_know.h"
#include "panel_voice.h"
#include "panel_catalog.h"
#include "panel_audio.h"
#include "panel_history.h"
#include "panel_talk.h"
#include "panel_volume.h"

// النص المسموع من السيرفر، apply.py بيوصله من application.cc
extern "C" float PanelWakeThreshold(float def) {
    Settings s("panel", false);
    int n = s.GetInt("wake_th2", -1);
    return n >= 10 && n <= 70 ? n / 100.0f : def;
}
// عتبة WakeNet (Alexa) من الصفحة: 40..98٪، ومن غير حفظ = عتبة الموديل
extern "C" float PanelWakeNetThreshold() {
    Settings s("panel", false);
    int n = s.GetInt("wake_net_th", -1);
    return n >= 40 && n <= 98 ? n / 100.0f : 0;
}
extern "C" void PanelOnReply(const char* text) {
    panel::HistoryAdd("المساعد", text);
}
extern "C" void PanelQuietStream() {
    panel::QuietStream();
}
extern "C" void PanelOnStt(const char* text) {
    panel::cmd_done = false;          // جملة جديدة
    panel::RememberUserStt(text);
    panel::LogSentence(text);
    panel::HistoryAdd("المستخدم", text);
    panel::sip::OnStt(text);
    panel::lesson::OnStt(text);
}

class PanelCodec : public NoAudioCodecSimplex {
public:
    using NoAudioCodecSimplex::NoAudioCodecSimplex;
public:
    // المكالمة بتقرا وتكتب من هنا مباشرة
    int RawRead(int16_t* dest, int samples) {
        int n = NoAudioCodecSimplex::Read(dest, samples);
        panel::ApplyGain(dest, n);
        panel::CallMic(dest, n);
        return n;
    }
    int RawWrite(const int16_t* data, int samples) {
        std::vector<int16_t> b(data, data + samples);
        panel::Scale(b.data(), samples, panel::vol_call);
        panel::EchoRef(b.data(), samples, panel::mp_call);
        return NoAudioCodecSimplex::Write(b.data(), samples);
    }
protected:
    int Read(int16_t* dest, int samples) override {
        if (panel::sip::audio_on) {      // أثناء المكالمة xiaozhi يسمع صمت
            vTaskDelay(pdMS_TO_TICKS(samples * 1000 / AUDIO_INPUT_SAMPLE_RATE));
            memset(dest, 0, samples * sizeof(int16_t));
            return samples;
        }
        int n = NoAudioCodecSimplex::Read(dest, samples);
        panel::MixPhone(dest, n);
        panel::ChatMic(dest, n, panel::Idle());
        panel::RecTap(dest, n);
        panel::SpeakerTap(dest, n);
        return n;
    }
    int Write(const int16_t* data, int samples) override {
        if (panel::sip::audio_on) {
            vTaskDelay(pdMS_TO_TICKS(samples * 1000 / AUDIO_OUTPUT_SAMPLE_RATE));
            return samples;
        }
        int percent = panel::playing_alarm ? (int)panel::vol_alarm : !panel::playing || !panel::Idle() ? (int)panel::vol_chat
                    : panel::play_kind == panel::kQuran ? (int)panel::vol_quran
                    : panel::play_kind == panel::kRadio ? (int)panel::vol_radio
                    : panel::play_kind == panel::kShaarawy ? (int)panel::vol_shaarawy : (int)panel::vol_media;
        if (Application::GetInstance().GetDeviceState() == kDeviceStateSpeaking)
            panel::VoiceTap(data, samples, AUDIO_OUTPUT_SAMPLE_RATE);
        std::vector<int16_t> b;
        if (percent != 100) {
            b.assign(data, data + samples);
            panel::Scale(b.data(), samples, percent);
            data = b.data();
        }
        panel::RelaySend(data, samples, AUDIO_OUTPUT_SAMPLE_RATE);
        panel::EchoRef(data, samples, panel::Idle() ? panel::mp_wake : panel::mp_chat);
        return NoAudioCodecSimplex::Write(data, samples);
    }
};

class CompactWifiBoard : public WifiBoard {
private:
    Button boot_button_;

    static void PanelTask(void*) {
        int tick = 0;
        bool said = false;      // التذكير اتقال بصوت المساعد ولا لسه
        int hold = 0;           // ثوانى نسكت فيها الرنين والمساعد بيتكلم
        int gap = 0;            // ثوانى بين كل تكرار لصوت التذكير
        int tries = 0;          // محاولات نطق التذكير
        std::string voice;      // ملف صوت التذكير الحالى
        while (true) {
            vTaskDelay(pdMS_TO_TICKS(50));
            panel::PollSwitches();
            {   // رنة جديدة: نعرضها لتطبيق الموبايل (الرنات القصيرة بتاعة الماتش لا)
                static bool ringing = false;
                static int seq = 0;
                bool now_ring = panel::ring_left > 0;
                if (now_ring != ringing) {
                    ringing = now_ring;
                    std::lock_guard<std::mutex> l(panel::fired_mtx);
                    panel::fired_id = now_ring && panel::ring_left > 6 ? ++seq : 0;
                    panel::fired_text = now_ring ? panel::ring_say : std::string();
                }
                // صفارة "سمعتك" بس على الموبايل اللى نادى
                static int talking = -1;
                bool idle = panel::Idle();
                if (!idle && talking < 0) {
                    talking = panel::PhoneHeard();
                    if (talking >= 0) panel::AckPhone(talking, 2);
                } else if (idle && talking >= 0) {
                    talking = -1;
                }
            }
            {   // "أليكسا" أثناء التشغيل والاتصال وقع من غير ما يسمع: نفتحه تانى مرة واحدة
                static bool was_playing = false, armed = false;
                static int waited = 0;
                auto& app = Application::GetInstance();
                auto ds = app.GetDeviceState();
                if (ds != kDeviceStateIdle && was_playing) { armed = true; waited = 0; was_playing = false; }
                if (ds == kDeviceStateListening || ds == kDeviceStateSpeaking) armed = false;
                if (ds == kDeviceStateIdle) {
                    was_playing = panel::playing && !armed;
                    if (armed && ++waited >= 30) {      // ثانية ونص
                        armed = false;
                        ESP_LOGW("panel_wake", "no session after wake, retry; free_internal=%u",
                                 (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
                        app.Schedule([]() {
                            auto& a = Application::GetInstance();
                            if (a.GetDeviceState() == kDeviceStateIdle) a.ToggleChatState();
                        });
                    }
                }
            }
            if (++tick % 20) continue;                 // الباقى مرة كل ثانية
            panel::SettingsTick();
            if (tick == 20 * 20) panel::StartClock();  // بعد 20 ثانية من التشغيل
            panel::TickTimers();
            panel::TickHabits();
            if (panel::sleep_left > 0 && --panel::sleep_left == 0 && !panel::playing_alarm) panel::Stop();
            panel::TickReminders();
            panel::TickSched();
            panel::TickRecord();
            panel::HistoryTick();
            if (panel::Now()) panel::StartNet();
            {
                bool setup = Application::GetInstance().GetDeviceState() == kDeviceStateWifiConfiguring;
                wifi_ap_record_t ap;    // متصل بالراوتر حتى لو مفيش نت (الساعة ما اتظبطتش)
                bool linked = esp_wifi_sta_get_ap_info(&ap) == ESP_OK;
                if (setup || linked || panel::Now()) panel::StartWeb(setup);
                static bool named = false;      // http://panel.local/ مهما اتغير الـ IP
                if (!named && !setup && linked && mdns_init() == ESP_OK) {
                    mdns_hostname_set("panel");
                    mdns_service_add(nullptr, "_http", "_tcp", 80, nullptr, 0);
                    named = true;
                }
            }
            if (panel::sip::state != panel::sip::kIdle) continue;   // المنبه يستنى المكالمة
            {   // نداء "أليكسا" أو BOOT أثناء الرنين = إيقاف. ولما الرنين يخلص نسكت الصوت فورا
                static bool was_ringing = false, was_idle = false;
                bool idle_now = panel::Idle();
                if (was_ringing && was_idle && !idle_now && panel::ring_left > 0 && hold == 0) panel::ring_left = 0;
                was_idle = idle_now;
                if (was_ringing && panel::ring_left <= 0 && panel::playing_alarm) panel::Stop();
                was_ringing = panel::ring_left > 0;
            }
            if (panel::ring_left <= 0) { panel::ring_say.clear(); said = false; hold = 0; gap = 0; tries = 0; panel::ring_mode = 2; }
            bool remind = panel::ring_mode == 1;
            if (remind && !panel::ring_say.empty()) voice = panel::VoicePath(panel::ring_say);
            bool saved = remind && panel::VoiceSaved(voice);
            bool phone_only = panel::alarm_to == 2 && panel::fired_id != 0 &&
                              esp_timer_get_time() - panel::app_seen < 10000000;
            if (panel::ring_left > 0 && !phone_only && !said && panel::ring_mode != 0 && !saved && !panel::ring_say.empty() && !panel::playing && panel::Idle()) {
                said = true;
                hold = 30;
                if (remind) panel::VoiceStart();
                Application::GetInstance().WakeWordInvoke(
                    "ده تنبيه من الجهاز. قول للمستخدم بالنص: «لا تنسى " + panel::ring_say +
                    "». متقولش حاجة تانية ومتنفذش أى أمر.");
            }
            if (hold > 0 && --hold < 25 && panel::Idle()) hold = 0;   // خلص كلامه أو مفيش نت
            if (hold == 0 && panel::voice_on) panel::VoiceSave(voice, AUDIO_OUTPUT_SAMPLE_RATE);
            if (panel::ring_left > 0 && hold == 0) {
                if (!phone_only && !panel::playing && panel::Idle() && remind) {   // التذكير: الصوت المحفوظ يتكرر
                    if (gap > 0) {
                        gap--;
                    } else if (panel::VoiceSaved(voice)) {
                        panel::Play(voice, true);
                        gap = 4;
                    } else if (tries < 2) {       // الكلام ما اتسجلش: جرب يقوله تانى قبل أى نغمة
                        tries++;
                        said = false;
                        gap = 15;
                    } else {                // من غير نت ومفيش صوت محفوظ: تنبيه قصير
                        Application::GetInstance().Schedule([]() {
                            Application::GetInstance().PlaySound(Lang::Sounds::OGG_EXCLAMATION);
                        });
                        gap = 4;
                    }
                } else if (!phone_only && !panel::playing && panel::Idle() && !remind) {   // الجرس متواصل
                    struct stat st;
                    if (stat(panel::Path("/alarm/alarm.wav").c_str(), &st) == 0) {
                        panel::Play("/alarm/alarm.wav", true);
                    } else {
                        Application::GetInstance().Schedule([]() {
                            Application::GetInstance().PlaySound(Lang::Sounds::OGG_EXCLAMATION);
                        });
                    }
                }
                if (--panel::ring_left <= 0) panel::ring_say.clear();
            }
        }
    }

public:
    CompactWifiBoard() : boot_button_(BOOT_BUTTON_GPIO) {
        panel::MountSd();
        panel::LoadWakeSd();
        panel::EnsureCatalog();
        panel::LoadAudio();
        panel::InitDevices();
        panel::InitReminders();
        panel::InitAi();
        panel::InitSched();
        panel::InitGuest();
        panel::RegisterTools();
        panel::RegisterMore();
        panel::RegisterHabits();
        panel::RegisterDeen();
        panel::RegisterPhones();
        panel::RegisterHistory();
        panel::RegisterVolume();
        panel::RegisterKnowledge();
        panel::RegisterPeople();
        panel::RegisterSpeaker();
        panel::RegisterGroups();       // لازم تبقى آخر واحدة
        panel::StartPlayer();
        auto codec = static_cast<PanelCodec*>(GetAudioCodec());
        panel::sip::raw_read = [codec](int16_t* d, int n) { return codec->RawRead(d, n); };
        panel::sip::raw_write = [codec](const int16_t* d, int n) { return codec->RawWrite(d, n); };
        panel::sip::Init();
        panel::lesson::Init();
        boot_button_.OnDoubleClick([]() {
            if (panel::sip::state == panel::sip::kRingIn) panel::sip::req_hangup = true;
        });
        boot_button_.OnClick([this]() {
            if (panel::sip::Click()) return;
            if (panel::ring_left > 0 || panel::playing) {
                panel::ring_left = 0;
                panel::Stop();
                return;
            }
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateStarting) { EnterWifiConfigMode(); return; }
            app.ToggleChatState();
        });
        xTaskCreate(panel::TalkTask, "panel_talk", 4096, nullptr, 2, nullptr);    // مهلة المحادثة
        xTaskCreate(PanelTask, "panel", 8192, nullptr, 3, nullptr);
        xTaskCreate(WifiWatch, "wifiwatch", 4096, this, 2, nullptr);
        xTaskCreate(panel::QuakeTask, "quake", 8192, nullptr, 2, nullptr);
    }

    // الشبكة مش موجودة: نفتح بث الإعداد لوحدنا. ولو محدش دخل عليه 10 دقايق نعيد المحاولة
    static void WifiWatch(void* arg) {
        auto self = static_cast<CompactWifiBoard*>(arg);
        int starting = 0, lost = 0, alone = 0;
        bool used = false;                  // حد بيستخدم البث من غير نت: ما نعملش restart
        while (true) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            auto state = Application::GetInstance().GetDeviceState();
            wifi_ap_record_t ap;
            if (state == kDeviceStateStarting) {
                if (++starting == 30) self->EnterWifiConfigMode();
            } else {
                starting = 0;
            }
            // الشبكة وقعت دقيقتين وإحنا شغالين: restart، ولو لسه مش موجودة هيفتح البث
            if (state == kDeviceStateIdle && esp_wifi_sta_get_ap_info(&ap) != ESP_OK) {
                if (++lost >= 120) esp_restart();
            } else {
                lost = 0;
            }
            wifi_sta_list_t clients = {};
            if (state == kDeviceStateWifiConfiguring && esp_wifi_ap_get_sta_list(&clients) == ESP_OK && !clients.num && !used) {
                if (++alone >= 600) esp_restart();
            } else {
                alone = 0;
                if (clients.num) used = true;
            }
        }
    }

    virtual AudioCodec* GetAudioCodec() override {
        static PanelCodec codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_SPK_GPIO_BCLK, AUDIO_I2S_SPK_GPIO_LRCK, AUDIO_I2S_SPK_GPIO_DOUT,
            AUDIO_I2S_MIC_GPIO_SCK, AUDIO_I2S_MIC_GPIO_WS, AUDIO_I2S_MIC_GPIO_DIN);
        return &codec;
    }
};

DECLARE_BOARD(CompactWifiBoard);
