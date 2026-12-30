// صفحة /manage: مفاتيح الخدمات، اختبار وتسجيل المايك، إدارة الذاكرة والتذكيرات
// بيتعمل له include من جوه namespace panel فى panel_web.h
static const char kManage[] = R"HTML(<!doctype html><html dir="rtl" lang="ar"><meta charset="utf-8">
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
<a href="/">رجوع</a> <b id="st"></b>
<h4>مفاتيح الخدمات</h4><div id="keys"></div>
<h4>المايك</h4>
<label>تكبير المايك ٪ <input id="g" type="number" min="50" max="400" value="100"></label><button id="gs">حفظ</button><br>
<label>مدة الاختبار <select id="ts"><option>3<option selected>5<option>10</select> ثانية</label><button id="tb">اختبار المايك</button>
<div id="lv"></div><audio id="au" controls></audio><br>
<input id="rc" placeholder="عنوان تسجيل جديد على الكارت" maxlength="40"><button id="r1">ابدأ التسجيل</button><button id="r0">إيقاف وحفظ</button>
<h4>ذاكرة جديدة</h4><input id="me" placeholder="معلومة تتفكر" maxlength="60"><button id="mb">حفظ</button>
<h4>تذكير جديد</h4><input id="rt" placeholder="التذكير" maxlength="60"><input id="ra" type="datetime-local"><select id="rp"></select><button id="rb">إضافة</button>
<h4>المحفوظات <button id="rf">تحديث</button></h4><div id="ls"></div>
<h4>المواعيد المجدولة</h4><pre id="sc"></pre><input id="si" type="number" placeholder="رقم الموعد"><button id="sd">إلغاء الموعد</button>
<script>
const pin=sessionStorage.p||'1';
fetch('/api?do=call',{method:'POST',headers:{'X-Pin':pin}}).then(r=>{if(r.status!=401)return;sessionStorage.removeItem('p');
const p=prompt('باسورد وضع الضيف');if(p){sessionStorage.p=p;location.reload()}});
const call=async o=>{const r=await fetch('/m',{method:'POST',headers:{'X-Pin':pin},body:JSON.stringify(o)});
if(r.status==401){sessionStorage.removeItem('p');st.textContent='محتاج باسورد الضيف، حدّث الصفحة';throw 0}
if(!r.ok){st.textContent='حصل خطأ';throw 0}return r};
const run=async o=>{const j=await(await call(o)).json();st.textContent=j.msg||(j.ok?'تم':'فشل');return j};
const el=(t,p,txt)=>{const e=document.createElement(t);if(txt)e.textContent=txt;p.appendChild(e);return e};
const REP=[[0,'مرة واحدة'],[3600,'كل ساعة'],[21600,'كل 6 ساعات'],[43200,'كل 12 ساعة'],[86400,'كل يوم'],[604800,'كل أسبوع']];
const fill=(s,v)=>{s.textContent='';const a=REP.some(x=>x[0]==v)?REP:REP.concat([[v,'كل '+v+' ثانية']]);a.forEach(x=>{const o=el('option',s,x[1]);o.value=x[0]});s.value=v};
fill(rp,0);
const KEYS=[['tavily','مفتاح Tavily (البحث)'],['geminikey','مفتاح Gemini (بكاء الطفل)'],
['smtp','الإيميل',['user','pass']],['sip','المكالمات SIP',['user','pass','server']],['micsecret','سر مايك الموبايل']];
async function keys(){const s=await(await call({a:'keys'})).json();document.getElementById('keys').textContent='';
KEYS.forEach(([k,n,f])=>{const d=el('div',document.getElementById('keys'));d.className='c';el('div',d,n+(s[k]?' ✓ محفوظ':' — غير محفوظ'));
const ins=(f||['']).map(x=>{const i=el('input',d);i.dir='ltr';i.placeholder=x;if(i.tagName=='INPUT'&&(x=='key'||x=='pass'||!x))i.type='password';return i});
el('button',d,'حفظ').onclick=async()=>{let v=ins[0].value.trim();if(f){const o={};f.forEach((x,n)=>{if(ins[n].value.trim())o[x]=ins[n].value.trim()});v=JSON.stringify(o)}
if(!v||v=='{}')return;if((await run({a:'set',k:k,v:v})).ok)keys()};
if(s[k])el('button',d,'مسح').onclick=async()=>{if(confirm('مسح '+n+'؟')){await run({a:'drop',k:k});keys()}}})}
async function list(){const s=await(await call({a:'list'})).json();ls.textContent='';sc.textContent=s.sched;
const names=['تذكير / منبه','تسجيل','ملاحظة','ذاكرة'];
s.items.forEach(it=>{const d=el('div',ls);d.className='c';el('div',d,'#'+it.i+' '+names[it.k]+(it.done?' (خلص)':''));
const t=el('input',d);t.value=it.t;t.style.width='100%';let at,rp2;
if(it.k==0){at=el('input',d);at.type='datetime-local';at.value=it.at;rp2=el('select',d);fill(rp2,it.p)}
el('button',d,'حفظ التعديل').onclick=async()=>{const o={a:'edit',id:it.i,t:t.value.trim()};
if(at&&(at.value!=it.at||rp2.value!=it.p)){o.at=at.value;o.rep=+rp2.value}await run(o);list()};
el('button',d,'مسح').onclick=async()=>{if(confirm('مسح رقم '+it.i+'؟')){await run({a:'del',id:it.i});list()}};
if(it.k==1)el('button',d,'سماع هنا').onclick=async()=>{au.src=URL.createObjectURL(await(await call({a:'file',id:it.i})).blob());au.play()};
if(it.k==2)el('button',d,'قراءة').onclick=async()=>el('pre',d,await(await call({a:'file',id:it.i})).text())})}
tb.onclick=async()=>{tb.disabled=true;st.textContent='اتكلم دلوقتى...';try{const r=await call({a:'mictest',s:+ts.value});
const p=+r.headers.get('X-Peak');lv.textContent='أعلى مستوى: '+p+'% — '+(p<5?'واطى جدا، راجع التوصيل أو زوّد التكبير':p>95?'عالى جدا، قلل التكبير':'كويس');
au.src=URL.createObjectURL(await r.blob());st.textContent='تم';au.play()}finally{tb.disabled=false}};
gs.onclick=()=>run({a:'set',k:'mic',v:JSON.stringify({percent:+g.value})});
r1.onclick=()=>run({a:'rec',t:rc.value.trim()});r0.onclick=async()=>{await run({a:'recstop'});setTimeout(list,2000)};
mb.onclick=async()=>{if(me.value.trim()){await run({a:'mem',t:me.value.trim()});me.value='';list()}};
rb.onclick=async()=>{if(rt.value.trim()&&ra.value){await run({a:'add',t:rt.value.trim(),at:ra.value,rep:+rp.value});rt.value='';list()}};
sd.onclick=async()=>{if(si.value){await run({a:'sdel',id:+si.value});list()}};rf.onclick=list;
keys().then(list);
</script><style>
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

