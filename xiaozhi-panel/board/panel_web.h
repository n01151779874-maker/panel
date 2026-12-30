// صفحة تحكم محلية: http://<IP اللوحة>/  — من غير رقم سرى
#pragma once
#include <esp_netif.h>
#include <string>
#include <cctype>
#include <cstdlib>
#include <dirent.h>
#include <vector>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include <esp_http_server.h>
#include <esp_netif.h>
#include <esp_wifi.h>
#include "ssid_manager.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "panel_devices.h"
#include "panel_reminders.h"
#include "panel_media.h"
#include "panel_sched.h"
#include "panel_sip.h"
#include "panel_learn.h"
#include "panel_msg.h"
#include "panel_audio.h"
#include "panel_extra.h"
#include "panel_phones.h"
#include "panel_rec.h"
#include "audio_codec.h"
#include "board.h"

namespace panel {

inline std::atomic<int> talk_idle_ms{6000};

static const char kPage[] = R"HTML(<!doctype html><html dir="rtl" lang="ar"><meta charset="utf-8">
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
<h3>لوحة البيت</h3><a href="/learn">التعليم والصحة والمحادثة</a> | <a href=/old>الواجهة القديمة</a> | <a href=/setup>⚙️ الإعدادات</a> | <a href=/net>📶 الشبكة وكلمات المرور</a> | <a href=/relays>🔌 الريلايات والمخارج</a> | <a href="/manage">المفاتيح والمايك والتذكيرات</a><br><a href="/relays" style="display:block;text-align:center;background:var(--ac);color:#fff;padding:14px;border-radius:12px;margin:10px 0">🔌 الريلايات</a><div id="d"></div><button id="halt">إيقاف الصوت</button><button id="off">إطفاء الكل</button><h4 id="cs"></h4><button id="ca">رد</button><button id="ch">إغلاق / رفض</button><div data-tune="call"></div><pre id="l"></pre>
<input id="i" type="number" placeholder="رقم"><button id="del">مسح</button><button id="sdel">إلغاء موعد</button>
<button id="pl">تشغيل تسجيل (بالرقم)</button>
<h4>اتصال وإيميل</h4><input id="cn" placeholder="اسم جهة الاتصال"><button id="cb">اتصال</button><br><textarea id="mt" rows="2" style="width:100%" placeholder="نص الإيميل"></textarea><button id="mb">إرسال إيميل</button>
<h4>القرآن والإذاعة</h4><div id="qbox"></div><input id="rn" placeholder="اسم الإذاعة، أو القاهرة / السعودية / الجزائر"><button id="rp">إذاعة</button><button id="rq">إذاعة القرآن</button>
<h4>تسجيل</h4><input id="rc" placeholder="عنوان التسجيل"><button id="r1">ابدأ</button><button id="r0">إيقاف وحفظ</button>
<h4>🔊 مستويات الصوت</h4><label>الصوت العام <b id="vol_v"></b><input id="vo" type="range" min="0" max="100" value="70"></label>
<label style="display:block">💬 المحادثة <b></b><input type="range" data-vol="v_chat" min="10" max="100"></label>
<label style="display:block">📖 القرآن <b></b><input type="range" data-vol="v_quran" min="0" max="100"></label>
<label style="display:block">📻 الإذاعة <b></b><input type="range" data-vol="v_radio" min="0" max="100"></label>
<label style="display:block">🎙️ الشعراوى <b></b><input type="range" data-vol="v_shaarawy" min="0" max="100"></label>
<label style="display:block">🔔 أصوات وتسجيلات <b></b><input type="range" data-vol="media" min="0" max="100"></label>
<label style="display:block">📞 المكالمات <b></b><input type="range" data-vol="call" min="10" max="100"></label>
<label style="display:block">⏰ المنبه <b></b><input type="range" data-vol="alarm" min="10" max="100"></label>
<label>المنبه يرن على <select id="at"><option value="0">اللوحة والموبايل</option><option value="1">اللوحة بس</option><option value="2">الموبايل بس</option></select></label>
<h4>ضبط المايك</h4><div data-tune="mic"></div>
<h4 id="gs">وضع الضيف</h4><input id="gp" type="password" inputmode="numeric" placeholder="باسورد الضيف (4-8 أرقام)"><button id="g1">تشغيل</button><button id="g0">إلغاء</button>
<h4>مايكات الموبايل</h4><input id="pn" placeholder="اسم الموبايل أو all"><button id="p1">تشغيل</button><button id="p0">إيقاف</button>
<h4>ذاكرة دائمة</h4><input id="me" placeholder="معلومة تتفكر (المسح بالرقم من فوق)"><button id="mm">حفظ</button>
<h4>أرجل الأجهزة 1 لـ 15</h4><input id="pd" type="number" min="1" max="15" placeholder="رقم الجهاز"><select id="pp"><option>10<option>21<option>47<option>7<option>8<option>9<option>14<option>38<option>39<option>40<option>1<option>2<option>42<option>41<option>48</select><button id="pb">تغيير الرجل</button>
<h4>تذكير جديد</h4><input id="rt" placeholder="التذكير" maxlength="60"><input id="ra" type="datetime-local"><button id="rb">إضافة</button>
<h4>ملاحظة جديدة</h4><input id="nt" placeholder="العنوان" maxlength="40"><br><textarea id="nb" rows="3" style="width:100%"></textarea><button id="ns">حفظ الملاحظة</button>
<h4>تغيير الواي فاي</h4><input id="ws" placeholder="اسم الشبكة" maxlength="32" dir="ltr"><input id="wp" type="password" placeholder="الباسورد" maxlength="63" dir="ltr"><button id="wb">حفظ الشبكة</button><br><input id="ip" placeholder="IP ثابت (فاضى = تلقائى)" dir="ltr"><input id="gw" placeholder="IP الراوتر (اختيارى)" dir="ltr"><button id="ipb">حفظ IP</button>
<h4>الإعدادات</h4><input id="c" type="number" min="1" max="15" placeholder="رقم الجهاز"><input id="m" placeholder="الاسم الجديد" maxlength="20"><button id="ren">تغيير</button>
<br><select id="sf"><option value="tavily">مفتاح Tavily (البحث)</option><option value="smtp">الإيميل smtp (JSON)</option><option value="contacts">جهات الاتصال (JSON)</option>
<option value="sip">حساب المكالمات sip (JSON)</option><option value="media">الإذاعات media (JSON)</option><option value="mic">المايك mic (JSON)</option><option value="micsecret">سر مايك الموبايل (8 حروف+)</option><option value="netip">IP ثابت netip (JSON)</option><option value="geminikey">مفتاح Gemini (بكاء الطفل)</option><option value="aliases">اختصارات الأوامر (JSON)</option><option value="sentlog">سجل الجمل (1 تشغيل / 0)</option></select>
<br><textarea id="t" rows="4" style="width:100%" dir="ltr"></textarea><button id="tv">حفظ</button><button id="sx">مسح الإعداد</button><button id="rs">إعادة تشغيل</button>
<h4>ملفات الكارت</h4><div><button id="up">فوق</button> <b id="cwd" dir="ltr">/</b></div><div id="fl"></div>
<input id="uf" type="file"><button id="ub">رفع</button>
<h4>تحديث اللوحة (xiaozhi.bin)</h4><input id="of" type="file" accept=".bin"><button id="ob">تحديث</button>
<h4>إعدادات النداء</h4>
<div data-tune="wake"></div>
اسم النداء (بالإنجليزى)<br><input id=wn maxlength=30 dir=ltr placeholder=alexa><br>
حساسية النداء (رقم أكبر = أقل حساسية): <b id=wv></b><br><input type=range id=wt min=10 max=70 oninput="wv.textContent=this.value">

يقفل الحوار بعد سكوت (ثوانى): <input type=number id=wi min=5 max=60>
<br><small id=ws>أى تغيير بيتحفظ لوحده. الاسم والحساسية بيتطبقوا بعد إعادة التشغيل</small>
<script>
let pin=sessionStorage.p||'1';
fetch('/api?do=call',{method:'POST',headers:{'X-Pin':pin}}).then(r=>{if(r.status!=401)return;sessionStorage.removeItem('p');
const p=prompt('باسورد وضع الضيف');if(p){sessionStorage.p=p;location.reload()}});
const api=async q=>{const r=await fetch('/api?'+q,{method:'POST',headers:{'X-Pin':pin}});
if(r.status==401){sessionStorage.removeItem('p');l.textContent='محتاج باسورد الضيف، حدّث الصفحة';throw 0}return r.json()};
async function load(){const s=await api('do=state');d.textContent='';s.ch.forEach((c,n)=>{const b=document.createElement('button');
b.textContent=c.name+(n<10?' ('+c.pin+')':'');b.className=c.on?'on':'';b.onclick=async()=>{if(!confirm(c.name+'؟'))return;
await api('do=set&ch='+n+'&on='+(c.on?0:1));load()};d.appendChild(b)});l.textContent=s.list;vo.value=s.vol;vol_v.textContent=s.vol+'٪';gs.textContent='وضع الضيف: '+(s.guest?'شغال':'مقفول');fill(s.audio)}
ca.onclick=()=>api('do=answer');ch.onclick=()=>api('do=hangup');setInterval(async()=>{cs.textContent=(await api('do=call')).call},3000);
halt.onclick=()=>api('do=stop');del.onclick=async()=>{await api('do=del&id='+(+i.value));load()};load();
sdel.onclick=async()=>{await api('do=sdel&id='+(+i.value));load()};
let filled=false;const fill=a=>{if(filled)return;filled=true;for(const e of document.querySelectorAll('[data-vol]')){e.value=a[e.dataset.vol];e.previousElementSibling.textContent=e.value+'٪'}at.value=a.alarm_to};
const save=async o=>{const r=await fetch('/settings',{method:'POST',headers:{'X-Pin':pin},body:JSON.stringify(o)});
const j=r.ok?await r.json():{};alert(j.msg||(j.ok?'اتحفظ':'فشل'));return j.ok};
ren.onclick=async()=>{await save({ch:+c.value-1,name:m.value});load()};tv.onclick=async()=>{const k=sf.value,v=t.value.trim();if(!v||!confirm('هيستبدل المحفوظ. متأكد؟'))return;
if(!await save({file:k,value:v}))return;if(k=='webpin'){sessionStorage.removeItem('p');location.reload()}t.value=''};
sx.onclick=async()=>{if(confirm('مسح '+sf.value+'؟'))await save({drop:sf.value})};
rs.onclick=async()=>{if(!confirm('إعادة تشغيل اللوحة؟'))return;await api('do=reboot').catch(()=>0);setTimeout(()=>location.reload(),20000)};
const ex={smtp:'{"user":"x@gmail.com","pass":"App Password"}',contacts:'[{"n":"أحمد","u":"ahmed","e":"a@x.com"}]',
sip:'{"server":"sip.linphone.org","user":"..","pass":".."}',media:'{"items":[{"k":"نجوم","t":"نجوم إف إم","u":"https://.."}]}',
mic:'{"percent":150}',netip:'{"ssid":"..","ip":"192.168.1.205","gateway":"192.168.1.1","mask":"255.255.255.0","dns":"192.168.1.1"}',
aliases:'{"نور الدنيا":"شغل نور الصالة"}',sentlog:'1'};
const hint=()=>t.placeholder=ex[sf.value]||'';sf.onchange=hint;hint();
off.onclick=async()=>{if(!confirm('إطفاء الكل؟'))return;await api('do=alloff');load()};
pl.onclick=()=>api('do=play&id='+(+i.value));
rb.onclick=async()=>{if(!rt.value||!ra.value)return;await save({rem:rt.value,at:ra.value});rt.value='';load()};
ns.onclick=async()=>{if(!nt.value||!nb.value)return;await save({note:nt.value,body:nb.value});nt.value=nb.value='';load()};
const act=async o=>{const r=await fetch('/settings',{method:'POST',headers:{'X-Pin':pin},body:JSON.stringify(o)});
const d=r.ok?await r.json():{};if(d.msg)alert(d.msg);else if(!d.ok)alert('فشل')};
wb.onclick=async()=>{if(!ws.value||!confirm('حفظ شبكة '+ws.value+'؟'))return;await act({wifi:ws.value,pass:wp.value});wp.value=''};
ipb.onclick=()=>act({ip:ip.value.trim(),gw:gw.value.trim(),net:ws.value});
cb.onclick=()=>cn.value&&act({call:cn.value});
mb.onclick=()=>cn.value&&mt.value&&confirm('إرسال؟')&&act({mail:cn.value,text:mt.value});
rp.onclick=()=>rn.value&&act({station:rn.value});rq.onclick=()=>rn.value&&act({radio:rn.value});
r1.onclick=()=>act({rec:rc.value||'تسجيل',secs:60});r0.onclick=()=>act({recstop:true});
const quiet=a=>fetch('/settings',{method:'POST',headers:{'X-Pin':pin},body:JSON.stringify({audio:a})}).then(r=>{if(!r.ok)throw 0}).catch(()=>alert('الحفظ فشل'));
vo.onchange=()=>{vol_v.textContent=vo.value+'٪';act({volume:+vo.value})};
for(const e of document.querySelectorAll('[data-vol]'))e.onchange=()=>{e.previousElementSibling.textContent=e.value+'٪';quiet({[e.dataset.vol]:+e.value})};
at.onchange=()=>quiet({alarm_to:+at.value});
const guest=async on=>{await act({guest:on,pass:gp.value});gp.value='';load()};g1.onclick=()=>guest(true);g0.onclick=()=>guest(false);
const phone=async on=>{if(!pn.value)return;await act({phone:pn.value,on});load()};p1.onclick=()=>phone(true);p0.onclick=()=>phone(false);
mm.onclick=async()=>{if(!me.value)return;await act({mem:me.value});me.value='';load()};
pb.onclick=async()=>{if(pd.value&&confirm('هيطفى كل الأجهزة ويغير الرجل. متأكد؟')){await act({pin:+pp.value,dev:+pd.value});load()}};
let dir='/';
const fx=async(op,path,body)=>{const r=await fetch('/files?do='+op,{method:'POST',headers:{'X-Pin':pin,'X-Path':encodeURIComponent(path)},body});
if(!r.ok){alert('فشل');throw 0}return r};
const join=n=>(dir=='/'?'':dir)+'/'+n;
const mk=(text,fn)=>{const b=document.createElement('button');b.textContent=text;b.onclick=fn;return b};
async function files(){const a=await(await fx('list',dir)).json();cwd.textContent=dir;fl.textContent='';
a.forEach(f=>{const row=document.createElement('div');
if(f.d)row.append(mk(f.n+' /',()=>{dir=join(f.n);files()}));
else{row.append(f.n+' ('+f.s+') ',mk('تنزيل',async()=>{const u=URL.createObjectURL(await(await fx('get',join(f.n))).blob());
const x=document.createElement('a');x.href=u;x.download=f.n;x.click();setTimeout(()=>URL.revokeObjectURL(u),9000)}),
mk('مسح',async()=>{if(confirm('مسح '+f.n+'؟')){await fx('del',join(f.n));files()}}))}
fl.append(row)})}
up.onclick=()=>{dir=dir.slice(0,dir.lastIndexOf('/'))||'/';files()};
ub.onclick=async()=>{const f=uf.files[0];if(!f||!confirm('رفع '+f.name+'؟'))return;ub.disabled=true;
try{await fx('put',join(f.name),f)}finally{ub.disabled=false}files()};
files();
ob.onclick=async()=>{const f=of.files[0];if(!f||!confirm('تحديث بالملف '+f.name+'؟'))return;ob.disabled=true;
const r=await fetch('/ota',{method:'POST',headers:{'X-Pin':pin},body:f}).catch(()=>null);
alert(r&&r.ok?'تم، اللوحة هتعيد التشغيل':'فشل التحديث');ob.disabled=false};
</script><script src="/qp.js"></script><script src="/tune.js"></script><script>
const wk=q=>fetch('/wake'+q,{method:'POST',headers:{'X-Pin':pin}}).then(r=>{if(!r.ok)throw 0;return r.json()});
for(const e of [wn,wt,wi])e.onchange=()=>wk('?name='+encodeURIComponent(wn.value)+'&th='+wt.value+'&idle='+wi.value)
.then(()=>ws.textContent='اتحفظ ✓').catch(()=>ws.textContent='الحفظ فشل');
wk('').then(j=>{wn.value=j.word;wt.value=j.th;wv.textContent=j.th;wi.value=j.idle}).catch(()=>{});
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

inline esp_err_t WebPage(httpd_req_t* r) {
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    return httpd_resp_send(r, kPage, HTTPD_RESP_USE_STRLEN);
}

// من غير رقم سرى، إلا فى وضع الضيف: باسورد الضيف. شرط الهيدر يمنع مواقع تانية من التحكم
inline bool WebAuth(httpd_req_t* r) {
    if (httpd_req_get_hdr_value_len(r, "X-Pin") == 0) return false;
    if (!guest_on) return true;
    static int fails = 0;
    static int64_t locked_until = 0;
    char given[40] = "";
    httpd_req_get_hdr_value_str(r, "X-Pin", given, sizeof(given));
    if (!ValidPass(given)) return false;
    int64_t up = esp_timer_get_time() / 1000000;
    if (up < locked_until) return false;
    Settings s("panel", false);
    std::string h = PassHash(s.GetString("salt", ""), given);
    if (h.empty() || h != s.GetString("hash", "")) {
        if (++fails >= 5) { fails = 0; locked_until = up + 60; }
        return false;
    }
    fails = 0;
    return true;
}

inline esp_err_t Deny(httpd_req_t* r) {
    vTaskDelay(pdMS_TO_TICKS(1000));      // يبطأ التخمين
    httpd_resp_set_status(r, "401 Unauthorized");
    return httpd_resp_send(r, "{}", 2);
}

// اسم قناة فى config.json من غير ما نضيع باقى الحقول
inline bool RenameChannel(int i, const std::string& name) {
    std::lock_guard<std::recursive_mutex> l(dev_mtx);
    if (i < 0 || i >= kCh || name.empty() || name.size() > 60) return false;
    cJSON* cfg = LoadJson("/config.json");
    struct stat st;
    if (!cfg && stat(Path("/config.json").c_str(), &st) == 0) return false;   // ملف بايظ: ما نكتبش فوقه
    if (!cfg) cfg = cJSON_CreateObject();
    cJSON* arr = cJSON_GetObjectItem(cfg, "commands");
    if (!arr) { arr = cJSON_CreateArray(); cJSON_AddItemToObject(cfg, "commands", arr); }
    while (cJSON_GetArraySize(arr) <= i) cJSON_AddItemToArray(arr, cJSON_CreateObject());
    cJSON* c = cJSON_GetArrayItem(arr, i);
    cJSON_DeleteItemFromObject(c, "name");
    cJSON_AddStringToObject(c, "name", name.c_str());
    bool ok = SaveJson("/config.json", cfg);
    cJSON_Delete(cfg);
    if (ok) ch_name[i] = name;
    return ok;
}

// تذكير أو ملاحظة من الصفحة
inline bool AddFromPage(cJSON* j) {
    std::string rem = Str(j, "rem"), note = Str(j, "note");
    if (!rem.empty()) {
        struct tm tm = {};
        if (sscanf(Str(j, "at").c_str(), "%d-%d-%dT%d:%d",
                   &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour, &tm.tm_min) != 5) return false;
        tm.tm_year -= 1900; tm.tm_mon -= 1; tm.tm_isdst = -1;
        int64_t due = mktime(&tm);
        return Now() && due > Now() && AddItem(0, due, rem, false, 0);
    }
    std::string body = Str(j, "body");
    if (note.empty() || body.empty() || body.size() > 6000) return false;
    std::lock_guard<std::recursive_mutex> l(rem_mtx);
    mkdir(Path("/rec").c_str(), 0775);
    int id = AddItem(2, 0, note, false, 0);
    if (!id) return false;
    if (WriteText("/rec/n" + std::to_string(id) + ".txt", body)) return true;
    Delete(id);
    return false;
}

// الإعدادات: {"ch":0,"name":".."} أو {"file":"smtp","value":".."} — كتابة بس، الأسرار ما بتتقريش من الصفحة
// يرجع سبب الرفض، أو فاضى لو القيمة سليمة
inline std::string CheckSetting(const std::string& k, const std::string& v) {
    if (v.empty()) return "القيمة فاضية";
    if (k == "webpin") {                       // بيتبعت فى هيدر، وأقصى قراءة 39
        if (v.size() < 4 || v.size() > 32) return "الرقم السرى من 4 لـ 32 حرف";
        for (unsigned char c : v)
            if (c <= ' ' || c > 126) return "حروف وأرقام إنجليزى بس من غير مسافات";
        return "";
    }
    if (k == "micsecret") return v.size() < 8 || v.size() > 64 ? "السر من 8 لـ 64 حرف" : "";
    if (k == "sentlog") return v != "0" && v != "1" ? "اكتب 1 أو 0" : "";
    if (k == "tavily") return v.size() > 190 ? "المفتاح طويل" : "";
    if (k == "geminikey") return v.size() > 95 ? "المفتاح طويل" : "";

    cJSON* j = cJSON_Parse(v.c_str());
    if (!j) return "JSON غلط";
    auto has = [](cJSON* o, const char* n) { return !Str(o, n).empty(); };
    std::string why;
    if (k == "smtp") {
        if (!has(j, "user") || !has(j, "pass")) why = "لازم user و pass";
    } else if (k == "sip") {
        if (!has(j, "user") || !has(j, "pass")) why = "لازم user و pass (و server اختيارى)";
    } else if (k == "contacts") {
        if (!cJSON_IsArray(j)) why = "لازم قايمة [ ]";
    } else if (k == "media") {
        if (!cJSON_IsArray(cJSON_GetObjectItem(j, "items"))) why = "لازم {\"items\":[ ]}";
    } else if (k == "mic") {
        cJSON* g = cJSON_GetObjectItem(j, "percent");
        if (!cJSON_IsNumber(g) || g->valuedouble < 50 || g->valuedouble > 400) why = "لازم percent من 50 لـ 400";
    } else if (k == "aliases") {
        if (!cJSON_IsObject(j)) why = "لازم { }";
    } else if (k == "netip") {
        esp_ip4_addr_t ip = {}, gw = {}, mask = {};
        if (!has(j, "ssid") || esp_netif_str_to_ip4(Str(j, "ip").c_str(), &ip) != ESP_OK ||
            esp_netif_str_to_ip4(Str(j, "gateway").c_str(), &gw) != ESP_OK ||
            esp_netif_str_to_ip4(Str(j, "mask").c_str(), &mask) != ESP_OK ||
            ip.addr == gw.addr || (ip.addr & mask.addr) != (gw.addr & mask.addr))
            why = "راجع ssid و ip و gateway و mask (الـ ip والـ gateway فى نفس الشبكة)";
    } else {
        why = "إعداد غير معروف";
    }
    cJSON_Delete(j);
    return why;
}

inline bool IsJsonSetting(const std::string& k) {
    for (const char* n : {"smtp", "contacts", "media", "mic", "sip", "aliases", "netip"})
        if (k == n) return true;
    return false;
}

inline bool IsTextSetting(const std::string& k) {
    for (const char* n : {"tavily", "webpin", "micsecret", "geminikey", "sentlog"})
        if (k == n) return true;
    return false;
}

// الإعدادات: {"ch":0,"name":".."} أو {"file":"smtp","value":".."} — كتابة بس، الأسرار ما بتتقريش من الصفحة
inline bool SaveSetting(const std::string& what, const std::string& value, std::string& msg) {
    if (!IsJsonSetting(what) && !IsTextSetting(what)) return false;
    msg = CheckSetting(what, value);
    if (!msg.empty()) return false;
    bool ok = what == "sentlog" ? SetLog(value == "1")
                                : WriteText("/" + what + (IsJsonSetting(what) ? ".json" : ".txt"), value);
    if (!ok) { msg = "الكتابة على الكارت فشلت"; return false; }
    if (what == "mic") {                          // يشتغل على طول
        if (cJSON* j = cJSON_Parse(value.c_str())) {
            mic_gain = (int)Num(j, "percent");
            cJSON_Delete(j);
        }
    }
    bool boot = what == "micsecret" || what == "sip" || what == "netip" || what == "aliases";
    msg = boot ? "اتحفظ. دوس «إعادة تشغيل» عشان يشتغل" : "اتحفظ واشتغل";
    return true;
}

// مسح إعداد (ومعاه النسخة الاحتياطية). الرقم السرى ما يتمسحش
inline bool DropSetting(const std::string& what, std::string& msg) {
    bool json = IsJsonSetting(what);
    if ((!json && !IsTextSetting(what)) || what == "webpin" || !sd_ok) { msg = "ما ينفعش يتمسح"; return false; }
    if (what == "sentlog") SetLog(false);
    remove(Path("/" + what + (json ? ".json" : ".txt")).c_str());
    remove(Path("/" + what + ".bak").c_str());
    if (what == "mic") mic_gain = 100;
    msg = "اتمسح. لو مش باين التغيير دوس «إعادة تشغيل»";
    return true;
}

// رجل الجهاز (أول 10 بس). لو الرجل مع جهاز تانى بيتبادلوا. كله بيتقفل الأول عشان state.json متخزن بالرجل
inline bool SetPin(int i, int pin, std::string& msg) {
    std::lock_guard<std::recursive_mutex> l(dev_mtx);
    bool known = false;
    for (int k = 0; k < kCh; k++) known = known || kPin[k] == pin;
    if (i < 0 || i >= kCh || !known) {
        msg = "الأجهزة 1 لـ 15، والرجل من: 10 21 47 7 8 9 14 38 39 40 1 2 42 41 48";
        return false;
    }
    cJSON* cfg = LoadJson("/config.json");
    struct stat st;
    if (!cfg && stat(Path("/config.json").c_str(), &st) == 0) { msg = "ملف config.json بايظ"; return false; }
    if (!cfg) cfg = cJSON_CreateObject();
    cJSON* arr = cJSON_GetObjectItem(cfg, "commands");
    if (!arr) arr = cJSON_AddArrayToObject(cfg, "commands");
    while (cJSON_GetArraySize(arr) < kCh) cJSON_AddItemToArray(arr, cJSON_CreateObject());
    int pins[kCh];
    for (int k = 0; k < kCh; k++) {           // المحفوظ (ممكن يكون اتغير ولسه ما اتعادش التشغيل)
        cJSON* p = cJSON_GetObjectItem(cJSON_GetArrayItem(arr, k), "pin");
        pins[k] = cJSON_IsNumber(p) ? p->valueint : kPin[k];
    }
    for (int k = 0; k < kCh; k++)
        if (k != i && pins[k] == pin) pins[k] = pins[i];
    pins[i] = pin;
    for (int k = 0; k < kCh; k++) {
        cJSON* c = cJSON_GetArrayItem(arr, k);
        cJSON_DeleteItemFromObject(c, "pin");
        cJSON_AddNumberToObject(c, "pin", pins[k]);
    }
    for (int k = 0; k < kCh; k++) { off_at[k] = 0; SetCh(k, false, false); }
    SaveState();
    bool ok = SaveJson("/config.json", cfg);
    cJSON_Delete(cfg);
    msg = ok ? "اتحفظ. دوس «إعادة تشغيل» دلوقتى" : "الكتابة على الكارت فشلت";
    return ok;
}

// أوامر الصفحة: اتصال، إيميل، قرآن، إذاعة، تسجيل، صوت. يرجع false لو مش منهم
inline bool PageAction(cJSON* j, std::string& msg) {
    auto has = [j](const char* k) { return cJSON_GetObjectItem(j, k) != nullptr; };
    if (has("get")) {       // المحفوظ للعرض فى الصفحة القديمة، من غير أى باسورد
        cJSON* o = cJSON_CreateObject();
        wifi_ap_record_t ap = {};
        cJSON_AddStringToObject(o, "ssid", esp_wifi_sta_get_ap_info(&ap) == ESP_OK ? (const char*)ap.ssid : "");
        cJSON* sj = LoadJson("/sip.json");
        cJSON_AddStringToObject(o, "srv", Str(sj, "server").c_str());
        cJSON_AddStringToObject(o, "user", Str(sj, "user").c_str());
        cJSON_AddBoolToObject(o, "reg", (bool)sip::registered);
        cJSON_Delete(sj);
        cJSON* mj = LoadJson("/smtp.json");
        cJSON_AddStringToObject(o, "email", Str(mj, "user").c_str());
        cJSON_Delete(mj);
        cJSON* cj = LoadJson("/contacts.json");
        cJSON_AddItemToObject(o, "contacts", cj ? cj : cJSON_CreateArray());
        char* out = cJSON_PrintUnformatted(o);
        cJSON_Delete(o);
        if (!out) return false;
        msg = out;
        cJSON_free(out);
    } else if (has("wifi")) {
        std::string ssid = Str(j, "wifi"), pass = Str(j, "pass");
        if (ssid.empty() || ssid.size() > 32 || pass.size() > 63 || (!pass.empty() && pass.size() < 8)) {
            msg = "اسم الشبكة لحد 32 حرف، والباسورد 8 لـ 63";
        } else {
            SsidManager::GetInstance().AddSsid(ssid, pass);
            msg = "اتحفظت. دوس «إعادة تشغيل»";
            cJSON* n = LoadJson("/netip.json");   // الـ IP الثابت يمشى مع الشبكة الجديدة
            if (cJSON_GetObjectItem(n, "ssid")) {
                cJSON_ReplaceItemInObject(n, "ssid", cJSON_CreateString(ssid.c_str()));
                if (!SaveJson("/netip.json", n)) msg += " (netip.json ما اتعدلش)";
            }
            cJSON_Delete(n);
        }
    } else if (has("ip")) {
        std::string addr = Str(j, "ip"), gw = Str(j, "gw"), ssid = Str(j, "net");
        cJSON* old = LoadJson("/netip.json");
        wifi_ap_record_t ap = {};
        if (ssid.empty() && esp_wifi_sta_get_ap_info(&ap) == ESP_OK) ssid = (const char*)ap.ssid;
        if (ssid.empty()) ssid = Str(old, "ssid");
        cJSON_Delete(old);
        if (addr.empty()) {
            remove(Path("/netip.json").c_str());
            remove(Path("/netip.bak").c_str());
            msg = "بقى تلقائى. دوس «إعادة تشغيل»";
            return true;
        }
        if (gw.empty()) gw = addr.substr(0, addr.rfind('.') + 1) + "1";
        esp_ip4_addr_t a = {}, g = {};
        if (ssid.empty()) {
            msg = "اكتب اسم الشبكة فى الخانة اللى فوق";
        } else if (esp_netif_str_to_ip4(addr.c_str(), &a) != ESP_OK ||
                   esp_netif_str_to_ip4(gw.c_str(), &g) != ESP_OK || a.addr == g.addr ||
                   addr.substr(0, addr.rfind('.')) != gw.substr(0, gw.rfind('.'))) {
            msg = "العنوان غلط. مثال: 192.168.1.111 والراوتر 192.168.1.1";
        } else {
            cJSON* n = cJSON_CreateObject();
            cJSON_AddStringToObject(n, "ssid", ssid.c_str());
            cJSON_AddStringToObject(n, "ip", addr.c_str());
            cJSON_AddStringToObject(n, "gateway", gw.c_str());
            cJSON_AddStringToObject(n, "mask", "255.255.255.0");
            cJSON_AddStringToObject(n, "dns", gw.c_str());
            msg = SaveJson("/netip.json", n) ? "اتحفظ. دوس «إعادة تشغيل»" : "الكتابة على الكارت فشلت";
            cJSON_Delete(n);
        }
    } else if (has("call")) {
        std::string n = Str(j, "call"), uri = sip::Lookup(n);
        if (uri.empty() && (n.find('@') != std::string::npos || n.rfind("sip:", 0) == 0)) uri = sip::ToUri(n);
        if (!sip::registered) msg = "حساب المكالمات مش مسجل";
        else if (sip::state != sip::kIdle) msg = "فيه مكالمة شغالة";
        else if (uri.empty()) msg = "الاسم مش موجود فى جهات الاتصال";
        else {
            std::lock_guard<std::mutex> l(sip::req_mtx);
            sip::req_dial = uri;
            sip::status_why.clear();
            msg = "بيتصل";
        }
    } else if (has("mail")) {
        std::string text = Str(j, "text");
        msg = text.empty() || text.size() > 4000 ? std::string("النص فاضى أو طويل") : SendEmail(Str(j, "mail"), text);
    } else if (has("quran")) {
        int s = (int)Num(j, "surah");
        msg = s >= 1 && s <= 114 ? PlayQuran(Str(j, "quran"), s) : std::string("رقم السورة من 1 لـ 114");
    } else if (has("station")) {
        msg = PlayStation(Str(j, "station"));
    } else if (has("radio")) {
        msg = PlayRadio(Str(j, "radio"));
    } else if (has("rec")) {
        std::string r = RecStart(Str(j, "rec").substr(0, 80), 60);
        msg = rec_state ? std::string("اتكلم جنب اللوحة بعد الرنة") : r;
    } else if (has("recstop")) {
        if (rec_state == 2) { rec_stop = true; msg = "بيتحفظ"; }
        else msg = "مفيش تسجيل شغال لسه";
    } else if (has("volume")) {
        int v = (int)Num(j, "volume");
        v = v < 0 ? 0 : v > 100 ? 100 : v;
        Application::GetInstance().Schedule([v]() { Board::GetInstance().GetAudioCodec()->SetOutputVolume(v); });
    } else if (has("guest")) {
        msg = cJSON_IsTrue(cJSON_GetObjectItem(j, "guest")) ? GuestOn(Str(j, "pass")) : GuestOff(Str(j, "pass"));
    } else if (has("phone")) {
        std::string n = Str(j, "phone");
        msg = n.empty() ? std::string("اكتب اسم الموبايل أو all")
                        : PhoneMic(cJSON_IsTrue(cJSON_GetObjectItem(j, "on")) ? "on" : "off", n);
    } else if (has("mem")) {
        std::string t = Str(j, "mem");
        msg = !t.empty() && t.size() <= 200 && AddItem(3, 0, t, false, 0) ? "اتحفظت" : "الحفظ فشل أو الذاكرة اتملت";
    } else if (has("pin")) {
        SetPin((int)Num(j, "dev") - 1, (int)Num(j, "pin"), msg);
    } else if (has("audio")) {
        ApplyAudio(cJSON_GetObjectItem(j, "audio"));
        cJSON* a = AudioJson();
        msg = SaveJson("/audio.json", a) ? "اتحفظ واشتغل" : "اشتغل بس الحفظ على الكارت فشل";
        cJSON_Delete(a);
    } else {
        return false;
    }
    return true;
}

inline esp_err_t WebSettings(httpd_req_t* r) {
    if (!WebAuth(r)) return Deny(r);
    if (r->content_len == 0 || r->content_len > 8000) return ESP_FAIL;
    std::vector<char> body(r->content_len + 1, 0);
    size_t got = 0;
    while (got < r->content_len) {
        int n = httpd_req_recv(r, body.data() + got, r->content_len - got);
        if (n <= 0) return ESP_FAIL;
        got += n;
    }
    cJSON* j = cJSON_Parse(body.data());
    bool ok = false;
    std::string msg;
    if (j) {
        std::string file = Str(j, "file");
        if (!file.empty()) ok = SaveSetting(file, Str(j, "value"), msg);
        else if (!Str(j, "drop").empty()) ok = DropSetting(Str(j, "drop"), msg);
        else if (PageAction(j, msg)) ok = true;
        else if (cJSON_GetObjectItem(j, "rem") || cJSON_GetObjectItem(j, "note")) ok = AddFromPage(j);
        else if (cJSON_IsNumber(cJSON_GetObjectItem(j, "ch"))) ok = RenameChannel((int)Num(j, "ch"), Str(j, "name"));
        cJSON_Delete(j);
    }
    httpd_resp_set_type(r, "application/json");
    cJSON* out = cJSON_CreateObject();
    cJSON_AddBoolToObject(out, "ok", ok);
    if (!msg.empty()) cJSON_AddStringToObject(out, "msg", msg.c_str());
    char* s = cJSON_PrintUnformatted(out);
    cJSON_Delete(out);
    if (!s) return ESP_FAIL;
    esp_err_t e = httpd_resp_send(r, s, HTTPD_RESP_USE_STRLEN);
    cJSON_free(s);
    return e;
}

inline esp_err_t WebApi(httpd_req_t* r) {
    if (!WebAuth(r)) return Deny(r);
    char q[96] = "", act[8] = "", a[8] = "", b[4] = "";
    httpd_req_get_url_query_str(r, q, sizeof(q));
    httpd_query_key_value(q, "do", act, sizeof(act));
    std::string cmd = act;
    if (cmd == "set") {
        if (httpd_query_key_value(q, "ch", a, sizeof(a)) == ESP_OK &&
            httpd_query_key_value(q, "on", b, sizeof(b)) == ESP_OK) {
            int i = atoi(a);
            std::lock_guard<std::recursive_mutex> l(dev_mtx);
            if (i >= 0 && i < kCh) { off_at[i] = 0; SetCh(i, b[0] == '1'); }
        }
    } else if (cmd == "stop") {
        ring_left = 0;
        Stop();
    } else if (cmd == "alloff") {
        std::lock_guard<std::recursive_mutex> l(dev_mtx);
        for (int i = 0; i < kCh; i++) { off_at[i] = 0; SetCh(i, false, false); }
        SaveState();
    } else if (cmd == "play") {
        if (httpd_query_key_value(q, "id", a, sizeof(a)) == ESP_OK && !ItemTitle(atoi(a)).empty())
            Play("/rec/m" + std::to_string(atoi(a)) + ".wav");
    } else if (cmd == "answer") {
        if (sip::state == sip::kRingIn) sip::req_answer = true;
    } else if (cmd == "hangup") {
        sip::req_hangup = true;
    } else if (cmd == "call") {
        cJSON* c = cJSON_CreateObject();
        cJSON_AddStringToObject(c, "call", sip::Status().c_str());
        char* t = cJSON_PrintUnformatted(c);
        cJSON_Delete(c);
        if (!t) return ESP_FAIL;
        httpd_resp_set_type(r, "application/json");
        esp_err_t e = httpd_resp_send(r, t, HTTPD_RESP_USE_STRLEN);
        cJSON_free(t);
        return e;
    } else if (cmd == "del") {
        if (httpd_query_key_value(q, "id", a, sizeof(a)) == ESP_OK) Delete(atoi(a));
    } else if (cmd == "sdel") {
        if (httpd_query_key_value(q, "id", a, sizeof(a)) == ESP_OK) SchedDelete(atoi(a));
    }
    if (cmd == "reboot") {
        httpd_resp_send(r, "{}", 2);
        vTaskDelay(pdMS_TO_TICKS(1000));
        esp_restart();
    }
    cJSON* j = cJSON_CreateObject();
    cJSON_AddNumberToObject(j, "vol", Board::GetInstance().GetAudioCodec()->output_volume());
    cJSON_AddItemToObject(j, "audio", AudioJson());
    cJSON_AddBoolToObject(j, "guest", guest_on);
    cJSON* arr = cJSON_CreateArray();
    cJSON_AddItemToObject(j, "ch", arr);
    for (int i = 0; i < kCh; i++) {
        cJSON* o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "name", std::string(ch_name[i]).c_str());
        cJSON_AddBoolToObject(o, "on", ch_on[i]);
        cJSON_AddNumberToObject(o, "pin", ch_pin[i]);
        cJSON_AddItemToArray(arr, o);
    }
    std::string list = "التذكيرات:\n" + ListItems(0) + "\nالتسجيلات:\n" + ListItems(1) + "\nالملاحظات:\n" + ListItems(2) + "\nالذاكرة:\n" + ListItems(3) +
                       "\nالمجدول:\n" + SchedList() + "\nالقوايم:\n" + ListOp(0, "", "") +
                       "\nالموبايلات:\n" + PhoneMic("list", "");
    cJSON_AddStringToObject(j, "list", list.c_str());
    char* s = cJSON_PrintUnformatted(j);
    cJSON_Delete(j);
    if (!s) return ESP_FAIL;
    httpd_resp_set_type(r, "application/json");
    esp_err_t e = httpd_resp_send(r, s, HTTPD_RESP_USE_STRLEN);
    cJSON_free(s);
    return e;
}

