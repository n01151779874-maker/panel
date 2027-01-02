// صفحات المفاتيح وحساب SIP وأدوات المايك والذاكرة والتذكيرات
// بيتعمل له include من جوه namespace panel فى panel_web.h
static const char kKeysPage[] = R"HTML(<!doctype html><html dir="rtl" lang="ar"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>مفاتيح الخدمات والروابط</title>
<style>*{box-sizing:border-box}body{max-width:680px;margin:auto;padding:12px;background:#0f172a;color:#e2e8f0;font:16px system-ui,Tahoma;line-height:1.7}a{color:#60a5fa}.card{background:#1e293b;border:1px solid #334155;border-radius:14px;padding:12px;margin:10px 0}label{display:block;margin-top:8px;color:#cbd5e1}input,textarea,button{font:inherit;width:100%;padding:10px;margin-top:6px;border-radius:10px;border:1px solid #334155;background:#0f172a;color:#e2e8f0}button{border:0;background:#2563eb;color:white}.del{background:#b91c1c}.status{color:#86efac}.hint{color:#cbd5e1;font-size:.92em}textarea{min-height:150px}</style>
<a href="/">→ الرئيسية</a> | <a href="/setup">جهات الاتصال</a> | <a href="/setup">حساب SIP</a><h3>🔑 مفاتيح الخدمات والروابط</h3><p id="msg" class="status"></p>
<div class="card"><b>بحث الويب — Tavily (لحد 10 مفاتيح)</b><div class="hint">لو مفتاح وقف بيقلب على اللى بعده. المحفوظ ما بيظهرش.</div><div id="tvkeys"></div><button class="del" id="dt">مسح كل المفاتيح</button><p id="tavilyStatus"></p></div>
<div class="card"><b>بحث الويب — Exa (لحد 10 مفاتيح)</b><div class="hint">بيشتغل لو Tavily مش شغال.</div><div id="exkeys"></div></div>
<div class="card"><b>Gemini — تحليل بكاء الطفل</b><div class="hint">الحفظ في <code>/geminikey.txt</code> على SD.</div><label>مفتاح Gemini</label><input id="geminikey" type="password" maxlength="95" autocomplete="new-password"><button id="sg">حفظ مفتاح Gemini</button><button class="del" id="dg">مسح المفتاح</button><p id="geminiStatus"></p></div>
<div class="card"><b>البريد المرسل (SMTP)</b><div class="hint">الحساب في <code>/smtp.json</code> على SD. استخدم App Password، مش كلمة مرور Gmail العادية. كلمة المرور المحفوظة ما بتظهرش.</div><label>البريد</label><input id="smtpUser" type="email" maxlength="63" dir="ltr" autocomplete="off"><label>كلمة مرور التطبيق (سيبها فاضية للاحتفاظ بالمحفوظة)</label><input id="smtpPass" type="password" maxlength="64" dir="ltr" autocomplete="new-password"><button id="ss">حفظ إعداد البريد</button><button class="del" id="ds">مسح إعداد البريد</button><p id="smtpStatus"></p></div>
<div class="card"><b>مايك الموبايل</b><div class="hint">السر في <code>/micsecret.txt</code> على SD، ولازم 8 حروف أو أكتر.</div><label>السر الجديد</label><input id="micsecret" type="password" minlength="8" maxlength="64" autocomplete="new-password"><button id="sm">حفظ سر المايك</button><button class="del" id="dm">مسح السر</button><p id="micStatus"></p></div>
<div class="card"><b>روابط الإذاعة وأصوات الحيوانات المخصصة</b><p class="hint">الملف <code>/media.json</code> على SD. الأصوات الافتراضية المدمجة لا تحتاج مفتاح سحابة. لكل رابط مخصص زر حفظ مستقل؛ اكتب كلمات المطابقة مفصولة بعلامة |، والرابط لازم يكون مباشراً لملف صوت.</p><div id="mediaItems"></div><button id="addMedia">＋ إضافة رابط مخصص</button><button class="del" id="dmf">مسح كل الروابط المخصصة</button><p id="mediaStatus"></p></div>
<div class="card"><b>الرياضة — API-Football (لحد 10 مفاتيح)</b><div class="hint">من غير مفتاح، أو لو المفاتيح وقفت، بيجيب من ESPN.</div><div id="fbkeys"></div></div>
<div class="card"><b>الرياضة — football-data.org (لحد 10 مفاتيح)</b><div class="hint">للبطولات الأوروبية، والنتايج متأخرة فى الخطة المجانية.</div><div id="fdkeys"></div></div>
<div class="card" hidden><b>مصدر الرياضة</b><p class="hint">معلومات المباريات الحالية بتتجاب من ESPN العام من غير مفتاح API؛ مفيش مفتاح رياضة مستخدم في النسخة دي عشان نخزّن قيمة مش متصلة بالخدمة.</p></div>
<script>
let pin=sessionStorage.p||'1';const $=id=>document.getElementById(id),msg=$('msg');
async function post(o){const r=await fetch('/m',{method:'POST',headers:{'X-Pin':pin},body:JSON.stringify(o)});if(r.status==401){sessionStorage.removeItem('p');msg.textContent='محتاج باسورد الضيف؛ حدّث الصفحة وأدخله';throw 0}if(!r.ok)throw 0;return r.json()}
async function run(o){try{const j=await post(o);msg.textContent=j.msg||(j.ok?'اتحفظ على SD':'فشل الحفظ');return j}catch{msg.textContent='فشل الاتصال أو الحفظ';return {ok:false}}}
const stat=(id,on)=>$(id).textContent=on?'✓ محفوظ على SD':'— مش محفوظ';
function addMedia(item={},id=-1){const d=document.createElement('div');d.className='card';
const input=(label,placeholder,value='')=>{const l=document.createElement('label');l.textContent=label;d.appendChild(l);const i=document.createElement('input');i.placeholder=placeholder;i.value=value;i.dir='ltr';d.appendChild(i);return i};
const k=input('كلمات المطابقة (افصل بينها بـ |)','صوت الغوريلا|الغوريلا|gorilla',item.k||'');
const t=input('الاسم المعروض','صوت الغوريلا',item.t||'');
const u=input('رابط مباشر للصوت','https://example.com/sound.mp3',item.u||'');
const save=document.createElement('button');save.textContent='حفظ الرابط على SD';save.onclick=async()=>{if(!k.value.trim()||!u.value.trim())return msg.textContent='اكتب كلمات المطابقة والرابط';const j=await run({a:'savemedia',id:id,k:k.value.trim(),t:t.value.trim(),u:u.value.trim()});if(j.ok)refresh()};d.appendChild(save);
const del=document.createElement('button');del.className='del';del.textContent='حذف الرابط';del.onclick=async()=>{if(id<0){d.remove();return}if(confirm('حذف الرابط من media.json؟')){const j=await run({a:'delmedia',id:id});if(j.ok)refresh()}};d.appendChild(del);$('mediaItems').appendChild(d)}
function renderMedia(items){const box=$('mediaItems');box.textContent='';if(!items.length){const p=document.createElement('p');p.className='hint';p.textContent='مفيش روابط مخصصة محفوظة. اضغط إضافة رابط عشان تضيف واحد.';box.appendChild(p);return}items.forEach((it,i)=>addMedia(it,i))}
function slots(box,p,n){for(let i=0;i<10;i++){const d=document.createElement('div');d.innerHTML='<label></label><input type="password" maxlength="190" dir="ltr" autocomplete="new-password"><button>حفظ</button><button class="del">مسح</button>';const [l,k,s,x]=d.children;l.textContent='مفتاح '+(i+1);l.id=p+i;s.onclick=async()=>{if(!k.value.trim())return msg.textContent='اكتب المفتاح الأول';const j=await run({a:'slotset',n:n,i:i,v:k.value.trim()});if(j.ok){k.value='';refresh()}};x.onclick=async()=>{if(!confirm('مسح المفتاح ده؟'))return;const j=await run({a:'slotset',n:n,i:i,v:''});if(j.ok)refresh()};$(box).appendChild(d)}}
async function marks(p,n){const t=await post({a:'slots',n:n});t.used.forEach((u,i)=>$(p+i).textContent='مفتاح '+(i+1)+(u?' ✓ محفوظ':'')+(u&&i==t.active?' — الشغال':''))}
slots('tvkeys','tvl','tavily');slots('fbkeys','fbl','football');slots('fdkeys','fdl','footdata');slots('exkeys','exl','exa');
async function refresh(){try{await marks('tvl','tavily');await marks('fbl','football');await marks('fdl','footdata');await marks('exl','exa');const s=await post({a:'keys'});stat('tavilyStatus',s.tavily);stat('geminiStatus',s.geminikey);stat('smtpStatus',s.smtp);stat('micStatus',s.micsecret);stat('mediaStatus',s.media);
const m=await post({a:'getmedia'});let items=[];if(m.value){try{items=JSON.parse(m.value).items||[]}catch{msg.textContent='ملف media.json محتاج تصحيح'}}renderMedia(items);const e=await post({a:'smtpinfo'});$('smtpUser').value=e.user||'';if(e.haspass)$('smtpPass').placeholder='موجودة بالفعل — سيبها فاضية لو مش هتغيرها';}catch{msg.textContent='تعذر تحميل حالة الإعدادات'}}
async function saveText(k,id){const v=$(id).value.trim();if(!v)return msg.textContent='اكتب القيمة الأول';const j=await run({a:'set',k:k,v:v});if(j.ok){$(id).value='';refresh()}}
async function drop(k){if(!confirm('مسح الإعداد المحفوظ من SD؟'))return;const j=await run({a:'drop',k:k});if(j.ok)refresh()}
$('sg').onclick=()=>saveText('geminikey','geminikey');$('sm').onclick=()=>saveText('micsecret','micsecret');
$('dt').onclick=()=>drop('tavily');$('dg').onclick=()=>drop('geminikey');$('dm').onclick=()=>drop('micsecret');$('ds').onclick=()=>drop('smtp');$('dmf').onclick=()=>drop('media');
$('ss').onclick=async()=>{if(!$('smtpUser').value.trim())return msg.textContent='اكتب البريد';const j=await run({a:'setsmtp',user:$('smtpUser').value.trim(),pass:$('smtpPass').value});if(j.ok){$('smtpPass').value='';refresh()}};
$('addMedia').onclick=()=>addMedia();
refresh();
</script><script src="/icons.js"></script></html>)HTML";

