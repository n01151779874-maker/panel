// الإعدادات العامة وجهات الاتصال: /setup
#pragma once

namespace panel {

static const char SETUP_HTML[] = R"HTML(<!doctype html><html dir=rtl lang=ar><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>إعدادات اللوحة</title>
<style>*{box-sizing:border-box}body{margin:0;padding:12px;background:#0f172a;color:#e2e8f0;font:16px system-ui,Tahoma}a{color:#60a5fa}details{background:#1e293b;border-radius:14px;padding:12px;margin:8px 0}summary{font-weight:700}label{display:block;margin-top:8px;color:#94a3b8}input,textarea,button{font:inherit;width:100%;padding:10px;margin-top:6px;border-radius:10px;border:1px solid #334155;background:#0f172a;color:#e2e8f0}input[type=checkbox]{width:auto}button{border:0;background:#2563eb;color:#fff}pre{white-space:pre-wrap}a.m{display:block;background:#1e293b;border-radius:14px;padding:12px;margin:8px 0}.contact{display:grid;grid-template-columns:1fr 1fr;gap:6px;background:#0f172a;border:1px solid #334155;border-radius:10px;padding:8px;margin:8px 0}.contact input{min-width:0}.contact .wide{grid-column:1/-1}.contact button{background:#b91c1c}</style>
<a href="/">→ الرئيسية</a><h3>⚙️ إعدادات اللوحة</h3>
<a class=m href=/keys>🔑 مفاتيح الخدمات والروابط</a><a class=m href=/net>📶 إعدادات الشبكة</a><a class=m href=/relays>🔌 الريلايات</a>
<details><summary>🔊 المضخم ومستويات الصوت</summary><label>الصوت العام <b id="vol_v"></b><input id="vo" type="range" min="0" max="100" value="70"></label>
<label style="display:block">💬 المحادثة <b></b><input type="range" data-vol="v_chat" min="10" max="100"></label>
<label style="display:block">📖 القرآن <b></b><input type="range" data-vol="v_quran" min="0" max="100"></label>
<label style="display:block">📻 الإذاعة <b></b><input type="range" data-vol="v_radio" min="0" max="100"></label>
<label style="display:block">🎙️ الشعراوى <b></b><input type="range" data-vol="v_shaarawy" min="0" max="100"></label>
<label style="display:block">🔔 أصوات وتسجيلات <b></b><input type="range" data-vol="media" min="0" max="100"></label>
<label style="display:block">📞 المكالمات <b></b><input type="range" data-vol="call" min="10" max="100"></label>
<label style="display:block">⏰ المنبه <b></b><input type="range" data-vol="alarm" min="10" max="100"></label>
<label>المنبه يرن على <select id="at"><option value="0">اللوحة والموبايل</option><option value="1">اللوحة بس</option><option value="2">الموبايل بس</option></select></label>
<button id=volsave>حفظ على SD</button></details>
<details><summary>🗣️ إعدادات النداء</summary>اسم النداء (بالإنجليزى)<br><input id=wn maxlength=30 dir=ltr placeholder=alexa><br>
حساسية النداء (رقم أكبر = أقل حساسية): <b id=wv></b><br><input type=range id=wt min=10 max=70 oninput="wv.textContent=this.value">

يقفل الحوار بعد سكوت (ثوانى): <input type=number id=wi min=5 max=60>
<br><small id=ws>الاسم والحساسية بيتطبقوا بعد إعادة التشغيل</small>
<button id="wksave">حفظ على SD</button>
<div data-tune=wake></div></details>
<details><summary>🎙️ مايك المحادثة</summary><div data-tune=chat></div></details>
<details><summary>📞 مايك المكالمات والرنين</summary><div data-tune=call></div></details>
<details><summary>📞 حساب SIP للوحة (المكالمات عبر الإنترنت)</summary><p id="sst"></p>
<input id="ssv" dir="ltr" placeholder="sip.linphone.org" autocapitalize="none"><input id="sdm" dir="ltr" placeholder="الدومين (سيبه فاضى لو نفس السيرفر)" autocapitalize="none"><input id="su" dir="ltr" placeholder="اسم المستخدم" autocapitalize="none"><input id="spw" type="password" autocomplete="new-password" placeholder="باسورد الحساب (مطلوب عند الحفظ)"><button id="ssave">حفظ على SD</button><button id="sboot">إعادة تشغيل</button></details>
<details><summary>🗣️ ألفاظ الأوامر</summary><div id=vag></div><button id=vas>حفظ على SD</button></details>
<details><summary>📚 ملفات معرفة المساعد</summary><input id=kf type=file multiple accept=.txt,.csv,.md><button id=kup>رفع</button><button id=kr>تحديث</button><div id=kl></div></details>
<details><summary>📱 مايكات الموبايل</summary><pre id=phl>...</pre><button id=phr>تحديث القايمة</button><input id=pn placeholder="اسم الموبايل أو all"><button id=p1>تشغيل</button><button id=p0>إيقاف</button><input id=phs type=password placeholder="كلمة السر (8 حروف فأكتر)"><button id=phsave>حفظ على SD</button></details>
<details><summary>👥 جهات اتصال المكالمات والبريد</summary><p>ضيف أكتر من شخص. الاسم مطلوب، وحط حساب SIP للاتصال بالبُعد أو البريد للإيميل (وممكن الاتنين). كل صف بيتحفظ في contacts.json على SD.</p><div id=ct></div><button id=ca>＋ إضافة شخص</button><button id=sc>💾 حفظ جهات الاتصال على SD</button></details>
<details><summary>🔐 وضع الضيف</summary><label>الباسورد (4-8 أرقام)</label><input id=gp type=password inputmode=numeric><button id=g1>تشغيل وضع الضيف</button><button id=g0>إلغاؤه</button></details>
<details><summary>🧠 الذاكرة الدائمة</summary><input id=me placeholder="معلومة تتحفظ"><button id=mm>حفظ على SD</button></details>
<details><summary>💾 إدارة الملفات وبطاقة SD</summary><button id=up>فوق</button><b id=cwd dir=ltr></b><div id=fl></div><input id=uf type=file><button id=ub>رفع الملف هنا</button></details>
<details><summary>⬆️ تحديث الجهاز</summary><input id=of type=file accept=.bin><button id=ob>تحديث</button><button id=rs>إعادة تشغيل اللوحة</button></details>
<script>
let pin=sessionStorage.p||'1',dir='/';const $=id=>document.getElementById(id);
async function req(u,body,h){const r=await fetch(u,{method:'POST',headers:{'X-Pin':pin,...h},body});
if(r.status==401){const p=prompt('باسورد الضيف');if(p){pin=sessionStorage.p=p;return req(u,body,h)}}if(!r.ok){alert('فشل');throw 0}return r}
const send=async o=>{const j=await(await req('/settings',JSON.stringify(o))).json();alert(j.msg||(j.ok?'اتحفظ':'فشل'));load();return j};
const file=(f,o)=>confirm('هيستبدل المحفوظ. متأكد؟')&&send({file:f,value:JSON.stringify(o)});
const act=send,rs_=()=>confirm('إعادة تشغيل اللوحة؟')&&req('/api?do=reboot');rs.onclick=rs_;sboot.onclick=rs_;
let al={},loaded=false;
const post=async o=>(await req('/settings',JSON.stringify(o))).json();
async function load(){const s=await(await req('/api?do=state')).json();vo.value=s.vol;vol_v.textContent=s.vol+'٪';
document.querySelectorAll('[data-vol]').forEach(e=>{e.value=s.audio[e.dataset.vol];e.previousElementSibling.textContent=e.value+'٪'});at.value=s.audio.alarm_to}
document.querySelectorAll('[data-vol]').forEach(e=>e.oninput=()=>e.previousElementSibling.textContent=e.value+'٪');vo.oninput=()=>vol_v.textContent=vo.value+'٪';
volsave.onclick=async()=>{const a={alarm_to:+at.value};document.querySelectorAll('[data-vol]').forEach(e=>a[e.dataset.vol]=+e.value);await send({audio:a});await send({volume:+vo.value})};
const account=async()=>{try{const d=JSON.parse((await post({get:true})).msg);ssv.value=d.srv||'';sdm.value=d.dom||'';su.value=d.user||'';sst.textContent=!d.user?'الحساب مش متسجل':d.reg?'✅ متصل':'⚠️ محفوظ بس مش متصل';al=d.aliases||{};drawAliases();loaded=true}catch{sst.textContent='تعذر قراءة المحفوظ'}};
function addContact(c={}){const row=document.createElement('div');row.className='contact';
const field=(key,placeholder,type='text',wide=false)=>{const i=document.createElement('input');i.dataset.key=key;i.placeholder=placeholder;i.type=type;i.value=c[key]||'';i.dir=key==='e'||key==='u'?'ltr':'auto';if(wide)i.className='wide';row.appendChild(i)};
field('n','الاسم');field('u','حساب SIP أو رقم/URI');field('e','البريد الإلكتروني','email',true);
const del=document.createElement('button');del.className='wide';del.textContent='حذف الشخص';del.onclick=()=>row.remove();row.appendChild(del);$('ct').appendChild(row)}
function contactValues(){return [...$('ct').querySelectorAll('.contact')].map(r=>{const o={};r.querySelectorAll('[data-key]').forEach(i=>o[i.dataset.key]=i.value.trim());return o}).filter(c=>c.n||c.u||c.e)}
async function loadContacts(){try{const outer=await(await req('/settings',JSON.stringify({get:true}))).json();const saved=outer.msg?JSON.parse(outer.msg):{};const a=Array.isArray(saved.contacts)?saved.contacts:[];$('ct').textContent='';if(a.length)a.forEach(addContact);else addContact()}catch{$('ct').textContent='';addContact()}}
$('ca').onclick=()=>addContact();$('sc').onclick=async()=>{const a=contactValues();if(!a.length)return alert('ضيف شخص واحد على الأقل');if(a.some(c=>!c.n||(!c.u&&!c.e)))return alert('كل شخص لازم له اسم، وحساب SIP أو بريد على الأقل');if(await file('contacts',a))loadContacts()};
async function bootContacts(){await loadContacts()};bootContacts();
g1.onclick=()=>send({guest:true,pass:gp.value});g0.onclick=()=>send({guest:false,pass:gp.value});
mm.onclick=()=>me.value&&send({mem:me.value});
const fx=(op,p,b)=>req('/files?do='+op,b,{'X-Path':encodeURIComponent(p)}),join=n=>(dir=='/'?'':dir)+'/'+n;
const btn=(t,f)=>{const b=document.createElement('button');b.textContent=t;b.onclick=f;return b};
async function files(){const a=await(await fx('list',dir)).json();cwd.textContent=dir;fl.textContent='';a.forEach(f=>{const d=document.createElement('div');
if(f.d)d.append(btn('📁 '+f.n,()=>{dir=join(f.n);files()}));else d.append(btn('🗑️ '+f.n+' ('+f.s+')',async()=>{if(confirm('مسح '+f.n+'؟')){await fx('del',join(f.n));files()}}));fl.append(d)})}
up.onclick=()=>{dir=dir.slice(0,dir.lastIndexOf('/'))||'/';files()};
ub.onclick=async()=>{const f=uf.files[0];if(f&&confirm('رفع '+f.name+'؟')){await fx('put',join(f.name),f);files()}};
ob.onclick=async()=>{const f=of.files[0];if(f&&confirm('تحديث بالملف '+f.name+'؟')){await req('/ota',f);alert('تم، اللوحة هتعيد التشغيل')}};
const CMD=[['شغل','تشغيل جهاز'],['اقفل','إيقاف جهاز'],['منبه','منبه'],['فكرني','تذكير'],['الغي','إلغاء'],['وقف','إيقاف الصوت'],['اتصل','اتصال'],['شغل قرآن','القرآن'],['شغل راديو','الإذاعة'],['اكتب ملاحظة','ملاحظة'],['الساعة','الساعة'],['الطقس','الطقس'],['ابحث','بحث'],['ارفع الصوت','رفع الصوت'],['وطي الصوت','خفض الصوت'],['اقفل الكل','إطفاء الكل'],['افتكر','الذاكرة']];
const phraseRow=(box,v)=>{const w=document.createElement('div'),x=document.createElement('input'),d=document.createElement('button');x.value=v;x.maxLength=63;d.textContent='✖';d.onclick=()=>w.remove();w.append(x,d);box.append(w)};
function drawAliases(){vag.textContent='';const known=CMD.map(c=>c[0]);
[...CMD,...[...new Set(Object.values(al))].filter(v=>!known.includes(v)).map(v=>[v,v])].forEach(([cmd,label])=>{const g=document.createElement('details'),s=document.createElement('summary'),box=document.createElement('div'),a=document.createElement('button');
s.textContent=label+' ← '+cmd;box.dataset.cmd=cmd;Object.keys(al).filter(k=>al[k]===cmd).forEach(k=>phraseRow(box,k));a.textContent='➕ إضافة';a.onclick=()=>{if(box.children.length<8)phraseRow(box,'')};g.append(s,box,a);vag.append(g)})}
vas.onclick=()=>{if(!loaded)return alert('المحفوظ ما اتقراش، حدّث الصفحة');const o={};vag.querySelectorAll('[data-cmd]').forEach(b=>b.querySelectorAll('input').forEach(x=>{const k=x.value.trim();if(k)o[k]=b.dataset.cmd}));al=o;act({file:'aliases',value:JSON.stringify(o)})};
ssave.onclick=()=>{if(!su.value||!spw.value)return alert('اكتب اسم المستخدم والباسورد');
act({file:'sip',value:JSON.stringify({server:ssv.value.trim()||'sip.linphone.org',user:su.value.trim(),domain:sdm.value.trim(),pass:spw.value})});spw.value=''};
const phones=async()=>{try{phl.textContent=(await post({phones:true})).msg}catch{phl.textContent='تعذر قراءة الموبايلات'}};
phones();phr.onclick=phones;
phsave.onclick=()=>{if(phs.value.length<8)return alert('8 حروف على الأقل');act({file:'micsecret',value:phs.value});phs.value=''};
const phone=async on=>{if(!pn.value)return;await act({phone:pn.value,on});phones()};p1.onclick=()=>phone(true);p0.onclick=()=>phone(false);
const mk=btn;
const know=async()=>{try{const a=await(await fx('list','/knowledge')).json();kl.textContent='';a.forEach(f=>{const r=document.createElement('div');r.append(f.n+' ',mk('مسح',async()=>{if(confirm('مسح '+f.n+'؟')){await fx('del','/knowledge/'+f.n);know()}}));kl.append(r)})}catch{}};
kr.onclick=know;kup.onclick=async()=>{for(const f of kf.files){if(!/\.(txt|csv|md)$/i.test(f.name)){alert('نوع غير مدعوم: '+f.name);continue}await fx('put','/knowledge/'+f.name,f)}know()};
account();know();
const wk=q=>fetch('/wake'+q,{method:'POST',headers:{'X-Pin':pin}}).then(r=>{if(!r.ok)throw 0;return r.json()});
for(const e of [wn,wt,wi])e.onchange=()=>wk('?name='+encodeURIComponent(wn.value)+'&th='+wt.value+'&idle='+wi.value)
.then(()=>ws.textContent='اتحفظ ✓').catch(()=>ws.textContent='الحفظ فشل');
wksave.onclick=()=>{const n=document.getElementById('nth');wk('?name='+encodeURIComponent(wn.value)+'&th='+wt.value+'&idle='+wi.value+(n&&n.dataset.set?'&nth='+n.value:''))
.then(j=>alert(j.sd?'اتحفظ على SD':'الحفظ على الكارت فشل')).catch(()=>alert('الحفظ فشل'))};
wk('').then(j=>{wn.value=j.word;wt.value=j.th;wv.textContent=j.th;wi.value=j.idle}).catch(()=>{});
load();files();
</script><script src=/qp.js></script><script src=/tune.js></script><script src=/icons.js></script></html>)HTML";

inline void RegisterSetupPage(httpd_handle_t server) {
    httpd_uri_t u = {};
    u.uri = "/setup"; u.method = HTTP_GET;
    u.handler = [](httpd_req_t* r) -> esp_err_t {
        httpd_resp_set_type(r, "text/html; charset=utf-8");
        return httpd_resp_send(r, SETUP_HTML, HTTPD_RESP_USE_STRLEN);
    };
    httpd_register_uri_handler(server, &u);
}

}  // namespace panel
