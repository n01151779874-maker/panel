/* edu.js — قسم التعليم (v3.22.29)
   بيتحمّل من index.html (<script src="/edu.js">) ويضيف زرار «🎓 التعليم» جنب أزرار الصفحة الرئيسية.
   - ألعاب الأطفال (حروف/أرقام/ألوان/أشكال/ABC) بتشتغل من غير إنترنت، والنطق من متصفح الهاتف.
   - الحيوانات: تشغيل تسجيل /www/animals/<id>.mp3 عند توفره؛ عند غيابه يظهر تنبيه ولا يُقلَّد صوت الحيوان بالكلام.
   - الشرح/الاختبار/الترجمة/دروس اللغات/المحادثة بتروح للشريحة: POST /api/edu/ask (بتستخدم مفاتيح الـ LLM بتاعتك). */
(function () {
'use strict';
if (window.eduOpen) return;

/* ============================ أدوات ============================ */
const $ = id => document.getElementById(id);
const esc = s => String(s == null ? '' : s).replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
const nl = s => esc(s).replace(/\n/g, '<br>');
const S = { tab: 'kids', kidsSub: 'ar', aFilter: 'all', aSel: null, game: null, gameType: 'animal',
  lvl: null, grp: 0, sub: '', lgMode: 'book', lgCode: 'en', lgLevel: 'مبتدئ', trTo: 'en', hist: [], last: '', busy: false, au: null };
let stars = 0;
try { stars = parseInt(localStorage.getItem('edu_stars') || '0', 10) || 0; } catch (e) {}
function addStar() { stars++; try { localStorage.setItem('edu_stars', String(stars)); } catch (e) {} const s = $('eduStars'); if (s) s.textContent = '⭐ ' + stars; }

function toast(m) {
  if (typeof window.showToast === 'function') { try { window.showToast(m, 'info'); return; } catch (e) {} }
  let t = $('eduToast');
  if (!t) { t = document.createElement('div'); t.id = 'eduToast'; document.body.appendChild(t); }
  t.textContent = m; t.className = 'show'; clearTimeout(t._h); t._h = setTimeout(() => { t.className = ''; }, 2600);
}

/* ============================ النطق (متصفح الهاتف) ============================ */
function pickVoice(lang) {
  if (!('speechSynthesis' in window)) return null;
  const vs = speechSynthesis.getVoices() || [], b = lang.slice(0, 2);
  return vs.find(v => v.lang === lang) || vs.find(v => v.lang && v.lang.replace('_', '-').slice(0, 2) === b) || null;
}
/* items = [[نص, لغة], ...] — بتتنطق ورا بعض */
function say(items, rate) {
  if (!('speechSynthesis' in window)) { toast('المتصفح مش بيدعم النطق'); return; }
  try {
    speechSynthesis.cancel();
    items.forEach(it => {
      if (!it[0]) return;
      const u = new SpeechSynthesisUtterance(it[0]); u.lang = it[1];
      const v = pickVoice(it[1]); if (v) u.voice = v;
      u.rate = rate || 0.9; speechSynthesis.speak(u);
    });
  } catch (e) {}
}
function stopAll() { try { speechSynthesis.cancel(); } catch (e) {} if (S.au) { try { S.au.pause(); } catch (e) {} S.au = null; } }

/* ============================ بيانات اللغات ============================ */
/* c=كود، n=الاسم بالعربي، e=الاسم بالإنجليزي (للـ LLM)، v=كود النطق */
const LANGS = [
  { c: 'en', n: 'الإنجليزية', e: 'English', v: 'en-US' }, { c: 'fr', n: 'الفرنسية', e: 'French', v: 'fr-FR' },
  { c: 'de', n: 'الألمانية', e: 'German', v: 'de-DE' }, { c: 'es', n: 'الإسبانية', e: 'Spanish', v: 'es-ES' },
  { c: 'it', n: 'الإيطالية', e: 'Italian', v: 'it-IT' }, { c: 'pt', n: 'البرتغالية', e: 'Portuguese', v: 'pt-BR' },
  { c: 'tr', n: 'التركية', e: 'Turkish', v: 'tr-TR' }, { c: 'ru', n: 'الروسية', e: 'Russian', v: 'ru-RU' },
  { c: 'zh', n: 'الصينية', e: 'Chinese (Mandarin)', v: 'zh-CN' }, { c: 'ja', n: 'اليابانية', e: 'Japanese', v: 'ja-JP' },
  { c: 'ko', n: 'الكورية', e: 'Korean', v: 'ko-KR' }, { c: 'hi', n: 'الهندية', e: 'Hindi', v: 'hi-IN' },
  { c: 'ur', n: 'الأردية', e: 'Urdu', v: 'ur-PK' }, { c: 'fa', n: 'الفارسية', e: 'Persian', v: 'fa-IR' },
  { c: 'nl', n: 'الهولندية', e: 'Dutch', v: 'nl-NL' }, { c: 'el', n: 'اليونانية', e: 'Greek', v: 'el-GR' },
  { c: 'he', n: 'العبرية', e: 'Hebrew', v: 'he-IL' }, { c: 'id', n: 'الإندونيسية', e: 'Indonesian', v: 'id-ID' },
  { c: 'sw', n: 'السواحيلية', e: 'Swahili', v: 'sw-KE' }, { c: 'ar', n: 'العربية', e: 'Arabic', v: 'ar-EG' }
];
const LG = c => LANGS.find(l => l.c === c) || LANGS[0];
const LEVELS_LG = ['أطفال', 'مبتدئ', 'متوسط', 'متقدم'];

/* عبارات جاهزة تشتغل من غير إنترنت (12 عبارة لكل لغة) */
const PH_AR = ['مرحبا', 'شكرًا', 'من فضلك', 'آسف', 'كيف حالك؟', 'اسمي ...', 'أين الحمام؟', 'بكم هذا؟', 'لا أفهم', 'ساعدني', 'ماء من فضلك', 'مع السلامة'];
const PHRASES = {
  en: ['Hello', 'Thank you', 'Please', 'Sorry', 'How are you?', 'My name is ...', 'Where is the bathroom?', 'How much is this?', "I don't understand", 'Help me', 'Water, please', 'Goodbye'],
  fr: ['Salut', 'Merci', "S'il vous plaît", 'Désolé', 'Comment ça va ?', "Je m'appelle ...", 'Où sont les toilettes ?', 'Combien ça coûte ?', 'Je ne comprends pas', 'Aidez-moi', "De l'eau, s'il vous plaît", 'Au revoir'],
  es: ['Hola', 'Gracias', 'Por favor', 'Lo siento', '¿Cómo estás?', 'Me llamo ...', '¿Dónde está el baño?', '¿Cuánto cuesta?', 'No entiendo', 'Ayúdame', 'Agua, por favor', 'Adiós'],
  de: ['Hallo', 'Danke', 'Bitte', 'Entschuldigung', "Wie geht's?", 'Ich heiße ...', 'Wo ist die Toilette?', 'Wie viel kostet das?', 'Ich verstehe nicht', 'Hilf mir', 'Wasser, bitte', 'Auf Wiedersehen'],
  it: ['Ciao', 'Grazie', 'Per favore', 'Scusa', 'Come stai?', 'Mi chiamo ...', "Dov'è il bagno?", 'Quanto costa?', 'Non capisco', 'Aiutami', 'Acqua, per favore', 'Arrivederci'],
  tr: ['Merhaba', 'Teşekkür ederim', 'Lütfen', 'Üzgünüm', 'Nasılsın?', 'Adım ...', 'Tuvalet nerede?', 'Bu ne kadar?', 'Anlamıyorum', 'Bana yardım edin', 'Su lütfen', 'Hoşça kalın'],
  zh: ['你好', '谢谢', '请', '对不起', '你好吗？', '我叫……', '洗手间在哪里？', '这个多少钱？', '我不明白', '请帮帮我', '请给我水', '再见'],
  ja: ['こんにちは', 'ありがとう', 'お願いします', 'ごめんなさい', 'お元気ですか？', '私の名前は……です', 'トイレはどこですか？', 'いくらですか？', 'わかりません', '助けてください', 'お水をください', 'さようなら']
};

/* ============================ بيانات الأطفال ============================ */
const AR_LETTERS = [['ا', 'أرنب', '🐰'], ['ب', 'بطة', '🦆'], ['ت', 'تفاحة', '🍎'], ['ث', 'ثعلب', '🦊'], ['ج', 'جمل', '🐪'], ['ح', 'حصان', '🐴'], ['خ', 'خروف', '🐑'],
  ['د', 'دجاجة', '🐔'], ['ذ', 'ذرة', '🌽'], ['ر', 'رمان', '🔴'], ['ز', 'زرافة', '🦒'], ['س', 'سمكة', '🐟'], ['ش', 'شمس', '☀️'], ['ص', 'صاروخ', '🚀'],
  ['ض', 'ضفدع', '🐸'], ['ط', 'طائرة', '✈️'], ['ظ', 'ظرف', '✉️'], ['ع', 'عنب', '🍇'], ['غ', 'غيمة', '☁️'], ['ف', 'فيل', '🐘'], ['ق', 'قمر', '🌙'],
  ['ك', 'كلب', '🐶'], ['ل', 'ليمون', '🍋'], ['م', 'موز', '🍌'], ['ن', 'نحلة', '🐝'], ['ه', 'هاتف', '📱'], ['و', 'وردة', '🌹'], ['ي', 'يد', '✋']];
const EN_LETTERS = [['A', 'Apple', '🍎'], ['B', 'Ball', '⚽'], ['C', 'Cat', '🐱'], ['D', 'Dog', '🐶'], ['E', 'Elephant', '🐘'], ['F', 'Fish', '🐟'], ['G', 'Grapes', '🍇'],
  ['H', 'Horse', '🐴'], ['I', 'Ice cream', '🍦'], ['J', 'Juice', '🧃'], ['K', 'Kite', '🪁'], ['L', 'Lion', '🦁'], ['M', 'Moon', '🌙'], ['N', 'Nose', '👃'],
  ['O', 'Orange', '🍊'], ['P', 'Pizza', '🍕'], ['Q', 'Queen', '👑'], ['R', 'Rainbow', '🌈'], ['S', 'Sun', '☀️'], ['T', 'Tree', '🌳'], ['U', 'Umbrella', '☂️'],
  ['V', 'Violin', '🎻'], ['W', 'Watermelon', '🍉'], ['X', 'Xylophone', '🎶'], ['Y', 'Yacht', '⛵'], ['Z', 'Zebra', '🦓']];
const NUMS = ['صفر', 'واحد', 'اثنان', 'ثلاثة', 'أربعة', 'خمسة', 'ستة', 'سبعة', 'ثمانية', 'تسعة', 'عشرة', 'أحد عشر', 'اثنا عشر', 'ثلاثة عشر', 'أربعة عشر', 'خمسة عشر', 'ستة عشر', 'سبعة عشر', 'ثمانية عشر', 'تسعة عشر', 'عشرون'];
const NUMS_EN = ['zero', 'one', 'two', 'three', 'four', 'five', 'six', 'seven', 'eight', 'nine', 'ten', 'eleven', 'twelve', 'thirteen', 'fourteen', 'fifteen', 'sixteen', 'seventeen', 'eighteen', 'nineteen', 'twenty'];
const COLORS = [['أحمر', 'red', '#e53935'], ['أزرق', 'blue', '#1e88e5'], ['أخضر', 'green', '#43a047'], ['أصفر', 'yellow', '#fdd835'], ['برتقالي', 'orange', '#fb8c00'],
  ['بنفسجي', 'purple', '#8e24aa'], ['وردي', 'pink', '#ec407a'], ['بني', 'brown', '#6d4c41'], ['أبيض', 'white', '#fafafa'], ['أسود', 'black', '#212121'], ['رمادي', 'gray', '#9e9e9e']];
const SHAPES = [['دائرة', 'circle', '⚪'], ['مربع', 'square', '🟥'], ['مثلث', 'triangle', '🔺'], ['نجمة', 'star', '⭐'], ['قلب', 'heart', '❤️'], ['معين', 'diamond', '🔷'], ['هلال', 'crescent', '🌙']];

/* ============================ الحيوانات ============================ */
/* [id, إيموجي, عربي, إنجليزي, مجموعة, نطق الصوت, وصف] — المجموعات: farm wild bird sea bug */
const ANIMALS = [
  ['cow', '🐄', 'بقرة', 'Cow', 'farm', 'موو موو', 'خوار'], ['sheep', '🐑', 'خروف', 'Sheep', 'farm', 'ماع ماع', 'ثغاء'], ['goat', '🐐', 'ماعز', 'Goat', 'farm', 'ماااع', 'ثغاء'],
  ['horse', '🐴', 'حصان', 'Horse', 'farm', 'هييييي', 'صهيل'], ['donkey', '🫏', 'حمار', 'Donkey', 'farm', 'هيء هاو', 'نهيق'], ['dog', '🐕', 'كلب', 'Dog', 'farm', 'هاو هاو', 'نباح'],
  ['cat', '🐈', 'قطة', 'Cat', 'farm', 'مياو مياو', 'مواء'], ['rabbit', '🐇', 'أرنب', 'Rabbit', 'farm', '', 'بيصدر أصوات خافتة جدًا'], ['rooster', '🐓', 'ديك', 'Rooster', 'farm', 'كوكو كوكو كوووو', 'صياح'],
  ['hen', '🐔', 'دجاجة', 'Hen', 'farm', 'قَوقو قَوقو', 'قوقأة'], ['duck', '🦆', 'بطة', 'Duck', 'farm', 'بَطْ بَطْ', 'بطبطة'], ['turkey', '🦃', 'ديك رومي', 'Turkey', 'farm', 'غلغل غلغل', 'غلغلة'],
  ['camel', '🐪', 'جمل', 'Camel', 'farm', 'غرررر', 'رغاء'],
  ['lion', '🦁', 'أسد', 'Lion', 'wild', 'غرررر', 'زئير'], ['tiger', '🐅', 'نمر', 'Tiger', 'wild', 'غرررر', 'زئير'], ['elephant', '🐘', 'فيل', 'Elephant', 'wild', 'برررررم', 'نفير'],
  ['monkey', '🐒', 'قرد', 'Monkey', 'wild', 'أو أو أه أه', 'صياح'], ['wolf', '🐺', 'ذئب', 'Wolf', 'wild', 'أووووو', 'عواء'], ['bear', '🐻', 'دب', 'Bear', 'wild', 'غررر', 'زمجرة'],
  ['fox', '🦊', 'ثعلب', 'Fox', 'wild', 'ياب ياب', 'عواء قصير'], ['giraffe', '🦒', 'زرافة', 'Giraffe', 'wild', '', 'نادرًا ما تصدر صوتًا'], ['zebra', '🦓', 'حمار وحشي', 'Zebra', 'wild', 'هيء هيء', 'نهيق'],
  ['hippo', '🦛', 'فرس النهر', 'Hippo', 'wild', 'هونك هونك', 'نخير'], ['rhino', '🦏', 'وحيد القرن', 'Rhino', 'wild', 'فرررر', 'نخير'], ['kangaroo', '🦘', 'كنغر', 'Kangaroo', 'wild', '', 'قرقرة خافتة'],
  ['deer', '🦌', 'غزال', 'Deer', 'wild', '', 'نغمة خافتة'], ['snake', '🐍', 'ثعبان', 'Snake', 'wild', 'ششششش', 'فحيح'], ['crocodile', '🐊', 'تمساح', 'Crocodile', 'wild', 'غرررر', 'زمجرة'],
  ['frog', '🐸', 'ضفدع', 'Frog', 'wild', 'نق نق نق', 'نقيق'],
  ['parrot', '🦜', 'ببغاء', 'Parrot', 'bird', 'كاك كاك', 'بيقلّد الكلام'], ['owl', '🦉', 'بومة', 'Owl', 'bird', 'هو هو', 'نعيق'], ['eagle', '🦅', 'نسر', 'Eagle', 'bird', 'كيييي', 'صرخة'],
  ['dove', '🕊️', 'حمامة', 'Dove', 'bird', 'هو هو هووو', 'هديل'], ['penguin', '🐧', 'بطريق', 'Penguin', 'bird', 'آااا', 'نعيق'], ['flamingo', '🦩', 'فلامنجو', 'Flamingo', 'bird', 'هونك', 'نعيق'],
  ['peacock', '🦚', 'طاووس', 'Peacock', 'bird', 'ميااو ميااو', 'صياح عالي'], ['sparrow', '🐦', 'عصفور', 'Sparrow', 'bird', 'تشيب تشيب', 'زقزقة'],
  ['dolphin', '🐬', 'دلفين', 'Dolphin', 'sea', 'صفير وطقطقة', 'صفير'], ['whale', '🐋', 'حوت', 'Whale', 'sea', 'أووووو', 'غناء الحيتان'], ['shark', '🦈', 'قرش', 'Shark', 'sea', '', 'مابيصدرش صوت'],
  ['octopus', '🐙', 'أخطبوط', 'Octopus', 'sea', '', 'مابيصدرش صوت'], ['fish', '🐟', 'سمكة', 'Fish', 'sea', '', 'مابتصدرش صوت مسموع'], ['seal', '🦭', 'فقمة', 'Seal', 'sea', 'أوه أوه', 'نباح'],
  ['turtle', '🐢', 'سلحفاة', 'Turtle', 'sea', '', 'فحيح خفيف'], ['crab', '🦀', 'سلطعون', 'Crab', 'sea', '', 'مابيصدرش صوت'],
  ['bee', '🐝', 'نحلة', 'Bee', 'bug', 'زززززز', 'طنين'], ['mosquito', '🦟', 'بعوضة', 'Mosquito', 'bug', 'ززززز', 'طنين'], ['cricket', '🦗', 'صرصور الحقل', 'Cricket', 'bug', 'ري ري ري', 'صرير'],
  ['butterfly', '🦋', 'فراشة', 'Butterfly', 'bug', '', 'مابتصدرش صوت']
];
const AGROUPS = [['all', 'الكل'], ['farm', 'مزرعة'], ['wild', 'برّية'], ['bird', 'طيور'], ['sea', 'بحر'], ['bug', 'حشرات']];

/* ============================ المناهج ============================ */
const CUR = [
  { id: 'kg', t: 'رياض أطفال', ic: '🧸', subs: ['الحروف', 'الأرقام', 'الألوان والأشكال', 'الأخلاق والآداب', 'الحيوانات والطبيعة', 'أناشيد وأغاني أطفال', 'قصص'] },
  { id: 'pri', t: 'ابتدائي', ic: '🎒', subs: ['لغة عربية', 'رياضيات', 'علوم', 'إنجليزي', 'دراسات اجتماعية', 'تربية دينية', 'حاسب آلي'] },
  { id: 'prep', t: 'إعدادي', ic: '📐', subs: ['لغة عربية', 'رياضيات (جبر وهندسة)', 'علوم', 'إنجليزي', 'دراسات اجتماعية', 'تربية دينية', 'حاسب آلي'] },
  { id: 'sec', t: 'ثانوي', ic: '🔬', subs: ['لغة عربية', 'رياضيات', 'فيزياء', 'كيمياء', 'أحياء', 'جيولوجيا', 'تاريخ', 'جغرافيا', 'فلسفة ومنطق', 'علم نفس واجتماع', 'إنجليزي', 'لغة ثانية', 'برمجة'] },
  { id: 'uni', t: 'جامعي', ic: '🎓', groups: [
    ['طب وصيدلة', ['تشريح', 'فسيولوجيا', 'كيمياء حيوية', 'باثولوجي', 'فارماكولوجي', 'ميكروبيولوجي', 'طب باطني', 'جراحة']],
    ['هندسة', ['تفاضل وتكامل', 'ميكانيكا', 'دوائر كهربية', 'ديناميكا حرارية', 'مقاومة المواد', 'إلكترونيات', 'نظم تحكم', 'هندسة مدنية']],
    ['حاسبات ومعلومات', ['برمجة', 'هياكل بيانات وخوارزميات', 'قواعد بيانات', 'شبكات حاسب', 'نظم تشغيل', 'ذكاء اصطناعي وتعلم آلة', 'أمن معلومات', 'هندسة برمجيات']],
    ['علوم', ['فيزياء عامة', 'كيمياء عضوية', 'كيمياء تحليلية', 'أحياء جزيئية', 'إحصاء واحتمالات', 'جبر خطي', 'معادلات تفاضلية']],
    ['تجارة واقتصاد', ['محاسبة', 'اقتصاد جزئي', 'اقتصاد كلي', 'إدارة أعمال', 'تسويق', 'تمويل', 'إحصاء']],
    ['حقوق', ['مدخل للعلوم القانونية', 'قانون مدني', 'قانون جنائي', 'قانون دستوري', 'قانون تجاري']],
    ['آداب وتربية', ['لغويات', 'أدب', 'تاريخ', 'فلسفة', 'علم نفس', 'علم اجتماع', 'مناهج وطرق تدريس']],
    ['دراسات عليا وبحث', ['منهجية البحث العلمي', 'كتابة ورقة بحثية', 'إحصاء للباحثين', 'مراجعة الأدبيات']]
  ] },
  { id: 'adult', t: 'كبار ومهارات', ic: '🧑‍💼', subs: ['محو أمية', 'لغات', 'برمجة', 'إكسل وأوفيس', 'تمويل شخصي', 'ريادة أعمال', 'مهارات تواصل', 'السيرة الذاتية والمقابلات', 'إدارة الوقت', 'طرق المذاكرة', 'إسعافات أولية (معلومات عامة)'] }
];

const RES = [
  ['📘 تعليم عام ومدرسي', [['Khan Academy بالعربي', 'https://ar.khanacademy.org'], ['إدراك', 'https://www.edraak.org'], ['مدرسة', 'https://www.madrasa.org'], ['بنك المعرفة المصري', 'https://www.ekb.eg'], ['رواق', 'https://www.rwaq.org']]],
  ['🎓 جامعي ودورات', [['Coursera', 'https://www.coursera.org'], ['edX', 'https://www.edx.org'], ['MIT OpenCourseWare', 'https://ocw.mit.edu'], ['Khan Academy', 'https://www.khanacademy.org']]],
  ['🧪 علوم ورياضيات تفاعلية', [['PhET', 'https://phet.colorado.edu'], ['GeoGebra', 'https://www.geogebra.org'], ['Desmos', 'https://www.desmos.com']]],
  ['💻 برمجة', [['Scratch (للأطفال)', 'https://scratch.mit.edu'], ['Code.org', 'https://code.org'], ['freeCodeCamp', 'https://www.freecodecamp.org']]],
  ['🗣️ لغات', [['Duolingo', 'https://www.duolingo.com'], ['BBC Learning English', 'https://www.bbc.co.uk/learningenglish'], ['Forvo (نطق الكلمات)', 'https://forvo.com']]],
  ['🐾 أصوات حيوانات وطبيعة', [['Freesound', 'https://freesound.org'], ['Xeno-canto (أصوات الطيور)', 'https://xeno-canto.org'], ['Wikimedia Commons', 'https://commons.wikimedia.org']]],
  ['🌐 مراجع عامة', [['ويكيبيديا العربية', 'https://ar.wikipedia.org'], ['TED', 'https://www.ted.com']]]
];

/* ============================ الاتصال بالشريحة ============================ */
async function ask(p) {
  const r = await fetch('/api/edu/ask', { method: 'POST', credentials: 'same-origin', headers: { 'Content-Type': 'application/json', 'X-Voice': '1', 'X-Pin': sessionStorage.p || '' }, body: JSON.stringify(p) });
  if (!r.ok) {
    let d = {}; try { d = await r.json(); } catch (e) {}
    const er = d.error || '';
    if (r.status === 401 || r.status === 403) throw new Error('سجّل دخول الأول');
    if (er === 'busy') throw new Error('الشريحة مشغولة، جرّب بعد ثواني');
    if (er === 'no_llm') throw new Error('مفيش مفتاح LLM متضبط في الشريحة');
    if (er.indexOf('llm_failed') === 0) throw new Error('الذكاء الاصطناعي مارداش (تأكد من مفاتيح الـ LLM والنت)');
    throw new Error('فشل (' + (er || r.status) + ')');
  }
  const d = await r.json(); return String(d.reply || '');
}
function setBusy(b) { S.busy = b; document.querySelectorAll('#eduOv .need-net').forEach(x => { x.disabled = b; }); }

/* ============================ العروض ============================ */
function chips(arr, cur, act, attr) {
  return '<div class="ech">' + arr.map(a => '<button class="' + (a[0] === cur ? 'on' : '') + '" data-a="' + act + '" data-' + attr + '="' + esc(a[0]) + '">' + esc(a[1]) + '</button>').join('') + '</div>';
}
function outBox(id) {
  return '<div class="eout" id="' + id + '" style="display:none"></div>';
}
function tutorBox() {
  return '<textarea id="eduQ" rows="3" maxlength="600" placeholder="اكتب سؤالك أو الدرس اللي عايز تفهمه... (أو سيبه فاضي وهيشرح المادة من الأول)"></textarea>' +
    '<div class="erow"><button class="need-net" data-a="ask" data-m="explain">💡 اشرح</button><button class="need-net" data-a="ask" data-m="example">✏️ مثال محلول</button>' +
    '<button class="need-net" data-a="ask" data-m="summary">📝 ملخص</button><button class="need-net" data-a="ask" data-m="quiz">❓ اختبرني</button>' +
    ((S.lvl && (S.lvl.id === 'kg' || S.lvl.id === 'pri')) ? '<button class="need-net" data-a="ask" data-m="story">📖 قصة</button>' : '') + '</div>' + outBox('eduOut');
}

const V = {};
/* ---- الأطفال ---- */
V.kids = function () {
  const subs = [['ar', '🔤 الحروف'], ['en', '🔠 ABC'], ['num', '🔢 الأرقام'], ['col', '🎨 الألوان'], ['shp', '🔷 الأشكال'], ['game', '🎮 ألعاب'], ['story', '📖 قصة']];
  let h = chips(subs, S.kidsSub, 'kidsSub', 's');
  const k = S.kidsSub;
  if (k === 'ar') h += '<div class="egrid">' + AR_LETTERS.map((x, i) => '<button class="ecard" data-a="sayAr" data-i="' + i + '"><b class="big">' + x[0] + '</b><span>' + x[2] + '</span><small>' + x[1] + '</small></button>').join('') + '</div>';
  else if (k === 'en') h += '<div class="egrid">' + EN_LETTERS.map((x, i) => '<button class="ecard" data-a="sayEn" data-i="' + i + '"><b class="big">' + x[0] + ' ' + x[0].toLowerCase() + '</b><span>' + x[2] + '</span><small>' + x[1] + '</small></button>').join('') + '</div>';
  else if (k === 'num') h += '<div class="egrid">' + NUMS.map((x, i) => '<button class="ecard" data-a="sayNum" data-i="' + i + '"><b class="big">' + i + '</b><small>' + x + '</small><small>' + NUMS_EN[i] + '</small></button>').join('') + '</div>';
  else if (k === 'col') h += '<div class="egrid">' + COLORS.map((x, i) => '<button class="ecard" data-a="sayCol" data-i="' + i + '"><i class="sw" style="background:' + x[2] + '"></i><small>' + x[0] + '</small><small>' + x[1] + '</small></button>').join('') + '</div>';
  else if (k === 'shp') h += '<div class="egrid">' + SHAPES.map((x, i) => '<button class="ecard" data-a="sayShp" data-i="' + i + '"><b class="big">' + x[2] + '</b><small>' + x[0] + '</small><small>' + x[1] + '</small></button>').join('') + '</div>';
  else if (k === 'game') {
    h += chips([['animal', '🐾 مين الحيوان'], ['letter', '🔤 أول حرف'], ['abc', '🔠 ABC'], ['math', '➕ حساب']], S.gameType, 'gameType', 't') + '<div id="eduGame"></div>';
  } else if (k === 'story') {
    h += '<div class="hint">اكتب موضوع القصة (مثلًا: أرنب بيتعلم الصدق) واختار سن الطفل — الشريحة بتحكي قصة قصيرة ومناسبة.</div>' +
      '<div class="erow"><input id="eduTopic" placeholder="موضوع القصة"><select id="eduAge"><option>3-5 سنين</option><option selected>6-8 سنين</option><option>9-12 سنة</option></select></div>' +
      '<div class="erow"><button class="need-net" data-a="story">📖 احكيلي قصة</button></div>' + outBox('eduOut');
  }
  return h;
};
/* ---- الألعاب ---- */
function rnd(n) { return Math.floor(Math.random() * n); }
function pick4(pool, ok, key) {
  const o = [ok]; let g = 0;
  while (o.length < 4 && g++ < 60) { const c = pool[rnd(pool.length)]; if (!o.some(x => key(x) === key(c))) o.push(c); }
  return o.sort(() => Math.random() - 0.5);
}
function newGame() {
  const t = S.gameType; let q, opts, ans, say_;
  if (t === 'animal') { const a = ANIMALS[rnd(ANIMALS.length)]; opts = pick4(ANIMALS, a, x => x[0]).map(x => [x[2], x[0] === a[0]]); q = '<div class="big">' + a[1] + '</div><div>إيه اسم الحيوان ده؟</div>'; say_ = [['إيه اسم الحيوان ده؟', 'ar-EG']]; }
  else if (t === 'letter') { const l = AR_LETTERS[rnd(AR_LETTERS.length)]; opts = pick4(AR_LETTERS, l, x => x[0]).map(x => [x[0], x[0] === l[0]]); q = '<div class="big">' + l[2] + '</div><div>' + l[1] + ' — بتبدأ بأنهي حرف؟</div>'; say_ = [[l[1] + '، بتبدأ بأنهي حرف؟', 'ar-EG']]; }
  else if (t === 'abc') { const l = EN_LETTERS[rnd(EN_LETTERS.length)]; opts = pick4(EN_LETTERS, l, x => x[0]).map(x => [x[0], x[0] === l[0]]); q = '<div class="big">' + l[2] + '</div><div>' + l[1] + ' — first letter?</div>'; say_ = [[l[1], 'en-US']]; }
  else { const a = rnd(10) + 1, b = rnd(10) + 1, plus = Math.random() < 0.6; const x = plus ? a + b : Math.max(a, b) - Math.min(a, b); const qa = plus ? a : Math.max(a, b), qb = plus ? b : Math.min(a, b);
    const s = new Set([x]); while (s.size < 4) s.add(Math.max(0, x + rnd(7) - 3)); opts = Array.from(s).sort(() => Math.random() - 0.5).map(v => [String(v), v === x]);
    q = '<div class="big">' + qa + ' ' + (plus ? '+' : '−') + ' ' + qb + ' = ؟</div>'; say_ = [[qa + (plus ? ' زائد ' : ' ناقص ') + qb + ' يساوي كام؟', 'ar-EG']]; }
  S.game = { q: q, opts: opts, say: say_ };
}
function renderGame() {
  const el = $('eduGame'); if (!el) return;
  if (!S.game) newGame();
  const g = S.game;
  el.innerHTML = '<div class="gq">' + g.q + '</div><div class="gopts">' + g.opts.map((o, i) => '<button data-a="pickAns" data-i="' + i + '">' + esc(o[0]) + '</button>').join('') + '</div>' +
    '<div class="erow"><button data-a="gameSay">🔊 اسمع السؤال</button><button data-a="gameNext">⏭️ سؤال تاني</button></div>';
}
/* ---- الحيوانات ---- */
V.animals = function () {
  const list = ANIMALS.filter(a => S.aFilter === 'all' || a[4] === S.aFilter);
  let h = chips(AGROUPS, S.aFilter, 'aFilter', 'f') + '<div class="egrid">' + list.map(a => '<button class="ecard' + (S.aSel === a[0] ? ' sel' : '') + '" data-a="animal" data-id="' + a[0] + '"><b class="big">' + a[1] + '</b><small>' + a[2] + '</small><small>' + a[3] + '</small></button>').join('') + '</div>';
  const s = ANIMALS.find(a => a[0] === S.aSel);
  if (s) {
    const q = encodeURIComponent(s[3]);
    h += '<div class="eout" id="aDet"><div class="big">' + s[1] + '</div><b>' + s[2] + ' — ' + s[3] + '</b><div>الصوت: ' + esc(s[6]) + (s[5] ? ' («' + esc(s[5]) + '»)' : '') + '</div>' +
      '<div class="erow"><button data-a="aName">🔊 الاسم</button><button data-a="aSound">🎵 الصوت</button><button data-a="stop">⏹️ إيقاف</button></div>' +
      '<div class="hint">لسماع الصوت الحقيقي من غير إنترنت: انسخ ملف صوت باسم <b dir="ltr">' + s[0] + '.mp3</b> في فولدر <b dir="ltr">/www/animals</b> على كارت SD. لو التسجيل غير موجود ستظهر رسالة بدل تقليد الصوت بالكلام.</div>' +
      '<div class="erow"><a target="_blank" rel="noopener noreferrer" href="https://freesound.org/search/?q=' + q + '">Freesound</a><a target="_blank" rel="noopener noreferrer" href="https://commons.wikimedia.org/w/index.php?search=' + q + '+sound&title=Special%3AMediaSearch&type=audio">Wikimedia</a><a target="_blank" rel="noopener noreferrer" href="https://www.youtube.com/results?search_query=' + q + '+animal+sound">YouTube</a></div></div>';
  }
  return h;
};
/* ---- الترجمة ---- */
function langSel(id, cur, skipAr) {
  return '<select id="' + id + '"' + (id === 'lgSel' ? ' onchange="eduLgChange()"' : '') + '>' + LANGS.filter(l => !(skipAr && l.c === 'ar')).map(l => '<option value="' + l.c + '"' + (l.c === cur ? ' selected' : '') + '>' + l.n + '</option>').join('') + '</select>';
}
V.tr = function () {
  return '<div class="hint">اكتب أو انطق النص بأي لغة، واختار لغة الترجمة. بيطلع النص مترجم + نطقه بحروف عربية، وتقدر تسمعه بصوت اللغة.</div>' +
    '<textarea id="trIn" rows="4" maxlength="600" placeholder="النص المراد ترجمته..."></textarea>' +
    '<div class="erow"><label>إلى:</label>' + langSel('trTo', S.trTo, false) + '<button data-a="trMic">🎤 نطق</button><button class="need-net" data-a="trGo">🌍 ترجم</button><button data-a="trClear">🗑️</button></div>' + outBox('trOut');
};
/* ---- اللغات ---- */
V.lang = function () {
  const modes = [['book', '📒 عبارات جاهزة'], ['lesson', '🎓 درس بالذكاء'], ['convo', '💬 محادثة تدريبية']];
  let h = '<div class="erow"><label>اللغة:</label>' + langSel('lgSel', S.lgCode, true) + '<label>المستوى:</label><select id="lgLvl" onchange="eduLgChange()">' + LEVELS_LG.map(x => '<option' + (x === S.lgLevel ? ' selected' : '') + '>' + x + '</option>').join('') + '</select></div>' + chips(modes, S.lgMode, 'lgMode', 'm');
  if (S.lgMode === 'book') {
    const p = PHRASES[S.lgCode];
    if (p) h += '<div class="hint">اضغط على العبارة لسماعها. (الصفحة بتنطق بصوت لغة الهاتف؛ لو الصوت مش موجود نزّله من إعدادات الهاتف ← تحويل النص إلى كلام.)</div><div class="elist">' + p.map((t, i) => '<button class="erow2" data-a="sp" data-t="' + esc(t) + '" data-l="' + LG(S.lgCode).v + '"><span class="tgt" dir="auto">' + esc(t) + '</span><small>' + PH_AR[i] + '</small></button>').join('') + '</div>';
    else h += '<div class="hint">العبارات الجاهزة متاحة للإنجليزية والفرنسية والإسبانية والألمانية والإيطالية والتركية والصينية واليابانية. للغات التانية استخدم «درس بالذكاء».</div>';
  } else if (S.lgMode === 'lesson') {
    h += '<div class="erow"><input id="lgTopic" placeholder="موضوع الدرس (مثلًا: في المطعم، السفر، الأسرة، الأرقام)"><button class="need-net" data-a="lesson">🎓 درس جديد</button></div>' + outBox('lgOut');
  } else {
    h += '<div class="hint">الشريحة بتتكلم معاك باللغة اللي اخترتها، وبتصحّح أخطاءك وبتترجم ردها.</div><div class="elog" id="cvLog"></div>' +
      '<div class="erow"><input id="cvIn" placeholder="اكتب رسالتك بلغة التعلّم..." onkeydown="if(event.key===\'Enter\')eduConvoSend()"><button class="need-net" data-a="cvSend">📤</button><button class="need-net" data-a="cvStart">▶️ ابدأ</button><button data-a="cvReset">🗑️</button></div>';
  }
  return h;
};
/* ---- المناهج ---- */
V.cur = function () {
  let h = '<div class="ech">' + CUR.map(l => '<button class="' + (S.lvl && S.lvl.id === l.id ? 'on' : '') + '" data-a="lvl" data-id="' + l.id + '">' + l.ic + ' ' + l.t + '</button>').join('') + '</div>';
  if (!S.lvl) return h + '<div class="hint">اختار المرحلة، وبعدين المادة، وبعدين اسأل. المساعد بيشرح ويحلّ ويختبرك في أي مادة حتى المستوى الجامعي والدراسات العليا.</div>';
  let subs = S.lvl.subs;
  if (S.lvl.groups) {
    h += '<div class="ech">' + S.lvl.groups.map((g, i) => '<button class="' + (S.grp === i ? 'on' : '') + '" data-a="grp" data-i="' + i + '">' + g[0] + '</button>').join('') + '</div>';
    subs = S.lvl.groups[S.grp][1];
  }
  h += '<div class="ech">' + subs.map(s => '<button class="' + (S.sub === s ? 'on' : '') + '" data-a="sub" data-s="' + esc(s) + '">' + esc(s) + '</button>').join('') + '</div>' +
    '<div class="erow"><input id="eduSub" placeholder="أو اكتب أي مادة تانية" value="' + esc(S.sub) + '" oninput="eduSetSub(this.value)"></div>';
  return h + tutorBox();
};
/* ---- مصادر ---- */
V.res = function () {
  return '<div class="hint">مواقع تعليمية معروفة (بتحتاج إنترنت على الهاتف). فتحتها هنا كروابط للصفحات الرئيسية.</div>' + RES.map(g => '<div class="rgrp"><b>' + g[0] + '</b><div class="erow">' + g[1].map(x => '<a target="_blank" rel="noopener noreferrer" href="' + x[1] + '">' + esc(x[0]) + '</a>').join('') + '</div></div>').join('');
};

/* ============================ العرض والأحداث ============================ */
const TABS = [['kids', '👶 أطفال'], ['animals', '🐾 حيوانات'], ['tr', '🌍 ترجمة'], ['lang', '🗣️ لغات'], ['cur', '📚 مناهج'], ['res', '🔗 مصادر']];
function render() {
  const b = $('eduBody'); if (!b) return;
  $('eduTabs').innerHTML = TABS.map(t => '<button class="' + (S.tab === t[0] ? 'on' : '') + '" data-a="tab" data-t="' + t[0] + '">' + t[1] + '</button>').join('');
  b.innerHTML = V[S.tab]();
  if (S.tab === 'kids' && S.kidsSub === 'game') renderGame();
  if (S.tab === 'lang' && S.lgMode === 'convo') cvRender();
  setBusy(S.busy);
}
window.eduSetSub = v => { S.sub = v; };
window.eduLgChange = () => { if ($('lgSel')) S.lgCode = $('lgSel').value; if ($('lgLvl')) S.lgLevel = $('lgLvl').value; if (S.lgMode === 'book') render(); };
function ctxLevel() { return S.lvl ? (S.lvl.groups ? S.lvl.t + ' — ' + S.lvl.groups[S.grp][0] : S.lvl.t) : ''; }

/* عرض ناتج الذكاء الاصطناعي (مع إخفاء إجابات الاختبار) */
function showOut(id, text, speakLang) {
  const el = $(id); if (!el) return; S.last = text; S.lastLang = speakLang || 'ar-EG';
  let body;
  const m = text.search(/(الإجابات|الاجابات|Answers)/);
  if (m > 0) body = nl(text.slice(0, m)) + '<details><summary>إظهار الإجابات</summary>' + nl(text.slice(m)) + '</details>'; else body = nl(text);
  el.style.display = 'block';
  el.innerHTML = '<div class="otxt" dir="auto">' + body + '</div><div class="erow"><button data-a="readOut">🔊 اقرأ</button><button data-a="chipOut">🔈 على سماعة الشريحة</button><button data-a="copyOut">📋 نسخ</button><button data-a="stop">⏹️</button></div>';
}
async function runAsk(outId, payload, speakLang, btn) {
  const el = $(outId); if (el) { el.style.display = 'block'; el.innerHTML = '<div class="hint">⏳ بيفكر...</div>'; }
  setBusy(true);
  try { const r = await ask(payload); if (!r.trim()) throw new Error('رد فاضي'); showOut(outId, r, speakLang); return r; }
  catch (e) { if (el) { el.style.display = 'block'; el.innerHTML = '<div class="err">⚠️ ' + esc(e.message || e) + '</div>'; } return ''; }
  finally { setBusy(false); }
}

/* محادثة التدريب */
function cvRender() {
  const l = $('cvLog'); if (!l) return;
  l.innerHTML = S.hist.length ? S.hist.map(m => m.r === 'u' ? '<div class="bub u" dir="auto">' + nl(m.t) + '</div>' : '<div class="bub a" dir="auto">' + nl(m.t) + '</div>').join('') : '<div class="hint">دوس «ابدأ» أو اكتب رسالتك.</div>';
  l.scrollTop = l.scrollHeight;
}
async function cvSend(text) {
  const lc = $('lgSel') ? $('lgSel').value : S.lgCode; S.lgCode = lc; const lv = $('lgLvl') ? $('lgLvl').value : S.lgLevel; S.lgLevel = lv;
  const L = LG(lc); const hist = S.hist.slice(-6).map(m => ({ r: m.r, t: m.t.slice(0, 280) }));
  if (text !== 'ابدأ المحادثة') S.hist.push({ r: 'u', t: text });
  cvRender(); setBusy(true);
  try {
    const r = await ask({ mode: 'convo', lang: L.e, level: lv, text: text, hist: hist });
    S.hist.push({ r: 'a', t: r }); cvRender();
    const first = r.split('\n')[0].trim(); say([[first, L.v]], 0.85);
  } catch (e) { S.hist.push({ r: 'a', t: '⚠️ ' + (e.message || e) }); cvRender(); }
  finally { setBusy(false); }
}
window.eduConvoSend = function () { const i = $('cvIn'); if (!i || !i.value.trim()) return; const t = i.value.trim(); i.value = ''; cvSend(t); };

/* ============================ الأفعال ============================ */
const A = {
  tab: el => { S.tab = el.dataset.t; stopAll(); render(); },
  kidsSub: el => { S.kidsSub = el.dataset.s; S.game = null; render(); },
  gameType: el => { S.gameType = el.dataset.t; S.game = null; render(); },
  aFilter: el => { S.aFilter = el.dataset.f; render(); },
  lgMode: el => { S.lgMode = el.dataset.m; window.eduLgChange(); render(); },
  lvl: el => { S.lvl = CUR.find(l => l.id === el.dataset.id); S.grp = 0; S.sub = ''; render(); },
  grp: el => { S.grp = parseInt(el.dataset.i, 10) || 0; S.sub = ''; render(); },
  sub: el => { S.sub = el.dataset.s; const i = $('eduSub'); if (i) i.value = S.sub; document.querySelectorAll('#eduBody .ech button[data-a="sub"]').forEach(b => b.classList.toggle('on', b.dataset.s === S.sub)); },
  sayAr: el => { const x = AR_LETTERS[+el.dataset.i]; say([['حرف ' + x[0] + '، ' + x[1], 'ar-EG']], 0.8); },
  sayEn: el => { const x = EN_LETTERS[+el.dataset.i]; say([[x[0] + '. ' + x[1], 'en-US']], 0.8); },
  sayNum: el => { const i = +el.dataset.i; say([[NUMS[i], 'ar-EG'], [NUMS_EN[i], 'en-US']], 0.85); },
  sayCol: el => { const x = COLORS[+el.dataset.i]; say([[x[0], 'ar-EG'], [x[1], 'en-US']], 0.85); },
  sayShp: el => { const x = SHAPES[+el.dataset.i]; say([[x[0], 'ar-EG'], [x[1], 'en-US']], 0.85); },
  sp: el => say([[el.dataset.t, el.dataset.l]], 0.8),
  stop: () => stopAll(),
  pickAns: el => {
    const o = S.game.opts[+el.dataset.i];
    if (o[1]) { el.classList.add('ok'); addStar(); say([['برافو', 'ar-EG']]); setTimeout(() => { newGame(); renderGame(); }, 900); }
    else { el.classList.add('bad'); say([['حاول تاني', 'ar-EG']]); }
  },
  gameSay: () => { if (S.game) say(S.game.say); },
  gameNext: () => { newGame(); renderGame(); },
  animal: el => { S.aSel = el.dataset.id; render(); A.aSound(); const d = $('aDet'); if (d && d.scrollIntoView) d.scrollIntoView({ block: 'nearest', behavior: 'smooth' }); },
  aName: () => { const s = ANIMALS.find(a => a[0] === S.aSel); if (s) say([[s[2], 'ar-EG'], [s[3], 'en-US']], 0.85); },
  aSound: () => {
    const s = ANIMALS.find(a => a[0] === S.aSel); if (!s) return; stopAll();
    let done = false;
    const fb = () => { if (done) return; done = true; S.au = null; toast('التسجيل الحقيقي لصوت الحيوان غير متوفر على البطاقة'); };
    try { const au = new Audio('/animals/' + s[0] + '.mp3'); S.au = au; au.onerror = fb; const p = au.play(); if (p && p.catch) p.catch(fb); } catch (e) { fb(); }
  },
  story: async () => {
    const t = ($('eduTopic') || {}).value || 'قصة لطيفة', age = ($('eduAge') || {}).value || '6-8 سنين';
    await runAsk('eduOut', { mode: 'story', level: age, subject: t, text: t }, 'ar-EG');
  },
  trGo: async () => {
    const t = $('trIn').value.trim(); if (!t) { toast('اكتب نص الأول'); return; }
    const L = LG($('trTo').value); S.trTo = L.c;
    const r = await runAsk('trOut', { mode: 'translate', lang: L.e, text: t }, L.v); if (!r) return;
    const mt = r.match(/(?:الترجمة|Translation)\s*[:：]\s*([\s\S]*?)(?:\n\s*(?:النطق|Pronunciation)\s*[:：]\s*([\s\S]*))?$/);
    const tr = mt ? mt[1].trim() : r.trim(), pr = mt && mt[2] ? mt[2].trim() : '';
    S.last = tr; S.lastLang = L.v;
    const el = $('trOut'); el.innerHTML = '<div class="otxt big2" dir="auto">' + nl(tr) + '</div>' + (pr ? '<div class="pron">النطق: ' + nl(pr) + '</div>' : '') +
      '<div class="erow"><button data-a="readOut">🔊 اسمع بصوت ' + L.n + '</button><button data-a="copyOut">📋 نسخ</button><button data-a="stop">⏹️</button></div>';
    say([[tr, L.v]], 0.85);
  },
  trClear: () => { $('trIn').value = ''; const o = $('trOut'); if (o) o.style.display = 'none'; },
  trMic: () => {
    const SR = window.SpeechRecognition || window.webkitSpeechRecognition; if (!SR) { toast('المتصفح مش بيدعم التعرّف على الصوت'); return; }
    const r = new SR(); r.lang = 'ar-EG'; r.interimResults = false; r.maxAlternatives = 1;
    r.onresult = e => { $('trIn').value = e.results[0][0].transcript; }; r.onerror = () => toast('ماسمعتش، جرّب تاني'); toast('🎤 اتكلم دلوقتي...'); try { r.start(); } catch (e) {}
  },
  lesson: async () => {
    const L = LG($('lgSel').value), lv = $('lgLvl').value; S.lgCode = L.c; S.lgLevel = lv;
    const topic = $('lgTopic').value.trim() || 'أساسيات وتحيات';
    const r = await runAsk('lgOut', { mode: 'lesson', lang: L.e, level: lv, subject: topic, text: topic }, L.v); if (!r) return;
    const rows = r.split('\n').map(x => x.split('|').map(y => y.trim())).filter(c => c.length >= 3 && c[0]);
    if (!rows.length) return;
    $('lgOut').innerHTML = '<div class="hint">اضغط على الكلمة لسماعها.</div><div class="elist">' + rows.map(c => '<button class="erow2" data-a="sp" data-t="' + esc(c[0]) + '" data-l="' + L.v + '"><span class="tgt" dir="auto">' + esc(c[0]) + '</span><small>' + esc(c[1]) + ' — ' + esc(c[2]) + (c[3] ? '<br>' + esc(c[3]) : '') + '</small></button>').join('') + '</div>';
  },
  cvSend: () => window.eduConvoSend(),
  cvStart: () => cvSend('ابدأ المحادثة'),
  cvReset: () => { S.hist = []; cvRender(); },
  ask: async el => {
    const sub = S.sub || (($('eduSub') || {}).value || '').trim(); if (!S.lvl) { toast('اختار المرحلة الأول'); return; }
    if (!sub) { toast('اختار المادة أو اكتبها'); return; }
    await runAsk('eduOut', { mode: el.dataset.m, level: ctxLevel(), subject: sub, text: ($('eduQ') || {}).value || '' }, 'ar-EG');
  },
  readOut: () => { if (S.last) say([[S.last.replace(/\n+/g, '. '), S.lastLang || 'ar-EG']], 0.9); },
  chipOut: async () => {
    if (!S.last) return; let t = S.last.replace(/[\n\r]+/g, '. ').slice(0, 700);
    try { const f = typeof window.api === 'function' ? window.api : null; if (!f) throw new Error('x');
      const r = await f('/api/say', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ text: t }) }); toast(r.ok ? '🔈 بيتنطق على الشريحة' : 'تعذّر النطق على الشريحة'); }
    catch (e) { toast('تعذّر النطق على الشريحة'); }
  },
  copyOut: () => { try { navigator.clipboard.writeText(S.last || ''); toast('📋 اتنسخ'); } catch (e) { toast('تعذّر النسخ'); } }
};

