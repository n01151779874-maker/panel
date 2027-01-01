// أدوات ضبط المايك والنداء والمكالمات (سكريبت مشترك)
#pragma once
#include <esp_http_server.h>

namespace panel {

static const char TUNE_JS[] = R"JS((()=>{const P=sessionStorage;
const req=async(u,b)=>{const r=await fetch(u,{method:'POST',headers:{'X-Pin':P.p||'1'},body:b});
if(r.status==401){const p=prompt('الرقم السرى');if(p){P.p=p;return req(u,b)}}if(!r.ok)throw 0;return r.json()};
// لكل ميزة: [اسمها، مفتاح زرها، المنزلقات [المفتاح، العنوان، أقل، أكبر، خطوة، الافتراضى]، افتراضى الزر]
const mic=(p,on,g,d)=>[['المعالجة كلها',on,[],d],
['إلغاء الصدى',p+'aec',[[p+'aec_ms','تأخير الصدى (ملى ثانية)',0,200,5,40],[p+'aec_len','طول الفلتر (أكبر = أقوى وأتقل)',128,512,64,256],[p+'aec_sup','كبت الصدى المتبقى ٪',0,90,5,50]],0],
['تكبير المايك',p+'gain_on',[[g,'التكبير ٪',50,400,10,100]],1],
['بوابة الضوضاء',p+'gate_on',[[p+'gate','حد البوابة',25,2000,25,300],[p+'cut','الصوت المتبقى تحتها ٪',0,100,1,12]],0],
['فلتر الهمهمة',p+'hp',[[p+'hp_k','القوة (أقل = قص أكتر)',80,99,1,96]],0],
['فلتر الوشوشة',p+'lp',[[p+'lp_k','القوة (أقل = قص أكتر)',20,90,1,60]],0],
['تكبير تلقائى',p+'agc',[[p+'agc_to','المستوى المطلوب',4000,28000,500,12000],[p+'agc_max','أقصى تكبير (مرات)',1,12,1,6]],0],
['منع التشويه (محدد الذروة)',p+'lim',[[p+'lim_to','أعلى مستوى مسموح',8000,32000,500,28000]],0]];
const chat=['مايك المحادثة',mic('','chat','gain',0),'peak'];
const wake=['مايك النداء (كلمة الإيقاظ)',mic('w_','w_on','w_gain',0),'w_peak'];
const call=['مايك المكالمات',[...mic('c_','c_on','call_mic',1),['كتم مايكى وقت كلام الطرف التانى',
'c_half',[],1]],'c_peak'];
const ring=['الرنين والرد',[['call','صوت المكالمة ٪',10,100,5,100],['rings','عدد مرات «هناك اتصال»',0,10,1,5],['ring_gap','الفاصل بينها (ثانية)',2,15,1,3],['ring_max','مدة الرنين قبل مكالمة فائتة (ثانية)',15,120,5,45],['auto_ans','رد تلقائى بعد (ثانية، 0 = مقفول)',0,30,1,0]]];
const G={mic:[chat,wake,call],chat:[chat],wake:[wake],call:[call]};
const el=(t,x)=>{const e=document.createElement(t);if(x)e.textContent=x;return e};
const inputs={};
const paint=(b,v)=>{b.dataset.v=v?1:0;b.textContent=(v?'✅ ':'⬜ ')+b.dataset.n+(v?': شغال':': مقفول');b.style.fontWeight=v?'bold':'normal'};
const show=(k,v)=>(inputs[k]||[]).forEach(([i,o])=>{if(!o)paint(i,v);else{i.value=v;o.textContent=v}});
const save=a=>req('/settings',JSON.stringify({audio:a})).then(()=>Object.entries(a).forEach(([k,v])=>show(k,v))).catch(()=>alert('الحفظ فشل'));
const add=(k,v)=>(inputs[k]=inputs[k]||[]).push(v);
const slider=(box,[k,label,min,max,step])=>{const l=el('label',label+' '),i=el('input'),o=el('b');l.style.display='block';
i.type='range';i.min=min;i.max=max;i.step=step;i.style.width='100%';i.oninput=()=>o.textContent=i.value;i.onchange=()=>save({[k]:+i.value});
add(k,[i,o]);l.append(o,i);box.append(l)};
const reset=(box,list)=>{const d=el('button','رجوع للإعدادات الأصلية');d.type='button';d.onclick=()=>confirm('متأكد؟')&&save(Object.fromEntries(list));box.append(d)};
const profile=(box,[title,list,peak])=>{box.append(el('h4',title));
list.forEach(([name,key,sliders])=>{const b=el('button');b.type='button';b.dataset.n=name;b.style.display='block';b.style.width='100%';paint(b,0);
b.onclick=()=>{const v=b.dataset.v=="1"?0:1;save(v?{[key]:1,[list[0][1]]:1}:{[key]:0})};add(key,[b]);box.append(b);sliders.forEach(s=>slider(box,s))});
reset(box,list.flatMap(([n,key,sliders,d])=>[[key,d],...sliders.map(s=>[s[0],s[5]])]));
const m=el('button','قياس مستوى المايك'),lv=el('p');m.type='button';let T;
m.onclick=()=>{if(T){clearInterval(T);T=0;lv.textContent='';return}T=setInterval(async()=>{const a=(await req('/api?do=state')).audio,x=Math.round(a[peak]*100/32767);lv.textContent='█'.repeat(Math.round(x/5))+' '+x+'% | الصدى المشال: '+a.echo_db+' dB'},700)};
const sb=el('button','حفظ على SD');sb.type='button';sb.style.display='block';sb.style.width='100%';sb.onclick=()=>{const a={};Object.entries(inputs).forEach(([k,items])=>{const [i,o]=items[items.length-1];a[k]=o?+i.value:+i.dataset.v});save(a)};box.append(m,lv,sb)};
const wakeExtra=box=>{
const call=q=>req('/wake'+q);
const l=el('label','عتبة كشف Alexa (أقل = أحسّ) '),o=el('b'),i=el('input');i.type='range';i.id='nth';i.min=40;i.max=98;i.value=65;i.style.width='100%';l.style.display='block';
i.oninput=()=>{o.textContent=i.value+'٪';i.dataset.set=1};i.onchange=()=>call('?nth='+i.value).then(()=>alert('اتحفظ. أعد تشغيل اللوحة')).catch(()=>alert('الحفظ فشل'));l.append(o,i);box.append(l);
call('').then(j=>{if(j.nth){i.dataset.set=1;i.value=j.nth;o.textContent=j.nth+'٪'}else o.textContent='(الافتراضى للموديل)'}).catch(()=>0);
const s=el('select');s.style.width='100%';
const PRE={'':['إعدادات جاهزة لمايك النداء...'],near:['من قريب (أقل من متر)',{w_on:1,w_gain_on:1,w_gain:100,w_agc:0,w_hp:0,w_gate_on:0}],
far:['من بعيد (2–4 متر)',{w_on:1,w_gain_on:1,w_gain:200,w_agc:1,w_agc_max:6,w_lim:1,w_gate_on:0}],
quiet:['صوت واطى',{w_on:1,w_gain_on:1,w_gain:250,w_agc:1,w_agc_max:8,w_lim:1,w_gate_on:0}],
noisy:['مكان فيه ضوضاء / مروحة',{w_on:1,w_gain_on:1,w_gain:100,w_agc:0,w_hp:1,w_hp_k:92,w_gate_on:0}]};
Object.entries(PRE).forEach(([k,[n]])=>{const x=el('option',n);x.value=k;s.append(x)});s.onchange=()=>s.value&&save(PRE[s.value][1]);box.append(s);
const b=el('button','🪄 ضبط تلقائى للمايك'),st=el('p');b.type='button';const wait=ms=>new Promise(r=>setTimeout(r,ms)),peak=async()=>(await req('/api?do=state')).audio.w_peak;
b.onclick=async()=>{b.disabled=true;try{await req('/settings',JSON.stringify({audio:{w_on:0}}));await peak();
st.textContent='اسكت 3 ثوانى...';await wait(3000);const noise=await peak();
st.textContent='قول Alexa بصوتك العادى 3 مرات (6 ثوانى)';await wait(6000);const voice=await peak();
if(voice<300||voice<noise*2){st.textContent='الصوت مش واضح فوق الضوضاء، جرّب تانى. (اتقفلت معالجة مايك النداء)';show('w_on',0)}
else{const g=Math.max(50,Math.min(400,Math.round(16000/voice*10)*10));await save({w_on:1,w_gain_on:1,w_gain:g,w_agc:0,w_gate_on:0,w_lim:1});st.textContent='اتظبط: التكبير '+g+'٪'}}
catch{st.textContent='الضبط فشل'}b.disabled=false};box.append(b,st)};
document.querySelectorAll('[data-tune]').forEach(box=>{const t=box.dataset.tune;if(t=='wake')wakeExtra(box);G[t].forEach(p=>profile(box,p));
if(t=='mic'){box.append(el('h4',ring[0]));ring[1].forEach(s=>slider(box,s));reset(box,ring[1].map(s=>[s[0],s[5]]));box.append(el('p','اسم كلمة النداء وحساسيتها من إعدادات النداء في الصفحة الرئيسية. إعدادات المايك هنا تُحفظ تلقائياً، وزر الحفظ يحفظ جميع القيم الحالية.'))}
if(t=='call'){box.append(el('h4',ring[0]));ring[1].forEach(s=>slider(box,s));reset(box,ring[1].map(s=>[s[0],s[5]]))}
if(t=='wake')box.append(el('p','تغيير حساسية النداء أو اسمه محتاج إعادة تشغيل.'))});
req('/api?do=state').then(s=>Object.keys(inputs).forEach(k=>show(k,s.audio[k]))).catch(()=>0)})();)JS";

