// المحطات والأصوات من المشروع القديم، الذاكرة الدائمة، الأسعار، ويكيبيديا
#pragma once
#include <string>
#include "panel_media.h"
#include "panel_info.h"

namespace panel {

#define SW(f) "https://seaworld.org/-/media/migrated-media/seaworld-dotorg/audio-files/sound-library/" f   // v3.22.44: مكتبة أصوات SeaWorld
struct MediaDef { const char* keys; const char* title; const char* url; bool live; bool animal = false; };
inline const MediaDef MEDIA_DEFAULT[] = {
  {"اذاعه الاخبار|راديو الاخبار|محطه الاخبار", "إذاعة الأخبار", "", true},
  {"اذاعه الاغاني|راديو الاغاني|محطه الاغاني", "إذاعة الأغاني", "", true},
  {"نجوم اف ام|نجوم|nogoum|nogoom", "نجوم إف إم", "https://audio.nrpstream.com/listen/nogoum_fm/radio.mp3", true},
  {"راديو بي بي سي|بي بي سي عربي|بي بي سي|bbc", "بي بي سي عربي", "https://stream.live.vc.bbcmedia.co.uk/bbc_arabic_radio", true},
  {"تفسير القران|تفسير", "تفسير القرآن", "", false},
  {"السيره النبويه|سيره", "السيرة النبوية", "", false},
  {"قصص الانبياء", "قصص الأنبياء", "", false},
  {"خطبه الجمعه|خطبه", "خطبة الجمعة", "", false},
  {"صوت المطر|مطر|امطار", "صوت المطر", "", true},
  {"صوت الامواج|امواج|موج البحر", "صوت الأمواج", "", true},
  {"ضوضاء بيضاء|وايت نويز|white noise", "الضوضاء البيضاء", "", true},
  {"قصه للاطفال|قصص للاطفال|قصه صوتيه|حكايه للاطفال|حدوته", "قصة للأطفال", "", false},
  // v3.22.44: أصوات الحيوانات مباشرة من مكتبة SeaWorld (من غير كارت). ملفات WAV بتتشغّل تلقائي، وMP3 كمان. اللي رابطه فاضي مفيش له صوت على الموقع
  {"صوت الفيل|صوت فيل|الفيل|فيل|الفيله|فيله|الافيال|افيال", "صوت الفيل", SW("elephant.wav?version=1_201811134825"), false, true},
  {"صوت الاسد|صوت اسد|زئير الاسد|الاسد|اسد|صوت السبع|صوت سبع", "صوت الأسد", SW("lion_1.wav?version=1_201811134826"), false, true},
  {"صوت شبل الاسد|شبل الاسد|شبل", "صوت شبل الأسد", SW("lion_2.wav?version=1_201811134822"), false, true},
  {"صوت النمر|صوت نمر|النمر|نمر|النمور|نمور", "صوت النمر", SW("bengal_tiger.wav?version=1_201811134825"), false, true},
  {"صوت الفهد|صوت فهد|الفهد|فهد", "صوت الفهد", SW("leopard.wav?version=1_201811134824"), false, true},
  {"صوت الجاغوار|صوت يغوار|الجاغوار|جاغوار|يغوار|جاجوار|الجاجوار", "صوت الجاغوار", SW("jaguar.wav?version=1_201811134817"), false, true},
  {"صوت الدب|صوت دب|الدب|الدببه|دببه", "صوت الدب", SW("bear.wav?version=1_201811134817"), false, true},
  {"صوت القطه|صوت قطه|مواء|القطه|قطه|القط|القطط|قطط|بسه|البسه", "صوت القطة", SW("domestic_cat.wav?version=1_201811134819"), false, true},
  {"صوت الكلب|صوت كلب|نباح|الكلب|كلب|الكلاب|كلاب", "صوت الكلب", SW("dogbark.wav?version=1_201811134824"), false, true},
  {"صوت الحصان|صوت حصان|صهيل|الحصان|حصان|الخيل|الفرس|فرس|الاحصنه|احصنه", "صوت الحصان", SW("clydesdale.mp3?version=1_201811130506"), false, true},
  {"صوت الخروف|صوت خروف|ماع|الخروف|خروف|الغنم|حمل|الخراف|خراف|الخرفان|خرفان|النعجه|نعجه|الاغنام|اغنام", "صوت الخروف", SW("lamb.wav?version=1_201811134817"), false, true},
  {"صوت الذئب|صوت ذئب|عواء|الذئب|ذئب|الذئاب|ذئاب|الديب|ديب|الذيب|ذيب", "صوت الذئب", SW("wolf.wav?version=1_201811134820"), false, true},
  {"صوت القرد|صوت قرد|القرد|قرد|الشمبانزي|شمبانزي|القرود|قرود|شمبنزي", "صوت القرد", "https://www.wavsource.com/snds_2020-10-01_3728627494378403/animals/monkey1.wav", false, true},
  {"صوت الغوريلا|صوت غوريلا|الغوريلا|غوريلا", "صوت الغوريلا", SW("gorilla2.wav?version=1_201811134826"), false, true},
  {"صوت الجيبون|الجيبون|جيبون", "صوت الجيبون", SW("gibbon.wav?version=1_201811134820"), false, true},
  {"صوت الجمل|صوت جمل|الجمل|جمل|الناقه|ناقه|الابل", "صوت الجمل", SW("camel.wav?version=1_201811134822"), false, true},
  {"صوت فرس النهر|فرس النهر|فرس البحر|فرس النيل", "صوت فرس النهر", SW("hippo.wav?version=1_201811134823"), false, true},
  {"صوت الخنزير|صوت خنزير|الخنزير|خنزير|الخنازير|خنازير", "صوت الخنزير", SW("pig.wav?version=1_201811134818"), false, true},
  {"صوت الضفدع|صوت ضفدع|نقيق|الضفدع|ضفدع|الضفدعه|ضفدعه|الضفادع|ضفادع", "صوت الضفدع", SW("frog.wav?version=1_201811134824"), false, true},
  {"صوت الصرصور|صوت جدجد|الصرصور|صرصور|الجدجد|جدجد|صرصور الليل|الجداجد|جداجد", "صوت الصرصور", SW("cricket.wav?version=1_201811134822"), false, true},
  {"صوت النسر|صوت نسر|النسر|نسر|العقاب|عقاب|النسور|نسور", "صوت النسر", SW("eagle_1.wav?version=1_201811134821"), false, true},
  {"صوت الصقر|صوت صقر|الصقر|صقر|الصقور|صقور", "صوت الصقر", SW("falcon.wav?version=1_201811134818"), false, true},
  // v3.30.22: SeaWorld صار يرجّع Cloudflare 403؛ البديلان WAV مباشران ويعملان مع مشغل WAV.
  {"صوت الدولفين|صوت دولفين|الدولفين|دولفين|الدلفين|دلفين|الدلافين|دلافين", "صوت الدولفين", "https://upload.wikimedia.org/wikipedia/commons/5/5a/161691_felixblume_dolphin-screaming-underwater-in-caribbean-sea-mexico.wav", false, true},
  {"صوت الحوت القاتل|الحوت القاتل|اوركا|حوت قاتل", "صوت الحوت القاتل", SW("killer-whale.mp3?version=1_201811132749"), false, true},
  {"صوت الحوت الأحدب|الحوت الأحدب|حوت احدب|humpback whale", "صوت الحوت الأحدب", "https://www.nps.gov/glba/learn/nature/upload/Humpback_whale_whup_24Oct00-131753.mp3", false, true},
  {"صوت الحوت|صوت حوت|الحوت|حوت|بيلوغا", "صوت الحوت", "https://www.pmel.noaa.gov/acoustics/whales/sounds/whalewav/nepblue24s10x.wav", false, true},
  {"صوت الفقمه|صوت فقمه|الفقمه|فقمه", "صوت الفقمة", SW("harbor-seal-001.mp3?version=1_201811132301"), false, true},
  // تسجيل حقيقي لقطيع فظ من USGS (Public Domain)، بدل مؤثر التصميم الصوتي الموجود على بعض البطاقات.
  {"صوت الفظ|صوت فظ|الفظ|فظ|ويلرس|walrus", "صوت الفظ", "https://d9-wret.s3.us-west-2.amazonaws.com/assets/palladium/production/s3fs-public/media/audio/Large%20walrus%20herd%20resting%20on%20Alaskan%20shore-20240913_0740_Guassian.mp3", false, true},
  {"صوت اسد البحر|اسد البحر", "صوت أسد البحر", SW("sea_lion.wav?version=1_201811134816"), false, true},
  {"صوت البطريق|صوت بطريق|البطريق|بطريق", "صوت البطريق", SW("penguin.mp3?version=1_201811133822"), false, true},
  {"صوت البقره|صوت بقره|خوار|البقره|بقره|البقر|بقر|الابقار|ابقار", "صوت البقرة", "https://bigsoundbank.com/UPLOAD/mp3/2383.mp3", false, true},
  {"صوت الديك|صوت ديك|صياح الديك|الديك|ديك|الديوك|ديوك", "صوت الديك", "https://bigsoundbank.com/UPLOAD/mp3/0440.mp3", false, true},
  {"صوت الحمار|صوت حمار|نهيق|الحمار|حمار|الحمير|حمير", "صوت الحمار", "https://bigsoundbank.com/UPLOAD/mp3/1550.mp3", false, true},
  {"صوت البطه|صوت بطه|البطه|بطه|البط|بط|بطات|البطات", "صوت البطة", "https://bigsoundbank.com/UPLOAD/mp3/0276.mp3", false, true},
  {"صوت العصفور|صوت عصفور|تغريد|العصفور|عصفور|الطيور|العصافير|عصافير", "صوت العصفور", "https://bigsoundbank.com/UPLOAD/mp3/1908.mp3", false, true},
  {"صوت الماعز|صوت معزه|الماعز|ماعز|المعزه|معزه|العنزه|عنزه", "صوت الماعز", "https://bigsoundbank.com/UPLOAD/mp3/0279.mp3", false, true},
  {"صوت الفرخه|صوت فرخه|الفرخه|فرخه|الفراخ|الدجاجه|دجاجه|الدجاج|دجاج|فراخ|الفروج|فروج", "صوت الفرخة", "https://bigsoundbank.com/UPLOAD/mp3/0978.mp3", false, true},
  {"صوت الغراب|صوت غراب|الغراب|غراب|الغربان|غربان", "صوت الغراب", "https://bigsoundbank.com/UPLOAD/mp3/0956.mp3", false, true},
  {"صوت البومه|صوت بومه|البومه|بومه|البوم|بوم", "صوت البومة", "https://bigsoundbank.com/UPLOAD/mp3/1763.mp3", false, true},
  {"صوت النحله|صوت نحله|النحله|نحله|الدبور|دبور|النحل|نحل|الدبابير|دبابير", "صوت النحلة", "https://bigsoundbank.com/UPLOAD/mp3/1000.mp3", false, true},
  {"صوت الحشرات|صوت حشرات|الحشرات|حشرات الليل|صوت الليل", "صوت الحشرات بالليل", "https://bigsoundbank.com/UPLOAD/mp3/1470.mp3", false, true},
  {"طيور الصباح|زقزقه الصباح|صوت طيور الصباح|الفجر والطيور", "طيور الصباح", "https://bigsoundbank.com/UPLOAD/mp3/0999.mp3", false, true},
  {"طيور المساء|طيور الغروب|صوت طيور المساء", "طيور المساء", "https://bigsoundbank.com/UPLOAD/mp3/1859.mp3", false, true},
  {"صوت الشحرور|الشحرور|شحرور", "صوت الشحرور", "https://bigsoundbank.com/UPLOAD/mp3/3503.mp3", false, true},
  {"صوت ابو الحناء|ابو الحناء|ابو الحنا|روبن", "صوت أبو الحناء", "https://bigsoundbank.com/UPLOAD/mp3/1670.mp3", false, true},
  {"صوت طيران الحمامه|طيران الحمام|رفرفة الحمام", "صوت طيران الحمامة", "https://bigsoundbank.com/UPLOAD/mp3/0840.mp3", false, true},
  {"صوت الحمام|صوت حمام|الحمام|حمام|الحمامه|حمامه|pigeon|rock dove|صوت اليمام|صوت يمام|اليمام|يمام|اليمامه|يمامه|turtle dove|dove", "هديل الحمام واليمام", "https://upload.wikimedia.org/wikipedia/commons/transcoded/0/05/Dove_cooing.ogg/Dove_cooing.ogg.mp3", false, true},
  {"صوت البجعة|صوت بجعة|البجعه|بجعه|البجعة|بجعة|swan|whooper swan", "صوت البجعة", "https://upload.wikimedia.org/wikipedia/commons/transcoded/4/4d/Whooper_Swan_%28Cygnus_cygnus%29_%28W_CYGNUS_CYGNUS_R1_C6%29.ogg/Whooper_Swan_%28Cygnus_cygnus%29_%28W_CYGNUS_CYGNUS_R1_C6%29.ogg.mp3", false, true},
  {"صوت الببغاء|صوت ببغاء|الببغاء|ببغاء|بغبغاء|parrot|parakeet", "صوت الببغاء", "https://upload.wikimedia.org/wikipedia/commons/d/db/Plum-headed_parakeet.wav", false, true},
  {"صوت الطاووس|صوت طاووس|الطاووس|طاووس|peacock|peafowl", "صوت الطاووس", "https://www.wavsource.com/snds_2020-10-01_3728627494378403/animals/peacock.wav", false, true},
  {"صوت النعام|صوت نعامة|النعام|نعام|النعامة|نعامه|ostrich", "صوت النعام", "https://xeno-canto.org/845956/download", false, true}
};

// أطول كلمة مفتاحية موجودة فى الطلب
inline int KeyScore(const std::string& ask, const std::string& keys) {
    int best = 0;
    size_t i = 0;
    while (i <= keys.size()) {
        size_t j = keys.find('|', i);
        if (j == std::string::npos) j = keys.size();
        std::string k = Norm(keys.substr(i, j - i));
        if (!k.empty() && ask.find(k) != std::string::npos && (int)k.size() > best) best = k.size();
        i = j + 1;
    }
    return best;
}

// /media.json على الكارت (نفس صيغة المشروع القديم) بيتقدم على القايمة المدمجة
inline std::string PlayStation(const std::string& name) {
    std::string ask = Norm(name), url, title;
    bool live = false;
    int best = 0;
    cJSON* j = LoadJson("/media.json");
    cJSON* it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "items")) {
        int s = KeyScore(ask, Str(it, "k"));
        if (s > best && !Str(it, "u").empty()) {
            best = s; url = Str(it, "u"); title = Str(it, "t");
            live = cJSON_IsTrue(cJSON_GetObjectItem(it, "live"));
        }
    }
    cJSON_Delete(j);
    if (!best) {
        for (const auto& m : MEDIA_DEFAULT) {
            int s = KeyScore(ask, m.keys);
            if (s > best && m.url[0]) { best = s; url = m.url; title = m.title; live = m.live; }
        }
    }
    if (url.empty()) return "مفيش رابط للاسم ده. ممكن يتضاف فى media.json على الكارت";
    Play(url, false, kRadio, live);
    return "هيبدأ: " + title;
}

