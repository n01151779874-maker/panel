/* health.js — قسم الصحة 🩺 (v3.22.30)
   بيتحمّل من index.html (<script src="/health.js">) ويضيف زرار «🩺 الصحة» جنب أزرار الصفحة الرئيسية.
   - الحسابات (مؤشر كتلة الجسم / السعرات / البروتين / الماء) وقايمة الأعشاب وعلامات الطوارئ بتشتغل من غير إنترنت.
   - فحص الأعراض وخطط الأكل والرياضة وأسئلة الأعشاب بتروح للشريحة: POST /api/health/ask (بتستخدم مفاتيح الـ LLM من صفحة 🔑 المفاتيح).
   - معلومات تثقيفية عامة، مش تشخيص ولا بديل عن الدكتور. مفيش أي بيانات صحية بتتخزّن في المتصفح أو الشريحة. */
(function () {
'use strict';
if (window.healthOpen) return;

/* ============================ أدوات ============================ */
const $ = id => document.getElementById(id);
const esc = s => String(s == null ? '' : s).replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
const S = { tab: 'sym', busy: false, f: {}, res: {}, hist: { sym: [], ask: [] }, plan: null, herbQ: '' };
const TABS = [['sym', '🩺 الأعراض'], ['plan', '⚖️ الوزن والتخسيس'], ['herb', '🌿 أعشاب'], ['er', '🚨 طوارئ'], ['ask', '❓ اسأل']];

function toast(m) {
  if (typeof window.showToast === 'function') { try { window.showToast(m, 'info'); return; } catch (e) {} }
  let t = $('hlToast');
  if (!t) { t = document.createElement('div'); t.id = 'hlToast'; document.body.appendChild(t); }
  t.textContent = m; t.className = 'show'; clearTimeout(t._h); t._h = setTimeout(() => { t.className = ''; }, 2600);
}
/* توحيد الحروف العربية عشان البحث عن كلمات الخطر */
function norm(s) {
  return String(s || '').toLowerCase().replace(/[\u064B-\u065F\u0670\u0640]/g, '').replace(/[أإآ]/g, 'ا').replace(/ى/g, 'ي').replace(/ة/g, 'ه')
    .replace(/[٠-٩]/g, d => String('٠١٢٣٤٥٦٧٨٩'.indexOf(d)));
}

/* ============================ علامات الخطر (محلي، قبل أي رد من الذكاء) ============================ */
const RED = [
  [/(الم|وجع|ضغط|انقباض|ثقل)\s*(شديد\s*)?(في|ع)?\s*(ال)?صدر/, 'ألم أو ضغط في الصدر'],
  [/(ضيق|صعوبه|صعوبة)\s*(في\s*)?(ال)?(نفس|تنفس)|مش\s*(قادر|عارف)\s*(اتنفس|انفس)|اختناق|ازرقاق/, 'ضيق أو صعوبة في التنفس'],
  [/شلل|تنميل\s*(مفاجئ|في\s*(ال)?(وجه|ذراع|دراع|نص))|تلعثم|ثقل\s*(في\s*)?(ال)?(كلام|لسان)|انحراف\s*(ال)?(وجه|فم)|التواء\s*(ال)?فم|فقدان\s*(ال)?بصر\s*(المفاجئ|فجاه)/, 'علامات محتملة لسكتة دماغية'],
  [/اغماء|اغمي\s*عليه|فقدان\s*(ال)?وعي|فقد\s*(ال)?وعي|تشنج|صرع|غيبوبه/, 'إغماء أو تشنجات'],
  [/نزيف\s*(شديد|غزير|مش\s*بيقف|مش\s*بيوقف)|(قيء|ترجيع|استفراغ|سعال|كحه|كحة)\s*(ب)?دم|براز\s*(اسود|دموي)/, 'نزيف شديد أو دم في القيء/السعال/البراز'],
  [/صداع\s*(مفاجئ|اسوا|الاسوا)|(صداع).*(تيبس|تصلب)\s*(ال)?رقبه/, 'صداع مفاجئ شديد أو مع تيبّس الرقبة'],
  [/(الم|وجع)\s*(شديد|مفاجئ|جامد)[^.\n]{0,12}(بطن|معده)|(الم|وجع)\s*(في\s*)?(ال)?(بطن|معده)\s*(شديد|مفاجئ|جامد)|بطن\s*(صلبه|خشبيه)/, 'ألم بطن شديد ومفاجئ'],
  [/(تورم|ورم)\s*(في\s*)?(ال)?(وجه|لسان|حلق|شفايف)|حساسيه\s*شديده/, 'تورم الوجه أو اللسان أو حساسية شديدة'],
  [/انتحار|اقتل\s*نفسي|ايذاء\s*نفسي|اذي\s*نفسي|عايز\s*اموت|مش\s*عايز\s*اعيش/, 'أفكار لإيذاء النفس'],
  [/رضيع|رضيعه|مولود\s*جديد|عمره\s*\d+\s*(ايام|يوم|اسابيع|اسبوع|شهر|شهور|اشهر)/, 'أعراض عند رضيع أو مولود'],
  [/(حامل|حمل).*(نزيف|الم\s*شديد|توقف\s*حركه|مفيش\s*حركه)|(نزيف|الم\s*شديد).*(حامل|حمل)/, 'أعراض خطيرة أثناء الحمل']
];
function redFlags(text) {
  const t = norm(text), out = [];
  RED.forEach(r => { if (r[0].test(t)) out.push(r[1]); });
  return out;
}
function redBanner(list) {
  if (!list.length) return '';
  const selfharm = list.indexOf('أفكار لإيذاء النفس') >= 0;
  return '<div class="hbox red"><b>🚨 تنبيه عاجل:</b> الكلام اللي كتبته فيه علامة ممكن تكون خطيرة (' + esc(list.join('، ')) + '). متستناش رد الذكاء الاصطناعي: اتصل بالإسعاف <b>123</b> (في مصر) أو روح أقرب طوارئ فورًا.' +
    (selfharm ? ' ولو بتفكر تؤذي نفسك، كلّم حد قريب منك دلوقتي ومتفضلش لوحدك.' : '') + '</div>';
}

/* ============================ الحسابات ============================ */
const ACT = [['1.2', 'قليل (قعاد/مكتب من غير رياضة)'], ['1.375', 'خفيف (مشي أو رياضة 1–3 أيام)'], ['1.55', 'متوسط (رياضة 3–5 أيام)'], ['1.725', 'عالي (رياضة 6–7 أيام أو شغل بدني)']];
function bmiCat(b) { return b < 18.5 ? 'نحافة' : b < 25 ? 'وزن طبيعي' : b < 30 ? 'زيادة وزن' : 'سمنة'; }
const r1 = x => Math.round(x * 10) / 10, r5 = x => Math.round(x / 5) * 5, r10 = x => Math.round(x / 10) * 10;
function calc(f) {
  const age = +f.age, h = +f.h, w = +f.w, tw = f.tw ? +f.tw : 0, male = f.sex === 'm', act = +f.act || 1.375;
  if (f.ed) return { stop: 'ed' };
  if (!(age >= 18 && age <= 65)) return { err: 'البرنامج ده للبالغين من 18 لـ 65 سنة. للأطفال والمراهقين وكبار السن الأفضل متابعة مع دكتور تغذية، لأن احتياجاتهم مختلفة ومؤشر كتلة الجسم مش بيتفسّر بنفس الطريقة.' };
  if (!(h >= 120 && h <= 220)) return { err: 'الطول لازم يكون بين 120 و220 سم.' };
  if (!(w >= 30 && w <= 250)) return { err: 'الوزن لازم يكون بين 30 و250 كجم.' };
  if (f.preg) return { stop: 'preg' };
  const m = h / 100, bmi = w / (m * m);
  const lo = r1(18.5 * m * m), hi = r1(24.9 * m * m);
  const o = { bmi: r1(bmi), cat: bmiCat(bmi), lo: lo, hi: hi, age: age, h: h, w: w, male: male, goal: f.goal };
  if (f.chronic) { o.stop = 'chronic'; return o; }
  const bmr = 10 * w + 6.25 * h - 5 * age + (male ? 5 : -161), tdee = bmr * act;
  o.bmr = r10(bmr); o.tdee = r10(tdee); o.act = act;
  if (f.goal === 'lose') {
    if (bmi < 18.5) return Object.assign(o, { stop: 'under' });
    const floor = male ? 1500 : 1200;
    if (tdee <= floor + 100) return Object.assign(o, { stop: 'low' });
    let target = tdee - Math.min(500, 0.2 * tdee), capped = false;
    if (target < floor) { target = floor; capped = true; }
    o.target = r10(target); o.capped = capped; o.weekly = r1(Math.max(0, (tdee - o.target) * 7 / 7700));
    o.prot = r5(1.2 * w);
  } else if (f.goal === 'gain') {
    if (bmi >= 25) o.note = 'وزنك مش ناقص (مؤشر الكتلة ' + o.bmi + '). لو عايز تزوّد كتلة عضلية ركّز على تمارين المقاومة وخلّي الزيادة بسيطة.';
    o.target = r10(tdee + 400); o.weekly = r1(400 * 7 / 7700); o.prot = r5(1.6 * w);
  } else { o.target = o.tdee; o.weekly = 0; o.prot = r5(1.0 * w); }
  o.water = r1(0.033 * w);
  if (tw) {
    if (tw < 30 || tw > 250) o.twNote = 'وزن الهدف غير منطقي.';
    else {
      const tb = tw / (m * m);
      if (f.goal === 'lose' && tw >= w) o.twNote = 'وزن الهدف مش أقل من وزنك الحالي.';
      else if (f.goal === 'gain' && tw <= w) o.twNote = 'وزن الهدف مش أكبر من وزنك الحالي.';
      else if (tb < 18.5) o.twNote = 'وزن الهدف ده تحت المدى الصحي لطولك (' + lo + '–' + hi + ' كجم). الأفضل تختار هدف جوه المدى ده.';
      else if (o.weekly > 0) { const wk = Math.ceil(Math.abs(tw - w) / o.weekly); o.twNote = 'بالمعدل ده الوصول لـ ' + tw + ' كجم هياخد حوالي ' + wk + ' أسبوع (' + Math.round(wk / 4.3) + ' شهر تقريبًا). الأرقام تقديرية والجسم مش بيمشي بخط مستقيم.'; }
    }
  }
  return o;
}
function planText(o, f) {
  const g = f.goal === 'lose' ? 'تخسيس' : f.goal === 'gain' ? 'زيادة وزن' : 'تثبيت الوزن';
  const a = ACT.filter(x => +x[0] === o.act)[0];
  let t = 'الهدف: ' + g + '. الجنس: ' + (o.male ? 'ذكر' : 'أنثى') + '. العمر: ' + o.age + '. الطول: ' + o.h + ' سم. الوزن: ' + o.w + ' كجم. مؤشر كتلة الجسم: ' + o.bmi + ' (' + o.cat + '). النشاط: ' + (a ? a[1] : '') +
    '. سعرات الصيانة: ' + o.tdee + '. السعرات المستهدفة يوميًا: ' + o.target + '. البروتين: ' + o.prot + ' جم. الماء: ' + o.water + ' لتر.';
  if (f.tw) t += ' وزن الهدف: ' + f.tw + ' كجم.';
  if (f.like) t += ' بيحب: ' + f.like.slice(0, 120) + '.';
  if (f.avoid) t += ' بيتجنب أو عنده حساسية من: ' + f.avoid.slice(0, 120) + '.';
  return t;
}

/* ============================ بيانات الأعشاب (محلي) ============================ */
/* [الاسم, الاستخدام الشائع, مستوى الدليل, تحذيرات] */
const HERBS = [
  ['الزنجبيل', 'غثيان (الحمل/السفر)، عسر هضم، تلطيف الحلق', 'جيد للغثيان — محدود للباقي', 'ممكن يزوّد النزف مع مميّعات الدم والأسبرين؛ حصوات المرارة؛ في الحمل بكميات صغيرة وبعد سؤال الدكتور.'],
  ['النعناع', 'غازات وانتفاخ ومغص القولون العصبي، تهدئة المعدة', 'متوسط (زيت النعناع المغلّف للقولون)', 'ممكن يزوّد الحموضة والارتجاع؛ ماتحطش زيت النعناع على وش الرضّع والأطفال الصغار.'],
  ['البابونج', 'تهدئة وراحة قبل النوم، مغص خفيف، تلطيف الحلق', 'محدود', 'حساسية لعيلة الأقحوان والراغويد؛ ممكن يتداخل مع مميّعات الدم (وارفارين).'],
  ['اليانسون', 'غازات، سعال خفيف، استخدام تقليدي لإدرار اللبن', 'محدود', 'حساسية؛ بكميات كبيرة مش مناسب في الحمل.'],
  ['الشمر', 'انتفاخ وغازات', 'محدود إلى متوسط', 'الحمل بكميات كبيرة؛ حساسية العيلة الخيمية (الكرفس/الجزر)؛ للرضّع بعد سؤال الدكتور.'],
  ['القرفة', 'طعم، ودعم بسيط محتمل لسكر الدم', 'متضارب', 'القرفة الكاسيا بكميات كبيرة ممكن تضر الكبد؛ مع أدوية السكر ممكن ينزل السكر أكتر من اللازم.'],
  ['الحلبة', 'إدرار اللبن (تقليدي)، دعم بسيط محتمل للسكر', 'محدود', 'تتجنّبها الحامل (ممكن تحفّز الانقباضات)؛ تتداخل مع أدوية السكر ومميّعات الدم؛ بتغيّر ريحة العرق والبول.'],
  ['الكركم', 'التهابات المفاصل الخفيفة (الكركمين)', 'متوسط', 'حصوات المرارة؛ مميّعات الدم؛ إيقافه قبل العمليات؛ المكملات المركّزة نادرًا بتأثر على الكبد.'],
  ['العسل (للسعال)', 'تهدئة السعال الليلي', 'جيد نسبيًا', 'ممنوع تمامًا للرضّع أقل من سنة؛ فيه سكر فمرضى السكر يحسبوه.'],
  ['الشاي الأخضر', 'مضادات أكسدة وتنبيه خفيف؛ تأثير بسيط جدًا على الوزن', 'محدود', 'كافيين؛ بيقلّل امتصاص الحديد؛ المستخلصات المركّزة (الكبسولات) مرتبطة بضرر الكبد؛ تتداخل مع وارفارين.'],
  ['الثوم', 'خفض بسيط محتمل للضغط والكوليسترول', 'متوسط', 'ممكن يزوّد النزف مع مميّعات الدم وقبل الجراحة؛ حموضة وارتجاع.'],
  ['العرقسوس', 'تلطيف السعال والحلق، حموضة وقرحة المعدة (نوع DGL)', 'محدود', 'الكتير أو المستمر بيرفع الضغط وبيقلّل البوتاسيوم: ممنوع لمرضى الضغط والقلب والكلى والحامل.'],
  ['حبة البركة', 'دعم بسيط محتمل للضغط والسكر', 'محدود', 'الحمل؛ بتتداخل مع أدوية السكر والضغط والتجلط.'],
  ['الكراوية', 'غازات ومغص خفيف', 'تقليدي/محدود', 'حساسية؛ الحمل بكميات كبيرة.'],
  ['الزعتر', 'تلطيف السعال والحلق', 'محدود', 'الحمل بجرعات كبيرة؛ حساسية العيلة الشفوية (النعناع/الريحان).']
];

/* ============================ علامات الطوارئ (محلي) ============================ */
const ER = [
  ['❤️ القلب', 'ألم أو ضغط في الصدر ممكن يمتد للذراع أو الفك أو الضهر، مع عرق بارد أو غثيان أو ضيق نفس.'],
  ['🧠 السكتة الدماغية', 'انحراف الوجه، ضعف أو تنميل في ذراع أو رجل، تلعثم أو صعوبة في الكلام، فقدان بصر أو دوخة مفاجئة. كل دقيقة بتفرق: اتصل بالإسعاف فورًا وماتستناش تتحسّن.'],
  ['🫁 التنفس', 'ضيق نفس شديد أو مفاجئ، ازرقاق الشفايف، مش قادر تكمّل جملة.'],
  ['🩸 النزيف', 'نزيف مش بيقف بعد 10 دقايق ضغط، قيء أو سعال بدم، براز أسود أو دموي.'],
  ['⚡ الوعي والتشنجات', 'إغماء، تشنجات، تغيّر مفاجئ في الوعي أو التصرّف، صداع مفاجئ هو الأسوأ في حياتك.'],
  ['🔥 الحرارة والعدوى', 'حرارة عالية مع تيبّس الرقبة أو طفح جلدي أو تشويش؛ حرارة 38° أو أكتر عند رضيع أقل من 3 شهور.'],
  ['🤰 الحمل', 'نزيف، ألم شديد في البطن، صداع شديد مع تشوّش في النظر أو تورّم مفاجئ، أو توقف حركة الجنين.'],
  ['⚠️ حاجات تانية', 'ألم بطن شديد ومفاجئ، تورّم الوش أو اللسان بعد أكل أو دوا، تسمّم أو بلع مادة خطرة، حروق كبيرة، حادثة أو إصابة في الراس.'],
  ['💙 الصحة النفسية', 'لو بتفكر تؤذي نفسك: كلّم حد قريب منك دلوقتي، ومتفضلش لوحدك، واتصل بالإسعاف أو روح أقرب طوارئ.']
];

/* ============================ الاتصال بالشريحة ============================ */
async function ask(mode, text, hist) {
  const body = { mode: mode, text: text };
  if (hist && hist.length) body.hist = hist.slice(-4);
  const ctl = typeof AbortController === 'function' ? new AbortController() : null;
  const tm = ctl ? setTimeout(() => ctl.abort(), 90000) : 0;
  let r;
  try {
    r = await fetch('/api/health/ask', { method: 'POST', credentials: 'same-origin', headers: { 'Content-Type': 'application/json', 'X-Voice': '1', 'X-Pin': sessionStorage.p || '' }, body: JSON.stringify(body), signal: ctl ? ctl.signal : undefined });
  } catch (e) { throw new Error('مفيش اتصال بالشريحة أو الرد اتأخر'); } finally { if (tm) clearTimeout(tm); }
  if (!r.ok) {
    let d = {}; try { d = await r.json(); } catch (e) {}
    const er = d.error || '';
    if (r.status === 401 || r.status === 403) throw new Error('سجّل دخول الأول');
    if (er === 'busy') throw new Error('الشريحة مشغولة، جرّب بعد ثواني');
    if (er === 'no_llm') throw new Error('مفيش مفتاح LLM متضبط — ضيفه من صفحة 🔑 المفاتيح');
    if (er === 'too_long') throw new Error('الكلام طويل شوية، اختصره');
    if (er.indexOf('llm_failed') === 0) throw new Error('الذكاء الاصطناعي مارداش (راجع المفاتيح والنت)');
    throw new Error('فشل (' + (er || r.status) + ')');
  }
  const d = await r.json(); return String(d.reply || '');
}
function setBusy(b) { S.busy = b; document.querySelectorAll('#hlOv .need-net').forEach(x => { x.disabled = b; }); }

/* ============================ عرض النتيجة ============================ */
function fmt(t) {
  const out = [];
  String(t || '').split(/\r?\n/).forEach(l => {
    l = l.trim(); if (!l) return;
    if (/^تنبيه عاجل\s*[:：]/.test(l)) out.push('<div class="hbox red">🚨 ' + esc(l) + '</div>');
    else if (/^تنبيه\s*[:：]/.test(l)) out.push('<div class="hw">⚠️ ' + esc(l.replace(/^تنبيه\s*[:：]\s*/, '')) + '</div>');   // v3.22.57: التنبيه الثابت من الشريحة
    else if (/^[^:：]{2,45}[:：]$/.test(l)) out.push('<h4>' + esc(l.replace(/[:：]$/, '')) + '</h4>');
    else if (/^[-•–—]\s*/.test(l)) out.push('<div class="li">' + esc(l.replace(/^[-•–—]\s*/, '')) + '</div>');
    else out.push('<p>' + esc(l) + '</p>');
  });
  return out.join('');
}
function resBox(k) {
  const r = S.res[k];
  if (!r) return '<div id="hlRes_' + k + '" class="hres" style="display:none"></div>';
  return '<div id="hlRes_' + k + '" class="hres">' + r.html + '<div class="hrow"><button data-a="say" data-k="' + k + '">🔊 اقرأها</button><button data-a="chipsay" data-k="' + k + '">🔈 على سماعة الشريحة</button><button data-a="copy" data-k="' + k + '">📋 نسخ</button></div></div>';
}
function showRes(k, text, pre) {
  S.res[k] = { text: text, html: (pre || '') + fmt(text) };
  const el = $('hlRes_' + k); if (el) { el.outerHTML = resBox(k); const n = $('hlRes_' + k); if (n && n.scrollIntoView) n.scrollIntoView({ behavior: 'smooth', block: 'start' }); }
}
function loading(k) { const el = $('hlRes_' + k); if (el) { el.style.display = ''; el.innerHTML = '<div class="hwait">⏳ بيفكّر... (ممكن ياخد لحد دقيقة)</div>'; } }
function failRes(k, msg) { const el = $('hlRes_' + k); if (el) { el.style.display = ''; el.innerHTML = '<div class="hbox red">⚠️ ' + esc(msg) + '</div>'; } }

/* ============================ حفظ/استرجاع حقول النماذج أثناء التنقل ============================ */
function saveForm() {
  document.querySelectorAll('#hlBody [data-f]').forEach(el => { S.f[el.dataset.f] = el.type === 'checkbox' ? el.checked : el.value; });
}
function loadForm() {
  document.querySelectorAll('#hlBody [data-f]').forEach(el => {
    const v = S.f[el.dataset.f]; if (v === undefined) return;
    if (el.type === 'checkbox') el.checked = !!v; else el.value = v;
  });
}
const fv = id => { const el = document.querySelector('#hlBody [data-f="' + id + '"]'); return el ? (el.type === 'checkbox' ? el.checked : el.value.trim()) : ''; };
const inp = (id, ph, extra) => '<input data-f="' + id + '" placeholder="' + esc(ph || '') + '" ' + (extra || '') + '>';
const sel = (id, opts) => '<select data-f="' + id + '">' + opts.map(o => '<option value="' + esc(o[0]) + '">' + esc(o[1]) + '</option>').join('') + '</select>';
const lab = (t, h) => '<label class="hlab"><span>' + esc(t) + '</span>' + h + '</label>';
const chk = (id, label) => '<label class="hck"><input type="checkbox" data-f="' + id + '"> ' + esc(label) + '</label>';

/* ============================ التبويبات ============================ */
function tabSym() {
  return '<div class="hbox">اوصف الأعراض بالتفصيل (من إمتى؟ شدّتها؟ إيه اللي بيزوّدها أو بيخفّفها؟). هرتّب لك الاحتمالات والرعاية المناسبة ومتى تروح للدكتور. الرد <b>احتمالات مش تشخيص نهائي</b>.</div>' +
    '<div class="hgrid">' + lab('الجنس', sel('sym_sex', [['', '—'], ['f', 'أنثى'], ['m', 'ذكر']])) + lab('العمر (سنة)', inp('sym_age', '', 'type="number" inputmode="numeric" min="0" max="110"')) + '</div>' +
    chk('sym_preg', 'حامل أو مرضعة') +
    '<textarea data-f="sym_text" rows="4" maxlength="600" placeholder="مثال: صداع في الجبهة من يومين مع سخونية خفيفة وانسداد في الأنف..."></textarea>' +
    inp('sym_ctx', 'أمراض مزمنة أو أدوية بتاخدها (اختياري)', 'maxlength="140"') +
    '<div class="hrow"><button class="need-net pri" data-a="symgo">🔎 حلّل الأعراض</button><button data-a="symreset">🗑 جديد</button></div>' +
    '<div id="hlSymAlert"></div>' + resBox('sym') +
    '<div id="hlSymFollow" style="' + (S.hist.sym.length ? '' : 'display:none') + '"><textarea data-f="sym_more" rows="2" maxlength="400" placeholder="جاوب على أسئلة المساعد أو أضف أعراض جديدة..."></textarea><div class="hrow"><button class="need-net" data-a="symmore">➕ كمّل</button></div></div>';
}
function tabPlan() {
  return '<div class="hbox">حسابات محلية بمعادلة Mifflin-St Jeor وبدون إنترنت. بعدها تقدر تطلب خطة أكل مصري ورياضة. <b>الأرقام تقديرية</b> ومفيش حاجة هنا بتتخزّن.</div>' +
    '<div class="hgrid">' + lab('الجنس', sel('p_sex', [['f', 'أنثى'], ['m', 'ذكر']])) + lab('العمر (18–65)', inp('p_age', '', 'type="number" inputmode="numeric" min="18" max="65"')) +
    lab('الطول (سم)', inp('p_h', '', 'type="number" inputmode="decimal"')) + lab('الوزن (كجم)', inp('p_w', '', 'type="number" inputmode="decimal"')) +
    lab('وزن الهدف (اختياري)', inp('p_tw', '', 'type="number" inputmode="decimal"')) + lab('الهدف', sel('p_goal', [['lose', 'تخسيس'], ['gain', 'زيادة وزن (نحافة)'], ['keep', 'تثبيت الوزن']])) + '</div>' +
    lab('مستوى النشاط', sel('p_act', ACT)) +
    inp('p_like', 'أكل بتحبه (اختياري) مثال: فراخ، سمك، فول', 'maxlength="100"') + inp('p_avoid', 'أكل بتتجنبه أو حساسية منه (اختياري)', 'maxlength="100"') +
    chk('p_preg', 'حامل أو مرضعة') + chk('p_chronic', 'عندي مرض مزمن (سكر، ضغط، كلى، قلب، غدة درقية، كبد) أو باخد أدوية بانتظام') + chk('p_ed', 'عندي أو كان عندي اضطراب في الأكل') +
    '<div class="hrow"><button class="pri" data-a="plancalc">🧮 احسب</button></div><div id="hlPlanOut">' + planOut() + '</div>';
}
function planOut() {
  const o = S.plan; if (!o) return '';
  if (o.stop === 'ed') return '<div class="hbox red">مش هعمل أرقام سعرات أو برنامج لوزن في الحالة دي. اضطراب الأكل محتاج متابعة مع دكتور نفسي أو أخصائي تغذية علاجية متخصص. ولو حابب تتكلم مع حد دلوقتي ابدأ بشخص قريب تثق فيه، ولو في أي خطر عاجل اتصل بالإسعاف 123.</div>';
  if (o.stop === 'preg') return '<div class="hbox red">في الحمل والرضاعة مفيش برامج تخسيس. الاحتياجات بتتغيّر وكل حاجة لازم تتابع مع دكتور النسا أو أخصائي تغذية.</div>';
  if (o.err) return '<div class="hbox red">' + esc(o.err) + '</div>';
  let h = '<div class="hcard"><div class="hrow2"><span>مؤشر كتلة الجسم</span><b>' + o.bmi + ' — ' + o.cat + '</b></div><div class="hrow2"><span>الوزن الصحي لطولك</span><b>' + o.lo + ' – ' + o.hi + ' كجم</b></div>';
  if (o.stop === 'chronic') return h + '</div><div class="hbox red">عشان عندك مرض مزمن أو بتاخد أدوية، مش هحسب سعرات ولا أعمل برنامج. الأكل والرياضة لازم يتظبطوا مع دكتورك أو أخصائي تغذية علاجية (خصوصًا السكر والكلى والقلب).</div>';
  if (o.stop === 'low') return h + '<div class="hrow2"><span>سعرات الصيانة (تقريبًا)</span><b>' + o.tdee + '</b></div></div><div class="hbox red">سعرات الصيانة بتاعتك قريبة من الحد الأدنى الآمن، فمش هقترح تقليل سعرات. زوّد حركتك اليومية تدريجيًا، ولو عايز تنزل وزن راجع أخصائي تغذية.</div>';
  if (o.stop === 'under') return h + '</div><div class="hbox red">وزنك أصلًا تحت المدى الصحي، فالتخسيس مش مناسب. اختار «زيادة وزن» أو اسأل دكتور عن سبب النحافة لو مش مقصودة.</div>';
  h += '<div class="hrow2"><span>سعرات الصيانة (تقريبًا)</span><b>' + o.tdee + '</b></div><div class="hrow2"><span>السعرات المستهدفة يوميًا</span><b>' + o.target + '</b></div>' +
    '<div class="hrow2"><span>معدل التغيّر المتوقع</span><b>' + (o.weekly ? (o.goal === 'gain' ? '+' : '−') + o.weekly + ' كجم/أسبوع' : 'ثابت') + '</b></div>' +
    '<div class="hrow2"><span>بروتين يوميًا</span><b>حوالي ' + o.prot + ' جم</b></div><div class="hrow2"><span>ماء يوميًا</span><b>حوالي ' + o.water + ' لتر</b></div></div>';
  if (o.capped) h += '<div class="hbox">رفعت السعرات للحد الأدنى الآمن (' + o.target + ') عشان ماتنزلش عنه. النزول الصحي بطيء ومستمر.</div>';
  if (o.note) h += '<div class="hbox">' + esc(o.note) + '</div>';
  if (o.twNote) h += '<div class="hbox">' + esc(o.twNote) + '</div>';
  h += '<div class="hbox">لو حسّيت بدوخة شديدة أو خفقان أو ألم في الصدر أو إجهاد غير عادي، وقّف وكلّم دكتور.</div>' +
    '<div class="hrow"><button class="need-net pri" data-a="planfood">🍽️ خطة أكل 7 أيام</button><button class="need-net" data-a="planmove">🏃 رياضة وعادات</button></div>' + resBox('pfood') + resBox('pmove');
  return h;
}
function tabHerb() {
  const q = norm(S.herbQ);
  const list = HERBS.filter(h => !q || norm(h.join(' ')).indexOf(q) >= 0);
  return '<div class="hbox">الأعشاب <b>مكمّلة وليست علاجًا</b> للأمراض الخطيرة أو المزمنة، ومش بديل عن دوا الدكتور. «طبيعي» مش معناه «من غير آثار جانبية».</div>' +
    '<div class="hbox red">⚠️ منتجات التخسيس العشبية الجاهزة (شاي، كبسولات، خلطات) كتير منها اتضح إنه فيه مواد غير معلنة أو مسهّلات ومدرّات بتضر القلب والكبد. متشتريش حاجة من مصدر مجهول، ومتوقفش دواء مزمن بسبب عشبة.</div>' +
    '<textarea data-f="herb_text" rows="2" maxlength="300" placeholder="اكتب مشكلتك أو اسم عشبة (مثال: انتفاخ بعد الأكل / كحة جافة / ينفع الزنجبيل مع دوا السيولة؟)"></textarea>' +
    '<div class="hrow"><button class="need-net pri" data-a="herbgo">🌿 اقترح أعشاب مناسبة</button></div>' + resBox('herb') +
    '<h4>📚 دليل سريع (من غير إنترنت)</h4><input id="hlHerbQ" placeholder="🔍 ابحث: زنجبيل، غازات، سعال..." value="' + esc(S.herbQ) + '">' +
    '<div id="hlHerbList">' + herbList(list) + '</div>';
}
function herbList(list) {
  if (!list.length) return '<div class="hbox">مفيش نتيجة.</div>';
  return list.map(h => '<details class="hcard"><summary>🌿 ' + esc(h[0]) + '</summary><div class="li"><b>الاستخدام الشائع:</b> ' + esc(h[1]) + '</div><div class="li"><b>مستوى الدليل:</b> ' + esc(h[2]) + '</div><div class="li"><b>تحذيرات:</b> ' + esc(h[3]) + '</div></details>').join('');
}
function tabEr() {
  return '<div class="hbox red"><b>🚨 اتصل بالإسعاف 123 (مصر) أو روح أقرب طوارئ فورًا</b> لو ظهرت أي علامة من دول. (خارج مصر: رقم الطوارئ المحلي.) متقودش بنفسك لو عندك ألم صدر أو دوخة شديدة.</div>' +
    ER.map(e => '<div class="hcard"><h4>' + esc(e[0]) + '</h4><div class="li">' + esc(e[1]) + '</div></div>').join('');
}
function tabAsk() {
  return '<div class="hbox">اسأل أي سؤال صحي عام (تغذية، نوم، رياضة، وقاية، فهم مرض أو تحليل أو دوا). للأعراض الشخصية استخدم تبويب «🩺 الأعراض».</div>' +
    '<textarea data-f="ask_text" rows="3" maxlength="500" placeholder="اكتب سؤالك..."></textarea>' +
    '<div class="hrow"><button class="need-net pri" data-a="askgo">📨 اسأل</button><button data-a="askreset">🗑 جديد</button></div><div id="hlAskAlert"></div>' + resBox('ask');
}
function render() {
  const t = $('hlTabs'), b = $('hlBody'); if (!t || !b) return;
  t.innerHTML = TABS.map(x => '<button class="' + (x[0] === S.tab ? 'on' : '') + '" data-a="tab" data-t="' + x[0] + '">' + x[1] + '</button>').join('');
  b.innerHTML = ({ sym: tabSym, plan: tabPlan, herb: tabHerb, er: tabEr, ask: tabAsk })[S.tab]();
  loadForm(); setBusy(S.busy);
  b.scrollTop = 0;
}

/* ============================ الأفعال ============================ */
const A = {
  tab(el) { saveForm(); S.tab = el.dataset.t; render(); },
  async symgo() {
    if (S.busy) return;
    const txt = fv('sym_text'); if (txt.length < 4) { toast('اكتب الأعراض الأول'); return; }
    const age = fv('sym_age'), sex = fv('sym_sex'), ctx = fv('sym_ctx');
    let q = 'الأعراض: ' + txt.slice(0, 600) + '.';
    if (age) q = 'العمر: ' + age + '. ' + q;
    if (sex) q = 'الجنس: ' + (sex === 'm' ? 'ذكر' : 'أنثى') + '. ' + q;
    if (fv('sym_preg')) q += ' حامل أو مرضعة.';
    if (ctx) q += ' أمراض مزمنة أو أدوية: ' + ctx.slice(0, 140) + '.';
    const rf = redFlags(txt + ' ' + ctx), pre = redBanner(rf);
    $('hlSymAlert').innerHTML = pre;
    S.hist.sym = []; delete S.res.sym; loading('sym'); setBusy(true);
    try { const r = await ask('symptoms', q, []); S.hist.sym.push({ r: 'u', t: q }, { r: 'a', t: r }); showRes('sym', r); const f = $('hlSymFollow'); if (f) f.style.display = ''; }
    catch (e) { failRes('sym', e.message); } finally { setBusy(false); }
  },
  async symmore() {
    if (S.busy) return;
    const more = fv('sym_more'); if (more.length < 2) { toast('اكتب ردك الأول'); return; }
    const rf = redFlags(more); if (rf.length) $('hlSymAlert').innerHTML = redBanner(rf);
    loading('sym'); setBusy(true);
    try { const r = await ask('symptoms', more.slice(0, 400), S.hist.sym); S.hist.sym.push({ r: 'u', t: more }, { r: 'a', t: r }); S.f.sym_more = ''; showRes('sym', r); const m = document.querySelector('[data-f="sym_more"]'); if (m) m.value = ''; }
    catch (e) { failRes('sym', e.message); } finally { setBusy(false); }
  },
  symreset() { S.hist.sym = []; delete S.res.sym; ['sym_text', 'sym_more', 'sym_ctx', 'sym_age', 'sym_sex'].forEach(k => delete S.f[k]); S.f.sym_preg = false; render(); },
  plancalc() {
    saveForm();
    const f = { sex: S.f.p_sex || 'f', age: S.f.p_age, h: S.f.p_h, w: S.f.p_w, tw: S.f.p_tw, goal: S.f.p_goal || 'lose', act: S.f.p_act || '1.2', like: String(S.f.p_like || ''), avoid: String(S.f.p_avoid || ''), preg: !!S.f.p_preg, chronic: !!S.f.p_chronic, ed: !!S.f.p_ed };
    S.planF = f; S.plan = calc(f); delete S.res.pfood; delete S.res.pmove;
    const o = $('hlPlanOut'); if (o) o.innerHTML = planOut();
  },
  async planfood() { await planAsk('plan_food', 'pfood'); },
  async planmove() { await planAsk('plan_move', 'pmove'); },
  async herbgo() {
    if (S.busy) return;
    saveForm(); const t = fv('herb_text'); if (t.length < 2) { toast('اكتب مشكلتك أو اسم العشبة'); return; }
    delete S.res.herb; loading('herb'); setBusy(true);
    try { const r = await ask('herbs', t.slice(0, 300), []); showRes('herb', r); } catch (e) { failRes('herb', e.message); } finally { setBusy(false); }
  },
  async askgo() {
    if (S.busy) return;
    const t = fv('ask_text'); if (t.length < 2) { toast('اكتب سؤالك'); return; }
    const rf = redFlags(t); $('hlAskAlert').innerHTML = redBanner(rf);
    loading('ask'); setBusy(true);
    try { const r = await ask('ask', t.slice(0, 500), S.hist.ask); S.hist.ask.push({ r: 'u', t: t }, { r: 'a', t: r }); S.f.ask_text = ''; showRes('ask', r); const m = document.querySelector('[data-f="ask_text"]'); if (m) m.value = ''; }
    catch (e) { failRes('ask', e.message); } finally { setBusy(false); }
  },
  askreset() { S.hist.ask = []; delete S.res.ask; delete S.f.ask_text; render(); },
  say(el) { const r = S.res[el.dataset.k]; if (!r) return; speak(r.text); },
  async chipsay(el) {
    const r = S.res[el.dataset.k]; if (!r) return;
    const t = r.text.replace(/[\n\r]+/g, '. ').slice(0, 700);
    try { const f = typeof window.api === 'function' ? window.api : null; if (!f) throw new Error('x'); const x = await f('/api/say', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ text: t }) }); toast(x.ok ? '🔈 بتتقرا على السماعة' : 'فشل النطق على الشريحة'); }
    catch (e) { toast('مش قادر أنطق على الشريحة'); }
  },
  copy(el) {
    const r = S.res[el.dataset.k]; if (!r) return;
    try { navigator.clipboard.writeText(r.text).then(() => toast('اتنسخ'), () => toast('فشل النسخ')); } catch (e) { toast('فشل النسخ'); }
  }
};
async function planAsk(mode, key) {
  if (S.busy || !S.plan || S.plan.stop || S.plan.err) return;
  delete S.res[key]; loading(key); setBusy(true);
  try { const r = await ask(mode, planText(S.plan, S.planF || {}), []); showRes(key, r); } catch (e) { failRes(key, e.message); } finally { setBusy(false); }
}
function speak(t) {
  if (!('speechSynthesis' in window)) { toast('المتصفح مش بيدعم النطق'); return; }
  try {
    speechSynthesis.cancel();
    const u = new SpeechSynthesisUtterance(String(t).replace(/[\n\r]+/g, '. ').slice(0, 1200)); u.lang = 'ar-EG'; u.rate = 0.95;
    const vs = speechSynthesis.getVoices() || [], v = vs.find(x => x.lang && x.lang.replace('_', '-') === 'ar-EG') || vs.find(x => x.lang && x.lang.slice(0, 2) === 'ar'); if (v) u.voice = v;
    speechSynthesis.speak(u);
  } catch (e) {}
}