inline esp_err_t ManagePage(httpd_req_t* r) {
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    return httpd_resp_send(r, kManage, HTTPD_RESP_USE_STRLEN);
}

inline esp_err_t SendJson(httpd_req_t* r, cJSON* o) {
    char* s = cJSON_PrintUnformatted(o);
    cJSON_Delete(o);
    if (!s) return ESP_FAIL;
    httpd_resp_set_type(r, "application/json");
    esp_err_t e = httpd_resp_send(r, s, HTTPD_RESP_USE_STRLEN);
    cJSON_free(s);
    return e;
}

inline void WavHeader(uint8_t* h, uint32_t data) {
    const uint32_t rate = AUDIO_INPUT_SAMPLE_RATE;
    memcpy(h, "RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x01\0\0\0\0\0\0\0\0\0\x02\0\x10\0" "data\0\0\0\0", 44);
    auto put = [h](int at, uint32_t v) { for (int i = 0; i < 4; i++) h[at + i] = v >> (8 * i); };
    put(4, data + 36); put(24, rate); put(28, rate * 2); put(40, data);
}

// بيسجل من مايك اللوحة فى الذاكرة ويبعته للمتصفح، من غير كتابة على الكارت
inline esp_err_t MicTest(httpd_req_t* r, int secs) {
    if (secs < 1 || secs > 10 || rec_state) return ESP_FAIL;
    size_t cap = (size_t)secs * AUDIO_INPUT_SAMPLE_RATE;
    int16_t* buf = (int16_t*)heap_caps_malloc(cap * 2, MALLOC_CAP_SPIRAM);
    if (!buf) return ESP_FAIL;
    { std::lock_guard<std::mutex> l(rec_mtx); test_buf = buf; test_cap = cap; test_len = 0; test_on = true; }
    for (int i = 0; i < secs * 10 + 10; i++) {
        vTaskDelay(pdMS_TO_TICKS(100));
        std::lock_guard<std::mutex> l(rec_mtx);
        if (test_len >= test_cap) break;
    }
    size_t len;
    { std::lock_guard<std::mutex> l(rec_mtx); len = test_len; test_on = false; test_buf = nullptr; test_cap = test_len = 0; }
    int peak = 0;
    for (size_t i = 0; i < len; i++) { int v = buf[i] < 0 ? -(int)buf[i] : buf[i]; if (v > peak) peak = v; }
    char pk[8];
    snprintf(pk, sizeof(pk), "%d", peak * 100 / 32768);
    uint8_t h[44];
    WavHeader(h, len * 2);
    httpd_resp_set_type(r, "audio/wav");
    httpd_resp_set_hdr(r, "X-Peak", pk);
    esp_err_t e = httpd_resp_send_chunk(r, (const char*)h, 44);
    if (e == ESP_OK && len) e = httpd_resp_send_chunk(r, (const char*)buf, len * 2);
    if (e == ESP_OK) e = httpd_resp_send_chunk(r, nullptr, 0);
    heap_caps_free(buf);
    return e;
}