static const char ICONS_JS[] = R"JS(((()=>{
const R=[[/إلغاء الصدى/,'🔁'],[/رجوع للإعدادات/,'♻️'],[/رجوع|الرئيسية/,'🏠'],[/إعادة تشغيل/,'🔄'],[/مسح|إلغاء|إلغاؤه/,'🗑️'],[/قفل الكل|إطفاء/,'⛔'],
[/إغلاق|رفض/,'📵'],[/^رد$/,'📲'],[/إيقاف/,'⏹️'],[/قياس|اختبار/,'📏'],[/المعالجة/,'🎛️'],[/تكبير المايك|التكبير/,'🔍'],
[/بوابة|الصوت المتبقى/,'🚪'],[/فلتر|طول الفلتر/,'🧹'],[/تلقائى.*رد|رد تلقائى/,'🤖'],[/تكبير تلقائى|المستوى المطلوب|أقصى تكبير/,'📈'],[/التشويه|أعلى مستوى/,'🛡️'],
[/الصدى|تأخير|الفاصل|مدة|مرات/,'⏱️'],[/كتم/,'🔇'],[/القوة|كبت/,'💪'],[/وضع الضيف|الباسورد|باسورد|كلمة.*مرور|App Password/,'🔒'],
[/واي|الشبكة|SSID|IP/,'📶'],[/حفظ/,'💾'],[/رفع/,'📤'],[/تنزيل/,'📥'],[/تحديث/,'⬆️'],[/مايك/,'🎙️'],[/النداء/,'🗣️'],
[/القرآن|قرآن/,'📖'],[/إذاعة/,'📻'],[/تسجيل|ابدأ/,'⏺️'],[/تشغيل/,'▶️'],[/إيميل|البريد|smtp/i,'📧'],[/الأشخاص|جهات الاتصال/,'👥'],
[/مكالم|اتصال|sip|SIP/,'📞'],[/المنبه/,'⏰'],[/تذكير|موعد|المواعيد/,'🗓️'],[/ملاحظ/,'📝'],[/ذاكرة/,'🧠'],[/المحفوظ/,'📋'],
[/ملفات|كارت|SD/,'💾'],[/الريلايات|المخارج|أرجل|الرجل|المفاتيح|مفاتيح/,'🔌'],[/الصوت|صوت/,'🔊'],[/الإعدادات|إعدادات/,'⚙️'],
[/الواجهة|لوحة/,'🖥️'],[/التعليم|محادثة/,'🎓'],[/بكاء/,'👶'],[/اسأل/,'❓'],[/نفّذ/,'⚡'],[/إضافة/,'➕'],[/تغيير/,'✏️'],[/فوق/,'⬆️'],
[/السيرفر/,'🌐'],[/المستخدم/,'👤'],[/Tavily/,'🔎'],[/Gemini/,'✨'],[/اختصارات|الألفاظ/,'🗣️'],[/سجل/,'📜'],[/media/,'📻']];
const has=/\p{Extended_Pictographic}/u;
function fix(e){const n=[...e.childNodes].find(n=>n.nodeType==3&&n.nodeValue.trim());if(!n)return;
const m=n.nodeValue.match(/^(\s*(?:[✅⬜➜→←⬅]️?\s*)?)([\s\S]*)$/u),text=m[2];
if(!text||has.test(text.slice(0,3)))return;
const r=R.find(r=>r[0].test(text));if(r)n.nodeValue=m[1]+r[1]+' '+text}
const S='button,summary,h3,h4,label,a,option[value]';
const all=()=>document.querySelectorAll(S).forEach(fix);
all();new MutationObserver(all).observe(document.body,{childList:true,subtree:true,characterData:true});
})());)JS";

inline void RegisterTune(httpd_handle_t server) {
    httpd_uri_t u = {};
    u.method = HTTP_GET;
    u.uri = "/tune.js";
    u.handler = [](httpd_req_t* r) -> esp_err_t {
        httpd_resp_set_type(r, "text/javascript; charset=utf-8");
        return httpd_resp_send(r, TUNE_JS, HTTPD_RESP_USE_STRLEN);
    };
    httpd_register_uri_handler(server, &u);
    u.uri = "/icons.js";        // رمز لكل زر وعنوان فى صفحات الإعدادات
    u.handler = [](httpd_req_t* r) -> esp_err_t {
        httpd_resp_set_type(r, "text/javascript; charset=utf-8");
        return httpd_resp_send(r, ICONS_JS, HTTPD_RESP_USE_STRLEN);
    };
    httpd_register_uri_handler(server, &u);
}

}  // namespace panel