// طلب صوت الحيوان: استخدم مكتبة الصوت السحابية عند توفر رابط مطابق، وإلا شغّل نسخة البطاقة.
inline std::string PlayAnimalSound(const std::string& animal) {
    std::string ask = Norm(animal);
    if (ask.rfind("صوت ", 0) == 0) ask.erase(0, strlen("صوت "));
    // يسمح بإضافة أو استبدال روابط أصوات الحيوانات من /media.json على SD.
    std::string custom_url, custom_title;
    int custom_score = 0;
    cJSON* custom = LoadJson("/media.json");
    cJSON* item;
    cJSON_ArrayForEach(item, cJSON_GetObjectItem(custom, "items")) {
        std::string terms = Str(item, "k") + "|" + Str(item, "t");
        int score = KeyScore(ask + "|صوت " + ask, terms);
        if (score > custom_score && !Str(item, "u").empty()) {
            custom_score = score;
            custom_url = Str(item, "u");
            custom_title = Str(item, "t");
        }
    }
    cJSON_Delete(custom);
    if (!custom_url.empty()) {
        Play(custom_url, false, kSounds);
        return std::string("هشغّل ") + (custom_title.empty() ? "صوت الحيوان" : custom_title) + " من الرابط المحفوظ على SD";
    }
    // الكارت الأول: أسرع وأضمن من النت
    std::string local = PlayAnimal(ask);
    if (local == "هتسمع الصوت دلوقتى") return local;
    const MediaDef* best = nullptr;
    int score = 0;
    for (const auto& m : MEDIA_DEFAULT) {
        if (!m.animal || !m.url[0]) continue;
        int s = KeyScore(ask, m.keys);
        if (s > score) { score = s; best = &m; }
    }
    if (best) {
        Play(best->url, false, kSounds);
        return std::string("هشغّل ") + best->title + " من مكتبة الأصوات السحابية";
    }
    return local;
}

