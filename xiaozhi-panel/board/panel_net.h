// مايكات الموبايل (UDP 4210، نفس بروتوكول تطبيق AuxMic) + إرسال صوت المساعد لـ ESP32 تانى (S3A1)
// السر فى /micsecret.txt (8 حروف أو أكتر). من غيره مايك الموبايل مقفول
#pragma once
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_timer.h>
#include <esp_heap_caps.h>
#include <lwip/sockets.h>
#include "panel_sd.h"

namespace panel {

constexpr int kRing = 16000;                 // ثانية صوت 16kHz لكل موبايل
constexpr int kPhones = 4;                   // زى القديم AUX_MAX_PHONES
struct Phone {
    int16_t* ring = nullptr;                 // PSRAM
    int head = 0, count = 0;
    uint16_t id = 0;
    uint32_t ip = 0;
    int64_t seen = 0;
    uint16_t port = 0;
    float gain = 1;                          // من صفحة الضبط فى التطبيق
    char name[16] = {};                      // من باكت hello
    bool on = true;                          // «وقف مايك موبايل ...»
};
inline Phone phones[kPhones];
inline std::mutex ring_mtx;
inline std::vector<uint16_t> phones_off;     // تحت ring_mtx، ومحفوظة فى /phones_off.txt
inline std::atomic<uint32_t> relay_ip{0};
inline std::atomic<int64_t> relay_seen{0};
inline std::atomic<int> relay_sock{-1};
inline int spoke_slot = -1;                  // آخر موبايل اتسمع (تحت ring_mtx)
inline int64_t spoke_at = 0;
inline std::atomic<int> ack_slot{-1};
inline std::atomic<int> ack_flag{0};         // 2 = سمعت النداء ، 4 = خلصت

// مكان الموبايل حسب معرفه؛ -1 لو مليان أو المعرف مكرر من IP تانى
inline int PhoneSlot(uint16_t id, uint32_t ip) {
    std::lock_guard<std::mutex> l(ring_mtx);
    int64_t now = esp_timer_get_time();
    int free_i = -1;
    for (int i = 0; i < kPhones; i++) {
        Phone& p = phones[i];
        bool alive = p.ring && now - p.seen < 6000000;
        if (p.ring && p.id == id) {
            if (alive && p.ip != ip) return -1;
            p.ip = ip; p.seen = now;
            return i;
        }
        if (!alive && free_i < 0) free_i = i;
    }
    if (free_i < 0) return -1;
    Phone& p = phones[free_i];
    if (!p.ring) p.ring = (int16_t*)heap_caps_malloc(kRing * 2, MALLOC_CAP_SPIRAM);
    if (!p.ring) return -1;
    p.head = p.count = 0; p.gain = 1; p.name[0] = 0; p.id = id;
    p.on = std::find(phones_off.begin(), phones_off.end(), id) == phones_off.end(); p.ip = ip; p.seen = now;
    return free_i;
}
inline void RingPush(int i, const int16_t* d, int n) {
    std::lock_guard<std::mutex> l(ring_mtx);
    Phone& p = phones[i];
    if (!p.on) return;
    for (int k = 0; k < n; k++) {
        float v = d[k] * p.gain;
        p.ring[p.head] = v > 32767 ? 32767 : v < -32768 ? -32768 : (int16_t)v;
        p.head = (p.head + 1) % kRing;
        if (p.count < kRing) p.count++;
    }
}

// أعلى مايك (موبايل أو اللوحة) هو اللى بيتسمع، ونفضل عليه ثانية عشان ما يقطعش
inline void MixPhone(int16_t* d, int n) {
    static int hold = 0, cur = -1;
    if (n <= 0) return;
    std::lock_guard<std::mutex> l(ring_mtx);
    int64_t chip = 0, best = 0;
    int best_i = -1;
    for (int k = 0; k < n; k++) chip += abs(d[k]);
    for (int i = 0; i < kPhones; i++) {
        Phone& p = phones[i];
        if (!p.ring) continue;
        if (p.count > kRing / 2) p.count = kRing / 10;       // ما نتأخرش
        if (p.count < n) continue;
        int at = (p.head - p.count + kRing) % kRing;
        int64_t e = 0;
        for (int k = 0; k < n; k++) e += abs(p.ring[(at + k) % kRing]);
        if (e > best) { best = e; best_i = i; }
    }
    if (best_i >= 0 && best > chip && best / n > 300 && (hold <= 0 || cur == best_i)) { cur = best_i; hold = 16000; }
    bool use = hold > 0 && cur >= 0;
    if (use) {
        Phone& p = phones[cur];
        int have = p.count < n ? p.count : n, at = (p.head - p.count + kRing) % kRing;
        for (int k = 0; k < n; k++) d[k] = k < have ? p.ring[(at + k) % kRing] : 0;
        hold -= n;
        spoke_slot = cur; spoke_at = esp_timer_get_time();
    }
    for (auto& p : phones) p.count -= p.count < n ? p.count : n;   // نستهلك بنفس سرعة المايك
}

// لو الكلام جاى من موبايل: يتسجل الرد وNetTask يبعته. يرجع رقم المكان أو -1
inline int PhoneHeard() {
    std::lock_guard<std::mutex> l(ring_mtx);
    if (spoke_slot < 0 || esp_timer_get_time() - spoke_at > 3000000) return -1;
    return spoke_slot;
}
inline void AckPhone(int slot, int flag) { ack_slot = slot; ack_flag = flag; }

// pcm صوت السماعة قبل الصوت (volume). من غير انتظار عشان ما يقطعش السماعة
inline void RelaySend(const int16_t* pcm, int frames, uint32_t rate) {
    int s = relay_sock;
    uint32_t ip = relay_ip;
    if (s < 0 || !ip || esp_timer_get_time() - relay_seen > 3000000) return;
    static uint16_t seq = 0;
    sockaddr_in to = {};
    to.sin_family = AF_INET;
    to.sin_port = htons(47320);
    to.sin_addr.s_addr = ip;
    uint8_t p[12 + 512];
    while (frames > 0) {
        uint16_t count = frames > 256 ? 256 : frames;
        memcpy(p, "S3A1", 4);
        memcpy(p + 4, &rate, 4);
        memcpy(p + 8, &count, 2);
        memcpy(p + 10, &seq, 2);
        seq++;
        memcpy(p + 12, pcm, count * 2);
        sendto(s, p, 12 + count * 2, MSG_DONTWAIT, (sockaddr*)&to, sizeof(to));
        pcm += count;
        frames -= count;
    }
}

inline int UdpOpen(uint16_t port) {
    int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s < 0) return -1;
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(s, (sockaddr*)&a, sizeof(a)) != 0) { close(s); return -1; }
    return s;
}

