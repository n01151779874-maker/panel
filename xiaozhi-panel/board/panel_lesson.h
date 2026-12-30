// تعليم الأطفال وتحفيظ القرآن — نفس بيانات وقواعد المشروع القديم (تاب 12)
// التصحيح بيتعمل على اللوحة من النص المسموع، والمساعد بينطق بس
#pragma once
#include <string>
#include <vector>
#include "panel_sip.h"
#include "panel_info.h"
#include "panel_player.h"

namespace panel {
namespace lesson {

struct LsItem { const char* say; const char* en; const char* ok; };   // say: الجملة العربي، en: نص إنجليزي صرف بيتنطق بصوت إنجليزي (Edge)، ok: الإجابات المقبولة مفصولة بـ |
inline const LsItem LS_AR_LETTERS[] = {
  {"حرف الألف. قول معايا: ألف", nullptr, "ألف|ا|الف"},
  {"حرف الباء. قول معايا: باء", nullptr, "باء|با|به|ب|بي"},
  {"حرف التاء. قول معايا: تاء", nullptr, "تاء|تا|ته|ت"},
  {"حرف الثاء. قول معايا: ثاء", nullptr, "ثاء|ثا|ثه|ث"},
  {"حرف الجيم. قول معايا: جيم", nullptr, "جيم|جم|ج"},
  {"حرف الحاء. قول معايا: حاء", nullptr, "حاء|حا|حه|ح"},
  {"حرف الخاء. قول معايا: خاء", nullptr, "خاء|خا|خه|خ"},
  {"حرف الدال. قول معايا: دال", nullptr, "دال|دل|د"},
  {"حرف الذال. قول معايا: ذال", nullptr, "ذال|ذل|ذ"},
  {"حرف الراء. قول معايا: راء", nullptr, "راء|را|ره|ر"},
  {"حرف الزاي. قول معايا: زاي", nullptr, "زاي|زي|زين|ز"},
  {"حرف السين. قول معايا: سين", nullptr, "سين|سن|س"},
  {"حرف الشين. قول معايا: شين", nullptr, "شين|شن|ش"},
  {"حرف الصاد. قول معايا: صاد", nullptr, "صاد|صد|ص"},
  {"حرف الضاد. قول معايا: ضاد", nullptr, "ضاد|ضد|ض"},
  {"حرف الطاء. قول معايا: طاء", nullptr, "طاء|طا|طه|ط"},
  {"حرف الظاء. قول معايا: ظاء", nullptr, "ظاء|ظا|ظه|ظ"},
  {"حرف العين. قول معايا: عين", nullptr, "عين|عن|ع"},
  {"حرف الغين. قول معايا: غين", nullptr, "غين|غن|غ"},
  {"حرف الفاء. قول معايا: فاء", nullptr, "فاء|فا|فه|ف"},
  {"حرف القاف. قول معايا: قاف", nullptr, "قاف|قف|ق"},
  {"حرف الكاف. قول معايا: كاف", nullptr, "كاف|كف|ك"},
  {"حرف اللام. قول معايا: لام", nullptr, "لام|لم|ل"},
  {"حرف الميم. قول معايا: ميم", nullptr, "ميم|مم|م"},
  {"حرف النون. قول معايا: نون", nullptr, "نون|نن|ن"},
  {"حرف الهاء. قول معايا: هاء", nullptr, "هاء|ها|هه|ه"},
  {"حرف الواو. قول معايا: واو", nullptr, "واو|وو|و"},
  {"حرف الياء. قول معايا: ياء", nullptr, "ياء|يا|يه|ي"},
};
inline const LsItem LS_AR_WORDS[] = {
  {"كلمة أرنب. قول معايا: أرنب", nullptr, "أرنب|ارنب"},
  {"كلمة بطة. قول معايا: بطة", nullptr, "بطة|بطه"},
  {"كلمة تفاحة. قول معايا: تفاحة", nullptr, "تفاحة|تفاحه|تفاح"},
  {"كلمة ثعلب. قول معايا: ثعلب", nullptr, "ثعلب|تعلب"},
  {"كلمة جمل. قول معايا: جمل", nullptr, "جمل"},
  {"كلمة حصان. قول معايا: حصان", nullptr, "حصان"},
  {"كلمة خروف. قول معايا: خروف", nullptr, "خروف"},
  {"كلمة دب. قول معايا: دب", nullptr, "دب"},
  {"كلمة زرافة. قول معايا: زرافة", nullptr, "زرافة|زرافه"},
  {"كلمة سمكة. قول معايا: سمكة", nullptr, "سمكة|سمكه|سمك"},
  {"كلمة شمس. قول معايا: شمس", nullptr, "شمس"},
  {"كلمة طيارة. قول معايا: طيارة", nullptr, "طيارة|طياره|طائرة|طايره"},
  {"كلمة عصفور. قول معايا: عصفور", nullptr, "عصفور"},
  {"كلمة فيل. قول معايا: فيل", nullptr, "فيل"},
  {"كلمة قمر. قول معايا: قمر", nullptr, "قمر"},
  {"كلمة كلب. قول معايا: كلب", nullptr, "كلب"},
  {"كلمة ليمون. قول معايا: ليمون", nullptr, "ليمون"},
  {"كلمة موز. قول معايا: موز", nullptr, "موز"},
  {"كلمة نمر. قول معايا: نمر", nullptr, "نمر"},
  {"كلمة وردة. قول معايا: وردة", nullptr, "وردة|ورده|ورد"},
};
inline const LsItem LS_EN_LETTERS[] = {
  {"حرف إيه بالإنجليزي. قول معايا:", "A", "a|ay|ei|eh|ايه|اي"},
  {"حرف بي بالإنجليزي. قول معايا:", "B", "b|be|bee|bi|بي|بيه"},
  {"حرف سي بالإنجليزي. قول معايا:", "C", "c|see|sea|si|سي|سيه"},
  {"حرف دي بالإنجليزي. قول معايا:", "D", "d|dee|di|دي|ديه"},
  {"حرف إي بالإنجليزي. قول معايا:", "E", "e|ee|ايي|اي|ي|يي"},
  {"حرف إف بالإنجليزي. قول معايا:", "F", "f|ef|eff|اف|افف"},
  {"حرف جي بالإنجليزي. قول معايا:", "G", "g|gee|ji|جي|جيه"},
  {"حرف إيتش بالإنجليزي. قول معايا:", "H", "h|aitch|eich|ايتش|اتش|ايش|اش"},
  {"حرف آي بالإنجليزي. قول معايا:", "I", "i|eye|ai|اي|عي"},
  {"حرف جاي بالإنجليزي. قول معايا:", "J", "j|jay|جاي|جي|جيي"},
  {"حرف كاي بالإنجليزي. قول معايا:", "K", "k|kay|kei|كاي|كي|كيه"},
  {"حرف إل بالإنجليزي. قول معايا:", "L", "l|el|ell|ال|ايل|ايلل"},
  {"حرف إم بالإنجليزي. قول معايا:", "M", "m|em|emm|ام|ايم"},
  {"حرف إن بالإنجليزي. قول معايا:", "N", "n|en|enn|ان|اين|ين"},
  {"حرف أو بالإنجليزي. قول معايا:", "O", "o|oh|او|اوو|اوه"},
  {"حرف بي بالإنجليزي. قول معايا:", "P", "p|pee|pea|بي|بيي"},
  {"حرف كيو بالإنجليزي. قول معايا:", "Q", "q|queue|cue|kew|كيو|كيوو"},
  {"حرف آر بالإنجليزي. قول معايا:", "R", "r|ar|are|ار|ارر"},
  {"حرف إس بالإنجليزي. قول معايا:", "S", "s|es|ess|اس|ايس|اسس"},
  {"حرف تي بالإنجليزي. قول معايا:", "T", "t|tee|tea|تي|تيي"},
  {"حرف يو بالإنجليزي. قول معايا:", "U", "u|you|yu|يو|يوو"},
  {"حرف في بالإنجليزي. قول معايا:", "V", "v|vee|vi|في|فيي"},
  {"حرف دابل يو بالإنجليزي. قول معايا:", "W", "w|double u|doubleu|دابل يو|دبل يو|دابليو|دبليو"},
  {"حرف إكس بالإنجليزي. قول معايا:", "X", "x|ex|eks|اكس|ايكس|اكسس"},
  {"حرف واي بالإنجليزي. قول معايا:", "Y", "y|why|wai|واي|وايي"},
  {"حرف زد بالإنجليزي. قول معايا:", "Z", "z|zee|zed|زي|زد|زيي"},
};
inline const LsItem LS_EN_WORDS[] = {
  {"كلمة إنجليزي، معناها تفاحة. قول معايا:", "apple", "apple|ابل|ايبل|اببل|ابيل"},
  {"كلمة إنجليزي، معناها قطة. قول معايا:", "cat", "cat|كات|كيت|كاط"},
  {"كلمة إنجليزي، معناها كلب. قول معايا:", "dog", "dog|دوج|دوغ|داج|داغ"},
  {"كلمة إنجليزي، معناها كورة. قول معايا:", "ball", "ball|بول|بال|باول"},
  {"كلمة إنجليزي، معناها كتاب. قول معايا:", "book", "book|بوك|بك"},
  {"كلمة إنجليزي، معناها شمس. قول معايا:", "sun", "sun|سن|صن|سان"},
  {"كلمة إنجليزي، معناها قمر. قول معايا:", "moon", "moon|مون|موون"},
  {"كلمة إنجليزي، معناها سمكة. قول معايا:", "fish", "fish|فيش|فش|فيشه"},
  {"كلمة إنجليزي، معناها عصفور. قول معايا:", "bird", "bird|بيرد|بيرت|بورد"},
  {"كلمة إنجليزي، معناها شجرة. قول معايا:", "tree", "tree|تري|تريي"},
  {"كلمة إنجليزي، معناها مياه. قول معايا:", "water", "water|واتر|ووتر|وتر|ووتير"},
  {"كلمة إنجليزي، معناها لبن. قول معايا:", "milk", "milk|ميلك|ملك|ميلق"},
  {"كلمة إنجليزي، معناها بيت. قول معايا:", "house", "house|هاوس|هوس|هاوز|هاوص"},
  {"كلمة إنجليزي، معناها عربية. قول معايا:", "car", "car|كار|كر"},
  {"كلمة إنجليزي، معناها أحمر. قول معايا:", "red", "red|ريد|ردد"},
  {"كلمة إنجليزي، معناها أزرق. قول معايا:", "blue", "blue|بلو|بلوو"},
  {"كلمة إنجليزي، معناها واحد. قول معايا:", "one", "one|وان|ون|ونن"},
  {"كلمة إنجليزي، معناها اتنين. قول معايا:", "two", "two|تو|توو"},
  {"كلمة إنجليزي، معناها تلاتة. قول معايا:", "three", "three|ثري|تري|سري"},
  {"كلمة إنجليزي، معناها أهلا. قول معايا:", "hello", "hello|هلو|هالو|هيلو|هللو"},
};
inline const LsItem LS_AR_NUMS[] = {   // v3.22.50: أرقام 1 إلى 20 (STT ممكن يرجّع رقم 5 بدل خمسة: الاتنين مقبولين)
  {"رقم واحد. قول معايا: واحد", nullptr, "واحد|واحده|وحد|1"},
  {"رقم اتنين. قول معايا: اتنين", nullptr, "اتنين|اثنين|اثنان|اتنان|2"},
  {"رقم تلاتة. قول معايا: تلاتة", nullptr, "تلاته|ثلاثه|ثلاث|تلات|3"},
  {"رقم أربعة. قول معايا: أربعة", nullptr, "اربعه|اربع|4"},
  {"رقم خمسة. قول معايا: خمسة", nullptr, "خمسه|خمس|5"},
  {"رقم ستة. قول معايا: ستة", nullptr, "سته|ست|6"},
  {"رقم سبعة. قول معايا: سبعة", nullptr, "سبعه|سبع|7"},
  {"رقم تمانية. قول معايا: تمانية", nullptr, "تمانيه|ثمانيه|ثمان|تمان|8"},
  {"رقم تسعة. قول معايا: تسعة", nullptr, "تسعه|تسع|9"},
  {"رقم عشرة. قول معايا: عشرة", nullptr, "عشره|عشر|10"},
  {"رقم حداشر. قول معايا: حداشر", nullptr, "حداشر|احد عشر|احدعشر|11"},
  {"رقم اتناشر. قول معايا: اتناشر", nullptr, "اتناشر|اثنا عشر|اثناعشر|12"},
  {"رقم تلتاشر. قول معايا: تلتاشر", nullptr, "تلتاشر|تلاتاشر|ثلاثه عشر|13"},
  {"رقم أربعتاشر. قول معايا: أربعتاشر", nullptr, "اربعتاشر|اربعطاشر|اربعه عشر|14"},
  {"رقم خمستاشر. قول معايا: خمستاشر", nullptr, "خمستاشر|خمسطاشر|خمسه عشر|15"},
  {"رقم ستاشر. قول معايا: ستاشر", nullptr, "ستاشر|سطاشر|سته عشر|16"},
  {"رقم سبعتاشر. قول معايا: سبعتاشر", nullptr, "سبعتاشر|سبعطاشر|سبعه عشر|17"},
  {"رقم تمنتاشر. قول معايا: تمنتاشر", nullptr, "تمنتاشر|تمانتاشر|ثمانيه عشر|18"},
  {"رقم تسعتاشر. قول معايا: تسعتاشر", nullptr, "تسعتاشر|تسعطاشر|تسعه عشر|19"},
  {"رقم عشرين. قول معايا: عشرين", nullptr, "عشرين|عشرون|20"},
};
inline const LsItem LS_EN_NUMS[] = {
  {"رقم وان بالإنجليزي. قول معايا:", "one", "one|1|وان|ون"},
  {"رقم اتنين بالإنجليزي. قول معايا:", "two", "two|2|تو|توو"},
  {"رقم تلاتة بالإنجليزي. قول معايا:", "three", "three|3|ثري|تري|سري"},
  {"رقم أربعة بالإنجليزي. قول معايا:", "four", "four|4|فور|فوار"},
  {"رقم خمسة بالإنجليزي. قول معايا:", "five", "five|5|فايف|فاييف"},
  {"رقم ستة بالإنجليزي. قول معايا:", "six", "six|6|سيكس|سكس"},
  {"رقم سبعة بالإنجليزي. قول معايا:", "seven", "seven|7|سفن|سيفن|سيفين"},
  {"رقم تمانية بالإنجليزي. قول معايا:", "eight", "eight|8|ايت|ايط"},
  {"رقم تسعة بالإنجليزي. قول معايا:", "nine", "nine|9|ناين|نين"},
  {"رقم عشرة بالإنجليزي. قول معايا:", "ten", "ten|10|تن|تين"},
  {"رقم حداشر بالإنجليزي. قول معايا:", "eleven", "eleven|11|ايليفن|اليفن|اليفين"},
  {"رقم اتناشر بالإنجليزي. قول معايا:", "twelve", "twelve|12|توالف|تويلف|توولف"},
  {"رقم تلتاشر بالإنجليزي. قول معايا:", "thirteen", "thirteen|13|ثيرتين|سيرتين|ثرتين"},
  {"رقم أربعتاشر بالإنجليزي. قول معايا:", "fourteen", "fourteen|14|فورتين|فورتن"},
  {"رقم خمستاشر بالإنجليزي. قول معايا:", "fifteen", "fifteen|15|فيفتين|فيفتن"},
  {"رقم ستاشر بالإنجليزي. قول معايا:", "sixteen", "sixteen|16|سيكستين|سكستين"},
  {"رقم سبعتاشر بالإنجليزي. قول معايا:", "seventeen", "seventeen|17|سفنتين|سيفنتين"},
  {"رقم تمنتاشر بالإنجليزي. قول معايا:", "eighteen", "eighteen|18|ايتين|ايتن|ايتتين"},
  {"رقم تسعتاشر بالإنجليزي. قول معايا:", "nineteen", "nineteen|19|ناينتين|ناينتن"},
  {"رقم عشرين بالإنجليزي. قول معايا:", "twenty", "twenty|20|توينتي|تونتي|توينتى"},
};
inline const char* const LS_PRAISE[] = {"برافو عليك!", "ممتاز، كده صح!", "أحسنت يا بطل!", "جميل جدًا، كمّل!", "شاطر أوي!"};
inline const char* const LS_SURAH[114] = {
  "الفاتحة","البقرة","آل عمران","النساء","المائدة","الأنعام","الأعراف","الأنفال","التوبة","يونس","هود","يوسف","الرعد","إبراهيم","الحجر","النحل","الإسراء","الكهف","مريم","طه",
  "الأنبياء","الحج","المؤمنون","النور","الفرقان","الشعراء","النمل","القصص","العنكبوت","الروم","لقمان","السجدة","الأحزاب","سبأ","فاطر","يس","الصافات","ص","الزمر","غافر",
  "فصلت","الشورى","الزخرف","الدخان","الجاثية","الأحقاف","محمد","الفتح","الحجرات","ق","الذاريات","الطور","النجم","القمر","الرحمن","الواقعة","الحديد","المجادلة","الحشر","الممتحنة",
  "الصف","الجمعة","المنافقون","التغابن","الطلاق","التحريم","الملك","القلم","الحاقة","المعارج","نوح","الجن","المزمل","المدثر","القيامة","الإنسان","المرسلات","النبأ","النازعات","عبس",
  "التكوير","الانفطار","المطففين","الانشقاق","البروج","الطارق","الأعلى","الغاشية","الفجر","البلد","الشمس","الليل","الضحى","الشرح","التين","العلق","القدر","البينة","الزلزلة","العاديات",
  "القارعة","التكاثر","العصر","الهمزة","الفيل","قريش","الماعون","الكوثر","الكافرون","النصر","المسد","الإخلاص","الفلق","الناس"};
inline const uint16_t LS_AYAHS[114] = {
  7,286,200,176,120,165,206,75,129,109,123,111,43,52,99,128,111,110,98,135,112,78,118,64,77,227,93,88,69,60,34,30,73,54,45,83,182,88,75,85,
  54,53,89,59,37,35,38,29,18,45,60,49,62,55,78,96,29,22,24,13,14,11,11,18,12,12,30,52,52,44,28,28,20,56,40,31,50,40,46,42,29,19,36,25,
  22,17,19,26,30,20,15,21,11,8,8,19,5,8,8,11,11,8,3,9,5,4,7,3,6,3,5,4,5,6};
inline const char* const LS_ALIAS_N[] = {"اللهب", "الانشراح", "قل هو الله احد", "جزء عم", "بني اسرائيل", "المعوذتين"};
inline const uint8_t LS_ALIAS_S[] = {111, 94, 112, 78, 17, 113};

enum Kind { kNone, kArLetters, kArWords, kEnLetters, kEnWords, kArNums, kEnNums, kQuran };
inline std::mutex mtx;
inline int kind = kNone, idx = 0, sura = 1, aya = 1, tries = 0, right = 0, done = 0;
inline std::string heard, ayah_text;
inline std::atomic<bool> armed{false}, request{false}, stop_req{false};

inline const LsItem* Items(int k, int& n) {
    #define SET(a) { n = sizeof(a) / sizeof(a[0]); return a; }
    if (k == kArLetters) SET(LS_AR_LETTERS)
    if (k == kArWords) SET(LS_AR_WORDS)
    if (k == kEnLetters) SET(LS_EN_LETTERS)
    if (k == kEnWords) SET(LS_EN_WORDS)
    if (k == kArNums) SET(LS_AR_NUMS)
    if (k == kEnNums) SET(LS_EN_NUMS)
    #undef SET
    n = 0;
    return nullptr;
}
// من غير تشكيل ولا علامات وقف ولا ترقيم
inline std::vector<std::string> Words(const std::string& in) {
    std::string s;
    for (size_t i = 0; i < in.size();) {
        unsigned char c = in[i];
        int len = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : 4;
        if (i + len > in.size()) break;
        unsigned cp = len == 1 ? c : c & (0xFF >> (len + 1));
        for (int k = 1; k < len; k++) cp = (cp << 6) | (in[i + k] & 0x3F);
        bool drop = (cp >= 0x610 && cp <= 0x61A) || (cp >= 0x64B && cp <= 0x65F) || cp == 0x670 || cp == 0x640 ||
                    (cp >= 0x6D6 && cp <= 0x6ED) || (cp >= 0x8D3 && cp <= 0x8FF);
        bool space = (len == 1 && !isalnum(c)) || cp == 0x60C || cp == 0x61B || cp == 0x61F || (cp >= 0x2010 && cp <= 0x2027);
        if (space) s += ' ';
        else if (!drop) s.append(in, i, len);
        i += len;
    }
    s = sip::Norm(s);
    std::vector<std::string> w;
    for (size_t a = 0; (a = s.find_first_not_of(' ', a)) != std::string::npos;) {
        size_t e = s.find(' ', a);
        if (e == std::string::npos) e = s.size();
        w.push_back(s.substr(a, e - a));
        a = e;
    }
    return w;
}
// تسامح بسيط فى الحروف (نفس swWordEq)
inline bool WordEq(const std::string& a, const std::string& b) {
    if (a == b) return true;
    int la = a.size(), lb = b.size(), m = la < lb ? la : lb;
    int tol = m >= 8 ? 2 : m >= 5 ? 1 : 0;
    if (!tol || abs(la - lb) > tol || la > 40 || lb > 40) return false;
    int prev[42], cur[42];
    for (int j = 0; j <= lb; j++) prev[j] = j;
    for (int i = 1; i <= la; i++) {
        cur[0] = i;
        for (int j = 1; j <= lb; j++) {
            int c = prev[j - 1] + (a[i - 1] != b[j - 1]), d = prev[j] + 1, e = cur[j - 1] + 1;
            cur[j] = c < d ? (c < e ? c : e) : (d < e ? d : e);
        }
        memcpy(prev, cur, sizeof(int) * (lb + 1));
    }
    return prev[lb] <= tol;
}
inline bool MatchOk(const std::string& said, const std::string& ok) {
    auto got = Words(said);
    std::string joined = " ";
    for (auto& g : got) joined += g + " ";
    for (size_t a = 0; a <= ok.size();) {
        size_t e = ok.find('|', a);
        if (e == std::string::npos) e = ok.size();
        auto f = Words(ok.substr(a, e - a));
        a = e + 1;
        if (f.size() > 1) {
            std::string j = " ";
            for (auto& x : f) j += x + " ";
            if (joined.find(j) != std::string::npos) return true;
        } else if (f.size() == 1) {
            for (auto& g : got)
                if (WordEq(g, f[0]) || (f[0].size() >= 4 && g.find(f[0]) != std::string::npos)) return true;
        }
    }
    return false;
}
// نسبة كلمات الآية (أول 16) اللى اتسمعت
inline float Score(const std::string& said) {
    auto exp = Words(ayah_text), got = Words(said);
    size_t cap = exp.size() < 16 ? exp.size() : 16;
    if (!cap || got.empty()) return 0;
    std::vector<bool> used(got.size());
    int hit = 0;
    for (size_t i = 0; i < cap; i++)
        for (size_t j = 0; j < got.size(); j++)
            if (!used[j] && WordEq(exp[i], got[j])) { used[j] = true; hit++; break; }
    return (float)hit / cap;
}
inline void OnStt(const std::string& text) {
    if (!armed || text.find("تنبيه") != std::string::npos) return;
    std::lock_guard<std::mutex> l(mtx);
    heard = text;
    armed = false;
}
inline void FetchAyah() {
    char u[96];
    snprintf(u, sizeof(u), "https://api.alquran.cloud/v1/ayah/%d:%d/quran-simple", sura, aya);
    ayah_text.clear();
    if (cJSON* j = cJSON_Parse(HttpGet(u, 6000).c_str())) {
        const char* t = cJSON_GetStringValue(cJSON_GetObjectItem(cJSON_GetObjectItem(j, "data"), "text"));
        if (t) ayah_text = t;
        cJSON_Delete(j);
    }
    // البسملة قبل أول آية فى النص مش موجودة فى الصوت
    auto w = Words(ayah_text);
    if (sura != 1 && aya == 1 && w.size() > 4 && w[0] == "بسم") {
        std::string rest;
        for (size_t i = 4; i < w.size(); i++) rest += w[i] + " ";
        ayah_text = rest;
    }
}
inline std::string ItemSay() {
    int n;
    const LsItem* it = Items(kind, n);
    std::string s = it[idx].say;
    if (it[idx].en && it[idx].en[0]) s += std::string(" ") + it[idx].en;
    return s;
}

// ---------- المهمة ----------
inline void Task(void*) {
    enum Phase { kOff, kClose, kSay, kSpeaking, kPlayWait, kListen };
    Phase ph = kOff;
    std::string say;
    bool play = false, spoke = false, started = false, ending = false;
    int64_t since = 0, toggled = 0, idle_since = 0;
    auto go = [&](Phase p) { ph = p; since = sip::Ms(); };
    auto finish = [&](const std::string& lead) {
        say = lead + " جبت " + std::to_string(right) + " صح من " + std::to_string(done) + ". برافو عليك!";
        ending = true;
        play = false;
    };
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(100));
        auto& app = Application::GetInstance();
        auto ds = app.GetDeviceState();
        int64_t now = sip::Ms();
        if (ds != kDeviceStateIdle) idle_since = 0;
        else if (!idle_since) idle_since = now;
        if (sip::state != sip::kIdle || (stop_req.exchange(false) && ph != kOff)) {
            ph = kOff; kind = kNone; armed = false; request = false;
            continue;
        }
        if (request.exchange(false)) {
            std::lock_guard<std::mutex> l(mtx);
            idx = tries = right = done = 0;
            ending = false; armed = false; heard.clear();
            play = kind == kQuran;
            if (play) {
                FetchAyah();
                say = std::string("هنبدأ سورة ") + LS_SURAH[sura - 1] + " من آية " + std::to_string(aya) +
                      ". اسمع الآية وردد ورايا. قول خلاص أو كفاية للخروج.";
            } else {
                say = "اسمع وردد ورايا. قول خلاص أو كفاية للخروج. " + ItemSay();
            }
            go(kClose);
        }
        if (ph == kOff) continue;
        if (ph == kClose) {                       // نسكت المساعد قبل ما نتكلم
            if (ds == kDeviceStateIdle) go(kSay);
            else if ((ds == kDeviceStateListening || ds == kDeviceStateSpeaking) && now - toggled > 1000) {
                toggled = now;
                app.Schedule([]() { Application::GetInstance().ToggleChatState(); });
            } else if (now - since > 15000) { ph = kOff; kind = kNone; }
        } else if (ph == kSay) {
            if (now - since > 500) { sip::Say(say); spoke = false; go(kSpeaking); }
        } else if (ph == kSpeaking) {
            if (ds == kDeviceStateSpeaking) spoke = true;
            else if (spoke) {                     // خلص كلامه
                if (ending) { ph = kOff; kind = kNone; if (ds == kDeviceStateListening) sip::CloseChat(); }
                else if (play) {
                    if (ds == kDeviceStateListening) sip::CloseChat();
                    else if (ds == kDeviceStateIdle) {
                        char u[120];
                        snprintf(u, sizeof(u), "https://everyayah.com/data/Minshawy_Teacher_128kbps/%03d%03d.mp3", sura, aya);
                        Play(u, false, kQuran);
                        started = false;
                        go(kPlayWait);
                    }
                } else if (ds == kDeviceStateListening) { armed = true; go(kListen); }
            }
            if (ph == kSpeaking && now - since > 30000) { ph = kOff; kind = kNone; }
        } else if (ph == kPlayWait) {
            if (playing) started = true;
            if ((started && !playing) || (!started && now - since > 8000)) {
                if (ds == kDeviceStateIdle) {     // نفتح الاستماع من غير كلمة نداء
                    app.Schedule([]() {
                        auto& a = Application::GetInstance();
                        if (a.GetDeviceState() == kDeviceStateIdle) a.ToggleChatState();
                    });
                } else if (ds == kDeviceStateListening) { armed = true; go(kListen); }
            }
            if (now - since > 180000) { ph = kOff; kind = kNone; }
        } else if (ph == kListen) {
            std::string t;
            { std::lock_guard<std::mutex> l(mtx); t.swap(heard); }
            if (t.empty()) {
                // سكوت 15 ثانية = نقفل الدرس (LESSON_SILENT_MAX 1)
                if (now - since > 15000 && !app.IsVoiceDetected()) {
                    armed = false; finish("مش سامعك، هنقف هنا."); go(kClose);
                } else if (ds == kDeviceStateIdle && now - since > 2000 && now - idle_since > 8000) { armed = false; ph = kOff; kind = kNone; }
                continue;
            }
            auto w = Words(t);
            bool quit = false;
            for (auto& x : w) if (w.size() <= 3 && (x == "خلاص" || x == "كفايه" || x == "خروج" || x == "وقف")) quit = true;
            if (quit) { finish("تمام، خلصنا الدرس."); go(kClose); continue; }
            bool quran = kind == kQuran;
            int n = 0;
            const LsItem* it = Items(kind, n);
            bool pass = quran ? (ayah_text.empty() ? w.size() >= 3
                                 : Words(ayah_text).size() == 1 && ayah_text.size() <= 12 ? !w.empty() : Score(t) >= 0.6f)
                              : MatchOk(t, it[idx].ok);
            std::string lead;
            bool next = pass;
            if (pass) { right++; done++; lead = LS_PRAISE[(right + (quran ? aya : idx)) % 5]; }
            else if (++tries >= 3) { done++; next = true; lead = "مفيش مشكلة، هترجع لها بعدين."; }
            else lead = tries == 1 ? "قريب! اسمعها تاني." : "حاول تاني، ركز معايا.";
            if (next) {
                tries = 0;
                if (quran) aya++; else idx++;
            }
            if (quran ? aya > LS_AYAHS[sura - 1] : idx >= n) {
                finish(lead + (quran ? " ما شاء الله خلصنا السورة." : " خلصنا الدرس."));
            } else if (quran) {
                if (next) FetchAyah();
                say = lead;
            } else {
                say = lead + " " + ItemSay();
            }
            go(kClose);
        }
    }
}

