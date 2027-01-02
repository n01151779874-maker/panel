// مشغل MP3/WAV من الإنترنت أو من الكارت. يقف أول ما تنادى الجهاز أو تدوس BOOT
#pragma once
#include <atomic>
#include <cctype>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/idf_additions.h>
#include <freertos/stream_buffer.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <esp_log.h>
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
inline bool play_next_live = false;
inline std::atomic<int> play_gen{0};
inline std::atomic<bool> playing{false}, playing_alarm{false};
inline std::atomic<int> sleep_left{0};      // مؤقت النوم بالثوانى
enum PlayKind { kSounds, kQuran, kRadio, kShaarawy };
inline std::atomic<int> play_kind{kSounds};     // نوع الشغال دلوقتى (عشان مستوى صوته)
inline int play_next_kind = kSounds;
inline std::string cut_radio;                   // إذاعة اتقطعت بسبب النداء (محمية بـ play_mtx)
inline std::atomic<int64_t> cut_at{0};

inline void Play(const std::string& src, bool alarm = false, int kind = kSounds, bool live = false) {
    std::lock_guard<std::mutex> l(play_mtx);
    play_next = src;
    play_next_alarm = alarm;
    play_next_kind = kind;
    play_next_live = live;
    cut_radio.clear();
    play_gen++;
}
inline void Stop() { Play(""); }

inline bool Idle() { return Application::GetInstance().GetDeviceState() == kDeviceStateIdle; }