// ---- تطبيق AuxMic: المنبه يرن على الموبايل ويتوقف منه ----
// زى المشروع القديم: من غير رقم سرى، بس لازم هيدر X-Voice (صفحة من موقع تانى ما تقدرش تبعته)
inline bool FromApp(httpd_req_t* r) {
    char v[4] = "";
    if (httpd_req_get_hdr_value_str(r, "X-Voice", v, sizeof(v)) == ESP_OK && !strcmp(v, "1")) return true;
    httpd_resp_set_status(r, "403 Forbidden");
    httpd_resp_send(r, "{}", 2);
    return false;
}

inline esp_err_t WebStatus(httpd_req_t* r) {
    if (!FromApp(r)) return ESP_OK;
    cJSON* j = cJSON_CreateObject();
    cJSON* arr = cJSON_AddArrayToObject(j, "fired");
    {
        app_seen = esp_timer_get_time();
        std::lock_guard<std::mutex> l(fired_mtx);
        if (fired_id && alarm_to != 1) {
            cJSON* o = cJSON_CreateObject();
            cJSON_AddNumberToObject(o, "id", fired_id);
            cJSON_AddNumberToObject(o, "t", 1);
            cJSON_AddStringToObject(o, "text", fired_text.empty() ? "تنبيه" : fired_text.c_str());
            cJSON_AddItemToArray(arr, o);
        }
    }
    char* s = cJSON_PrintUnformatted(j);
    cJSON_Delete(j);
    if (!s) return ESP_FAIL;
    httpd_resp_set_type(r, "application/json");
    esp_err_t e = httpd_resp_send(r, s, HTTPD_RESP_USE_STRLEN);
    cJSON_free(s);
    return e;
}