inline void Init() {
    AddGuarded("self.lesson.start",
        "درس تعليم للأطفال بالترديد والتصحيح. kind: 1 حروف عربى، 2 كلمات عربى، 3 حروف انجليزى، 4 كلمات انجليزى، "
        "5 أرقام عربى، 6 أرقام انجليزى. بعد الاستدعاء قول كلمة واحدة بس.",
        PropertyList({Property("kind", kPropertyTypeInteger, 1, 6)}), [](const PropertyList& p) -> ReturnValue {
            std::lock_guard<std::mutex> l(mtx);
            kind = p["kind"].value<int>();
            request = true;
            return std::string("الدرس هيبدأ. قول: حاضر");
        });
    AddGuarded("self.lesson.quran",
        "تحفيظ وتسميع القرآن آية آية بالمصحف المعلم مع التصحيح. surah رقم السورة، ayah أول آية. بعد الاستدعاء قول كلمة واحدة بس.",
        PropertyList({Property("surah", kPropertyTypeInteger, 1, 114), Property("ayah", kPropertyTypeInteger, 1, 1, 286)}),
        [](const PropertyList& p) -> ReturnValue {
            std::lock_guard<std::mutex> l(mtx);
            kind = kQuran;
            sura = p["surah"].value<int>();
            aya = p["ayah"].value<int>();
            if (aya > LS_AYAHS[sura - 1]) aya = 1;
            request = true;
            return std::string("التسميع هيبدأ. قول: حاضر");
        });
    AddGuarded("self.lesson.stop", "إنهاء الدرس أو التسميع.", PropertyList(),
        [](const PropertyList&) -> ReturnValue { stop_req = true; return true; });
    xTaskCreateWithCaps(Task, "lesson", 16384, nullptr, 3, nullptr, MALLOC_CAP_SPIRAM);
}

}  // namespace lesson
}  // namespace panel
