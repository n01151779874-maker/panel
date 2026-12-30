// الإعدادات (زى قايمة السوفت القديم): /setup
#pragma once

namespace panel {

static const char SETUP_HTML[] = R"HTML(<!doctype html><html dir=rtl lang=ar><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>الإعدادات</title>
<style>*{box-sizing:border-box}body{margin:0;padding:12px;background:#0f172a;color:#e2e8f0;font:16px system-ui,Tahoma}a{color:#60a5fa}details{background:#1e293b;border-radius:14px;padding:12px;margin:8px 0}summary{font-weight:700}label{display:block;margin-top:8px;color:#94a3b8}input,textarea,button{font:inherit;width:100%;padding:10px;margin-top:6px;border-radius:10px;border:1px solid #334155;background:#0f172a;color:#e2e8f0}input[type=checkbox]{width:auto}button{border:0;background:#2563eb;color:#fff}pre{white-space:pre-wrap}a.m{display:block;background:#1e293b;border-radius:14px;padding:12px;margin:8px 0}</style>
<a href="/">→ الرئيسية</a><h3>⚙️ الإعدادات</h3><a class=m href=/net>📶 الشبكة وكلمات المرور</a><a class=m href=/relays>🔌 الريلايات</a>
<details open><summary>📖 القرآن الكريم</summary><div id=qbox></div></details>
<details><summary>🔊 المضخم ومستويات الصوت</summary><label>الصوت العام</label><input id=vol type=number min=0 max=100><label>أصوات وتسجيلات (القرآن والإذاعة والباقى من الصفحة الرئيسية)</label><input id=media type=number><label>المنبه</label><input id=alarm type=number><label>المكالمة</label><input id=call type=number><label>المنبه بعد (القيمة المحفوظة)</label><input id=alarm_to type=number><button id=sa>حفظ</button></details>
<details><summary>🎙️ ضبط المايك</summary><div data-tune=mic></div></details>
<details><summary>🗣️ زر النداء</summary><div data-tune=wake></div></details>
<details><summary>📞 زر المكالمات</summary><div data-tune=call></div></details>
<details><summary>⏺️ تسجيل تجربة</summary><button id=r1>تسجيل 10 ثوانى</button><button id=r0>إيقاف التسجيل</button></details>
<details><summary>🗣️ ألفاظ الأوامر الصوتية</summary><label>سطر لكل لفظ: اللفظ = الأمر. الحفظ بيستبدل المحفوظ كله.</label><textarea id=al rows=5 placeholder="نور الدنيا = شغل نور الصالة"></textarea><button id=sl>حفظ الألفاظ</button></details>
<details><summary>👥 الأشخاص</summary><label>سطر لكل شخص: الاسم , حساب SIP , البريد. الحفظ بيستبدل المحفوظ كله.</label><textarea id=ct rows=5></textarea><button id=sc>حفظ الأشخاص</button><label>وضع الضيف: الباسورد (4-8 أرقام)</label><input id=gp type=password inputmode=numeric><button id=g1>تشغيل وضع الضيف</button><button id=g0>إلغاؤه</button></details>
<details><summary>🗓️ التذكيرات والملاحظات</summary><input id=rt placeholder=التذكير maxlength=60><input id=ra type=datetime-local><button id=rb>إضافة تذكير</button><input id=nt placeholder="عنوان الملاحظة" maxlength=40><textarea id=nb rows=3></textarea><button id=ns>حفظ الملاحظة</button></details>
<details><summary>🧠 الذاكرة الدائمة</summary><input id=me placeholder="معلومة تتحفظ"><button id=mm>حفظ</button></details>
<details><summary>📋 المحفوظ حالياً</summary><pre id=ls></pre></details>
<details><summary>💾 إدارة الملفات وبطاقة SD</summary><button id=up>فوق</button><b id=cwd dir=ltr></b><div id=fl></div><input id=uf type=file><button id=ub>رفع الملف هنا</button></details>
<details><summary>⬆️ تحديث الجهاز</summary><input id=of type=file accept=.bin><button id=ob>تحديث</button></details>
<script>
let pin=sessionStorage.p||'1',dir='/';
async function req(u,body,h){const r=await fetch(u,{method:'POST',headers:{'X-Pin':pin,...h},body});
if(r.status==401){const p=prompt('باسورد الضيف');if(p){pin=sessionStorage.p=p;return req(u,body,h)}}if(!r.ok){alert('فشل');throw 0}return r}
const send=async o=>{const j=await(await req('/settings',JSON.stringify(o))).json();alert(j.msg||(j.ok?'اتحفظ':'فشل'));load()};
const file=(f,o)=>confirm('هيستبدل المحفوظ. متأكد؟')&&send({file:f,value:JSON.stringify(o)});
const N=['media','alarm','call','alarm_to'];
async function load(){const s=await(await req('/api?do=state')).json();vol.value=s.vol;N.forEach(k=>window[k].value=s.audio[k]);ls.textContent=s.list}
const audio=()=>{const a={};N.forEach(k=>a[k]=+window[k].value);return send({audio:a})};
sa.onclick=async()=>{const v=+vol.value;await audio();send({volume:v})};
let T;
r1.onclick=()=>send({rec:'اختبار المايك',secs:10});r0.onclick=()=>send({recstop:true});
const lines=t=>t.value.split('\n').map(x=>x.trim()).filter(x=>x);
sl.onclick=()=>{const o={};lines(al).forEach(x=>{const[a,b]=x.split('=').map(y=>y.trim());if(a&&b)o[a]=b});if(Object.keys(o).length)file('aliases',o)};
sc.onclick=()=>{const a=lines(ct).map(x=>{const[n,u,e]=x.split(/[,،]/).map(y=>y.trim());return{n,u:u||'',e:e||''}});if(a.length)file('contacts',a)};
g1.onclick=()=>send({guest:true,pass:gp.value});g0.onclick=()=>send({guest:false,pass:gp.value});
rb.onclick=()=>rt.value&&ra.value&&send({rem:rt.value,at:ra.value});ns.onclick=()=>nt.value&&nb.value&&send({note:nt.value,body:nb.value});mm.onclick=()=>me.value&&send({mem:me.value});
const fx=(op,p,b)=>req('/files?do='+op,b,{'X-Path':encodeURIComponent(p)}),join=n=>(dir=='/'?'':dir)+'/'+n;
const btn=(t,f)=>{const b=document.createElement('button');b.textContent=t;b.onclick=f;return b};
async function files(){const a=await(await fx('list',dir)).json();cwd.textContent=dir;fl.textContent='';a.forEach(f=>{const d=document.createElement('div');
if(f.d)d.append(btn('📁 '+f.n,()=>{dir=join(f.n);files()}));else d.append(btn('🗑️ '+f.n+' ('+f.s+')',async()=>{if(confirm('مسح '+f.n+'؟')){await fx('del',join(f.n));files()}}));fl.append(d)})}
up.onclick=()=>{dir=dir.slice(0,dir.lastIndexOf('/'))||'/';files()};
ub.onclick=async()=>{const f=uf.files[0];if(f&&confirm('رفع '+f.name+'؟')){await fx('put',join(f.name),f);files()}};
ob.onclick=async()=>{const f=of.files[0];if(f&&confirm('تحديث بالملف '+f.name+'؟')){await req('/ota',f);alert('تم، اللوحة هتعيد التشغيل')}};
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
