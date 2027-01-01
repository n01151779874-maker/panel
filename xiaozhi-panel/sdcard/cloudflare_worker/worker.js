const ORIGINS = {
  animalsounds: "https://animalsounds.org",
  kids: "https://www.animalsoundsforkids.com",
};
const ARABIC_ALIASES = {
  cow: ["بقره", "بقر", "بقره", "ثور", "جاموس", "عجله"],
  dog: ["كلب", "كلبه", "كلاب", "جرو"], cat: ["قط", "قطه", "قطط", "بس", "مواء"],
  pig: ["خنزير", "خنزيره", "خنازير"], horse: ["حصان", "حصانه", "خيول", "فرس"],
  sheep: ["خروف", "غنم", "نعجه", "كبش"], goat: ["ماعز", "معزه", "جدي", "تيس"],
  duck: ["بط", "البط", "بطة", "بطه"], chicken: ["دجاج", "دجاجه", "فرخه", "كتكوت"],
  rooster: ["ديك", "ديك رومي"], goose: ["اوزه", "اوز", "إوزة"], donkey: ["حمار", "حماره"],
  rabbit: ["ارنب", "ارنب"], lion: ["اسد", "اسد"], tiger: ["نمر", "ببر"],
  elephant: ["فيل", "فيله"], camel: ["جمل", "ناقه", "جمل عربي"],
  wolf: ["ذئب", "ذيب", "ذئاب"], fox: ["ثعلب", "ثعالب"], bear: ["دب", "دببه"],
  monkey: ["قرد", "قرود", "شمبانزي", "غوريلا"], bird: ["طائر", "طيور", "عصفور", "عصافير"],
  owl: ["بومه", "بومة"], eagle: ["عقاب", "نسر", "صقر"], parrot: ["ببغاء", "ببغاء"],
  whale: ["حوت", "حوت ابيض", "حوت قاتل"], dolphin: ["دلفين"], seal: ["فقمه", "فقمة"],
  penguin: ["بطريق"], frog: ["ضفدع", "ضفادع"], snake: ["ثعبان", "افعى", "افعى الجلجلة"],
  crocodile: ["تمساح"], bee: ["نحله", "نحل", "نحله طنانة"], butterfly: ["فراشه", "فراشات"],
  cricket: ["جندب", "صرصور الليل"], mosquito: ["بعوض", "بعوضه"], fly: ["ذبابة", "ذباب"],
  dinosaur: ["ديناصور", "تيرانوصور", "تريسراتبس", "ستيغوصور", "براكيوصور"],
};
const ALIAS_INDEX = new Map();
for (const [english, aliases] of Object.entries(ARABIC_ALIASES)) {
  ALIAS_INDEX.set(norm(english), english);
  for (const alias of aliases) ALIAS_INDEX.set(norm(alias), english);
}

