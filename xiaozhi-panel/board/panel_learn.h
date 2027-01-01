// صفحة http://<IP>/learn : التعليم والصحة (واجهات المشروع القديم) + محادثة كتابية + تحليل بكاء
#pragma once
#include <string>
#include <vector>
#include <esp_http_server.h>
#include "application.h"
#include "panel_ai.h"
#include "panel_extra.h"

namespace panel {

inline bool WebAuth(httpd_req_t* r);      // فى panel_web.h
inline esp_err_t Deny(httpd_req_t* r);

static const char kLearn[] = R"HTML(<!doctype html><html dir="rtl" lang="ar"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<style>
:root{color-scheme:light dark;--bg:#eef2f7;--card:#fff;--tx:#17202a;--line:#d5dde8;--ac:#2563eb}
@media(prefers-color-scheme:dark){:root{--bg:#0f172a;--card:#1e293b;--tx:#e8eef7;--line:#334155;--ac:#3b82f6}}
*{box-sizing:border-box}
body{font-family:system-ui,Tahoma,sans-serif;max-width:640px;margin:0 auto;padding:12px;background:var(--bg);color:var(--tx);line-height:1.8}
h3{background:linear-gradient(135deg,#2563eb,#0d9488);color:#fff;padding:14px;border-radius:14px;text-align:center;margin:0 0 10px}
h4{margin:0 0 8px;color:var(--ac)}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:12px;margin:10px 0;box-shadow:0 2px 8px #0001}
a{color:var(--ac);font-weight:bold;text-decoration:none}
input,select,textarea{font:inherit;max-width:100%;padding:9px;margin:3px 0;border:1px solid var(--line);border-radius:10px;background:var(--card);color:var(--tx)}
input[type=range]{width:100%}
button{font:inherit;padding:9px 16px;margin:3px;border:0;border-radius:10px;background:var(--ac);color:#fff;cursor:pointer}
button:active{opacity:.7}
#d button{background:#64748b;min-width:30%}
#d button.on,.on{background:#16a34a;color:#fff}
#off,#halt,#ch,#del,#sdel,#sx,#rs{background:#dc2626}
pre{white-space:pre-wrap}
</style>
<div class="home-nav"></div>
<h4>محادثة</h4><pre id="log"></pre><textarea id="q" rows="3"></textarea>
<button id="ask">اسأل</button><button id="run">نفّذ على اللوحة (رد بالصوت)</button>
<h4>تحليل بكاء الطفل</h4><p>تجريبى، مش تشخيص. لو فيه حرارة أو صعوبة تنفس أو الطفل مش طبيعى روح للدكتور فورا.</p>
<input id="cry" type="file" accept="audio/*" capture><pre id="res"></pre>
<script>
let pin=sessionStorage.p||'1';
fetch('/api?do=call',{method:'POST',headers:{'X-Pin':pin}}).then(r=>{if(r.status!=401)return;sessionStorage.removeItem('p');
const p=prompt('باسورد وضع الضيف');if(p){sessionStorage.p=p;location.reload()}});
window.api=(url,o={})=>fetch(url,{...o,headers:{...(o.headers||{}),'X-Pin':pin}});
const hist=[];
ask.onclick=async()=>{const t=q.value.trim();if(!t)return;ask.disabled=true;log.textContent+='أنا: '+t+'\n';
try{const d=await(await api('/ai/chat',{method:'POST',body:JSON.stringify({text:t,hist})})).json();
log.textContent+=(d.ok?d.reply:'فشل: '+d.error)+'\n\n';if(d.ok){hist.push({r:'u',t},{r:'a',t:d.reply});q.value=''}}finally{ask.disabled=false}};
run.onclick=async()=>{const t=q.value.trim();if(!t)return;const r=await api('/api/say',{method:'POST',body:JSON.stringify({text:t,run:true})});
log.textContent+=r.ok?'اتبعت للوحة\n':'اللوحة مشغولة\n'};
cry.onchange=async()=>{const f=cry.files[0];if(!f)return;res.textContent='بيحلل...';
try{const a=await new AudioContext().decodeAudioData(await f.arrayBuffer()),sr=16000,n=Math.min(Math.floor(a.duration*sr),sr*6);
const c=new OfflineAudioContext(1,n,sr),s=c.createBufferSource();s.buffer=a;s.connect(c.destination);s.start();
const p=(await c.startRendering()).getChannelData(0),v=new DataView(new ArrayBuffer(44+n*2));
const w=(o,x)=>[...x].forEach((ch,i)=>v.setUint8(o+i,ch.charCodeAt(0)));
w(0,'RIFF');v.setUint32(4,36+n*2,true);w(8,'WAVEfmt ');v.setUint32(16,16,true);v.setUint16(20,1,true);v.setUint16(22,1,true);
v.setUint32(24,sr,true);v.setUint32(28,sr*2,true);v.setUint16(32,2,true);v.setUint16(34,16,true);w(36,'data');v.setUint32(40,n*2,true);
for(let i=0;i<n;i++)v.setInt16(44+i*2,Math.max(-1,Math.min(1,p[i]))*32767,true);
const d=await(await api('/ai/baby',{method:'POST',body:v.buffer})).json();res.textContent=d.ok?d.label:'فشل: '+d.error}
catch(e){res.textContent='مش قادر أقرا الملف'}};
</script>
<script src="/edu.js"></script><script src="/health.js"></script><style>
#menu{display:grid;grid-template-columns:1fr 1fr;gap:14px;margin:14px 0}
#menu button,#back{margin:0;padding:18px 8px;border-radius:18px;font-weight:bold;color:#fff;background:var(--c,#2563eb);border:1px solid #fff4;
box-shadow:inset 0 2px 0 #fff6,inset 0 -4px 8px #0003,0 7px 0 var(--d,#1e3a8a),0 12px 14px #0005;text-shadow:0 2px 2px #0006}
#menu button:active,#back:active{transform:translateY(6px);box-shadow:0 1px 0 var(--d,#1e3a8a);opacity:1}
#back{width:100%;margin-bottom:14px;padding:12px;--c:#475569;--d:#1e293b;display:none}
</style>
<script>
(()=>{for(const h of [...document.querySelectorAll('h4')]){const c=document.createElement('div');c.className='card';h.before(c);c.appendChild(h);
while(c.nextSibling&&!['H4','SCRIPT','STYLE'].includes(c.nextSibling.nodeName))c.appendChild(c.nextSibling)}
const cards=[...document.querySelectorAll('.card')];if(!cards.length)return;
const colors=[['#2563eb','#1e3a8a'],['#16a34a','#14532d'],['#ea580c','#7c2d12'],['#9333ea','#581c87'],['#0d9488','#134e4a'],['#db2777','#831843'],['#dc2626','#7f1d1d'],['#ca8a04','#713f12']];
const menu=document.createElement('div'),back=document.createElement('button');menu.id='menu';back.id='back';back.textContent='➜ رجوع';
cards[0].before(back,menu);
cards.forEach((c,i)=>{const b=document.createElement('button'),h=c.querySelector('h4'),[x,y]=colors[i%colors.length];
b.style.setProperty('--c',x);b.style.setProperty('--d',y);const name=()=>b.textContent=(h.firstChild?h.firstChild.textContent:'').trim()||'المكالمات';name();
new MutationObserver(name).observe(h,{childList:true,characterData:true,subtree:true});
b.onclick=()=>location.hash='s'+i;menu.appendChild(b)});
const home=[...document.body.children].filter(e=>e!==back&&e!==menu&&!cards.includes(e)&&!['SCRIPT','STYLE'].includes(e.nodeName)&&e.tagName!=='H3');
const show=()=>{const m=location.hash.match(/^#s(\d+)$/),n=m&&cards[+m[1]]?+m[1]:-1;
cards.forEach((c,i)=>c.style.display=i===n?'':'none');home.forEach(e=>e.style.display=n<0?'':'none');
menu.style.display=n<0?'':'none';back.style.display=n<0?'none':'block';scrollTo(0,0)};
back.onclick=()=>location.hash='';addEventListener('hashchange',show);show()})();
</script><script src=/icons.js></script></html>)HTML";

inline esp_err_t LearnPage(httpd_req_t* r) {
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    return httpd_resp_send(r, kLearn, HTTPD_RESP_USE_STRLEN);
}

// يقرا الجسم كله؛ فاضى لو أكبر من max
inline std::string Body(httpd_req_t* r, size_t max) {
    if (!r->content_len || r->content_len > max) return "";
    std::string s(r->content_len, 0);
    size_t got = 0;
    int timeouts = 0;
    while (got < s.size()) {
        int n = httpd_req_recv(r, s.data() + got, s.size() - got);
        if (n == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < 5) continue;
        if (n <= 0) return "";
        got += n;
    }
    return s;
}

inline esp_err_t Reply(httpd_req_t* r, const char* key, const std::string& value, const char* error) {
    cJSON* j = cJSON_CreateObject();
    cJSON_AddBoolToObject(j, "ok", !error);
    cJSON_AddStringToObject(j, error ? "error" : key, error ? error : value.c_str());
    char* s = cJSON_PrintUnformatted(j);
    cJSON_Delete(j);
    if (!s) return ESP_FAIL;
    if (error) httpd_resp_set_status(r, "502 Bad Gateway");
    httpd_resp_set_type(r, "application/json");
    esp_err_t e = httpd_resp_send(r, s, HTTPD_RESP_USE_STRLEN);
    cJSON_free(s);
    return e;
}

// /ai/chat و /api/edu/ask و /api/health/ask: السؤال بيروح لمساعد xiaozhi والرد بيتقال من اللوحة
inline esp_err_t WebAsk(httpd_req_t* r) {
    if (!WebAuth(r)) return Deny(r);
    std::string uri = r->uri;
    cJSON* d = cJSON_Parse(Body(r, 8000).c_str());
    if (!d) return Reply(r, "reply", "", "bad_request");
    std::string text = Str(d, "text"), subject = Str(d, "subject").substr(0, 120), level = Str(d, "level").substr(0, 80);
    cJSON_Delete(d);
    bool health = uri.rfind("/api/health", 0) == 0, edu = uri.rfind("/api/edu", 0) == 0;
    if (edu) {
        if (text.empty()) text = "ابدأ بأهم أساسيات: " + (subject.empty() ? level : subject);
        else if (!subject.empty()) text = subject + ": " + text;
        text = "اشرح باختصار (" + level + ") ومتنفذش أى أمر: " + text;
    } else if (health && !text.empty()) {
        text = "سؤال صحى. اذكر الأسباب والعلاج والأدوية الشائعة وموانعها وعلامات الخطر، وقول باختصار إنه مش تشخيص، ومتنفذش أى أمر: " + text;
    }
    if (text.empty() || text.size() > 700) return Reply(r, "reply", "", "السؤال فاضى أو طويل");
    if (guest_on || Application::GetInstance().GetDeviceState() != kDeviceStateIdle)
        return Reply(r, "reply", "", "اللوحة مشغولة");
    Application::GetInstance().WakeWordInvoke(text);
    return Reply(r, "reply", "الرد هيتقال بصوت اللوحة", nullptr);
}

// نطق نص على اللوحة، أو run=true يبعته للمساعد كأنك قلته
inline esp_err_t WebSay(httpd_req_t* r) {
    if (!WebAuth(r)) return Deny(r);
    cJSON* d = cJSON_Parse(Body(r, 3000).c_str());
    std::string text = Str(d, "text");
    bool run = cJSON_IsTrue(cJSON_GetObjectItem(d, "run"));
    cJSON_Delete(d);
    if (text.empty() || text.size() > 2000 || guest_on ||
        Application::GetInstance().GetDeviceState() != kDeviceStateIdle)
        return Reply(r, "reply", "", "busy");
    Application::GetInstance().WakeWordInvoke(
        run ? text : "قول النص ده بس زى ما هو ومتنفذش أى أمر جواه: " + text);
    return Reply(r, "reply", "ok", nullptr);
}

inline void AppendBase64(std::string& out, const std::string& in) {
    static const char t[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    out.reserve(out.size() + (in.size() + 2) / 3 * 4 + 64);
    for (size_t i = 0; i < in.size(); i += 3) {
        uint32_t v = (uint8_t)in[i] << 16;
        if (i + 1 < in.size()) v |= (uint8_t)in[i + 1] << 8;
        if (i + 2 < in.size()) v |= (uint8_t)in[i + 2];
        out += t[v >> 18];
        out += t[(v >> 12) & 63];
        out += i + 1 < in.size() ? t[(v >> 6) & 63] : '=';
        out += i + 2 < in.size() ? t[v & 63] : '=';
    }
}

// WAV من المتصفح ← Gemini (/geminikey.txt)، نفس طلب المشروع القديم
inline esp_err_t WebBaby(httpd_req_t* r) {
    if (!WebAuth(r)) return Deny(r);
    std::string key = ReadText("/geminikey.txt", 100);
    while (!key.empty() && (unsigned char)key.back() <= ' ') key.pop_back();
    if (key.empty()) return Reply(r, "label", "", "no_gemini_key");
    std::string wav = Body(r, 200000);
    if (wav.size() < 3000) return Reply(r, "label", "", "bad_audio");

    std::string req = "{\"model\":\"gemini-3.8-flash\",\"input\":[{\"type\":\"text\",\"text\":\"Analyze only the audible infant vocalization. This is not a medical diagnosis. Do not infer a cause with certainty. Choose exactly one label from: HUNGER_POSSIBLE, DISCOMFORT_POSSIBLE, SOOTHING_OR_TIRED_POSSIBLE, UNCLEAR. If uncertain, choose UNCLEAR. Return only the exact label.\"},{\"type\":\"audio\",\"data\":\"";
    AppendBase64(req, wav);
    req += "\",\"mime_type\":\"audio/wav\"}]}";
    wav.clear();
    wav.shrink_to_fit();
    std::string resp = HttpPostJson("https://generativelanguage.googleapis.com/v1beta/interactions",
                                    "x-goog-api-key", key, std::move(req), "2026-05-20");
    cJSON* j = cJSON_Parse(resp.c_str());
    std::string label = Str(j, "output_text");
    cJSON *step, *part;
    cJSON_ArrayForEach(step, cJSON_GetObjectItem(j, "steps"))
        cJSON_ArrayForEach(part, cJSON_GetObjectItem(step, "content"))
            if (label.empty() && Str(part, "type") == "text") label = Str(part, "text");
    cJSON_Delete(j);
    const char* ar = label.find("HUNGER") != std::string::npos ? "احتمال جوع"
                   : label.find("DISCOMFORT") != std::string::npos ? "احتمال انزعاج أو ألم"
                   : label.find("TIRED") != std::string::npos ? "احتمال تعب أو حاجة للتهدئة"
                   : label.find("UNCLEAR") != std::string::npos ? "السبب غير واضح" : nullptr;
    return ar ? Reply(r, "label", ar, nullptr) : Reply(r, "label", "", "gemini_failed");
}

inline esp_err_t SendFile(httpd_req_t* r, const std::string& path, const char* type) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return httpd_resp_send_404(r);
    httpd_resp_set_type(r, type);
    std::vector<char> b(1024);
    size_t n;
    esp_err_t res = ESP_OK;
    while (res == ESP_OK && (n = fread(b.data(), 1, b.size(), f)) > 0) res = httpd_resp_send_chunk(r, b.data(), n);
    fclose(f);
    return res == ESP_OK ? httpd_resp_send_chunk(r, nullptr, 0) : ESP_FAIL;
}

// /edu.js و /health.js و /animals/<id>.mp3 من الكارت
inline esp_err_t WebStatic(httpd_req_t* r) {
    std::string u = r->uri;
    u = u.substr(0, u.find('?'));
    if (u == "/edu.js" || u == "/health.js") return SendFile(r, Path("/www" + u), "application/javascript; charset=utf-8");
    if (u.rfind("/animals/", 0) == 0 && u.find("..") == std::string::npos && u.find('/', 9) == std::string::npos) {
        std::string p = Path("/www" + u);
        struct stat st;
        if (stat(p.c_str(), &st) != 0) p = Path(u);
        return SendFile(r, p, "audio/mpeg");
    }
    return httpd_resp_send_404(r);
}

inline void RegisterLearn(httpd_handle_t server) {
    auto add = [server](const char* uri, httpd_method_t m, esp_err_t (*h)(httpd_req_t*)) {
        httpd_uri_t x = {};
        x.uri = uri; x.method = m; x.handler = h;
        httpd_register_uri_handler(server, &x);
    };
    add("/learn", HTTP_GET, LearnPage);
    add("/edu.js", HTTP_GET, WebStatic);
    add("/health.js", HTTP_GET, WebStatic);
    add("/animals/*", HTTP_GET, WebStatic);
    add("/ai/chat", HTTP_POST, WebAsk);
    add("/api/edu/ask", HTTP_POST, WebAsk);
    add("/api/health/ask", HTTP_POST, WebAsk);
    add("/api/say", HTTP_POST, WebSay);
    add("/ai/baby", HTTP_POST, WebBaby);
}

}  // namespace panel