// ينتظر نهاية الرد، ولو الجلسة فضلت سامعة يقفلها
inline bool WaitIdle(int gen) {
    for (int i = 0, listening = 0; i < 600 && gen == play_gen; i++) {
        if (Idle()) return true;
        listening = Application::GetInstance().GetDeviceState() == kDeviceStateListening ? listening + 1 : 0;
        if (listening == 15)
            Application::GetInstance().Schedule([]() { Application::GetInstance().ToggleChatState(); });
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    return false;
}

using StreamHttp = decltype(Board::GetInstance().GetNetwork()->CreateHttp(4));

// يفتح الرابط ويتبع التحويلات
inline bool StreamOpen(StreamHttp& http, std::string url, size_t from = 0, int* status = nullptr) {
    for (int hop = 0; hop < 4; hop++) {
        http = Board::GetInstance().GetNetwork()->CreateHttp(4);
        http->SetTimeout(15000);
        http->SetHeader("User-Agent", "ESP32-Panel");
        if (from) http->SetHeader("Range", "bytes=" + std::to_string(from) + "-");   // كمّل من مكان القطع
        if (!http->Open("GET", url)) return false;
        int code = http->GetStatusCode().value_or(-1);
        if (status) *status = code;
        if (code == (from ? 206 : 200)) return true;
        std::string loc = http->GetResponseHeader("Location");
        http->Close();
        if (code < 300 || code > 399 || loc.rfind("http", 0) != 0) return false;
        url = loc;
    }
    return false;
}

// مخزن مؤقت: مهمة بتنزل من النت ومهمة بتشغل
struct StreamJob {
    std::string url;
    bool live = false;
    int gen = 0;
    StreamBufferHandle_t buf = nullptr;
    std::atomic<bool> quit{false}, eof{false}, done{false};
};

inline StreamJob stream_job;
inline TaskHandle_t stream_task = nullptr;

inline void StreamRun(StreamJob* net) {
    {
        StreamHttp http;
        std::vector<char> chunk(2048);
        bool open = false;
        int fails = 0;
        size_t got = 0;          // اللى نزل من الملف (لغير البث المباشر)
        while (!net->quit && net->gen == play_gen) {
            if (!open) {
                int code = -1;
                open = StreamOpen(http, net->url, net->live ? 0 : got, &code);
                if (!open) {
                    // الملف خلص (السيرفر رفض التكملة) أو فشلنا كتير
                    bool finished = !net->live && (code == 416 || code == 200);
                    if (!finished) {
                        ++fails;
                        if (fails == 1 || fails == 5 || fails == 20 || fails % (net->live ? 60 : 10) == 0)
                            ESP_LOGW("panel_stream", "open failed: HTTP=%d attempt=%d live=%d free_internal=%u",
                                     code, fails, net->live,
                                     (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
                    }
                    if (finished || (!net->live && fails > 10)) break;
                    vTaskDelay(pdMS_TO_TICKS(1000));
                    continue;
                }
            }
            int n = http->Read(chunk.data(), chunk.size()).value_or(-1);
            if (n <= 0) {
                http->Close();
                open = false;
                ++fails;
                if (fails == 1 || fails == 5 || fails == 20 || fails % (net->live ? 60 : 10) == 0)
                    ESP_LOGW("panel_stream", "read stalled: result=%d attempt=%d live=%d free_internal=%u",
                             n, fails, net->live,
                             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
                if (!net->live && fails > 10) break;   // البث الحى يفضل يحاول لحد أمر إيقاف
                vTaskDelay(pdMS_TO_TICKS(500));
                continue;
            }
            fails = 0;
            got += n;
            size_t sent = 0;
            while (sent < (size_t)n && !net->quit && net->gen == play_gen)
                sent += xStreamBufferSend(net->buf, chunk.data() + sent, n - sent, pdMS_TO_TICKS(100));
        }
        if (open) http->Close();
    }
    if (!net->quit && net->gen == play_gen)
        ESP_LOGE("panel_stream", "stream stopped after retries; buffered=%u free_internal=%u",
                 (unsigned)xStreamBufferBytesAvailable(net->buf),
                 (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
    net->eof = true;
}

// المهمة بتفضل عايشة: لا مسح ولا إعادة حجز (كان بيحصل assert فى tlsf_free عند قفل البث)
inline void StreamTask(void*) {
    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        StreamRun(&stream_job);
        stream_job.done = true;
    }
}

inline bool StreamStart(const std::string& url, int gen, bool live) {
    StreamJob& net = stream_job;
    if (!net.buf) net.buf = xStreamBufferCreateWithCaps(128 * 1024, 1, MALLOC_CAP_SPIRAM);
    if (!net.buf) return false;
    if (!stream_task &&
        xTaskCreateWithCaps(StreamTask, "panel_stream", 8192, nullptr, 4, &stream_task, MALLOC_CAP_SPIRAM) != pdPASS &&
        xTaskCreate(StreamTask, "panel_stream", 8192, nullptr, 4, &stream_task) != pdPASS) {
        stream_task = nullptr;
        return false;
    }
    xStreamBufferReset(net.buf);
    net.url = url;
    net.gen = gen;
    net.live = live || url.find("radiojar.com") != std::string::npos || url.find("webradio") != std::string::npos;
    net.quit = false;
    net.eof = false;
    net.done = false;
    xTaskNotifyGive(stream_task);
    return true;
}

// يقفل اتصال البث ويستنى لحد ما يخلص (لحد 3 ثوانى) قبل ما المساعد يفتح اتصاله
inline void QuietStream() {
    if (!stream_task || stream_job.done) return;
    stream_job.quit = true;
    for (int i = 0; i < 120 && !stream_job.done; i++) vTaskDelay(pdMS_TO_TICKS(50));
    ESP_LOGI("panel_stream", "closed before voice session: done=%d free_internal=%u", (int)stream_job.done,
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
}

inline void PlayOne(const std::string& src, int gen, bool live) {
    FILE* file = nullptr;
    StreamJob& net = stream_job;
    if (src.rfind("http", 0) == 0) {
        if (!StreamStart(src, gen, live)) {
            ESP_LOGE("panel_stream", "stream start failed; free_internal=%u",
                     (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
            return;
        }
        // خزن شوية قبل ما تبدأ
        while (gen == play_gen && Idle() && !net.eof && xStreamBufferBytesAvailable(net.buf) < 32 * 1024)
            vTaskDelay(pdMS_TO_TICKS(50));
    } else {
        file = sd_ok ? fopen(Path(src).c_str(), "rb") : nullptr;
        if (!file) {
            ESP_LOGE("panel_stream", "cannot open %s (sd_ok=%d)", src.c_str(), (int)sd_ok);
            return;
        }
        ESP_LOGI("panel_stream", "playing file %s", src.c_str());
    }

    esp_audio_simple_dec_cfg_t cfg = {};
    std::string audio_path = src.substr(0, src.find('?'));
    for (auto& ch : audio_path) ch = (char)std::tolower((unsigned char)ch);
    bool wav = audio_path.size() >= 4 && audio_path.compare(audio_path.size() - 4, 4, ".wav") == 0;
    cfg.dec_type = wav ? ESP_AUDIO_SIMPLE_DEC_TYPE_WAV : ESP_AUDIO_SIMPLE_DEC_TYPE_MP3;
    esp_audio_simple_dec_handle_t dec = nullptr;
    if (esp_audio_simple_dec_open(&cfg, &dec) == ESP_AUDIO_ERR_OK) {
        std::vector<uint8_t> in(2048), out(8192);
        std::vector<int16_t> pcm;
        auto codec = Board::GetInstance().GetAudioCodec();
        double pos = 0;
        while (gen == play_gen && Idle()) {
            int n = file ? (int)fread(in.data(), 1, in.size(), file)
                         : (int)xStreamBufferReceive(net.buf, in.data(), in.size(), pdMS_TO_TICKS(100));
            if (n <= 0) {
                if (!file && (!net.eof || xStreamBufferBytesAvailable(net.buf))) continue;
                break;
            }
            // المخزن فضى: استنى يتملى شوية بدل التقطيع
            if (!file && !net.eof && xStreamBufferBytesAvailable(net.buf) == 0) {
                while (gen == play_gen && Idle() && !net.eof && xStreamBufferBytesAvailable(net.buf) < 16 * 1024)
                    vTaskDelay(pdMS_TO_TICKS(50));
            }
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
                if ((info.bits_per_sample != 16 && info.bits_per_sample != 8) || !info.channel || !info.sample_rate) {
                    ESP_LOGW("panel_stream", "unsupported audio: bits=%d ch=%d rate=%d", (int)info.bits_per_sample,
                             (int)info.channel, (int)info.sample_rate);
                    continue;
                }
                const int16_t* s = (const int16_t*)out.data();
                bool b8 = info.bits_per_sample == 8;
                int frames = frame.decoded_size / (b8 ? 1 : 2) / info.channel;
                auto sample = [&](int k) { return b8 ? ((int)out[k] - 128) * 256 : (int)s[k]; };
                double step = (double)info.sample_rate / codec->output_sample_rate();
                pcm.clear();
                for (; pos < frames; pos += step) {
                    int i = (int)pos;
                    int v = sample(i * info.channel);
                    if (info.channel == 2) v = (v + sample(i * 2 + 1)) / 2;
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
    if (!file) {
        net.quit = true;
        while (!net.done) vTaskDelay(pdMS_TO_TICKS(50));
    }
}

inline std::string ShaarawyNext();    // فى panel_media.h

inline void PlayerTask(void*) {
    esp_audio_dec_register_default();
    esp_audio_simple_dec_register_default();
    int done = 0;
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(100));
        if (play_gen == done) continue;
        std::string src;
        bool alarm, live;
        {
            std::lock_guard<std::mutex> l(play_mtx);
            src = play_next;
            alarm = play_next_alarm;
            live = play_next_live;
            done = play_gen;
            if (!src.empty()) play_kind = play_next_kind;
        }
        if (src.empty()) continue;
        playing = true;
        playing_alarm = alarm;
        if (!alarm) vTaskDelay(pdMS_TO_TICKS(1500));   // سيب المساعد يبدأ رده
        if (WaitIdle(done)) {
            int64_t began = esp_timer_get_time();
            PlayOne(src, done, live);
            // الحلقة خلصت لوحدها (مش إيقاف ولا نداء ولا عطل فى أولها): شغل اللى بعدها
            if (play_kind == kShaarawy && done == play_gen && Idle() && esp_timer_get_time() - began > 60000000)
                ShaarawyNext();
            if (play_kind == kRadio && done == play_gen && !Idle()) {   // اتقطعت من النداء مش بأمر إيقاف
                std::lock_guard<std::mutex> l(play_mtx);
                if (done == play_gen) { cut_radio = src; cut_at = esp_timer_get_time(); }
            }
        }
        playing = false;
        playing_alarm = false;
    }
}

inline void StartPlayer() {
    xTaskCreateWithCaps(PlayerTask, "panel_play", 20480, nullptr, 4, nullptr, MALLOC_CAP_SPIRAM);
}

}  // namespace panel

// audio_service بيسأل عليها قبل ما يطفى السماعة لعدم النشاط
extern "C" bool PanelPlaying() { return panel::playing; }
