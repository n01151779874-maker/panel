// صفحة الشبكة فقط: Wi-Fi وIP ثابت؛ حساب SIP والبريد في صفحتيهما المنفصلتين
#pragma once

namespace panel {

static const char NET_HTML[] = R"HTML(<!doctype html><html dir=rtl lang=ar><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>الشبكة</title>
<style>*{box-sizing:border-box}body{margin:0;padding:12px;background:#0f172a;color:#e2e8f0;font:16px system-ui,Tahoma}a{color:#60a5fa}.f{background:#1e293b;border-radius:14px;padding:12px;margin:10px 0}
label{display:block;margin-top:8px;color:#94a3b8}input,button{font:inherit;width:100%;padding:11px;border-radius:10px;border:1px solid #334155;background:#0f172a;color:#e2e8f0}button{border:0;background:#2563eb;color:#fff;margin-top:10px}</style>
<a href="/">→ الرئيسية</a> | <a href="/keys">مفاتيح الخدمات</a> | <a href="/setup">حساب SIP</a><h3>📶 إعدادات الشبكة</h3>
<div class=f><b>📶 الواي فاي</b><label>اسم الشبكة (SSID)</label><input id=ssid maxlength=32 autocomplete=off autocapitalize=none dir=ltr><label>باسورد الواي فاي (اتركه فاضي لو هتستخدم شبكة مفتوحة)</label><input id=wpass type=password maxlength=63 autocomplete=new-password dir=ltr><button onclick=wifi()>💾 حفظ الواي فاي</button></div>
<div class=f><b>🌐 عنوان IP</b><label>عنوان IP ثابت (اتركه فاضي للعودة للتلقائي DHCP)</label><input id=ip maxlength=15 dir=ltr placeholder="192.168.1.205"><label>عنوان الراوتر (اختياري)</label><input id=gw maxlength=15 dir=ltr placeholder="192.168.1.1"><button onclick=ipset()>💾 حفظ إعداد IP على SD</button></div>
<button style="background:#607d8b" onclick=boot()>🔄 إعادة تشغيل</button>
<script>
const $=i=>document.getElementById(i),v=i=>$(i).value.trim();let pin=sessionStorage.p||'1';
async function call(u,body){const r=await fetch(u,{method:'POST',headers:{'X-Pin':pin},body});
if(r.status==401){const p=prompt('الرقم السرى');if(p){pin=sessionStorage.p=p;return call(u,body)}}if(!r.ok)throw 0;return r.json()}
const send=o=>call('/settings',JSON.stringify(o)).then(j=>alert(j.msg||(j.ok?'اتحفظ':'فشل'))).catch(()=>alert('فشل الاتصال'));
function wifi(){if(!v('ssid'))return alert('اكتب اسم الشبكة');if(confirm('حفظ شبكة '+v('ssid')+'؟'))send({wifi:v('ssid'),pass:$('wpass').value})}
function ipset(){if(!v('ip')&&!confirm('إزالة IP الثابت والعودة للتلقائي؟'))return;send({ip:v('ip'),gw:v('gw'),net:v('ssid')})}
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