inline esp_err_t WebAck(httpd_req_t* r) {
    if (!FromApp(r)) return ESP_OK;
    char body[24];
    if (r->content_len && r->content_len < sizeof(body)) httpd_req_recv(r, body, r->content_len);
    ring_left = 0;
    if (playing_alarm) Stop();
    httpd_resp_set_type(r, "application/json");
    return httpd_resp_send(r, "{\"ok\":true}", HTTPD_RESP_USE_STRLEN);
}

// ---- مدير ملفات الكارت ----
inline std::string UrlDecode(const char* s) {
    std::string o;
    for (; *s; s++) {
        if (*s == '%' && isxdigit((unsigned char)s[1]) && isxdigit((unsigned char)s[2])) {
            char h[3] = {s[1], s[2], 0};
            o += (char)strtol(h, nullptr, 16);
            s += 2;
        } else o += *s;
    }
    return o;
}

// يمنع الخروج من الكارت ولمس ملفات الأسرار
inline bool SafePath(const std::string& p) {
    if (p.empty() || p[0] != '/') return false;
    if (p == "/") return true;
    std::string part;
    for (size_t i = 1; i <= p.size(); i++) {
        if (i < p.size() && p[i] != '/') {
            unsigned char c = p[i];
            if (c < 32 || c == '\\' || c == ':' || c == '~') return false;
            part += (char)tolower(c);
            continue;
        }
        if (part.empty() || part.front() == ' ' || part.back() == ' ' || part.back() == '.') return false;
        if (part.rfind("webpin.", 0) == 0 || part.rfind("tavily.", 0) == 0 || part.rfind("smtp.", 0) == 0 || part.rfind("hakim.", 0) == 0 || part.rfind("micsecret.", 0) == 0 || part.rfind("sip.", 0) == 0 || part.rfind("llm.", 0) == 0 || part.rfind("geminikey.", 0) == 0) return false;
        part.clear();
    }
    return true;
}