/* ============================ الواجهة ============================ */
function build() {
  if ($('eduOv')) return;
  const st = document.createElement('style');
  st.textContent = '#eduOv{display:none;position:fixed;inset:0;z-index:1100;overflow:auto;background:linear-gradient(145deg,#15223a,#0c1729);color:#fff;padding:12px;-webkit-overflow-scrolling:touch}#eduOv.open{display:block}' +
    '#eduOv .eh{display:flex;justify-content:space-between;align-items:center;gap:8px;margin:0 auto 8px;max-width:900px}#eduOv .eh h3{color:#4dd0e1;font-size:1.1rem}' +
    '#eduOv button,#eduOv select,#eduOv input,#eduOv textarea,#eduOv a{font-family:inherit;font-size:.95rem}' +
    '#eduOv button,#eduOv a{background:rgba(255,255,255,.1);border:1px solid rgba(255,255,255,.2);color:#fff;padding:8px 12px;border-radius:10px;cursor:pointer;text-decoration:none;display:inline-block}' +
    '#eduOv button:disabled{opacity:.5}#eduOv button.on{background:#4dd0e1;color:#06202a;border-color:#4dd0e1;font-weight:700}' +
    '#eduOv .tabs,#eduOv .ech,#eduOv .erow{display:flex;gap:6px;flex-wrap:wrap;margin:8px 0;align-items:center}#eduOv .tabs{max-width:900px;margin:0 auto 8px;overflow-x:auto;flex-wrap:nowrap}#eduOv .tabs button{white-space:nowrap}' +
    '#eduBody{max-width:900px;margin:0 auto}#eduOv input,#eduOv select,#eduOv textarea{background:rgba(0,0,0,.3);color:#fff;border:1px solid rgba(255,255,255,.2);border-radius:10px;padding:9px;width:100%}#eduOv .erow input{flex:1;min-width:140px;width:auto}#eduOv .erow select{width:auto}' +
    '#eduOv select option{background:#16213e;color:#fff}#eduOv textarea{resize:vertical;margin:6px 0}' +
    '#eduOv .egrid{display:grid;grid-template-columns:repeat(auto-fill,minmax(92px,1fr));gap:8px;margin-top:8px}#eduOv .ecard{display:flex;flex-direction:column;align-items:center;gap:3px;padding:10px 4px;text-align:center}#eduOv .ecard.sel{border-color:#4dd0e1;background:rgba(77,208,225,.2)}' +
    '#eduOv .big{font-size:2.2rem;line-height:1.2}#eduOv .big2{font-size:1.3rem}#eduOv small{color:#cfd8dc}#eduOv .sw{display:block;width:44px;height:44px;border-radius:50%;border:2px solid rgba(255,255,255,.5)}' +
    '#eduOv .eout{background:rgba(255,255,255,.07);border:1px solid rgba(255,255,255,.15);border-radius:14px;padding:12px;margin-top:10px;line-height:1.8}#eduOv .otxt{white-space:normal}#eduOv .pron{color:#ffd54f;margin-top:6px}#eduOv .err{color:#ff8a80}#eduOv .hint{color:#b0bec5;font-size:.85rem;margin:6px 0;line-height:1.6}' +
    '#eduOv .gq{text-align:center;background:rgba(255,255,255,.07);border-radius:14px;padding:14px;margin:10px 0}#eduOv .gopts{display:grid;grid-template-columns:1fr 1fr;gap:8px}#eduOv .gopts button{padding:14px;font-size:1.2rem}#eduOv .gopts .ok{background:#43a047}#eduOv .gopts .bad{background:#e53935}' +
    '#eduOv .elist{display:flex;flex-direction:column;gap:6px;margin-top:8px}#eduOv .erow2{display:flex;justify-content:space-between;align-items:center;gap:10px;text-align:right}#eduOv .tgt{font-size:1.1rem;direction:ltr;unicode-bidi:plaintext}' +
    '#eduOv .elog{max-height:45vh;overflow:auto;display:flex;flex-direction:column;gap:6px;margin:8px 0}#eduOv .bub{padding:8px 12px;border-radius:12px;max-width:90%}#eduOv .bub.u{background:rgba(77,208,225,.25);align-self:flex-start}#eduOv .bub.a{background:rgba(255,255,255,.1);align-self:flex-end}' +
    '#eduOv .rgrp{margin:12px 0}#eduOv details{margin-top:8px}#eduOv summary{cursor:pointer;color:#4dd0e1}#eduToast{position:fixed;bottom:20px;left:50%;transform:translateX(-50%);background:#000c;color:#fff;padding:8px 16px;border-radius:20px;z-index:1200;display:none}#eduToast.show{display:block}';
  document.head.appendChild(st);
  const ov = document.createElement('div'); ov.id = 'eduOv'; ov.setAttribute('dir', 'rtl');
  ov.innerHTML = '<div class="eh"><h3>🎓 التعليم <span id="eduStars" style="font-weight:400;color:#ffd54f">⭐ ' + stars + '</span></h3><button onclick="eduClose()">✖ إغلاق</button></div><div class="tabs" id="eduTabs"></div><div id="eduBody"></div>';
  document.body.appendChild(ov);
  ov.addEventListener('click', e => { const el = e.target.closest('[data-a]'); if (!el || !ov.contains(el)) return; const f = A[el.dataset.a]; if (f) f(el, e); });
  if ('speechSynthesis' in window) { try { speechSynthesis.getVoices(); } catch (e) {} }
}
window.eduOpen = function () { build(); $('eduOv').classList.add('open'); document.body.style.overflow = 'hidden'; render(); };
window.eduClose = function () { stopAll(); const o = $('eduOv'); if (o) o.classList.remove('open'); document.body.style.overflow = ''; };

function addButton() {
  const nav = document.querySelector('.home-nav');
  const b = document.createElement('button'); b.textContent = '🎓 التعليم'; b.onclick = window.eduOpen;
  if (nav) { b.className = nav.firstElementChild ? nav.firstElementChild.className : ''; nav.appendChild(b); }
  else { b.style.cssText = 'position:fixed;bottom:14px;left:14px;z-index:900;padding:10px 14px;border-radius:24px;border:0;background:#4dd0e1;color:#06202a;font-weight:700'; document.body.appendChild(b); }
}
if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', addButton); else addButton();
})();