inline std::string Prices() {
    std::string out;
    cJSON* j = cJSON_Parse(HttpGet("https://open.er-api.com/v6/latest/USD", 12000).c_str());
    cJSON* r = cJSON_GetObjectItem(j, "rates");
    double egp = r ? Num(r, "EGP") : 0, sar = r ? Num(r, "SAR") : 0, eur = r ? Num(r, "EUR") : 0;
    cJSON_Delete(j);
    if (egp <= 0) return "مش قادر أجيب الأسعار";
    char b[200];
    snprintf(b, sizeof(b), "الدولار %.2f جنيه", egp);
    out = b;
    if (sar > 0) { snprintf(b, sizeof(b), "، الريال %.2f", egp / sar); out += b; }
    if (eur > 0) { snprintf(b, sizeof(b), "، اليورو %.2f", egp / eur); out += b; }
    j = cJSON_Parse(HttpGet("https://api.gold-api.com/price/XAU", 2000).c_str());
    double oz = j ? Num(j, "price") : 0;
    cJSON_Delete(j);
    if (oz > 0) {
        double g24 = oz / 31.1035 * egp;
        snprintf(b, sizeof(b), ". جرام الذهب عالميا بدون مصنعية: عيار 24 %.0f، عيار 21 %.0f", g24, g24 * 21 / 24);
        out += b;
    }
    return out;
}

inline std::string Wikipedia(const std::string& q) {
    std::string url = "https://ar.wikipedia.org/w/api.php?action=query&format=json&generator=search&gsrlimit=1"
                      "&prop=extracts&exintro=1&explaintext=1&exchars=450&redirects=1&gsrsearch=";
    for (unsigned char c : q) {
        char h[4];
        snprintf(h, sizeof(h), "%%%02X", c);
        url += h;
    }
    cJSON* j = cJSON_Parse(HttpGet(url, 8000).c_str());
    cJSON* pages = cJSON_GetObjectItem(cJSON_GetObjectItem(j, "query"), "pages");
    std::string out = pages && pages->child ? Str(pages->child, "extract") : "";
    cJSON_Delete(j);
    return out.empty() ? "مش لاقى المعلومة" : out;
}

}  // namespace panel