inline esp_err_t WebFiles(httpd_req_t* r) {
    if (!WebAuth(r)) return Deny(r);
    char q[32] = "", act[8] = "";
    std::vector<char> enc(768, 0), buf(1024);      // على الـ heap: حد الـ stack هنا 1536
    httpd_req_get_url_query_str(r, q, sizeof(q));
    httpd_query_key_value(q, "do", act, sizeof(act));
    if (httpd_req_get_hdr_value_str(r, "X-Path", enc.data(), enc.size()) != ESP_OK) return ESP_FAIL;
    std::string p = UrlDecode(enc.data()), cmd = act;
    if (!sd_ok || !SafePath(p)) return ESP_FAIL;
    std::string full = p == "/" ? std::string("/sdcard") : Path(p);

    if (cmd == "list") {
        DIR* d = opendir(full.c_str());
        if (!d) return ESP_FAIL;
        cJSON* arr = cJSON_CreateArray();
        int count = 0;
        while (dirent* e = readdir(d)) {
            std::string name = e->d_name;
            if (!SafePath("/" + name)) continue;
            struct stat st;
            if (stat((full + "/" + name).c_str(), &st) != 0) continue;
            cJSON* o = cJSON_CreateObject();
            cJSON_AddStringToObject(o, "n", name.c_str());
            cJSON_AddNumberToObject(o, "s", st.st_size);
            cJSON_AddBoolToObject(o, "d", S_ISDIR(st.st_mode));
            cJSON_AddItemToArray(arr, o);
            if (++count >= 200) break;
        }
        closedir(d);
        char* s = cJSON_PrintUnformatted(arr);
        cJSON_Delete(arr);
        if (!s) return ESP_FAIL;
        httpd_resp_set_type(r, "application/json");
        esp_err_t res = httpd_resp_send(r, s, HTTPD_RESP_USE_STRLEN);
        cJSON_free(s);
        return res;
    }
    if (cmd == "get") {
        FILE* f = fopen(full.c_str(), "rb");
        if (!f) return ESP_FAIL;
        httpd_resp_set_type(r, "application/octet-stream");
        size_t n;
        esp_err_t res = ESP_OK;
        while (res == ESP_OK && (n = fread(buf.data(), 1, buf.size(), f)) > 0) res = httpd_resp_send_chunk(r, buf.data(), n);
        fclose(f);
        return res == ESP_OK ? httpd_resp_send_chunk(r, nullptr, 0) : ESP_FAIL;
    }
    if (p == "/") return ESP_FAIL;
    if (cmd == "del") {
        if (remove(full.c_str()) != 0) return ESP_FAIL;
        return httpd_resp_send(r, "{}", 2);
    }
    if (cmd == "put") {
        std::string part = full + ".part";
        FILE* f = fopen(part.c_str(), "wb");
        if (!f) return ESP_FAIL;
        size_t left = r->content_len;
        int timeouts = 0;
        while (left > 0) {
            int n = httpd_req_recv(r, buf.data(), left < buf.size() ? left : buf.size());
            if (n == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < 5) continue;
            if (n <= 0 || fwrite(buf.data(), 1, n, f) != (size_t)n) break;
            left -= n;
        }
        bool ok = fclose(f) == 0 && left == 0;
        if (ok) {
            struct stat st;
            if (stat(full.c_str(), &st) == 0) {      // نسيب نسخة من القديم
                std::string old = full + ".old";
                remove(old.c_str());
                ok = rename(full.c_str(), old.c_str()) == 0;
            }
            ok = ok && rename(part.c_str(), full.c_str()) == 0;
        }
        if (!ok) { remove(part.c_str()); return ESP_FAIL; }
        return httpd_resp_send(r, "{}", 2);
    }
    return ESP_FAIL;
}