/* ============================ الهيكل والتركيب ============================ */
function build() {
  if ($('hlOv')) return;
  const st = document.createElement('style'); st.id = 'hlStyle';
  st.textContent =
    '#hlOv{position:fixed;inset:0;z-index:1100;background:#0f151c;color:#e8eef5;overflow:auto;display:none;font-family:inherit;line-height:1.6}#hlOv.open{display:block}' +
    '#hlOv .hs{position:sticky;top:0;z-index:3;background:#0f151c}#hlOv .hh{display:flex;align-items:center;justify-content:space-between;gap:8px;padding:10px 14px;background:#0a0f14;border-bottom:1px solid #2c3846}#hlOv .hh h3{margin:0;font-size:1.05rem}' +
    '#hlOv .hh button{border:0;background:#2c3846;color:inherit;border-radius:20px;padding:7px 14px;cursor:pointer}' +
    '#hlOv .hw{background:#3a2f0f;color:#ffd166;font-size:.82rem;padding:6px 14px;border-bottom:1px solid #5a4610}' +
    '#hlOv .htabs{display:flex;gap:6px;overflow-x:auto;padding:10px 12px}#hlOv .htabs button{white-space:nowrap;border:1px solid #2c3846;background:#1a222d;color:inherit;border-radius:20px;padding:7px 14px;cursor:pointer}#hlOv .htabs button.on{background:#4dd0e1;color:#06202a;border-color:#4dd0e1;font-weight:700}' +
    '#hlBody{max-width:720px;margin:0 auto;padding:6px 14px 80px}#hlOv h4{margin:14px 0 6px;color:#4dd0e1}' +
    '#hlOv input,#hlOv select,#hlOv textarea{width:100%;background:#0b1117;color:inherit;border:1px solid #2c3846;border-radius:10px;padding:10px;margin:5px 0;font:inherit;box-sizing:border-box}#hlOv input[type=checkbox]{width:auto;margin:0 0 0 6px}' +
    '#hlOv .hlab{display:block;font-size:.8rem;color:#8fa1b5}#hlOv .hlab span{display:block;margin-top:4px}#hlOv .hgrid{display:grid;grid-template-columns:1fr 1fr;gap:8px}#hlOv .hck{display:block;margin:8px 0;font-size:.92rem}' +
    '#hlOv button{font:inherit}#hlOv .hrow{display:flex;gap:8px;flex-wrap:wrap;margin:10px 0}#hlOv .hrow button{border:0;background:#2c3846;color:inherit;border-radius:10px;padding:10px 14px;cursor:pointer}#hlOv .hrow button.pri{background:#4dd0e1;color:#06202a;font-weight:700}#hlOv button:disabled{opacity:.45}' +
    '#hlOv .hbox{background:#16202b;border:1px solid #2c3846;border-radius:10px;padding:10px 12px;margin:10px 0;font-size:.92rem}#hlOv .hbox.red{background:#3a1616;border-color:#7a2a2a;color:#ffd0d0}' +
    '#hlOv .hcard{background:#1a222d;border:1px solid #2c3846;border-radius:12px;padding:10px 12px;margin:8px 0}#hlOv .hcard summary{cursor:pointer;font-weight:700}#hlOv .hrow2{display:flex;justify-content:space-between;gap:10px;padding:5px 0;border-bottom:1px dashed #2c3846}#hlOv .hrow2:last-child{border:0}' +
    '#hlOv .hres{background:#141c25;border:1px solid #2c3846;border-radius:12px;padding:6px 14px 10px;margin:12px 0}#hlOv .hres p{margin:6px 0}#hlOv .li{margin:4px 0;padding-right:14px;position:relative}#hlOv .li:before{content:"•";position:absolute;right:0;color:#4dd0e1}' +
    '#hlOv .hwait{padding:14px;text-align:center;color:#8fa1b5}#hlToast{position:fixed;bottom:20px;left:50%;transform:translateX(-50%);background:#000c;color:#fff;padding:8px 16px;border-radius:20px;z-index:1200;display:none}#hlToast.show{display:block}' +
    'body.light #hlOv{background:#f4f7fa;color:#14202b}body.light #hlOv .hs{background:#e6edf3}body.light #hlOv .hh{background:#e6edf3}body.light #hlOv .hcard,body.light #hlOv .hres,body.light #hlOv .hbox{background:#fff;border-color:#cfd9e2}body.light #hlOv input,body.light #hlOv select,body.light #hlOv textarea{background:#fff;border-color:#b8c5d1}body.light #hlOv .hbox.red{background:#fde8e8;color:#7a1212}';
  document.head.appendChild(st);
  const ov = document.createElement('div'); ov.id = 'hlOv'; ov.setAttribute('dir', 'rtl');
  ov.innerHTML = '<div class="hs"><div class="hh"><h3>🩺 الصحة</h3><button title="إغلاق" onclick="healthClose()">✖ إغلاق</button></div>' +
    '<div class="hw">⚠️ معلومات تثقيفية عامة — مش تشخيص ولا بديل عن الدكتور. في الطوارئ اتصل بالإسعاف 123.</div>' +
    '<div class="htabs" id="hlTabs"></div></div><div id="hlBody"></div>';
  document.body.appendChild(ov);
  ov.addEventListener('click', e => { const el = e.target.closest('[data-a]'); if (!el || !ov.contains(el)) return; const f = A[el.dataset.a]; if (f) f(el, e); });
  ov.addEventListener('input', e => {
    if (e.target && e.target.id === 'hlHerbQ') { S.herbQ = e.target.value; const l = $('hlHerbList'); if (l) { const q = norm(S.herbQ); l.innerHTML = herbList(HERBS.filter(h => !q || norm(h.join(' ')).indexOf(q) >= 0)); } }
  });
  if ('speechSynthesis' in window) { try { speechSynthesis.getVoices(); } catch (e) {} }
}
window.healthOpen = function () { build(); $('hlOv').classList.add('open'); document.body.style.overflow = 'hidden'; render(); };
window.healthClose = function () { try { speechSynthesis.cancel(); } catch (e) {} const o = $('hlOv'); if (o) { saveForm(); o.classList.remove('open'); } document.body.style.overflow = ''; };

function addButton() {
  const nav = document.querySelector('.home-nav');
  const b = document.createElement('button'); b.textContent = '🩺 الصحة'; b.onclick = window.healthOpen;
  if (nav) { b.className = nav.firstElementChild ? nav.firstElementChild.className : ''; nav.appendChild(b); }
  else { b.style.cssText = 'position:fixed;bottom:14px;right:14px;z-index:900;padding:10px 14px;border-radius:24px;border:0;background:#4dd0e1;color:#06202a;font-weight:700'; document.body.appendChild(b); }
}
if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', addButton); else addButton();
/* للاختبار فقط (مش بيأثر على الصفحة) */
window.__health = { calc: calc, redFlags: redFlags, norm: norm };
})();