inline esp_err_t SendFile(httpd_req_t* r, int id) {
    int kind = -1;
    {
        std::lock_guard<std::recursive_mutex> l(rem_mtx);
        cJSON* o;
        cJSON_ArrayForEach(o, Items()) if ((int)Num(o, "i") == id) kind = (int)Num(o, "k");
    }
    if (kind != 1 && kind != 2) return ESP_FAIL;
    std::string p = std::string("/rec/") + (kind == 1 ? "m" : "n") + std::to_string(id) + (kind == 1 ? ".wav" : ".txt");
    FILE* f = fopen(Path(p).c_str(), "rb");
    if (!f) return ESP_FAIL;
    httpd_resp_set_type(r, kind == 1 ? "audio/wav" : "text/plain; charset=utf-8");
    std::vector<char> b(2048);
    size_t n;
    esp_err_t e = ESP_OK;
    while (e == ESP_OK && (n = fread(b.data(), 1, b.size(), f)) > 0) e = httpd_resp_send_chunk(r, b.data(), n);
    fclose(f);
    if (e == ESP_OK) e = httpd_resp_send_chunk(r, nullptr, 0);
    return e;
}

inline int64_t ParseAt(const std::string& at) {
    struct tm tm = {};
    if (sscanf(at.c_str(), "%d-%d-%dT%d:%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour, &tm.tm_min) != 5) return 0;
    tm.tm_year -= 1900; tm.tm_mon -= 1; tm.tm_isdst = -1;
    return mktime(&tm);
}

inline bool EditItem(cJSON* j) {
    std::lock_guard<std::recursive_mutex> l(rem_mtx);
    int id = (int)Num(j, "id");
    std::string t = Cut(Str(j, "t"));
    if (!sd_ok || t.empty()) return false;
    cJSON* o;
    cJSON_ArrayForEach(o, Items()) {
        if ((int)Num(o, "i") != id) continue;
        cJSON_ReplaceItemInObject(o, "t", cJSON_CreateString(t.c_str()));
        if (!Str(j, "at").empty() && (int)Num(o, "k") == 0) {
            int64_t due = ParseAt(Str(j, "at"));
            double rep = Num(j, "rep");
            if (!due || rep < 0 || (!rep && due <= Now())) return false;
            if (rep != Num(o, "p")) {          // التكرار اتغير: نشيل أيام الأسبوع ونهاية الكورس
                cJSON_DeleteItemFromObject(o, "w");
                cJSON_DeleteItemFromObject(o, "e");
            }
            SetNum(o, "d", (double)due);
            SetNum(o, "p", rep);
            SetNum(o, "s", 0);
        }
        return SaveJson("/reminders.json", rem_doc);
    }
    return false;
}

inline esp_err_t ManageApi(httpd_req_t* r) {
    if (!WebAuth(r)) return Deny(r);
    if (r->content_len == 0 || r->content_len > 4000) return ESP_FAIL;
    std::vector<char> body(r->content_len + 1, 0);
    size_t got = 0;
    while (got < r->content_len) {
        int n = httpd_req_recv(r, body.data() + got, r->content_len - got);
        if (n <= 0) return ESP_FAIL;
        got += n;
    }
    cJSON* j = cJSON_Parse(body.data());
    if (!j) return ESP_FAIL;
    std::string a = Str(j, "a");
    int id = (int)Num(j, "id");
    cJSON* out = cJSON_CreateObject();
    bool ok = false;
    std::string msg;

    if (a == "mictest" || a == "file") {
        int secs = (int)Num(j, "s");
        cJSON_Delete(j);
        cJSON_Delete(out);
        return a == "file" ? SendFile(r, id) : MicTest(r, secs);
    }
    if (a == "keys") {          // بنقول محفوظ ولا لأ بس، المفتاح نفسه ما بيخرجش
        for (const char* k : {"tavily", "geminikey", "smtp", "sip", "micsecret"}) {
            struct stat st;
            std::string file = std::string("/") + k + (IsJsonSetting(k) ? ".json" : ".txt");
            cJSON_AddBoolToObject(out, k, sd_ok && stat(Path(file).c_str(), &st) == 0);
        }
        cJSON_Delete(j);
        return SendJson(r, out);
    }
    if (a == "list") {
        cJSON* arr = cJSON_AddArrayToObject(out, "items");
        {
            std::lock_guard<std::recursive_mutex> l(rem_mtx);
            cJSON* o;
            cJSON_ArrayForEach(o, Items()) {
                cJSON* it = cJSON_CreateObject();
                SetNum(it, "i", Num(o, "i"));
                SetNum(it, "k", Num(o, "k"));
                SetNum(it, "p", Num(o, "p"));
                cJSON_AddStringToObject(it, "t", Str(o, "t").c_str());
                std::string at = Num(o, "d") > 0 ? Fmt((int64_t)Num(o, "d")) : "";
                if (at.size() > 10) at[10] = 'T';
                cJSON_AddStringToObject(it, "at", at.c_str());
                cJSON_AddBoolToObject(it, "done", (int)Num(o, "k") == 0 && (int)Num(o, "s") != 0 && !Num(o, "p"));
                cJSON_AddItemToArray(arr, it);
            }
        }
        cJSON_AddStringToObject(out, "sched", SchedList().c_str());
        cJSON_Delete(j);
        return SendJson(r, out);
    }
    if (a == "set") ok = SaveSetting(Str(j, "k"), Str(j, "v"), msg);
    else if (a == "drop") ok = DropSetting(Str(j, "k"), msg);
    else if (a == "rec") { msg = RecStart(Str(j, "t").empty() ? "تسجيل" : Str(j, "t"), 60); ok = rec_state != 0; if (ok) msg = "اتكلم بعد الرنة (لحد دقيقة)"; }
    else if (a == "recstop") { rec_stop = true; ok = true; }
    else if (a == "mem") ok = !Str(j, "t").empty() && AddItem(3, 0, Str(j, "t"), false, 0) != 0;
    else if (a == "add") {
        int64_t due = ParseAt(Str(j, "at"));
        double rep = Num(j, "rep");
        if (due <= Now() || rep < 0) msg = "اختار ميعاد لسه ما جاش";
        else ok = !Str(j, "t").empty() && AddItem(0, due, Str(j, "t"), false, (uint32_t)rep) != 0;
    }
    else if (a == "edit") ok = EditItem(j);
    else if (a == "del") ok = Delete(id);
    else if (a == "sdel") ok = SchedDelete(id);
    cJSON_AddBoolToObject(out, "ok", ok);
    if (!msg.empty()) cJSON_AddStringToObject(out, "msg", msg.c_str());
    cJSON_Delete(j);
    return SendJson(r, out);
}

inline void RegisterManage(httpd_handle_t server) {
    httpd_uri_t page = {};
    page.uri = "/manage"; page.method = HTTP_GET; page.handler = ManagePage;
    httpd_register_uri_handler(server, &page);
    httpd_uri_t api = {};
    api.uri = "/m"; api.method = HTTP_POST; api.handler = ManageApi;
    httpd_register_uri_handler(server, &api);
}
