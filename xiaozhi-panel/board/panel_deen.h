// أذكار وحديث وآية اليوم (النصوص منقولة زى ما هى من المشروع القديم) + تحويل العملات
#pragma once
#include <cstdio>
#include <string>
#include "panel_tools.h"

namespace panel {

static const char* const INFO_HADITH[] = {
  "قال رسول الله صلى الله عليه وسلم: إنما الأعمال بالنيات، وإنما لكل امرئ ما نوى. متفق عليه.",
  "قال رسول الله صلى الله عليه وسلم: من كان يؤمن بالله واليوم الآخر فليقل خيرًا أو ليصمت. متفق عليه.",
  "قال رسول الله صلى الله عليه وسلم: لا يؤمن أحدكم حتى يحب لأخيه ما يحب لنفسه. متفق عليه.",
  "قال رسول الله صلى الله عليه وسلم: الدين النصيحة. رواه مسلم.",
  "قال رسول الله صلى الله عليه وسلم: من سلك طريقًا يلتمس فيه علمًا سهّل الله له به طريقًا إلى الجنة. رواه مسلم.",
  "قال رسول الله صلى الله عليه وسلم: الكلمة الطيبة صدقة. متفق عليه.",
  "قال رسول الله صلى الله عليه وسلم: تبسمك في وجه أخيك لك صدقة. رواه الترمذي.",
  "قال رسول الله صلى الله عليه وسلم: خيركم من تعلم القرآن وعلمه. رواه البخاري.",
  "قال رسول الله صلى الله عليه وسلم: ليس الشديد بالصرعة، إنما الشديد الذي يملك نفسه عند الغضب. متفق عليه.",
  "قال رسول الله صلى الله عليه وسلم: من لا يرحم لا يرحم. متفق عليه.",
  "قال رسول الله صلى الله عليه وسلم: المسلم من سلم المسلمون من لسانه ويده. متفق عليه." };
static const char* const INFO_DHIKR[] = {
  "سبحان الله وبحمده، سبحان الله العظيم. كلمتان خفيفتان على اللسان، ثقيلتان في الميزان، حبيبتان إلى الرحمن.",
  "لا إله إلا الله وحده لا شريك له، له الملك وله الحمد وهو على كل شيء قدير.",
  "لا حول ولا قوة إلا بالله. وهي كنز من كنوز الجنة.",
  "أستغفر الله وأتوب إليه.",
  "اللهم صل وسلم على نبينا محمد.",
  "سبحان الله، والحمد لله، ولا إله إلا الله، والله أكبر.",
  "حسبي الله لا إله إلا هو، عليه توكلت وهو رب العرش العظيم.",
  "اللهم أعني على ذكرك وشكرك وحسن عبادتك." };

// ---- أذكار الصباح والمساء والنوم (نص ينطقه المساعد؛ آية الكرسي والمعوذات تقدر تطلبها بصوت قارئ: «اقرأ سورة الإخلاص») ----
static const char* INFO_ADHKAR_MORNING =
  "أذكار الصباح. أصبحنا وأصبح الملك لله، والحمد لله، لا إله إلا الله وحده لا شريك له، له الملك وله الحمد وهو على كل شيء قدير. "
  "اللهم بك أصبحنا، وبك أمسينا، وبك نحيا، وبك نموت، وإليك النشور. "
  "أصبحنا على فطرة الإسلام، وعلى كلمة الإخلاص، وعلى دين نبينا محمد صلى الله عليه وسلم، وعلى ملة أبينا إبراهيم حنيفًا مسلمًا وما كان من المشركين. "
  "سبحان الله وبحمده مئة مرة. ولا تنس قراءة آية الكرسي، وقل هو الله أحد، والمعوذتين.";
static const char* INFO_ADHKAR_EVENING =
  "أذكار المساء. أمسينا وأمسى الملك لله، والحمد لله، لا إله إلا الله وحده لا شريك له، له الملك وله الحمد وهو على كل شيء قدير. "
  "اللهم بك أمسينا، وبك أصبحنا، وبك نحيا، وبك نموت، وإليك المصير. "
  "أمسينا على فطرة الإسلام، وعلى كلمة الإخلاص، وعلى دين نبينا محمد صلى الله عليه وسلم، وعلى ملة أبينا إبراهيم حنيفًا مسلمًا وما كان من المشركين. "
  "أعوذ بكلمات الله التامات من شر ما خلق، ثلاث مرات. ولا تنس قراءة آية الكرسي، وقل هو الله أحد، والمعوذتين.";
static const char* INFO_ADHKAR_SLEEP =
  "دعاء النوم. باسمك اللهم أموت وأحيا. "
  "باسمك ربي وضعت جنبي، وبك أرفعه، فإن أمسكت نفسي فارحمها، وإن أرسلتها فاحفظها بما تحفظ به عبادك الصالحين. "
  "اللهم قني عذابك يوم تبعث عبادك. "
  "وسبّح الله ثلاثًا وثلاثين، واحمده ثلاثًا وثلاثين، وكبّره أربعًا وثلاثين. وتصبح على خير.";

template <int N>
inline std::string DayPick(const char* const (&list)[N]) {
    time_t t = (time_t)Now();
    return list[(t / 86400) % N];
}

inline std::string DayAyah() {
    int num = (int)(((uint32_t)(Now() / 86400) * 2654435761u) % 6236u) + 1;
    std::string body = HttpGet("https://api.alquran.cloud/v1/ayah/" + std::to_string(num) + "/quran-simple", 8192), out;
    if (cJSON* j = cJSON_Parse(body.c_str())) {
        cJSON* d = cJSON_GetObjectItem(j, "data");
        cJSON* text = cJSON_GetObjectItem(d, "text");
        cJSON* name = cJSON_GetObjectItem(cJSON_GetObjectItem(d, "surah"), "name");
        cJSON* n = cJSON_GetObjectItem(d, "numberInSurah");
        if (cJSON_IsString(text) && cJSON_IsString(name) && cJSON_IsNumber(n))
            out = std::string(name->valuestring) + "، آية " + std::to_string(n->valueint) + ": " + text->valuestring;
        cJSON_Delete(j);
    }
    return out.empty() ? std::string("مقدرتش أجيب آية اليوم") : out;
}

inline std::string Convert(std::string from, std::string to, double amount) {
    auto fix = [](std::string& c) {
        if (c.size() != 3) return false;
        for (char& x : c) {
            if (x >= 'a' && x <= 'z') x -= 32;
            if (x < 'A' || x > 'Z') return false;
        }
        return true;
    };
    if (!fix(from) || !fix(to)) return "كود العملة لازم 3 حروف زى USD و EGP";
    double rate = 0;
    if (cJSON* j = cJSON_Parse(HttpGet("https://open.er-api.com/v6/latest/" + from, 12000).c_str())) {
        cJSON* v = cJSON_GetObjectItem(cJSON_GetObjectItem(j, "rates"), to.c_str());
        if (cJSON_IsNumber(v)) rate = v->valuedouble;
        cJSON_Delete(j);
    }
    if (rate <= 0) return "مقدرتش أجيب سعر العملة دلوقتي";
    char b[120];
    snprintf(b, sizeof(b), "%.2f %s = %.2f %s", amount, from.c_str(), amount * rate, to.c_str());
    return b;
}

inline void RegisterDeen() {
    AddGuarded("self.info.azkar",
        "أذكار أو حديث أو ذكر أو آية اليوم. kind: morning، evening، sleep، hadith، dhikr، ayah. "
        "اقرا النص الراجع حرفيا من غير تغيير.",
        PropertyList({Property("kind", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue {
            std::string k = p["kind"].value<std::string>();
            if (k == "morning") return std::string(INFO_ADHKAR_MORNING);
            if (k == "evening") return std::string(INFO_ADHKAR_EVENING);
            if (k == "sleep") return std::string(INFO_ADHKAR_SLEEP);
            if (k == "hadith") return DayPick(INFO_HADITH);
            if (k == "dhikr") return DayPick(INFO_DHIKR);
            if (k == "ayah") return DayAyah();
            return std::string("kind غير معروف");
        });
    AddGuarded("self.info.currency",
        "تحويل أى عملة لأى عملة. from و to أكواد من 3 حروف (USD, EGP, KWD...). amount نص رقمى، الافتراضى 1.",
        PropertyList({Property("from", kPropertyTypeString), Property("to", kPropertyTypeString),
                      Property("amount", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue {
            double a = atof(p["amount"].value<std::string>().c_str());
            return Convert(p["from"].value<std::string>(), p["to"].value<std::string>(), a > 0 ? a : 1);
        });
}

}  // namespace panel