function norm(s) {
  return String(s || "").toLowerCase().normalize("NFD")
    .replace(/[\u0300-\u036f\u064B-\u065F\u0670\u0640]/g, "")
    .replace(/[أإآٱ]/g, "ا").replace(/ى/g, "ي").replace(/ة/g, "ه")
    .replace(/ئ/g, "ي").replace(/ؤ/g, "و").replace(/ء/g, "")
    .replace(/[^\p{L}\p{N}]+/gu, " ").trim().replace(/\s+/g, " ");
}
function unescapeHtml(s) {
  return String(s).replace(/&amp;/g, "&").replace(/&quot;/g, '"')
    .replace(/&#39;|&apos;/g, "'").replace(/&lt;/g, "<").replace(/&gt;/g, ">");
}
function corsHeaders(extra = {}) {
  return { "Access-Control-Allow-Origin": "*", "Access-Control-Allow-Methods": "GET, HEAD, OPTIONS",
    "Access-Control-Allow-Headers": "Content-Type, Range", "Access-Control-Expose-Headers": "Content-Length, Content-Range, Accept-Ranges",
    ...extra };
}
function json(data, status = 200) {
  return new Response(JSON.stringify(data), { status, headers: corsHeaders({
    "Content-Type": "application/json; charset=utf-8", "Cache-Control": "public, max-age=900" }) });
}
async function getText(url) {
  const ctl = new AbortController();
  const timer = setTimeout(() => ctl.abort(), 12000);
  try {
    const res = await fetch(url, { signal: ctl.signal, headers: { "User-Agent": "AnimalSoundPanel/1.0 (audio catalog client)" },
      cf: { cacheEverything: true, cacheTtl: 1800 } });
    if (!res.ok) throw new Error(`source_${res.status}`);
    return await res.text();
  } finally { clearTimeout(timer); }
}
async function getCatalog() {
  const sources = await Promise.allSettled([
    getText("https://animalsounds.org/ar/"), getText("https://www.animalsoundsforkids.com/")
  ]);
  const arabicHtml = sources[0].status === "fulfilled" ? sources[0].value : "";
  const kidsHtml = sources[1].status === "fulfilled" ? sources[1].value : "";
  const errors = sources.map((x, i) => x.status === "rejected" ? `${i === 0 ? "animalsounds" : "kids"}:${String(x.reason?.message || x.reason)}` : null).filter(Boolean);
  const rows = new Map();
  const tagRe = /<[^>]*data-sound="([^"<>]+\.mp3)"[^>]*data-animal="([^"<>]+)"[^>]*>/g;
  let m;
  while ((m = tagRe.exec(arabicHtml))) {
    const file = unescapeHtml(m[1]);
    if (!file.startsWith("/sounds/") || file.includes("..")) continue;
    const item = { provider: "animalsounds", name: unescapeHtml(m[2]), file };
    rows.set(`${item.provider}:${file}`, item);
  }
  const arrStart = kidsHtml.indexOf("const sounds = [");
  const arrEnd = arrStart >= 0 ? kidsHtml.indexOf("\n    ];", arrStart) : -1;
  if (arrStart >= 0 && arrEnd > arrStart) {
    const chunk = kidsHtml.slice(arrStart, arrEnd);
    const itemRe = /\{\s*name:\s*"([^"\\]*(?:\\.[^"\\]*)*)"\s*,\s*category:\s*"([^"\\]+)"\s*,\s*audioFile:\s*"([^"\\]+\.mp3)"\s*\}/g;
    while ((m = itemRe.exec(chunk))) {
      const file = unescapeHtml(m[3]);
      if (!file.startsWith("sounds/") || file.includes("..")) continue;
      const item = { provider: "kids", name: unescapeHtml(m[1]), category: m[2], file };
      rows.set(`${item.provider}:${file}`, item);
    }
  }
  return { items: [...rows.values()], errors };
}
function matchScore(item, query, english) {
  const name = norm(item.name), file = norm(item.file), q = norm(query), en = norm(english);
  const clean = x => x.replace(/^ال/, "");
  const nn = clean(name), qq = clean(q);
  let score = 0;
  if (nn === qq || name === q) score = 100;
  else if (nn.startsWith(qq) || nn.includes(qq) || file.includes(qq)) score = 70;
  if (en) {
    const words = `${nn} ${file}`.split(/\s+/);
    if (words.includes(en)) score = Math.max(score, nn === en ? 95 : 75);
  }
  return score;
}
async function handle(request) {
  const url = new URL(request.url);
  if (request.method === "OPTIONS") return new Response(null, { status: 204, headers: corsHeaders() });
  if (url.pathname === "/health") {
    try { const c = await getCatalog(); return json({ ok: c.items.length > 0, count: c.items.length, providers: ["animalsounds", "kids"], sourceWarnings: c.errors }); }
    catch (e) { return json({ ok: false, error: String(e.message || e) }, 502); }
  }
  if (url.pathname === "/catalog") {
    try {
      const source = url.searchParams.get("source") || "all";
      const c = await getCatalog(), items = c.items;
      return json({ ok: true, count: items.length, sourceWarnings: c.errors, items: source === "all" ? items : items.filter(x => x.provider === source) });
    } catch (e) { return json({ ok: false, error: String(e.message || e) }, 502); }
  }
  if (url.pathname === "/search") {
    const q = (url.searchParams.get("q") || "").trim();
    if (!q || q.length > 80) return json({ ok: false, error: "bad_query" }, 400);
    try {
      const c = await getCatalog(), items = c.items;
      const nq = norm(q);
      const english = ALIAS_INDEX.get(nq) || ALIAS_INDEX.get(nq.replace(/^ال/, "")) || "";
      const results = items.map(item => ({ ...item, score: matchScore(item, q, english) }))
        .filter(x => x.score >= 60)
        .sort((a, b) => b.score - a.score || ((a.provider === "animalsounds" ? 0 : 1) - (b.provider === "animalsounds" ? 0 : 1)))
        .slice(0, 8);
      return json({ ok: true, query: q, sourceWarnings: c.errors, results });
    } catch (e) { return json({ ok: false, error: String(e.message || e) }, 502); }
  }
  if (url.pathname === "/audio") {
    const provider = url.searchParams.get("provider") || "";
    const file = url.searchParams.get("file") || "";
    if (!ORIGINS[provider] || !file.endsWith(".mp3") || file.includes("..") || file.includes("\\"))
      return json({ ok: false, error: "bad_audio_path" }, 400);
    const valid = provider === "animalsounds"
      ? /^\/sounds\/[A-Za-z0-9_\/-]+\.mp3$/.test(file)
      : /^sounds\/[A-Za-z0-9_-]+\.mp3$/.test(file);
    if (!valid) return json({ ok: false, error: "bad_audio_path" }, 400);
    try {
      const upstream = new URL(file, ORIGINS[provider]);
      const headers = new Headers();
      const range = request.headers.get("Range"); if (range) headers.set("Range", range);
      const audio = await fetch(upstream.toString(), { method: request.method === "HEAD" ? "HEAD" : "GET", headers,
        cf: { cacheEverything: true, cacheTtl: 3600 } });
      const out = new Headers(corsHeaders({ "Content-Type": audio.headers.get("Content-Type") || "audio/mpeg",
        "Cache-Control": "public, max-age=3600", "Accept-Ranges": audio.headers.get("Accept-Ranges") || "bytes" }));
      for (const key of ["Content-Length", "Content-Range"]) { const v = audio.headers.get(key); if (v) out.set(key, v); }
      return new Response(audio.body, { status: audio.status, headers: out });
    } catch (e) { return json({ ok: false, error: "audio_fetch_failed", detail: String(e.message || e) }, 502); }
  }
  return json({ ok: false, error: "not_found", routes: ["/health", "/catalog", "/search?q=بقرة", "/audio?provider=animalsounds&file=/sounds/farm/cow.mp3"] }, 404);
}
export default { fetch: handle };
