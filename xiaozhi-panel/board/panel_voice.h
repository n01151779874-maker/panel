// صوت التذكير: أول مرة بصوت المساعد ويتسجل فى /say، وبعد كده يتكرر من الكارت
#pragma once
#include <sys/stat.h>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>
#include "panel_sd.h"

namespace panel {

inline std::mutex voice_mtx;
inline std::atomic<bool> voice_on{false};
inline std::vector<int16_t> voice_buf;

// الاسم من نص التذكير: لو النص اتغير يتسجل صوت جديد
inline std::string VoicePath(const std::string& text) {
    uint32_t h = 2166136261u;
    for (unsigned char c : text) h = (h ^ c) * 16777619u;
    return "/say/r" + std::to_string(h) + ".wav";
}
inline bool VoiceSaved(const std::string& p) {
    struct stat st;
    return stat(Path(p).c_str(), &st) == 0 && st.st_size > 44;
}
inline void VoiceStart() {
    std::lock_guard<std::mutex> l(voice_mtx);
    voice_buf.clear();
    voice_on = true;
}
inline void VoiceTap(const int16_t* d, int n, int rate) {
    if (!voice_on) return;
    std::lock_guard<std::mutex> l(voice_mtx);
    if (voice_buf.size() < (size_t)rate * 30) voice_buf.insert(voice_buf.end(), d, d + n);
}
inline void VoiceSave(const std::string& p, uint32_t rate) {
    std::vector<int16_t> b;
    {
        std::lock_guard<std::mutex> l(voice_mtx);
        voice_on = false;
        b.swap(voice_buf);
    }
    if (b.size() < rate / 2) return;        // مفيش كلام (مفيش نت مثلا)
    mkdir(Path("/say").c_str(), 0775);
    std::string tmp = Path(p) + ".tmp";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) return;
    uint32_t bytes = b.size() * 2, riff = bytes + 36, sixteen = 16, bps = rate * 2;
    uint16_t pcm = 1, mono = 1, align = 2, bits = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    fwrite(&sixteen, 4, 1, f); fwrite(&pcm, 2, 1, f); fwrite(&mono, 2, 1, f);
    fwrite(&rate, 4, 1, f); fwrite(&bps, 4, 1, f); fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f);
    bool ok = fwrite(b.data(), 2, b.size(), f) == b.size();
    if (fclose(f) == 0 && ok) rename(tmp.c_str(), Path(p).c_str());
    else remove(tmp.c_str());
}

}  // namespace panel