// تحديث الفيرموير: ملف التطبيق xiaozhi.bin مش merged-binary.bin
inline esp_err_t WebOta(httpd_req_t* r) {
    if (!WebAuth(r)) return Deny(r);
    const esp_partition_t* part = esp_ota_get_next_update_partition(nullptr);
    if (!part || r->content_len < 1024 || r->content_len > part->size) return ESP_FAIL;
    esp_ota_handle_t h = 0;
    std::vector<char> buf(1024);
    size_t left = r->content_len, have = 0;
    int timeouts = 0;
    bool first = true, ok = true;
    while (ok && left > 0) {
        size_t room = buf.size() - have;
        int n = httpd_req_recv(r, buf.data() + have, left < room ? left : room);
        if (n == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < 5) continue;
        if (n <= 0) { ok = false; break; }
        have += n;
        left -= n;
        if (have < buf.size() && left > 0) continue;
        if (first) {
            // علامة وصف التطبيق عند 32: ترفض الملف المدمج وأى ملف غلط
            static const unsigned char magic[4] = {0x32, 0x54, 0xCD, 0xAB};
            ok = (unsigned char)buf[0] == 0xE9 && memcmp(buf.data() + 32, magic, 4) == 0 &&
                 esp_ota_begin(part, OTA_WITH_SEQUENTIAL_WRITES, &h) == ESP_OK;
            first = false;
        }
        ok = ok && esp_ota_write(h, buf.data(), have) == ESP_OK;
        have = 0;
    }
    if (ok) ok = esp_ota_end(h) == ESP_OK && esp_ota_set_boot_partition(part) == ESP_OK;
    else if (h) esp_ota_abort(h);
    if (!ok) return ESP_FAIL;
    httpd_resp_send(r, "{}", 2);
    vTaskDelay(pdMS_TO_TICKS(1000));
    esp_restart();
    return ESP_OK;
}

