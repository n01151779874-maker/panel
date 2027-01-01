// قوايم اختيار القارئ والسورة
#pragma once
#include "panel_media.h"
#include "panel_catalog.h"

namespace panel {

static const char QURAN_PICK_JS[] = R"JS((()=>{const box=document.getElementById('qbox');if(!box)return;
const S='الفاتحة,البقرة,آل عمران,النساء,المائدة,الأنعام,الأعراف,الأنفال,التوبة,يونس,هود,يوسف,الرعد,إبراهيم,الحجر,النحل,الإسراء,الكهف,مريم,طه,الأنبياء,الحج,المؤمنون,النور,الفرقان,الشعراء,النمل,القصص,العنكبوت,الروم,لقمان,السجدة,الأحزاب,سبأ,فاطر,يس,الصافات,ص,الزمر,غافر,فصلت,الشورى,الزخرف,الدخان,الجاثية,الأحقاف,محمد,الفتح,الحجرات,ق,الذاريات,الطور,النجم,القمر,الرحمن,الواقعة,الحديد,المجادلة,الحشر,الممتحنة,الصف,الجمعة,المنافقون,التغابن,الطلاق,التحريم,الملك,القلم,الحاقة,المعارج,نوح,الجن,المزمل,المدثر,القيامة,الإنسان,المرسلات,النبأ,النازعات,عبس,التكوير,الانفطار,المطففين,الانشقاق,البروج,الطارق,الأعلى,الغاشية,الفجر,البلد,الشمس,الليل,الضحى,الشرح,التين,العلق,القدر,البينة,الزلزلة,العاديات,القارعة,التكاثر,العصر,الهمزة,الفيل,قريش,الماعون,الكوثر,الكافرون,النصر,المسد,الإخلاص,الفلق,الناس'.split(',');
const r=document.createElement('select'),s=document.createElement('select'),b=document.createElement('button');
r.style.width=s.style.width='100%';b.textContent='▶ تشغيل';b.disabled=true;box.append(r,s,b);r.add(new Option('جارى تحميل القراء…',''));
const fill=()=>{const c=window.MP3QURAN_CATALOG.reciters[r.selectedIndex],have=new Set(c.moshaf.flatMap(m=>m.surah_list.split(',').map(Number))),old=s.value;
s.innerHTML='';S.forEach((n,i)=>{if(have.has(i+1))s.add(new Option((i+1)+' - '+n,i+1))});if(have.has(+old))s.value=old};
const j=document.createElement('script');j.src='/quran_catalog.js';
j.onload=()=>{const L=window.MP3QURAN_CATALOG.reciters;r.innerHTML='';L.forEach(x=>r.add(new Option(x.name,x.name)));r.value=localStorage.reciter||L[0].name;if(r.selectedIndex<0)r.selectedIndex=0;r.onchange=()=>{localStorage.reciter=r.value;fill()};fill();b.disabled=false};
j.onerror=()=>r.options[0].text='مش لاقى www/quran_catalog.js على الكارت';document.head.append(j);
let pin=sessionStorage.p||'1';
b.onclick=async()=>{const q=await fetch('/settings',{method:'POST',headers:{'X-Pin':pin},body:JSON.stringify({quran:r.value,surah:+s.value})});
if(q.status==401){const p=prompt('الرقم السرى');if(p){pin=sessionStorage.p=p;b.onclick()}return}
const d=q.ok?await q.json():{};alert(d.msg||'فشل')};})();)JS";

inline void RegisterQuranPick(httpd_handle_t server) {
    httpd_uri_t u = {};
    u.method = HTTP_GET;
    u.uri = "/qp.js";
    u.handler = [](httpd_req_t* r) -> esp_err_t {
        httpd_resp_set_type(r, "text/javascript; charset=utf-8");
        return httpd_resp_send(r, QURAN_PICK_JS, HTTPD_RESP_USE_STRLEN);
    };
    httpd_register_uri_handler(server, &u);
    u.uri = "/quran_catalog.js";
    u.handler = [](httpd_req_t* r) -> esp_err_t {
        std::string c = ReadText("/www/quran_catalog.js", 200000);
        if (c.empty()) c = QURAN_CATALOG;
        httpd_resp_set_type(r, "text/javascript; charset=utf-8");
        return httpd_resp_send(r, c.data(), c.size());
    };
    httpd_register_uri_handler(server, &u);
}

}  // namespace panel
