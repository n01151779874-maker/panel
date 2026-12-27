// مشغل MP3/WAV من الإنترنت أو من الكارت. يقف أول ما تنادى الجهاز أو تدوس BOOT
#pragma once
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/idf_additions.h>
#include <esp_heap_caps.h>
#include "esp_audio_dec_default.h"
#include "esp_audio_simple_dec.h"
#include "esp_audio_simple_dec_default.h"
#include "application.h"
#include "board.h"
#include "audio_codec.h"
#include "panel_sd.h"

namespace panel {

inline std::mutex play_mtx;
inline std::string play_next;          // "http..." أو مسار على الكارت يبدأ بـ /
inline bool play_next_alarm = false;
inline std::atomic<int> play_gen{0};
inline std::atomic<bool> playing{false}, playing_alarm{false};
inline std::atomic<int> sleep_left{0};      // مؤقت النوم بالثوانى

inline void Play(const std::string& src, bool alarm = false) {
    std::lock_guard<std::mutex> l(play_mtx);
    play_next = src;
    play_next_alarm = alarm;
    play_gen++;
}
inline void Stop() { Play(""); }

inline bool Idle() { return Application::GetInstance().GetDeviceState() == kDeviceStateIdle; }

// ينتظر نهاية الرد، ولو الجلسة فضلت سامعة يقفلها
inline bool WaitIdle(int gen) {
    for (int i = 0; i < 600 && gen == play_gen; i++) {
        if (Idle()) return true;
        if (i == 80 && Application::GetInstance().GetDeviceState() == kDeviceStateListening)
            Application::GetInstance().Schedule([]() { Application::GetInstance().ToggleChatState(); });
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    return false;
}

inline void PlayOne(const std::string& src, int gen) {
    FILE* file = nullptr;
    decltype(Board::GetInstance().GetNetwork()->CreateHttp(4)) http;
    if (src.rfind("http", 0) == 0) {
        std::string url = src;
        for (int hop = 0; hop < 4; hop++) {
            http = Board::GetInstance().GetNetwork()->CreateHttp(4);
            http->SetTimeout(15000);
            http->SetHeader("User-Agent", "ESP32-Panel");
            if (!http->Open("GET", url)) return;
            int code = http->GetStatusCode().value_or(-1);
            if (code == 200) break;
            std::string loc = http->GetResponseHeader("Location");
            http->Close();
            if (code < 300 || code > 399 || loc.rfind("http", 0) != 0 || hop == 3) return;
            url = loc;
        }
    } else {
        file = sd_ok ? fopen(Path(src).c_str(), "rb") : nullptr;
        if (!file) return;
    }

    esp_audio_simple_dec_cfg_t cfg = {};
    bool wav = src.size() > 4 && src.compare(src.size() - 4, 4, ".wav") == 0;
    cfg.dec_type = wav ? ESP_AUDIO_SIMPLE_DEC_TYPE_WAV : ESP_AUDIO_SIMPLE_DEC_TYPE_MP3;
    esp_audio_simple_dec_handle_t dec = nullptr;
    if (esp_audio_simple_dec_open(&cfg, &dec) == ESP_AUDIO_ERR_OK) {
        std::vector<uint8_t> in(2048), out(8192);
        std::vector<int16_t> pcm;
        auto codec = Board::GetInstance().GetAudioCodec();
        double pos = 0;
        while (gen == play_gen && Idle()) {
            int n = file ? (int)fread(in.data(), 1, in.size(), file)
                         : http->Read((char*)in.data(), in.size()).value_or(-1);
            if (n <= 0) break;
            esp_audio_simple_dec_raw_t raw = {};
            raw.buffer = in.data();
            raw.len = n;
            while (raw.len && gen == play_gen && Idle()) {
                esp_audio_simple_dec_out_t frame = {};
                frame.buffer = out.data();
                frame.len = out.size();
                auto err = esp_audio_simple_dec_process(dec, &raw, &frame);
                if (err == ESP_AUDIO_ERR_BUFF_NOT_ENOUGH) { out.resize(frame.needed_size); continue; }
                if (err != ESP_AUDIO_ERR_OK) break;
                raw.buffer += raw.consumed;
                raw.len -= raw.consumed;
                if (!frame.decoded_size) { if (!raw.consumed) break; continue; }
                esp_audio_simple_dec_info_t info = {};
                esp_audio_simple_dec_get_info(dec, &info);
                if (info.bits_per_sample != 16 || !info.channel || !info.sample_rate) continue;
                const int16_t* s = (const int16_t*)out.data();
                int frames = frame.decoded_size / 2 / info.channel;
                double step = (double)info.sample_rate / codec->output_sample_rate();
                pcm.clear();
                for (; pos < frames; pos += step) {
                    int i = (int)pos;
                    int v = s[i * info.channel];
                    if (info.channel == 2) v = (v + s[i * 2 + 1]) / 2;
                    pcm.push_back((int16_t)v);
                }
                pos -= frames;
                if (!codec->output_enabled()) codec->EnableOutput(true);
                codec->OutputData(pcm);
            }
        }
        esp_audio_simple_dec_close(dec);
    }
    if (file) fclose(file);
    if (http) http->Close();
}

inline void PlayerTask(void*) {
    esp_audio_dec_register_default();
    esp_audio_simple_dec_register_default();
    int done = 0;
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(100));
        if (play_gen == done) continue;
        std::string src;
        bool alarm;
        {
            std::lock_guard<std::mutex> l(play_mtx);
            src = play_next;
            alarm = play_next_alarm;
            done = play_gen;
        }
        if (src.empty()) continue;
        playing = true;
        playing_alarm = alarm;
        if (!alarm) vTaskDelay(pdMS_TO_TICKS(1500));   // سيب المساعد يبدأ رده
        if (WaitIdle(done)) PlayOne(src, done);
        playing = false;
        playing_alarm = false;
    }
}

inline void StartPlayer() {
    xTaskCreateWithCaps(PlayerTask, "panel_play", 20480, nullptr, 4, nullptr, MALLOC_CAP_SPIRAM);
}

}  // namespace panel