// بعد ما الشبكة تشتغل (الساعة اتظبطت)، عشان ما نتعارضش مع صفحة إعداد الواى فاى
#include "panel_manage.h"

// صفحة IP وقت ربط الواى فاى بس: http://192.168.4.1:8080/ip
inline std::string QueryArg(const char* q, const char* key) {
    char v[128] = "";
    if (httpd_query_key_value(q, key, v, sizeof(v)) != ESP_OK) return "";
    std::string s = v;
    for (char& c : s)
        if (c == '+') c = ' ';
    return UrlDecode(s.c_str());
}

inline esp_err_t WebIpSetup(httpd_req_t* r) {
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    char q[384] = "";
    std::string msg;
    if (httpd_req_get_url_query_str(r, q, sizeof(q)) == ESP_OK) {
        std::string ssid = QueryArg(q, "ssid"), ip = QueryArg(q, "ip"), gw = QueryArg(q, "gw");
        esp_ip4_addr_t a = {}, g = {};
        size_t dot = ip.rfind('.');
        if (gw.empty() && dot != std::string::npos) gw = ip.substr(0, dot) + ".1";
        if (ssid.empty() || esp_netif_str_to_ip4(ip.c_str(), &a) != ESP_OK ||
            esp_netif_str_to_ip4(gw.c_str(), &g) != ESP_OK || a.addr == g.addr ||
            (a.addr & 0x00FFFFFF) != (g.addr & 0x00FFFFFF)) {
            msg = "البيانات غلط. راجع اسم الشبكة والـ IP";
        } else {
            cJSON* j = cJSON_CreateObject();
            cJSON_AddStringToObject(j, "ssid", ssid.c_str());
            cJSON_AddStringToObject(j, "ip", ip.c_str());
            cJSON_AddStringToObject(j, "gateway", gw.c_str());
            cJSON_AddStringToObject(j, "mask", "255.255.255.0");
            cJSON_AddStringToObject(j, "dns", gw.c_str());
            char* out = cJSON_PrintUnformatted(j);
            cJSON_Delete(j);
            bool ok = false;
            if (out && sd_ok) {
                if (FILE* f = fopen(Path("/netip.json").c_str(), "wb")) {
                    ok = fputs(out, f) >= 0;
                    ok = fclose(f) == 0 && ok;
                }
            }
            if (out) cJSON_free(out);
            msg = ok ? "اتحفظ. ارجع لصفحة الواى فاى وكمل الربط" : "الحفظ فشل. اتأكد من كارت SD";
        }
    }
    std::string page =
        "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
        "<style>*{box-sizing:border-box}body{margin:0;padding:8px;background:transparent;font:16px system-ui,Tahoma,sans-serif}"
        "div{background:#fff;color:#17202a;border:1px solid #d5dde8;border-radius:14px;padding:14px;max-width:420px;margin:0 auto}"
        "h3{margin:0 0 8px;font-size:18px;color:#2563eb;text-align:center}"
        "input{width:100%;padding:9px;margin:2px 0 8px;border:1px solid #d5dde8;border-radius:10px;font:inherit;background:#fff;color:#17202a}"
        "button{width:100%;padding:10px;border:0;border-radius:10px;background:#2563eb;color:#fff;font:inherit}</style>"
        "<body dir=rtl><div><h3>IP صفحة الإعدادات</h3>" + msg +
        "<form action=/ip>اسم شبكة الواى فاى<input name=ssid required dir=ltr>"
        "IP اللوحة<input name=ip required placeholder=192.168.1.200 inputmode=decimal dir=ltr>"
        "IP الراوتر (سيبه فاضى لو آخره .1)<input name=gw inputmode=decimal dir=ltr><button>حفظ الـ IP</button></form>"
        "<p style='text-align:center'><a href='http://192.168.4.1:8080/' target=_top>لوحة التحكم من غير نت ⬅</a></p></div>";
    return httpd_resp_send(r, page.c_str(), HTTPD_RESP_USE_STRLEN);
}

