// صفحة الشبكة وكلمات المرور (زى السوفت القديم): /net
#pragma once

namespace panel {

static const char NET_HTML[] = R"HTML(<!doctype html><html dir=rtl lang=ar><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>الشبكة وكلمات المرور</title>
<style>*{box-sizing:border-box}body{margin:0;padding:12px;background:#0f172a;color:#e2e8f0;font:16px system-ui,Tahoma}a{color:#60a5fa}.f{background:#1e293b;border-radius:14px;padding:12px;margin:10px 0}
label{display:block;margin-top:8px;color:#94a3b8}input,button{font:inherit;width:100%;padding:11px;border-radius:10px;border:1px solid #334155;background:#0f172a;color:#e2e8f0}button{border:0;background:#2563eb;color:#fff;margin-top:10px}</style>
<a href="/">→ الرئيسية</a><h3>📶 الشبكة وكلمات المرور</h3>
<div class=f><b>📶 الوايفاي</b><label>اسم الشبكة (SSID)</label><input id=ssid maxlength=32 autocomplete=off autocapitalize=none><label>باسورد الوايفاي (8 حروف على الأقل)</label><input id=wpass type=password maxlength=63 autocomplete=new-password><button onclick=wifi()>💾 حفظ الوايفاي</button></div>
<div class=f><b>📞 حساب الاتصال SIP</b><label>السيرفر</label><input id=srv maxlength=63 autocapitalize=none placeholder=sip.linphone.org><label>اسم المستخدم</label><input id=user maxlength=47 autocomplete=off autocapitalize=none><label>باسورد الحساب</label><input id=spass type=password maxlength=63 autocomplete=new-password><button onclick=sip()>💾 حفظ الحساب</button></div>
<div class=f><b>✉️ حساب البريد للإرسال</b><label>بريد Gmail المرسل</label><input id=mu type=email maxlength=63 autocapitalize=none><label>كلمة مرور التطبيقات</label><input id=mp type=password maxlength=64 autocomplete=new-password><label>لا تضع كلمة مرور Gmail العادية؛ استخدم App Password.</label><button onclick=mail()>💾 حفظ بريد الإرسال على SD</button></div>
<button style="background:#607d8b" onclick=boot()>🔄 إعادة تشغيل</button>
<script>
const $=i=>document.getElementById(i),v=i=>$(i).value.trim();let pin=sessionStorage.p||'1';
async function call(u,body){const r=await fetch(u,{method:'POST',headers:{'X-Pin':pin},body});
if(r.status==401){const p=prompt('الرقم السرى');if(p){pin=sessionStorage.p=p;return call(u,body)}}if(!r.ok)throw 0;return r.json()}
const send=o=>call('/settings',JSON.stringify(o)).then(j=>alert(j.msg||(j.ok?'اتحفظ':'فشل'))).catch(()=>alert('فشل الاتصال'));
const file=(f,o)=>send({file:f,value:JSON.stringify(o)});
function wifi(){if(v('ssid')&&confirm('حفظ شبكة '+v('ssid')+'؟'))send({wifi:v('ssid'),pass:$('wpass').value})}
function sip(){if(!v('user')||!$('spass').value)return alert('اكتب المستخدم والباسورد');file('sip',{server:v('srv')||'sip.linphone.org',user:v('user'),pass:$('spass').value})}
function mail(){if(!v('mu')||!$('mp').value)return alert('اكتب البريد وكلمة المرور');file('smtp',{user:v('mu'),pass:$('mp').value.replace(/ /g,'')})}
function boot(){if(confirm('إعادة تشغيل اللوحة؟'))call('/api?do=reboot').catch(()=>0)}
</script><script src=/icons.js></script></html>)HTML";

inline void RegisterNetPage(httpd_handle_t server) {
    httpd_uri_t u = {};
    u.uri = "/net"; u.method = HTTP_GET;
    u.handler = [](httpd_req_t* r) -> esp_err_t {
        httpd_resp_set_type(r, "text/html; charset=utf-8");
        return httpd_resp_send(r, NET_HTML, HTTPD_RESP_USE_STRLEN);
    };
    httpd_register_uri_handler(server, &u);
}

}  // namespace panel