static const char kSipPage[] = R"HTML(<!doctype html><html dir="rtl" lang="ar"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>حساب SIP</title>
<style>*{box-sizing:border-box}body{max-width:620px;margin:auto;padding:12px;background:#0f172a;color:#e2e8f0;font:16px system-ui,Tahoma;line-height:1.7}a{color:#60a5fa}.card{background:#1e293b;border:1px solid #334155;border-radius:14px;padding:12px;margin:10px 0}label{display:block;margin-top:8px;color:#cbd5e1}input,button{font:inherit;width:100%;padding:11px;margin-top:6px;border-radius:10px;border:1px solid #334155;background:#0f172a;color:#e2e8f0}button{border:0;background:#2563eb;color:white}#reboot{background:#475569}</style>
<a href="/">→ الرئيسية</a> | <a href="/setup">جهات الاتصال</a> | <a href="/keys">مفاتيح الخدمات</a><h3>📞 حساب SIP للمكالمات عبر الإنترنت</h3>
<div class="card"><p>ده حساب مكالمات SIP عبر الإنترنت/Wi‑Fi، منفصل عن قائمة الأشخاص. البيانات بتتحفظ في <code>/sip.json</code> على SD. كلمة المرور الحالية ما بتظهرش؛ سيب خانتها فاضية للاحتفاظ بيها، أو اكتب كلمة مرور جديدة.</p><label>سيرفر SIP</label><input id="server" maxlength="63" dir="ltr" placeholder="sip.linphone.org"><label>اسم المستخدم أو الحساب</label><input id="user" maxlength="47" dir="ltr" autocomplete="off"><label>كلمة المرور</label><input id="pass" type="password" maxlength="63" dir="ltr" autocomplete="new-password"><button id="save">💾 حفظ حساب SIP على SD</button><p id="state"></p></div>
<button id="reboot">🔄 إعادة تشغيل بعد تغيير الحساب</button>
<script>
let pin=sessionStorage.p||'1';const $=id=>document.getElementById(id),state=$('state');
async function post(o){const r=await fetch('/m',{method:'POST',headers:{'X-Pin':pin},body:JSON.stringify(o)});if(r.status==401){sessionStorage.removeItem('p');state.textContent='محتاج باسورد الضيف؛ حدّث الصفحة وأدخله';throw 0}if(!r.ok)throw 0;return r.json()}
async function load(){try{const j=await post({a:'sipinfo'});$('server').value=j.server||'sip.linphone.org';$('user').value=j.user||'';state.textContent=j.saved?'✓ حساب محفوظ على SD'+(j.haspass?'، كلمة المرور مخفية':''):'لسه مفيش حساب محفوظ'}catch{state.textContent='تعذر قراءة حالة الحساب'}}
$('save').onclick=async()=>{if(!$('user').value.trim())return state.textContent='اكتب اسم المستخدم';try{const j=await post({a:'setsip',server:$('server').value.trim(),user:$('user').value.trim(),pass:$('pass').value});state.textContent=j.msg||(j.ok?'اتحفظ':'فشل');if(j.ok){$('pass').value='';load()}}catch{state.textContent='فشل الحفظ'}};
$('reboot').onclick=async()=>{if(confirm('إعادة تشغيل اللوحة؟')){await fetch('/api?do=reboot',{method:'POST',headers:{'X-Pin':pin}}).catch(()=>0)}};
load();
</script><script src="/icons.js"></script></html>)HTML";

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
<a href="/">رجوع</a> | <a href="/keys">مفاتيح الخدمات</a> <b id="st"></b><h3>المايك والتذكيرات والذاكرة</h3>
<h4>اختبار المايك</h4>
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
r1.onclick=()=>run({a:'rec',t:rc.value.trim()});r0.onclick=async()=>{await run({a:'recstop'});setTimeout(list,2000)};
mb.onclick=async()=>{if(me.value.trim()){await run({a:'mem',t:me.value.trim()});me.value='';list()}};
rb.onclick=async()=>{if(rt.value.trim()&&ra.value){await run({a:'add',t:rt.value.trim(),at:ra.value,rep:+rp.value});rt.value='';list()}};
sd.onclick=async()=>{if(si.value){await run({a:'sdel',id:+si.value});list()}};rf.onclick=list;
list();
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

    if (a == "smtpinfo" || a == "sipinfo") {
        const bool is_sip = a == "sipinfo";
        cJSON* saved = LoadJson(is_sip ? "/sip.json" : "/smtp.json");
        if (is_sip) cJSON_AddStringToObject(out, "server", Str(saved, "server").c_str());
        cJSON_AddStringToObject(out, "user", Str(saved, "user").c_str());
        cJSON_AddBoolToObject(out, "haspass", !Str(saved, "pass").empty());
        cJSON_AddBoolToObject(out, "saved", saved != nullptr);
        cJSON_Delete(saved);
        cJSON_Delete(j);
        return SendJson(r, out);
    }
    if (a == "getmedia") {
        std::string value = sd_ok ? ReadText("/media.json", 3800) : "";
        cJSON_AddStringToObject(out, "value", value.c_str());
        cJSON_Delete(j);
        return SendJson(r, out);
    }
    if (a == "mictest" || a == "file") {
        int secs = (int)Num(j, "s");
        cJSON_Delete(j);
        cJSON_Delete(out);
        return a == "file" ? SendFile(r, id) : MicTest(r, secs);
    }
    if (a == "slots") {
        std::string n = Str(j, "n");
        if (n != "football" && n != "footdata" && n != "exa") n = "tavily";
        cJSON* used = cJSON_AddArrayToObject(out, "used");
        for (const auto& k : SlotKeys(n)) cJSON_AddItemToArray(used, cJSON_CreateBool(!k.empty()));
        cJSON_AddNumberToObject(out, "active", SlotActive(n));
        cJSON_Delete(j);
        return SendJson(r, out);
    }
    if (a == "keys") {          // بنقول محفوظ ولا لأ بس، المفتاح نفسه ما بيخرجش
        for (const char* k : {"tavily", "geminikey", "smtp", "micsecret", "media"}) {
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
    else if (a == "slotset") ok = SlotSet(Str(j, "n"), (int)Num(j, "i"), Str(j, "v"));
    else if (a == "savemedia" || a == "delmedia") {
        struct stat st = {};
        cJSON* doc = LoadJson("/media.json");
        if (!sd_ok) msg = "بطاقة SD مش جاهزة";
        else if (!doc && stat(Path("/media.json").c_str(), &st) == 0) msg = "media.json تالف؛ صححه أو انقله قبل التعديل";
        else {
            if (!doc) doc = cJSON_CreateObject();
            cJSON* items = cJSON_GetObjectItem(doc, "items");
            if (!cJSON_IsObject(doc)) msg = "media.json لازم يكون كائن JSON";
            else {
                if (!items) items = cJSON_AddArrayToObject(doc, "items");
                if (!cJSON_IsArray(items)) msg = "items لازم تكون قايمة";
                else if (a == "savemedia") {
                    std::string keys = Str(j, "k"), title = Str(j, "t"), url = Str(j, "u");
                    bool url_ok = url.rfind("https://", 0) == 0 || url.rfind("http://", 0) == 0;
                    if (keys.empty() || keys.size() > 160 || title.size() > 120 || url.size() > 512 || !url_ok)
                        msg = "اكتب كلمات مطابقة ورابط http أو https صالح";
                    else {
                        cJSON* item = cJSON_CreateObject();
                        cJSON_AddStringToObject(item, "k", keys.c_str());
                        cJSON_AddStringToObject(item, "t", title.c_str());
                        cJSON_AddStringToObject(item, "u", url.c_str());
                        int count = cJSON_GetArraySize(items);
                        if (id == -1) cJSON_AddItemToArray(items, item);
                        else if (id >= 0 && id < count) cJSON_ReplaceItemInArray(items, id, item);
                        else { cJSON_Delete(item); msg = "الرابط اتغير؛ حدّث الصفحة وحاول تاني"; }
                        if (msg.empty()) {
                            char* raw = cJSON_PrintUnformatted(doc);
                            ok = raw && SaveSetting("media", raw, msg);
                            if (raw) cJSON_free(raw);
                        }
                    }
                } else if (id < 0 || id >= cJSON_GetArraySize(items)) msg = "الرابط مش موجود";
                else {
                    cJSON_DeleteItemFromArray(items, id);
                    char* raw = cJSON_PrintUnformatted(doc);
                    ok = raw && SaveSetting("media", raw, msg);
                    if (raw) cJSON_free(raw);
                }
            }
        }
        cJSON_Delete(doc);
    }
    else if (a == "setsmtp" || a == "setsip") {
        const bool is_sip = a == "setsip";
        const char* setting = is_sip ? "sip" : "smtp";
        cJSON* saved = LoadJson(is_sip ? "/sip.json" : "/smtp.json");
        std::string user = Str(j, "user"), pass = Str(j, "pass");
        if (user.empty()) user = Str(saved, "user");
        if (pass.empty()) pass = Str(saved, "pass");
        cJSON* value = cJSON_CreateObject();
        cJSON_AddStringToObject(value, "user", user.c_str());
        cJSON_AddStringToObject(value, "pass", pass.c_str());
        if (is_sip) {
            std::string server = Str(j, "server");
            if (server.empty()) server = Str(saved, "server");
            if (server.empty()) server = "sip.linphone.org";
            cJSON_AddStringToObject(value, "server", server.c_str());
        }
        char* raw = cJSON_PrintUnformatted(value);
        ok = raw && SaveSetting(setting, raw, msg);
        if (raw) cJSON_free(raw);
        cJSON_Delete(value);
        cJSON_Delete(saved);
    }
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
    httpd_uri_t keys = {};
    keys.uri = "/keys"; keys.method = HTTP_GET;
    keys.handler = [](httpd_req_t* r) -> esp_err_t {
        httpd_resp_set_type(r, "text/html; charset=utf-8");
        return httpd_resp_send(r, kKeysPage, HTTPD_RESP_USE_STRLEN);
    };
    httpd_register_uri_handler(server, &keys);
    httpd_uri_t sip = {};
    sip.uri = "/sip-account"; sip.method = HTTP_GET;
    sip.handler = [](httpd_req_t* r) -> esp_err_t {
        httpd_resp_set_type(r, "text/html; charset=utf-8");
        return httpd_resp_send(r, kSipPage, HTTPD_RESP_USE_STRLEN);
    };
    httpd_register_uri_handler(server, &sip);
    httpd_uri_t page = {};
    page.uri = "/manage"; page.method = HTTP_GET; page.handler = ManagePage;
    httpd_register_uri_handler(server, &page);
    httpd_uri_t api = {};
    api.uri = "/m"; api.method = HTTP_POST; api.handler = ManageApi;
    httpd_register_uri_handler(server, &api);
}