// إعدادات النداء: /wake?th=35&reply=1&idle=10
inline esp_err_t WebWake(httpd_req_t* r) {
    if (!WebAuth(r)) return Deny(r);
    char q[384] = "", v[8];
    if (httpd_req_get_url_query_str(r, q, sizeof(q)) == ESP_OK) {
        Settings s("panel", true);
        std::string word = QueryArg(q, "name");     // الاسم المكتوب هو المسموع والظاهر
        for (char& c : word) c = tolower((unsigned char)c);
        if (word.size() >= 3 && word.size() <= 30 &&
            word.find_first_not_of("abcdefghijklmnopqrstuvwxyz ") == std::string::npos)
        {
            s.SetString("wake_word2", word);
            s.SetString("wake_name2", word);
        }
        if (httpd_query_key_value(q, "th", v, sizeof(v)) == ESP_OK) {
            int n = atoi(v);
            if (n >= 10 && n <= 70) s.SetInt("wake_th2", n);
        }
        if (httpd_query_key_value(q, "idle", v, sizeof(v)) == ESP_OK) {
            int n = atoi(v);
            if (n >= 5 && n <= 60) { talk_idle_ms = n * 1000; s.SetInt("wake_idle2", n); }
        }
    }
    Settings s("panel", false);
    cJSON* j = cJSON_CreateObject();
    cJSON_AddStringToObject(j, "name", s.GetString("wake_name2", CONFIG_CUSTOM_WAKE_WORD_DISPLAY).c_str());
    cJSON_AddStringToObject(j, "word", s.GetString("wake_word2", CONFIG_CUSTOM_WAKE_WORD).c_str());
    cJSON_AddNumberToObject(j, "th", s.GetInt("wake_th2", CONFIG_CUSTOM_WAKE_WORD_THRESHOLD));
    cJSON_AddNumberToObject(j, "idle", talk_idle_ms / 1000);
    char* out = cJSON_PrintUnformatted(j);
    cJSON_Delete(j);
    if (!out) return ESP_FAIL;
    httpd_resp_set_type(r, "application/json");
    esp_err_t err = httpd_resp_send(r, out, HTTPD_RESP_USE_STRLEN);
    cJSON_free(out);
    return err;
}

}  // namespace panel
#include "panel_relays.h"
#include "panel_quranpick.h"
#include "panel_tune.h"
#include "panel_netpage.h"
#include "panel_setup.h"
#include "panel_oldui.h"
namespace panel {

inline void StartWeb(bool setup) {
    static httpd_handle_t server = nullptr;
    static bool setup_now = false;
    if (server && setup != setup_now) { httpd_stop(server); server = nullptr; }
    if (server) return;
    setup_now = setup;
    httpd_config_t c = HTTPD_DEFAULT_CONFIG();
    if (setup) {                         // صفحة xiaozhi واخدة البورت 80
        c.server_port = setup ? 8080 : 80;   // 80 مشغول بصفحة الواى فاى وقت الإعداد بس
        c.ctrl_port = 32769;
        c.max_open_sockets = 3;
        c.lru_purge_enable = true;
    }
    c.stack_size = 12288;                // طلبات HTTPS من صفحة /learn
    c.max_uri_handlers = 48;
    c.uri_match_fn = httpd_uri_match_wildcard;
    if (httpd_start(&server, &c) != ESP_OK) { server = nullptr; return; }
    httpd_uri_t page = {};
    page.uri = "/"; page.method = HTTP_GET; page.handler = WebPage;
    httpd_register_uri_handler(server, &page);
    httpd_uri_t api = {};
    api.uri = "/api"; api.method = HTTP_POST; api.handler = WebApi;
    httpd_register_uri_handler(server, &api);
    httpd_uri_t set = {};
    set.uri = "/settings"; set.method = HTTP_POST; set.handler = WebSettings;
    httpd_register_uri_handler(server, &set);
    httpd_uri_t files = {};
    files.uri = "/files"; files.method = HTTP_POST; files.handler = WebFiles;
    httpd_register_uri_handler(server, &files);
    httpd_uri_t ota = {};
    ota.uri = "/ota"; ota.method = HTTP_POST; ota.handler = WebOta;
    httpd_register_uri_handler(server, &ota);
    httpd_uri_t status = {};
    status.uri = "/api/status"; status.method = HTTP_GET; status.handler = WebStatus;
    httpd_register_uri_handler(server, &status);
    httpd_uri_t ack = {};
    ack.uri = "/api/ack"; ack.method = HTTP_POST; ack.handler = WebAck;
    httpd_register_uri_handler(server, &ack);
    if (setup) {
        httpd_uri_t ip = {};
        ip.uri = "/ip"; ip.method = HTTP_GET; ip.handler = WebIpSetup;
        httpd_register_uri_handler(server, &ip);
    }
    httpd_uri_t wake = {};
    wake.uri = "/wake"; wake.method = HTTP_POST; wake.handler = WebWake;
    httpd_register_uri_handler(server, &wake);
    RegisterLearn(server);
    RegisterManage(server);
    RegisterRelays(server);
    RegisterQuranPick(server);
    RegisterTune(server);
    RegisterNetPage(server);
    RegisterSetupPage(server);
    RegisterOldUi(server);
}

}  // namespace panel
