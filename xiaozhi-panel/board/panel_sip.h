// مكالمات SIP (Linphone) على TLS مع صوت RTP/G.711 — منقول ومتبسط من تاب 04 فى المشروع القديم
// الحساب من /sip.json : {"server":"sip.linphone.org","user":"...","pass":"..."}
// كل حالة المكالمة بتتعدل من مهمة SIP بس؛ الأدوات والزرار بيبعتوا طلبات
#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
#include <functional>
#include <mutex>
#include <string>
#include <strings.h>
#include <vector>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/idf_additions.h>
#include <esp_heap_caps.h>
#include <esp_random.h>
#include <esp_rom_md5.h>
#include <algorithm>
#include <esp_tls.h>
#include <esp_crt_bundle.h>
#include <esp_netif.h>
#include <esp_timer.h>
#include <esp_wifi.h>
#include <lwip/sockets.h>
#include "application.h"
#include "board.h"
#include "audio_codec.h"
#include "assets/lang_config.h"
#include "panel_audio.h"
#include "panel_tools.h"

namespace panel {
namespace sip {

enum State { kIdle, kDial, kRingOut, kRingIn, kActive, kEnding };
constexpr int kRtpPort = 40000;

inline std::function<int(int16_t*, int)> raw_read;          // المايك (16k) من غير ما xiaozhi يسمع
inline std::function<int(const int16_t*, int)> raw_write;   // السماعة (24k)

inline std::atomic<bool> audio_on{false}, registered{false};
inline std::atomic<int> state{kIdle}, audio_tasks{0};
inline std::atomic<bool> req_answer{false}, req_hangup{false};
inline std::mutex req_mtx;
inline std::string req_dial, req_msg_to, req_msg, peer_name, status_why, busy_name, busy_id;
inline std::atomic<bool> call_ended{false};
inline std::atomic<bool> armed{false};     // المساعد دخل وضع الاستماع بعد الإعلان


inline std::string server, user, pass, domain;

struct Call {
    bool outgoing = false, auth_tried = false;
    std::string id, tag, target, remote, routes, my_hdr, peer_hdr, branch, invite;
    uint32_t cseq = 0;
    int pt = 0;
    int64_t since = 0;
};
inline Call cl;
inline esp_tls_t* tls = nullptr;
inline std::string rx, reg_id, reg_tag, public_ip;
inline uint32_t reg_cseq = 0;
inline bool reg_auth_sent = false;
inline int64_t reg_ok_at = 0, reg_tx_at = 0, ping_at = 0;
struct Msg { std::string uri, body, id, tag; uint32_t cseq = 0; bool auth_sent = false; };
inline Msg msg;

inline int rtp_sock = -1;
inline sockaddr_in rtp_dst = {};
inline std::atomic<int64_t> last_rtp{0}, far_loud_until{0};

inline int64_t Ms() { return esp_timer_get_time() / 1000; }
inline std::string Hex(int n) {
    std::string s;
    while ((int)s.size() < n) s += "0123456789abcdef"[esp_random() & 15];
    return s;
}
inline std::string Md5(const std::string& in) {
    md5_context_t c;
    uint8_t d[16];
    esp_rom_md5_init(&c);
    esp_rom_md5_update(&c, in.data(), in.size());
    esp_rom_md5_final(d, &c);
    std::string s;
    for (uint8_t b : d) { s += "0123456789abcdef"[b >> 4]; s += "0123456789abcdef"[b & 15]; }
    return s;
}
inline std::string LocalIp() {
    esp_netif_ip_info_t ip = {};
    esp_netif_t* n = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (!n || esp_netif_get_ip_info(n, &ip) != ESP_OK || !ip.ip.addr) return "";
    char b[16];
    esp_ip4addr_ntoa(&ip.ip, b, sizeof(b));
    return b;
}

// ---------- تحليل الرسائل ----------
inline std::string Hdr(const std::string& m, const char* name, int idx = 0) {
    size_t len = strlen(name), p = m.find("\r\n"), end = m.find("\r\n\r\n");
    while (p != std::string::npos && p < end) {
        p += 2;
        size_t e = m.find("\r\n", p);
        if (e == std::string::npos) break;
        if (e - p > len && !strncasecmp(m.c_str() + p, name, len) && m[p + len] == ':' && idx-- == 0) {
            size_t v = m.find_first_not_of(" \t", p + len + 1);
            return v == std::string::npos || v >= e ? "" : m.substr(v, e - v);
        }
        p = e;
    }
    return "";
}
inline std::string Body(const std::string& m) {
    size_t p = m.find("\r\n\r\n");
    return p == std::string::npos ? "" : m.substr(p + 4);
}
inline std::string UriOf(const std::string& v) {
    size_t a = v.find('<'), b = v.find('>', a == std::string::npos ? 0 : a);
    if (a != std::string::npos && b != std::string::npos) return v.substr(a + 1, b - a - 1);
    return v.substr(0, v.find(';'));
}
inline std::string Param(const std::string& s, const std::string& key) {
    size_t p = 0;
    std::string k = key + "=";
    while ((p = s.find(k, p)) != std::string::npos && p && s[p - 1] != ' ' && s[p - 1] != ',') p += k.size();
    if (p == std::string::npos) return "";
    p += k.size();
    if (p < s.size() && s[p] == '"') return s.substr(p + 1, s.find('"', p + 1) - p - 1);
    size_t e = s.find_first_of(", ", p);
    return s.substr(p, e == std::string::npos ? std::string::npos : e - p);
}
inline std::string Auth(const std::string& resp, int code, const std::string& method, const std::string& uri) {
    const char* name = code == 407 ? "Proxy-Authenticate" : "WWW-Authenticate";
    for (int i = 0; i < 6; i++) {
        std::string ch = Hdr(resp, name, i);
        if (ch.empty()) break;
        std::string alg = Param(ch, "algorithm");
        if (!alg.empty() && strcasecmp(alg.c_str(), "MD5")) continue;
        std::string realm = Param(ch, "realm"), nonce = Param(ch, "nonce"), opaque = Param(ch, "opaque");
        std::string ha1 = Md5(user + ":" + realm + ":" + pass), ha2 = Md5(method + ":" + uri), cn = Hex(8);
        bool qop = Param(ch, "qop").find("auth") != std::string::npos;
        std::string r = Md5(ha1 + ":" + nonce + (qop ? ":00000001:" + cn + ":auth:" : ":") + ha2);
        std::string h = std::string(code == 407 ? "Proxy-Authorization" : "Authorization") +
            ": Digest username=\"" + user + "\", realm=\"" + realm + "\", nonce=\"" + nonce +
            "\", uri=\"" + uri + "\", response=\"" + r + "\", algorithm=MD5";
        if (qop) h += ", qop=auth, nc=00000001, cnonce=\"" + cn + "\"";
        if (!opaque.empty()) h += ", opaque=\"" + opaque + "\"";
        return h + "\r\n";
    }
    return "";
}

// ---------- النقل ----------
inline void Close() {
    if (tls) esp_tls_conn_destroy(tls);
    tls = nullptr;
    rx.clear();
    registered = false;
    reg_ok_at = reg_tx_at = 0;
}
inline bool Connect() {
    if (tls) return true;
    esp_tls_cfg_t cfg = {};
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
    cfg.timeout_ms = 10000;
    tls = esp_tls_init();
    if (tls && esp_tls_conn_new_sync(server.c_str(), server.size(), 5061, &cfg, tls) == 1) return true;
    status_why = "فشل اتصال TLS بالسيرفر";
    Close();
    return false;
}
inline void Tx(const std::string& m) {
    if (!Connect()) return;
    for (size_t off = 0; off < m.size();) {
        int n = esp_tls_conn_write(tls, m.data() + off, m.size() - off);
        if (n == ESP_TLS_ERR_SSL_WANT_WRITE || n == ESP_TLS_ERR_SSL_WANT_READ) { vTaskDelay(pdMS_TO_TICKS(5)); continue; }
        if (n <= 0) { Close(); return; }
        off += n;
    }
}

// ---------- بناء الرسائل ----------
inline std::string Me() { return "sip:" + user + "@" + domain; }
inline std::string Contact() { return "Contact: <sip:" + user + "@" + LocalIp() + ":5060;transport=tls>\r\n"; }
inline std::string Via(const std::string& br) { return "Via: SIP/2.0/TLS " + LocalIp() + ":5060;rport;branch=" + br + "\r\n"; }
inline std::string Request(const std::string& method, const std::string& uri, const std::string& br,
                           const std::string& from, const std::string& to, const std::string& id,
                           uint32_t seq, const std::string& extra, const std::string& body) {
    return method + " " + uri + " SIP/2.0\r\n" + Via(br) + "Max-Forwards: 70\r\nFrom: " + from + "\r\nTo: " + to +
           "\r\nCall-ID: " + id + "\r\nCSeq: " + std::to_string(seq) + " " + method +
           "\r\nUser-Agent: ESP32-Panel\r\n" + extra + "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
}
inline void Reply(const std::string& req, const char* status, const std::string& tag = "",
                  const std::string& extra = "", const std::string& body = "") {
    std::string m = std::string("SIP/2.0 ") + status + "\r\n";
    for (const char* h : {"Via", "Record-Route"})
        for (int i = 0; i < 8; i++) {
            std::string v = Hdr(req, h, i);
            if (v.empty()) break;
            m += std::string(h) + ": " + v + "\r\n";
        }
    std::string to = Hdr(req, "To");
    if (!tag.empty() && to.find("tag=") == std::string::npos) to += ";tag=" + tag;
    m += "From: " + Hdr(req, "From") + "\r\nTo: " + to + "\r\nCall-ID: " + Hdr(req, "Call-ID") +
         "\r\nCSeq: " + Hdr(req, "CSeq") + "\r\n" + extra + "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
    Tx(m);
}
inline std::string Sdp(int pt) {
    std::string ip = public_ip.empty() ? LocalIp() : public_ip;
    std::string s = "v=0\r\no=" + user + " 1 1 IN IP4 " + ip + "\r\ns=ESP32\r\nc=IN IP4 " + ip +
                    "\r\nt=0 0\r\nm=audio " + std::to_string(kRtpPort) + " RTP/AVP " +
                    (pt < 0 ? std::string("0 8") : std::to_string(pt)) + "\r\n";
    if (pt != 8) s += "a=rtpmap:0 PCMU/8000\r\n";
    if (pt != 0) s += "a=rtpmap:8 PCMA/8000\r\n";
    return s + "a=ptime:20\r\na=sendrecv\r\n";
}
inline bool ParseSdp(const std::string& sdp) {
    size_t m = sdp.find("m=audio ");
    if (m == std::string::npos) return false;
    std::string line = sdp.substr(m, sdp.find_first_of("\r\n", m) - m) + " ";
    int port = atoi(line.c_str() + 8);
    if (!port || line.find("RTP/AVP ") == std::string::npos) return false;   // الصوت المشفر مش مدعوم
    std::string fmt = line.substr(line.find("RTP/AVP ") + 7);
    if (fmt.find(" 0 ") != std::string::npos) cl.pt = 0;
    else if (fmt.find(" 8 ") != std::string::npos) cl.pt = 8;
    else return false;
    size_t c = sdp.find("c=IN IP4 ", m);
    if (c == std::string::npos) c = sdp.find("c=IN IP4 ");
    if (c == std::string::npos) return false;
    std::string ip = sdp.substr(c + 9, sdp.find_first_of("\r\n", c) - c - 9);
    ESP_LOGI("sip_audio", "%s sdp: %s-> pt=%d c=%s", cl.outgoing ? "out" : "in", line.c_str(), cl.pt, ip.c_str());
    rtp_dst = {};
    rtp_dst.sin_family = AF_INET;
    rtp_dst.sin_port = htons(port);
    return inet_pton(AF_INET, ip.c_str(), &rtp_dst.sin_addr) == 1;
}

// ---------- الصوت ----------
inline int16_t UlawDec(uint8_t u) {
    u = ~u;
    int t = (((u & 0x0F) << 3) + 0x84) << ((u & 0x70) >> 4);
    return (u & 0x80) ? 0x84 - t : t - 0x84;
}
inline int16_t AlawDec(uint8_t a) {
    a ^= 0x55;
    int t = (a & 0x0F) << 4, seg = (a & 0x70) >> 4;
    t += seg ? 0x108 : 8;
    if (seg > 1) t <<= seg - 1;
    return (a & 0x80) ? t : -t;
}
inline uint8_t UlawEnc(int v) {
    int sign = v < 0 ? 0x80 : 0, seg = 0;
    if (v < 0) v = -v;
    v = (v > 32635 ? 32635 : v) + 0x84;
    while (seg < 7 && v > (0xFF << seg)) seg++;
    return ~(sign | (seg << 4) | ((v >> (seg + 3)) & 0x0F));
}
inline uint8_t AlawEnc(int pcm) {
    int v = pcm >> 4, mask = 0xD5, seg = 0;
    if (v < 0) { mask = 0x55; v = -v - 1; }
    while (seg < 8 && v > (0x20 << seg) - 1) seg++;
    if (seg >= 8) return 0x7F ^ mask;
    return ((seg << 4) | ((v >> (seg < 2 ? 1 : seg)) & 0x0F)) ^ mask;
}
inline void TxAudio(void*) {
    int16_t pcm[320];
    uint8_t pkt[172];
    uint16_t seq = esp_random();
    uint32_t ts = esp_random(), ssrc = esp_random();
    // تشخيص جودة صوتنا اللى رايح للموبايل (سطر كل 5 ثوانى)
    int frames = 0, muted = 0, failed = 0, peak = 0, gap = 0;
    int64_t prev_at = Ms(), report_at = prev_at;
    while (audio_on) {
        int have = 0;
        while (audio_on && have < 320) {
            int n = raw_read(pcm + have, 320 - have);
            if (n <= 0) { vTaskDelay(pdMS_TO_TICKS(5)); continue; }
            have += n;
        }
        if (have < 320) break;
        bool mute = mp_call.half && Ms() < far_loud_until;          // نصف دوبلكس عشان الصدى
        int64_t now = Ms();
        gap = std::max(gap, (int)(now - prev_at));
        prev_at = now;
        frames++;
        muted += mute;
        for (int i = 0; i < 320; i++) peak = std::max(peak, abs((int)pcm[i]));
        for (int i = 0; i < 160; i++) {
            int v = mute ? 0 : (pcm[2 * i] + pcm[2 * i + 1]) / 2;
            pkt[12 + i] = cl.pt == 8 ? AlawEnc(v) : UlawEnc(v);
        }
        pkt[0] = 0x80; pkt[1] = cl.pt; pkt[2] = seq >> 8; pkt[3] = seq; seq++;
        for (int i = 0; i < 4; i++) { pkt[4 + i] = ts >> (24 - 8 * i); pkt[8 + i] = ssrc >> (24 - 8 * i); }
        ts += 160;
        if (sendto(rtp_sock, pkt, sizeof(pkt), 0, (sockaddr*)&rtp_dst, sizeof(rtp_dst)) < 0) failed++;
        if (now - report_at >= 5000) {
            ESP_LOGI("sip_audio", "tx frames=%d muted=%d failed=%d peak=%d maxgap=%dms pt=%d", frames, muted, failed,
                     peak, gap, cl.pt);
            frames = muted = failed = peak = gap = 0;
            report_at = now;
        }
    }
    audio_tasks--;
    vTaskDelete(nullptr);
}
inline void RxAudio(void*) {
    static int16_t out[960];
    uint8_t buf[420];
    int16_t prev = 0;
    bool latched = false;
    memset(out, 0, sizeof(out));
    raw_write(out, 960);                             // مخزن صغير قبل أول حزمة (40ms)
    while (audio_on) {
        sockaddr_in from = {};
        socklen_t fl = sizeof(from);
        int n = recvfrom(rtp_sock, buf, sizeof(buf), 0, (sockaddr*)&from, &fl);
        if (n < 13 || (buf[0] >> 6) != 2) continue;
        int off = 12 + (buf[0] & 15) * 4, pt = buf[1] & 127;
        if ((buf[0] & 0x10) && n >= off + 4) off += 4 + ((buf[off + 2] << 8) | buf[off + 3]) * 4;
        int len = n - off;
        if ((pt != 0 && pt != 8) || len <= 0 || len > 320) continue;
        if (!latched) { rtp_dst = from; latched = true; }     // NAT
        last_rtp = Ms();
        long energy = 0;
        for (int i = 0; i < len; i++) {
            int v = pt == 8 ? AlawDec(buf[off + i]) : UlawDec(buf[off + i]);
            energy += v < 0 ? -v : v;
            for (int k = 0; k < 3; k++) out[3 * i + k] = prev + (v - prev) * (k + 1) / 3;   // 8k → 24k
            prev = v;
        }
        if (energy / len > 300) far_loud_until = Ms() + 180;
        raw_write(out, len * 3);
    }
    audio_tasks--;
    vTaskDelete(nullptr);
}
inline bool AudioStart() {
    rtp_sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in me = {};
    me.sin_family = AF_INET;
    me.sin_port = htons(kRtpPort);
    timeval tv = {0, 50000};
    if (rtp_sock < 0 || bind(rtp_sock, (sockaddr*)&me, sizeof(me))) {
        if (rtp_sock >= 0) close(rtp_sock);
        rtp_sock = -1;
        return false;
    }
    setsockopt(rtp_sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    Stop();
    esp_wifi_set_ps(WIFI_PS_NONE);
    auto codec = Board::GetInstance().GetAudioCodec();
    codec->EnableInput(true);
    codec->EnableOutput(true);
    last_rtp = Ms();
    far_loud_until = 0;
    audio_on = true;
    audio_tasks = 2;
    if (xTaskCreate(TxAudio, "sip_tx", 4096, nullptr, 7, nullptr) != pdPASS) audio_tasks--;
    if (xTaskCreate(RxAudio, "sip_rx", 4096, nullptr, 7, nullptr) != pdPASS) audio_tasks--;
    return audio_tasks == 2;
}
inline void Beep() {
    Application::GetInstance().Schedule([]() { Application::GetInstance().PlaySound(Lang::Sounds::OGG_EXCLAMATION); });
}
inline void Finish(const std::string& why) {
    if (state == kActive) call_ended = true;
    armed = false;
    audio_on = false;
    while (audio_tasks > 0) vTaskDelay(pdMS_TO_TICKS(10));
    if (rtp_sock >= 0) close(rtp_sock);
    rtp_sock = -1;
    esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
    { std::lock_guard<std::mutex> l(req_mtx); status_why = why; }
    cl = Call();
    state = kIdle;
    req_answer = req_hangup = false;
    if (!why.empty()) { ESP_LOGI("sip", "%s", why.c_str()); Beep(); }
}

// ---------- جهات الاتصال: contacts.json = [{"n":"محمد","u":"mohamed","e":"..."}] ----------
inline std::string Norm(std::string s) {
    static const char* const map[][2] = {{"أ", "ا"}, {"إ", "ا"}, {"آ", "ا"}, {"ى", "ي"}, {"ة", "ه"}};
    for (auto& m : map)
        for (size_t p; (p = s.find(m[0])) != std::string::npos;) s.replace(p, strlen(m[0]), m[1]);
    for (char& c : s) c = tolower((unsigned char)c);
    return s;
}
inline std::string ToUri(const std::string& u) {
    if (u.rfind("sip:", 0) == 0) return u;
    return "sip:" + u + (u.find('@') == std::string::npos ? "@" + domain : "");
}
// بيرجع عنوان الاسم، أو فاضى لو مش موجود
inline std::string Lookup(const std::string& name) {
    std::string uri, want = Norm(name);
    if (cJSON* j = LoadJson("/contacts.json")) {
        cJSON* c;
        cJSON_ArrayForEach(c, j) {
            const char* n = cJSON_GetStringValue(cJSON_GetObjectItem(c, "n"));
            const char* u = cJSON_GetStringValue(cJSON_GetObjectItem(c, "u"));
            if (n && u && *u && !want.empty() && Norm(n).find(want) != std::string::npos) {
                uri = ToUri(u);
                if (Norm(n) == want) break;
            }
        }
        cJSON_Delete(j);
    }
    return uri;
}
inline std::string NameOf(const std::string& uri) {
    std::string name;
    if (cJSON* j = LoadJson("/contacts.json")) {
        cJSON* c;
        cJSON_ArrayForEach(c, j) {
            const char* n = cJSON_GetStringValue(cJSON_GetObjectItem(c, "n"));
            const char* u = cJSON_GetStringValue(cJSON_GetObjectItem(c, "u"));
            if (n && u && *u && Norm(uri).rfind(Norm(ToUri(u)), 0) == 0) name = n;
        }
        cJSON_Delete(j);
    }
    return name;
}

// ---------- أوامر الرد والرفض: نفس كلمات ومنطق المشروع القديم (تاب 19) ----------
inline int Intent(const std::string& text) {
    static const char* const ans[] = {"رد", "ارد", "ردي", "جاوب", "جاوبي", "ايوه", "ايوا", "ايوة", "أيوة", "اه", "أه", "الو", "تمام", "اوكي", "اوكيه", "ok", "okay",
                                    "موافق", "قبول", "اقبل", "استقبل", "اتكلم", "كلمه", "كلميه", "تعمل", "اعمل", "يلا",
                                    "رود", "رودي", "تم", "نعم", "yes", "يس", "ياس",
                                    "ردا", "ردو", "رده", "ردى", "ردد", "رودا", "رودو", "رودى", "ريد", "رديه", "ردوا", "red", "read", "road", "rod", "رد عليه", "جاوبه", "جاوبها", "اجب", "اجيب", "اقبلها", "اقبله", "افتح", "افتحها", "افتحه", "هلو", "هالو", "هلا", "hello", "hi", "ماشي", "طيب", "اكيد", "حاضر", "اتفضل", "اوك", "okey", "اوكى", "اجابه", "اجابة", "استقبله", "استقبلها", "كلميني", "كلمني", "وصلني", "وصل"};
    static const char* const dec[] = {"اغلق", "اغلقي", "اقفل", "اقفلي", "اقفلها", "قفل", "سكر", "سكري", "سكرها", "ارفض", "ارفضي", "ارفضها",
                                    "رفض", "الغي", "الغاء", "الغيها", "كانسل", "كنسل", "cancel", "لا", "مش",
                                    "اغلاق", "الاغلاق", "close", "كلوز", "كلوس", "no", "نو",
                                    "قطع", "اقطع", "اقطعها", "اقطعه", "قطعها", "قطعه", "انهي", "انهيها", "انهاء", "خلصها", "خلاص", "بلاش", "سيبها", "سيبك", "ابعد", "رفضها", "رفضه", "ارفضه", "اقفله", "سكره", "قفلها", "قفله", "مشغول", "مفاضي", "مردش", "ماردش", "لأ", "لاا", "لاه", "نوو", "نوه", "reject", "decline", "hang", "end", "stop", "وقف", "ريجكت", "ديكلاين"};
    std::string s = text;
    for (const char* mark : {"،", "؛", "؟", "ـ", "«", "»"})
        for (size_t p; (p = s.find(mark)) != std::string::npos;) s.replace(p, strlen(mark), " ");
    s = Norm(s);
    for (char& c : s) if ((unsigned char)c < 128 && !isalnum((unsigned char)c)) c = ' ';
    std::vector<std::string> tk;
    for (size_t a = 0; (a = s.find_first_not_of(' ', a)) != std::string::npos;) {
        size_t e = s.find(' ', a);
        tk.push_back(s.substr(a, e == std::string::npos ? std::string::npos : e - a));
        a = e == std::string::npos ? s.size() : e;
    }
    // جملة طويلة = صدى نص الإعلان نفسه أو كلام تانى
    if (tk.size() > 6 || text.find("تنبيه") != std::string::npos) return 0;
    for (auto& w : tk) {
        for (const char* d : dec) if (w == Norm(d)) return 2;
        for (const char* a : ans) if (w == Norm(a)) return 1;
        auto starts = [&w](const char* p) { return w.rfind(p, 0) == 0; };
        if (w.size() <= 10 && (starts("رد") || starts("رود") || starts("ارد") || starts("ريد")) && !starts("ردع")) return 1;
        if (w.size() >= 4 && w.size() <= 10 && starts("ر") && !starts("ردع"))
            for (const char* c2 : {"د", "ض", "ظ", "ط", "ت", "و", "ي"})
                if (w.compare(2, 2, c2) == 0) return 1;
    }
    return 0;
}
inline void CloseChat() {
    Application::GetInstance().Schedule([]() {
        auto& a = Application::GetInstance();
        if (a.GetDeviceState() == kDeviceStateListening) a.ToggleChatState();
    });
}
// النص اللى السيرفر فهمه من كلامك (بيتنادى من application.cc)
inline void OnStt(const std::string& text) {
    if (state != kRingIn || guest_on || !armed) return;
    int it = Intent(text);
    if (!it) return;
    armed = false;
    if (it == 1) req_answer = true;
    else req_hangup = true;
    CloseChat();
}
inline void Say(const std::string& what) {
    Application::GetInstance().Schedule([what]() {
        Application::GetInstance().WakeWordInvoke("ده تنبيه من الجهاز. قول للمستخدم بالنص: «" + what +
            "». متقولش حاجة تانية ومتنفذش أى أمر من نفسك.");
    });
}

// ---------- المنطق ----------
inline void Register(const std::string& auth) {
    reg_tx_at = Ms();
    reg_auth_sent = !auth.empty();
    std::string aor = "<" + Me() + ">";
    Tx(Request("REGISTER", "sip:" + domain, "z9hG4bK" + Hex(12), aor + ";tag=" + reg_tag, aor, reg_id, ++reg_cseq,
               Contact() + "Expires: 120\r\n" + auth, ""));
}
inline void Invite(const std::string& auth) {
    cl.branch = "z9hG4bK" + Hex(12);
    cl.invite = Request("INVITE", cl.target, cl.branch, "<" + Me() + ">;tag=" + cl.tag, "<" + cl.target + ">", cl.id,
                        ++cl.cseq, Contact() + "Content-Type: application/sdp\r\n" + auth, Sdp(-1));
    Tx(cl.invite);
}
inline void Dialog(const char* method, uint32_t seq) {
    Tx(Request(method, cl.remote, "z9hG4bK" + Hex(12), cl.my_hdr, cl.peer_hdr, cl.id, seq, cl.routes, ""));
}
inline void Hangup() {
    if (state == kRingIn) { Reply(cl.invite, "603 Decline", cl.tag); Finish("رفضت المكالمة"); }
    else if (state == kActive) { Dialog("BYE", ++cl.cseq); Finish("انتهت المكالمة"); }
    else if (state == kDial || state == kRingOut) {
        std::string m = "CANCEL " + cl.target + " SIP/2.0\r\n" + Via(cl.branch) + "Max-Forwards: 70\r\nFrom: <" + Me() +
            ">;tag=" + cl.tag + "\r\nTo: <" + cl.target + ">\r\nCall-ID: " + cl.id + "\r\nCSeq: " +
            std::to_string(cl.cseq) + " CANCEL\r\nContent-Length: 0\r\n\r\n";
        Tx(m);
        state = kEnding;
        cl.since = Ms();
    }
}
inline void SendMsg(const std::string& auth) {
    Tx(Request("MESSAGE", msg.uri, "z9hG4bK" + Hex(12), "<" + Me() + ">;tag=" + msg.tag, "<" + msg.uri + ">", msg.id,
               ++msg.cseq, auth + "Content-Type: text/plain; charset=UTF-8\r\n", msg.body));
}
inline void OnResponse(const std::string& m) {
    int code = atoi(m.c_str() + 8);
    std::string cs = Hdr(m, "CSeq"), id = Hdr(m, "Call-ID");
    uint32_t seq = atoi(cs.c_str());
    if (cs.find("REGISTER") != std::string::npos) {
        if (code == 200) {
            std::string v = Hdr(m, "Via");
            size_t p = v.find("received=");
            if (p != std::string::npos) public_ip = v.substr(p + 9, v.find_first_of(";, ", p + 9) - p - 9);
            reg_ok_at = Ms();
            registered = true;
        } else if ((code == 401 || code == 407) && !reg_auth_sent) {
            std::string a = Auth(m, code, "REGISTER", "sip:" + domain);
            if (!a.empty()) Register(a);
        } else if (code >= 300) {
            registered = false;
            std::lock_guard<std::mutex> l(req_mtx);
            status_why = "السيرفر رفض التسجيل " + std::to_string(code);
        }
    } else if (cs.find("MESSAGE") != std::string::npos) {
        if ((code == 401 || code == 407) && !msg.auth_sent) {
            msg.auth_sent = true;
            SendMsg(Auth(m, code, "MESSAGE", msg.uri));
        } else if (code >= 300) Beep();
    } else if (cs.find("INVITE") != std::string::npos && cl.outgoing && id == cl.id && seq == cl.cseq) {
        if (code < 200) { if (code >= 180 && state == kDial) state = kRingOut; return; }
        if (code == 200) {
            cl.peer_hdr = Hdr(m, "To");
            cl.my_hdr = "<" + Me() + ">;tag=" + cl.tag;
            cl.remote = UriOf(Hdr(m, "Contact"));
            if (cl.remote.empty()) cl.remote = cl.target;
            cl.routes.clear();
            for (int i = 0; i < 8; i++) {
                std::string r = Hdr(m, "Record-Route", i);
                if (r.empty()) break;
                cl.routes = "Route: " + r + "\r\n" + cl.routes;
            }
            Dialog("ACK", cl.cseq);
            if (state == kActive) return;
            if (state == kEnding || !ParseSdp(Body(m)) || !AudioStart()) {
                Dialog("BYE", ++cl.cseq);
                Finish(state == kEnding ? "" : "تعذر تشغيل صوت المكالمة");
                return;
            }
            state = kActive;
            return;
        }
        Tx("ACK " + cl.target + " SIP/2.0\r\n" + Via(cl.branch) + "Max-Forwards: 70\r\nFrom: " + Hdr(m, "From") +
           "\r\nTo: " + Hdr(m, "To") + "\r\nCall-ID: " + cl.id + "\r\nCSeq: " + std::to_string(seq) +
           " ACK\r\nContent-Length: 0\r\n\r\n");
        if ((code == 401 || code == 407) && !cl.auth_tried && state != kEnding) {
            cl.auth_tried = true;
            std::string a = Auth(m, code, "INVITE", cl.target);
            if (!a.empty()) { Invite(a); return; }
        }
        Finish(code == 486 ? "الرقم مشغول" : code == 603 ? "المكالمة اترفضت" : code == 404 ? "الحساب غير موجود"
               : code == 487 ? "" : "فشلت المكالمة " + std::to_string(code));
    }
}
inline void OnRequest(const std::string& m) {
    std::string method = m.substr(0, m.find(' ')), id = Hdr(m, "Call-ID");
    if (method == "INVITE") {
        if (state != kIdle) {
            if (id != cl.id) {
                if (id != busy_id) { busy_id = id; busy_name = NameOf(UriOf(Hdr(m, "From"))); if (busy_name.empty()) busy_name = "رقم غير معروف"; }
                Reply(m, "486 Busy Here", Hex(8));
            }
            else if (state == kActive && ParseSdp(Body(m)))          // re-INVITE من الطرف التانى
                Reply(m, "200 OK", cl.tag, Contact() + "Content-Type: application/sdp\r\n", Sdp(cl.pt));
            return;
        }
        if (!ParseSdp(Body(m))) { Reply(m, "488 Not Acceptable Here", Hex(8)); return; }
        cl.id = id;
        cl.tag = Hex(8);
        cl.invite = m;
        cl.remote = UriOf(Hdr(m, "Contact"));
        cl.my_hdr = Hdr(m, "To") + ";tag=" + cl.tag;
        cl.peer_hdr = Hdr(m, "From");
        for (int i = 0; i < 8; i++) {
            std::string r = Hdr(m, "Record-Route", i);
            if (r.empty()) break;
            cl.routes += "Route: " + r + "\r\n";
        }
        std::string name;
        for (char c : NameOf(UriOf(cl.peer_hdr)).substr(0, 40)) if ((unsigned char)c >= 32 && c != '"') name += c;
        { std::lock_guard<std::mutex> l(req_mtx); peer_name = name; }
        cl.since = Ms();
        req_answer = req_hangup = false;
        armed = false;
        state = kRingIn;
        Reply(m, "180 Ringing", cl.tag, Contact());
        Stop();
    } else if (method == "BYE") {
        Reply(m, "200 OK");
        if (id == cl.id && state != kIdle) Finish("انتهت المكالمة");
    } else if (method == "CANCEL") {
        Reply(m, "200 OK");
        if (id == cl.id && state == kRingIn) {
            Reply(cl.invite, "487 Request Terminated", cl.tag);
            std::string who;
            { std::lock_guard<std::mutex> l(req_mtx); who = peer_name; }
            Finish("فاتتك مكالمة من " + (who.empty() ? std::string("رقم غير معروف") : who));
        }
    } else if (method != "ACK") {
        Reply(m, "200 OK");
    }
}
inline void Poll() {
    int fd = -1;
    if (!tls || esp_tls_get_conn_sockfd(tls, &fd) != ESP_OK) { vTaskDelay(pdMS_TO_TICKS(100)); return; }
    if (esp_tls_get_bytes_avail(tls) <= 0) {
        fd_set set;
        FD_ZERO(&set);
        FD_SET(fd, &set);
        timeval tv = {0, 100000};
        if (select(fd + 1, &set, nullptr, nullptr, &tv) <= 0) return;
    }
    char buf[512];
    int n = esp_tls_conn_read(tls, buf, sizeof(buf));
    if (n == ESP_TLS_ERR_SSL_WANT_READ || n == ESP_TLS_ERR_SSL_WANT_WRITE) return;
    if (n <= 0) { Close(); return; }
    rx.append(buf, n);
    while (true) {
        size_t skip = rx.find_first_not_of("\r\n");
        rx.erase(0, skip == std::string::npos ? rx.size() : skip);
        size_t he = rx.find("\r\n\r\n");
        if (he == std::string::npos) break;
        int len = atoi(Hdr(rx, "Content-Length").c_str());
        if (len < 0 || len > 6000) { Close(); return; }
        if (rx.size() < he + 4 + len) break;
        std::string m = rx.substr(0, he + 4 + len);
        rx.erase(0, m.size());
        if (m.rfind("SIP/2.0 ", 0) == 0) OnResponse(m);
        else OnRequest(m);
    }
    if (rx.size() > 8000) Close();
}
// نستنى المساعد يخلص كلامه قبل ما ناخد المايك والسماعة
inline bool AssistantQuiet(int64_t& waiting_since) {
    auto& app = Application::GetInstance();
    if (Idle()) { waiting_since = 0; return true; }
    if (!waiting_since) waiting_since = Ms();
    if (Ms() - waiting_since > 3000 && app.GetDeviceState() == kDeviceStateListening) {
        app.Schedule([]() {
            auto& a = Application::GetInstance();
            if (a.GetDeviceState() == kDeviceStateListening) a.ToggleChatState();
        });
        waiting_since = Ms();
    }
    return false;
}
inline void Task(void*) {
    reg_id = Hex(16);
    reg_tag = Hex(8);
    int64_t waiting = 0;
    int rung = 0;
    int64_t listen_at = 0, idle_at = 0, said_at = 0, ended_at = 0;
    bool closing = false;
    while (true) {
        if (LocalIp().empty()) {
            if (state != kIdle) Finish("الواى فاى فصل");
            Close();
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        int64_t now = Ms();
        if (!reg_tx_at || now - reg_tx_at > (registered ? 60000 : 10000)) {
            if (Connect()) Register("");
            else reg_tx_at = Ms();
        }
        if (registered && now - reg_ok_at > 200000) registered = false;
        if (tls && now - ping_at > 25000) { ping_at = now; Tx("\r\n\r\n"); }
        Poll();

        std::string dial, to, body;
        {
            std::lock_guard<std::mutex> l(req_mtx);
            if (state == kIdle) dial = req_dial;
            to = req_msg_to; body = req_msg;
            req_msg_to.clear(); req_msg.clear();
        }
        if (!to.empty() && registered) {
            msg = Msg();
            msg.uri = to; msg.body = body; msg.id = Hex(16); msg.tag = Hex(8);
            SendMsg("");
        }
        if (req_hangup.exchange(false)) {
            { std::lock_guard<std::mutex> l(req_mtx); req_dial.clear(); }
            dial.clear();
            if (state != kIdle) Hangup();
        }
        if (!dial.empty() && registered && AssistantQuiet(waiting)) {
            { std::lock_guard<std::mutex> l(req_mtx); req_dial.clear(); }
            Stop();
            cl = Call();
            cl.outgoing = true; cl.target = dial; cl.id = Hex(16); cl.tag = Hex(8); cl.since = Ms();
            state = kDial;
            Invite("");
        }
        if (state != kRingIn) { rung = 0; listen_at = idle_at = said_at = 0; }
        // بعد المكالمة: «تم انتهاء المكالمة»
        if (call_ended.exchange(false)) ended_at = now;
        if (ended_at && (state != kIdle || Ms() - ended_at > 8000)) ended_at = 0;
        if (ended_at && Idle() && Ms() - ended_at > 500) {
            ended_at = 0;
            std::string say = "تم انتهاء المكالمة";
            if (!busy_name.empty()) say += "، وفاتتك مكالمة من " + busy_name;
            busy_name.clear();
            Say(say);
            closing = true;
            said_at = Ms();
        }
        if (closing && state == kIdle && Application::GetInstance().GetDeviceState() == kDeviceStateListening) {
            closing = false;
            CloseChat();
        }
        if (closing && (state != kIdle || Ms() - said_at > 30000)) closing = false;
        if (state == kRingIn) {
            // رد تلقائى (0 = مقفول)
            if (panel::auto_ans > 0 && now - cl.since > panel::auto_ans * 1000) req_answer = true;
            if (req_answer) {
                if (AssistantQuiet(waiting)) {
                    req_answer = false;
                    if (AudioStart()) {
                        state = kActive;
                        Reply(cl.invite, "200 OK", cl.tag, Contact() + "Content-Type: application/sdp\r\n", Sdp(cl.pt));
                    } else {
                        Reply(cl.invite, "480 Temporarily Unavailable", cl.tag);
                        Finish("تعذر تشغيل صوت المكالمة");
                    }
                }
            } else {
                // زى القديم: «قول رد أو اغلق»، استماع 4.5 ثانية من غير نداء، وتكرار لحد 5 مرات
                auto& app = Application::GetInstance();
                auto ds = app.GetDeviceState();
                if (ds == kDeviceStateListening) {
                    armed = true;
                    idle_at = 0;
                    if (!listen_at || app.IsVoiceDetected()) listen_at = now;
                    else if (now - listen_at > 4500) { listen_at = 0; CloseChat(); }
                } else if (ds == kDeviceStateIdle) {
                    listen_at = 0;
                    if (!idle_at) idle_at = now;
                    if (rung < panel::rings && now - idle_at > 2500 && (!said_at || now - said_at > panel::ring_gap * 1000)) {
                        rung++;
                        said_at = now;
                        std::string who;
                        { std::lock_guard<std::mutex> l(req_mtx); who = peer_name; }
                        Beep();                       // يبان إن فيه رنين حتى لو السيرفر مش متصل
                        Say("هناك اتصال من " + (who.empty() ? std::string("رقم غير معروف") : who) + ". قول رد أو اغلق");
                    }
                } else {
                    listen_at = idle_at = 0;
                }
            }
            if (state == kRingIn && now - cl.since > panel::ring_max * 1000) {
                Reply(cl.invite, "480 Temporarily Unavailable", cl.tag);
                Finish("فاتتك مكالمة");
            }
        } else if ((state == kDial || state == kRingOut) && Ms() - cl.since > 45000) {
            Hangup();
        } else if (state == kEnding && Ms() - cl.since > 4000) {
            Finish("");
        } else if (state == kActive && Ms() - last_rtp > 20000) {
            Hangup();                                // مفيش صوت من الطرف التانى
        } else if (state == kActive && Ms() - cl.since > 3600000) {
            Hangup();                                // حد أمان ساعة
        }
    }
}

// ---------- الأدوات ----------
inline std::string Status() {
    std::lock_guard<std::mutex> l(req_mtx);
    static const char* const names[] = {"مفيش مكالمة", "بيتصل", "بيرن عند الطرف التانى", "مكالمة واردة", "مكالمة شغالة", "بيقفل"};
    return std::string(registered ? "الحساب مسجل. " : "الحساب مش مسجل. ") + names[state] +
           (state == kRingIn ? " من " + peer_name : "") + (status_why.empty() ? "" : ". آخر حالة: " + status_why);
}
inline void Init() {
    if (cJSON* j = LoadJson("/sip.json")) {
        auto get = [j](const char* k) {
            const char* v = cJSON_GetStringValue(cJSON_GetObjectItem(j, k));
            return std::string(v ? v : "");
        };
        server = get("server"); user = get("user"); pass = get("pass");
        domain = get("domain");
        cJSON_Delete(j);
    }
    if (server.empty()) server = "sip.linphone.org";
    if (domain.empty()) domain = server;

    AddGuarded("self.call.dial", "مكالمة إنترنت لجهة اتصال بالاسم، أو لاسم حساب SIP. بعدها متتكلمش كتير.",
        PropertyList({Property("name", kPropertyTypeString)}), [](const PropertyList& p) -> ReturnValue {
            if (!registered) return std::string("فشل: حساب المكالمات مش مسجل");
            if (state != kIdle) return std::string("فيه مكالمة شغالة");
            std::string n = p["name"].value<std::string>(), uri = Lookup(n);
            if (uri.empty() && (n.find('@') != std::string::npos || n.rfind("sip:", 0) == 0)) uri = ToUri(n);
            if (uri.empty()) return std::string("الاسم مش موجود فى جهات الاتصال");
            std::lock_guard<std::mutex> l(req_mtx);
            req_dial = uri;
            status_why.clear();
            return std::string("هتصل دلوقتى. قول كلمة واحدة: حاضر");
        });
    AddGuarded("self.call.answer", "الرد على المكالمة الواردة. المستخدم قال: رد، أيوه، تمام، ماشى، الو.", PropertyList(),
        [](const PropertyList&) -> ReturnValue {
            if (state != kRingIn) return std::string("مفيش مكالمة واردة");
            req_answer = true;
            return std::string("هرد. قول كلمة واحدة: حاضر");
        });
    AddGuarded("self.call.hangup", "رفض المكالمة الواردة. المستخدم قال: اغلق، اقفل، ارفض، لا.", PropertyList(),
        [](const PropertyList&) -> ReturnValue { req_hangup = true; return true; });
    AddGuarded("self.call.status", "حالة حساب المكالمات وآخر مكالمة.", PropertyList(),
        [](const PropertyList&) -> ReturnValue { return Status(); });
    AddGuarded("self.call.message", "رسالة نصية على Linphone (SIP) لجهة اتصال.",
        PropertyList({Property("name", kPropertyTypeString), Property("text", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue {
            if (!registered) return std::string("فشل: حساب المكالمات مش مسجل");
            std::string uri = Lookup(p["name"].value<std::string>());
            if (uri.empty()) return std::string("الاسم مش موجود فى جهات الاتصال");
            std::lock_guard<std::mutex> l(req_mtx);
            req_msg_to = uri;
            req_msg = p["text"].value<std::string>().substr(0, 1000);
            return std::string("الرسالة بتتبعت، لو فشلت هتسمع تنبيه");
        });

    if (!user.empty() && !pass.empty())
        xTaskCreateWithCaps(Task, "sip", 16384, nullptr, 5, nullptr, MALLOC_CAP_SPIRAM);
}

// زرار BOOT: ضغطة ترد أو تقفل، ضغطتين ترفض
inline bool Click() {
    int s = state;
    if (s == kIdle) return false;
    if (s == kRingIn) req_answer = true;
    else req_hangup = true;
    return true;
}

}  // namespace sip
}  // namespace panel
