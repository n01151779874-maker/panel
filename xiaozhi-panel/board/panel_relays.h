// صفحة الريلايات والمخارج (زى السوفت القديم): /relays
#pragma once

namespace panel {

static const char RELAYS_HTML[] = R"HTML(<!doctype html><html dir=rtl lang=ar><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>الريلايات والمخارج</title>
<style>body{margin:0;padding:12px;background:#0f172a;color:#e2e8f0;font:16px system-ui,Tahoma}a{color:#60a5fa}.hint{color:#94a3b8;margin:8px 0}
.c{background:#1e293b;border:2px solid #1e293b;border-radius:14px;padding:10px;margin:8px 0;display:grid;grid-template-columns:28px 1fr auto;gap:8px;align-items:center}.s{background:#3b2a0a;border-color:#f59e0b}.w{grid-column:2/4;color:#fcd34d}
input,select{font:inherit;padding:9px;border-radius:10px;border:1px solid #334155;background:#0f172a;color:#e2e8f0;min-width:0}
button{font:inherit;padding:10px;border:0;border-radius:10px;color:#fff;background:#2563eb}.t{background:#64748b}.t.on{background:#16a34a}.big{width:100%;margin-top:8px}</style>
<a href="/">→ الرئيسية</a><h3>🔌 الريلايات</h3><div class=hint>اكتب اسم كل ريلاى واختار رجل GPIO. اللون البرتقالى (11–15) بيحس بمفتاح الحيطة ويعكس الريلاى. الأرجل 43 و44 و19 و20 مشتركة مع السيريال وUSB.</div>
<div id=g></div><button class=big onclick="save()">💾 حفظ</button><button class=big style="background:#d97706" onclick="act('off')">قفل الكل</button><button class=big style="background:#dc2626" onclick="if(confirm('مسح كل الإعدادات؟'))act('reset')">مسح الإعدادات</button><div class=hint id=m></div>
<script>
const $=i=>document.getElementById(i);let pin=sessionStorage.p||'1',D;
async function call(u,body){const r=await fetch(u,{method:'POST',headers:{'X-Pin':pin},body});
if(r.status==401){const p=prompt('الرقم السرى');if(p){pin=sessionStorage.p=p;return call(u,body)}}if(!r.ok)throw 0;return r.json()}
const api=(q,b)=>call('/relays?do='+q,b);
const sel=(id,list,v,f)=>{const s=document.createElement('select');s.id=id;list.forEach(p=>s.add(new Option(f(p),p)));s.value=v;return s};
const state=(b,on)=>{b.textContent=on?'شغال':'مقفول';b.className='t'+(on?' on':'');b.dataset.on=on?1:0};
function draw(){$('g').innerHTML='';D.ch.forEach((c,i)=>{const d=document.createElement('div');d.className=i<10?'c':'c s';
const n=document.createElement('input');n.id='n'+i;n.value=c.name;n.maxLength=20;n.placeholder='اسم الريلاى (مثلا نور الصالة)';
const b=document.createElement('button');b.id='t'+i;state(b,c.on);b.onclick=async()=>{await call('/api?do=set&ch='+i+'&on='+(b.dataset.on=='1'?0:1));poll()};
const no=document.createElement('b');no.textContent=i+1;d.append(no,n,b,document.createElement('span'),sel('p'+i,D.pins,c.pin,p=>'رجل GPIO '+p));
if(i>=10){const w=document.createElement('label');w.className='w';w.append('رجل الإحساس ',sel('w'+(i-10),D.senses,D.sense[i-10],p=>p<0?'من غير':'GPIO '+p));d.append(document.createElement('span'),w)}$('g').append(d)})}
const poll=()=>api('load').then(j=>j.ch.forEach((c,i)=>state($('t'+i),c.on))).catch(()=>0);
const load=()=>api('load').then(j=>{D=j;draw()}).catch(()=>$('m').textContent='⚠️ فشل التحميل');
async function save(){const c=D.ch.map((x,i)=>({name:$('n'+i).value.trim()||x.name,pin:+$('p'+i).value}));const sense=D.sense.map((x,k)=>+$('w'+k).value);
const u=sense.filter(p=>p>=0);if(new Set(c.map(x=>x.pin)).size<c.length||new Set(u).size<u.length){$('m').textContent='❌ فيه رجل متكررة';return}
try{await api('save',JSON.stringify({commands:c,sense}));$('m').textContent='✅ اتحفظ. أعد تشغيل اللوحة علشان الأرجل والأسماء الصوتية تتطبق';load()}catch(e){$('m').textContent='❌ فشل'}}
const act=q=>api(q).then(()=>{$('m').textContent=q=='off'?'✅ الكل اتقفل':'✅ اتمسح. أعد التشغيل';poll()}).catch(()=>$('m').textContent='❌ فشل');
load();setInterval(()=>D&&poll(),2000);
</script><script src=/icons.js></script></html>)HTML";

inline esp_err_t WebRelaysPage(httpd_req_t* r) {
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    return httpd_resp_send(r, RELAYS_HTML, HTTPD_RESP_USE_STRLEN);
}

inline bool SaveRelays(const char* body) {
    cJSON* in = cJSON_Parse(body);
    cJSON* src = cJSON_GetObjectItem(in, "commands");
    bool ok = cJSON_GetArraySize(src) == kCh;
    for (int i = 0; ok && i < kCh; i++) {
        cJSON* c = cJSON_GetArrayItem(src, i);
        cJSON* n = cJSON_GetObjectItem(c, "name");
        cJSON* p = cJSON_GetObjectItem(c, "pin");
        ok = cJSON_IsString(n) && n->valuestring[0] && strlen(n->valuestring) <= 60 && cJSON_IsNumber(p);
        bool allowed = false;
        if (ok)
            for (int k = 0; k < kCh; k++) allowed |= kPin[k] == p->valueint;
        ok = ok && allowed;
        for (int k = 0; ok && k < i; k++)
            ok = cJSON_GetObjectItem(cJSON_GetArrayItem(src, k), "pin")->valueint != p->valueint;
    }
    cJSON* sw = cJSON_GetObjectItem(in, "sense");
    ok = ok && cJSON_GetArraySize(sw) == 5;
    for (int k = 0; ok && k < 5; k++) {
        cJSON* v = cJSON_GetArrayItem(sw, k);
        bool found = false;
        for (int a : kSense) found |= cJSON_IsNumber(v) && a == v->valueint;
        ok = found;
        for (int m = 0; ok && m < k; m++)
            ok = v->valueint < 0 || cJSON_GetArrayItem(sw, m)->valueint != v->valueint;
    }
    if (ok) {
        cJSON* cfg = LoadJson("/config.json");
        if (!cfg) cfg = cJSON_CreateObject();
        cJSON_DeleteItemFromObject(cfg, "commands");
        cJSON_AddItemToObject(cfg, "commands", cJSON_Duplicate(src, true));
        cJSON_DeleteItemFromObject(cfg, "sense");
        cJSON_AddItemToObject(cfg, "sense", cJSON_Duplicate(sw, true));
        ok = SaveJson("/config.json", cfg);
        cJSON_Delete(cfg);
        if (ok)
            for (int i = 0; i < kCh; i++)
                ch_name[i] = cJSON_GetObjectItem(cJSON_GetArrayItem(src, i), "name")->valuestring;
    }
    cJSON_Delete(in);
    return ok;
}

inline esp_err_t WebRelays(httpd_req_t* r) {
    if (!WebAuth(r)) return Deny(r);
    char q[32] = "", op[8] = "";
    httpd_req_get_url_query_str(r, q, sizeof(q));
    httpd_query_key_value(q, "do", op, sizeof(op));
    std::lock_guard<std::recursive_mutex> l(dev_mtx);
    bool ok = true;
    if (!strcmp(op, "save")) {
        std::string body;
        char buf[256];
        ok = r->content_len > 0 && r->content_len < 4096;
        while (ok && body.size() < r->content_len) {
            int n = httpd_req_recv(r, buf, sizeof(buf));
            if (n <= 0) ok = false;
            else body.append(buf, n);
        }
        ok = ok && SaveRelays(body.c_str());
    } else if (!strcmp(op, "off")) {
        for (int i = 0; i < kCh; i++) { off_at[i] = 0; SetCh(i, false); }
    } else if (!strcmp(op, "reset")) {
        remove(Path("/config.json").c_str());
    }
    if (!ok) return httpd_resp_send_500(r);
    cJSON* j = cJSON_CreateObject();
    cJSON* pins = cJSON_AddArrayToObject(j, "pins");
    for (int k = 0; k < kCh; k++) cJSON_AddItemToArray(pins, cJSON_CreateNumber(kPin[k]));
    cJSON* senses = cJSON_AddArrayToObject(j, "senses");
    for (int a : kSense) cJSON_AddItemToArray(senses, cJSON_CreateNumber(a));
    cJSON* sense = cJSON_AddArrayToObject(j, "sense");
    cJSON* saved = LoadJson("/config.json");
    cJSON* cfgp = saved;
    cJSON* arr = cJSON_GetObjectItem(saved, "sense");
    for (int k = 0; k < 5; k++) {
        cJSON* v = cJSON_GetArrayItem(arr, k);
        cJSON_AddItemToArray(sense, cJSON_CreateNumber(cJSON_IsNumber(v) ? v->valueint : sw_pin[k]));
    }
    cJSON* ch = cJSON_AddArrayToObject(j, "ch");
    for (int i = 0; i < kCh; i++) {
        cJSON* c = cJSON_CreateObject();
        cJSON_AddStringToObject(c, "name", ch_name[i].c_str());
        cJSON_AddBoolToObject(c, "on", ch_on[i]);
        cJSON* sc = cJSON_GetArrayItem(cJSON_GetObjectItem(cfgp, "commands"), i);
        cJSON* sp = cJSON_GetObjectItem(sc, "pin");
        cJSON_AddNumberToObject(c, "pin", cJSON_IsNumber(sp) ? sp->valueint : ch_pin[i]);
        cJSON_AddItemToArray(ch, c);
    }
    cJSON_Delete(saved);
    char* out = cJSON_PrintUnformatted(j);
    cJSON_Delete(j);
    if (!out) return ESP_FAIL;
    httpd_resp_set_type(r, "application/json");
    esp_err_t err = httpd_resp_send(r, out, HTTPD_RESP_USE_STRLEN);
    cJSON_free(out);
    return err;
}

inline void RegisterRelays(httpd_handle_t server) {
    httpd_uri_t u = {};
    u.uri = "/relays"; u.method = HTTP_GET; u.handler = WebRelaysPage;
    httpd_register_uri_handler(server, &u);
    u.method = HTTP_POST; u.handler = WebRelays;
    httpd_register_uri_handler(server, &u);
}

}  // namespace panel