inline void LoadPhonesOff() {
    std::string s = ReadText("/phones_off.txt", 400);
    std::lock_guard<std::mutex> l(ring_mtx);
    phones_off.clear();
    for (const char* c = s.c_str(); *c;) {
        char* end;
        long v = strtol(c, &end, 10);
        if (end == c) break;
        phones_off.push_back((uint16_t)v);
        c = end;
    }
}

inline void NetTask(void*) {
    LoadPhonesOff();
    std::string secret = ReadText("/micsecret.txt", 70);
    while (!secret.empty() && (unsigned char)secret.back() <= ' ') secret.pop_back();
    uint32_t tag = 2166136261u;
    for (unsigned char c : secret) tag = (tag ^ c) * 16777619u;

    int mic = UdpOpen(4210), status = UdpOpen(47321);
    relay_sock = UdpOpen(47322);
    timeval tv = {0, 100000};
    if (mic >= 0) setsockopt(mic, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    static uint8_t b[1612];
    while (true) {
        sockaddr_in from = {};
        socklen_t fl = sizeof(from);
        int n = mic >= 0 ? recvfrom(mic, b, sizeof(b), 0, (sockaddr*)&from, &fl) : -1;
        if (mic < 0) vTaskDelay(pdMS_TO_TICKS(100));
        if (n >= 12 && secret.size() >= 8 && b[0] == 'P' && b[1] == 'M' && b[2] == 1 && memcmp(b + 4, &tag, 4) == 0) {
            uint16_t id;
            memcpy(&id, b + 8, 2);
            int slot = PhoneSlot(id, from.sin_addr.s_addr);
            if (slot >= 0) {
                std::lock_guard<std::mutex> l(ring_mtx);
                phones[slot].port = from.sin_port;
                if (b[3] == 16 && n >= 21 && b[12] == 1) {       // ضبط الحساسية من التطبيق
                    int db = (int8_t)b[14];
                    db = db < -12 ? -12 : db > 24 ? 24 : db;
                    phones[slot].gain = powf(10.0f, db / 20.0f);
                }
            }
            if (slot >= 0 && (b[3] & 1)) {                       // hello: نرد عشان التطبيق يعرف إننا سامعينه
                {
                    std::lock_guard<std::mutex> l(ring_mtx);
                    int len = n - 12 > 15 ? 15 : n - 12;
                    if (len > 0) { memcpy(phones[slot].name, b + 12, len); phones[slot].name[len] = 0; }
                }
                uint8_t ack[12] = {'P', 'M', 1, 32};
                memcpy(ack + 4, &tag, 4);
                memcpy(ack + 8, b + 8, 2);
                sendto(mic, ack, 12, 0, (sockaddr*)&from, fl);
            } else if (slot >= 0 && b[3] == 0) {
                RingPush(slot, (const int16_t*)(b + 12), (n - 12) / 2);
            }
        }
        if (int f = ack_flag.exchange(0); f && mic >= 0) {
            sockaddr_in to = {};
            to.sin_family = AF_INET;
            uint16_t id = 0;
            {
                std::lock_guard<std::mutex> l(ring_mtx);
                int i = ack_slot;
                if (i >= 0 && i < kPhones) { to.sin_addr.s_addr = phones[i].ip; to.sin_port = phones[i].port; id = phones[i].id; }
            }
            if (to.sin_port) {
                uint8_t h[12] = {'P', 'M', 1, (uint8_t)f};
                memcpy(h + 4, &tag, 4);
                memcpy(h + 8, &id, 2);
                sendto(mic, h, 12, 0, (sockaddr*)&to, sizeof(to));
            }
        }
        char m[20];
        fl = sizeof(from);
        int k = status >= 0 ? recvfrom(status, m, sizeof(m), MSG_DONTWAIT, (sockaddr*)&from, &fl) : -1;
        if (k >= 9 && memcmp(m, "S3A:READY", 9) == 0) {
            relay_ip = from.sin_addr.s_addr;
            relay_seen = esp_timer_get_time();
        } else if (k >= 8 && memcmp(m, "S3A:BUSY", 8) == 0 && relay_ip == from.sin_addr.s_addr) {
            relay_ip = 0;
        }
    }
}

inline void StartNet() {
    static bool started = false;
    if (started) return;
    started = true;
    xTaskCreate(NetTask, "panel_net", 6144, nullptr, 3, nullptr);
}

}  // namespace panel
