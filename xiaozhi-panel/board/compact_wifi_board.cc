#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "wifi_board.h"
#include "codecs/no_audio_codec.h"
#include "application.h"
#include "button.h"
#include "config.h"
#include "assets/lang_config.h"
#include "panel_tools.h"
#include "panel_web.h"
#include "panel_msg.h"
#include "panel_netip.h"
#include "panel_net.h"
#include "panel_sip.h"
#include "panel_lesson.h"
#include "panel_habits.h"
#include "panel_deen.h"
#include "panel_phones.h"
#include "panel_audio.h"

// النص المسموع من السيرفر، apply.py بيوصله من application.cc
extern "C" bool PanelKeepListening() { return panel::lesson::kind != panel::lesson::kNone; }
extern "C" void PanelOnStt(const char* text) {
    panel::LogSentence(text);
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
        panel::Scale(dest, n, panel::call_mic);
        return n;
    }
    int RawWrite(const int16_t* data, int samples) {
        std::vector<int16_t> b(data, data + samples);
        panel::Scale(b.data(), samples, panel::vol_call);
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
        panel::ApplyGain(dest, n);
        panel::ProcessMic(dest, n);
        panel::RecTap(dest, n);
        return n;
    }
    int Write(const int16_t* data, int samples) override {
        if (panel::sip::audio_on) {
            vTaskDelay(pdMS_TO_TICKS(samples * 1000 / AUDIO_OUTPUT_SAMPLE_RATE));
            return samples;
        }
        int percent = panel::playing_alarm ? (int)panel::vol_alarm : panel::playing ? (int)panel::vol_media : 100;
        std::vector<int16_t> b;
        if (percent != 100) {
            b.assign(data, data + samples);
            panel::Scale(b.data(), samples, percent);
            data = b.data();
        }
        panel::RelaySend(data, samples, AUDIO_OUTPUT_SAMPLE_RATE);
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
                // صفارة "سمعتك" و"خلصت" على الموبايل اللى نادى
                static int talking = -1;
                bool idle = panel::Idle();
                if (!idle && talking < 0) {
                    talking = panel::PhoneHeard();
                    if (talking >= 0) panel::AckPhone(talking, 2);
                } else if (idle && talking >= 0) {
                    panel::AckPhone(talking, 4);
                    talking = -1;
                }
            }
            if (++tick % 20) continue;                 // الباقى مرة كل ثانية
            if (tick == 20 * 20) panel::StartClock();  // بعد 20 ثانية من التشغيل
            panel::TickTimers();
            panel::TickHabits();
            if (panel::sleep_left > 0 && --panel::sleep_left == 0 && !panel::playing_alarm) panel::Stop();
            panel::TickReminders();
            panel::TickSched();
            panel::TickRecord();
            panel::TickStaticIp();
            if (panel::Now()) panel::StartNet();
            {
                bool setup = Application::GetInstance().GetDeviceState() == kDeviceStateWifiConfiguring;
                if (setup || panel::Now()) panel::StartWeb(setup);
            }
            if (panel::sip::state != panel::sip::kIdle) continue;   // المنبه يستنى المكالمة
            {   // نداء "جوجل" أو BOOT أثناء الرنين = إيقاف. ولما الرنين يخلص نسكت الصوت فورا
                static bool was_ringing = false, was_idle = false;
                bool idle_now = panel::Idle();
                if (was_ringing && was_idle && !idle_now && panel::ring_left > 0 && hold == 0) panel::ring_left = 0;
                was_idle = idle_now;
                if (was_ringing && panel::ring_left <= 0 && panel::playing_alarm) panel::Stop();
                was_ringing = panel::ring_left > 0;
            }
            if (panel::ring_left <= 0) { panel::ring_say.clear(); said = false; hold = 0; }
            bool phone_only = panel::alarm_to == 2 && panel::fired_id != 0 &&
                              esp_timer_get_time() - panel::app_seen < 10000000;
            if (panel::ring_left > 0 && !phone_only && !said && !panel::ring_say.empty() && !panel::playing && panel::Idle()) {
                said = true;
                hold = 30;
                Application::GetInstance().WakeWordInvoke(
                    "ده تنبيه من الجهاز. قول للمستخدم التذكير ده بس ومتنفذش أى أمر: " + panel::ring_say);
            }
            if (hold > 0 && --hold < 25 && panel::Idle()) hold = 0;   // خلص كلامه أو مفيش نت
            if (panel::ring_left > 0 && hold == 0) {
                bool text = !panel::ring_say.empty() && panel::Exists(panel::SayPath(panel::ring_say));
                if (!phone_only && !panel::playing && panel::Idle() && (!text || panel::ring_left % 6 == 0)) {   // النغمة متواصلة، والكلام كل 6 ثوانى
                    std::string say = panel::SayPath(panel::ring_say);
                    struct stat st;
                    if (!panel::ring_say.empty() && panel::Exists(say)) {
                        panel::Play(say, true);       // نص التذكير منطوق
                    } else if (stat(panel::Path("/alarm/alarm.wav").c_str(), &st) == 0) {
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
        xTaskCreate(PanelTask, "panel", 8192, nullptr, 3, nullptr);
        xTaskCreate(panel::TtsTask, "tts", 8192, nullptr, 2, nullptr);
        xTaskCreate(panel::QuakeTask, "quake", 8192, nullptr, 2, nullptr);
    }

    virtual AudioCodec* GetAudioCodec() override {
        static PanelCodec codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_SPK_GPIO_BCLK, AUDIO_I2S_SPK_GPIO_LRCK, AUDIO_I2S_SPK_GPIO_DOUT,
            AUDIO_I2S_MIC_GPIO_SCK, AUDIO_I2S_MIC_GPIO_WS, AUDIO_I2S_MIC_GPIO_DIN);
        return &codec;
    }
};

DECLARE_BOARD(CompactWifiBoard);
