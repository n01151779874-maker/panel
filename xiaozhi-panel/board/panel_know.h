// ملفات معرفة المساعد: TXT / CSV / MD فى /knowledge على الكارت
#pragma once
#include <algorithm>
#include <dirent.h>
#include <sys/stat.h>
#include "panel_sip.h"
#include "panel_tools.h"

namespace panel {

// أول 64KB من كل ملف (24 ملف بالكتير)، وأحسن 5 سطور فيها كلمات السؤال
inline std::string SearchKnowledge(const std::string& query) {
    std::vector<std::string> words;
    std::string w;
    for (char c : sip::Norm(query) + " ") {
        if (c != ' ') { w += c; continue; }
        if (w.size() >= 4) words.push_back(w);      // حرفين عربى أو 4 لاتينى
        w.clear();
    }
    if (words.empty()) return "اكتب كلمة للبحث";
    std::string dir = Path("/knowledge");
    DIR* d = opendir(dir.c_str());
    if (!d) return "مفيش ملفات معرفة على الكارت";
    std::vector<std::pair<int, std::string>> best;
    int files = 0;
    while (dirent* e = readdir(d)) {
        std::string name = e->d_name, low = sip::Norm(name);
        auto ends = [&low](const char* x) { size_t n = strlen(x); return low.size() > n && low.compare(low.size() - n, n, x) == 0; };
        if (!ends(".txt") && !ends(".csv") && !ends(".md")) continue;
        if (++files > 24) break;
        FILE* f = fopen((dir + "/" + name).c_str(), "rb");
        if (!f) continue;
        char buf[512];
        std::string header;
        size_t read = 0;
        while (read < 65536 && fgets(buf, sizeof(buf), f)) {
            std::string line = buf;
            read += line.size();
            while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) line.pop_back();
            bool first = ends(".csv") && header.empty();
            if (first) header = line;
            std::string n = sip::Norm(line);
            int score = 0;
            for (auto& k : words) score += n.find(k) != std::string::npos;
            if (!score || first) continue;
            std::string hit = name + ": " + (header.empty() ? "" : "[" + header + "] ") + line;
            best.push_back({score, hit});
            std::stable_sort(best.begin(), best.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
            if (best.size() > 5) best.pop_back();
        }
        fclose(f);
    }
    closedir(d);
    std::string out;
    for (auto& b : best) out += b.second + "\n";
    return out.empty() ? std::string("مفيش نتيجة فى ملفات المعرفة") : out;
}

// قواعد الرد الصحى: معلومة مفيدة بدل الرفض، مع حدود الأمان
static const char* const HEALTH_GUIDE =
    "رد بالعربى المصرى بمعلومات عملية ومباشرة: الأسباب المحتملة، العلاج فى البيت، "
    "الأدوية الشائعة للحالة (المادة الفعالة واستخدامها)، وأهم موانعها. ما ترفضش الكلام عن الأدوية. "
    "للأدوية من غير روشتة اذكر جرعة الكبار المعتادة المكتوبة فى النشرة. أدوية الروشتة زى المضاد الحيوى اشرحها "
    "من غير ما تحدد جرعة. للأطفال والحامل والمرضعة وأمراض الكلى أو الكبد أو القلب واللى بياخد أدوية تانية: "
    "اسأل عن السن والوزن والحالة وقول يتأكد من الصيدلى. لو فيه علامة خطر (ألم صدر، ضيق نفس، إغماء، نزيف، "
    "ضعف مفاجئ فى ناحية) قول يتصل بالإسعاف 123 فورا. وضح مرة واحدة باختصار إنه مش تشخيص.";

inline void RegisterKnowledge() {
    AddGuarded("self.info.health",
        "استخدمها لأى سؤال عن مرض أو عرض أو علاج أو دوا قبل ما ترد. بترجع طريقة الرد المطلوبة.",
        PropertyList({Property("question", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue {
            return std::string(HEALTH_GUIDE) + " السؤال: " + p["question"].value<std::string>();
        });
    mkdir(Path("/knowledge").c_str(), 0775);
    AddGuarded("self.note.search_files",
        "ابحث فى ملفات المستخدم المرفوعة (معرفة المساعد) لما يسأل عن معلومة خاصة بيه. query كلمات البحث.",
        PropertyList({Property("query", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue { return SearchKnowledge(p["query"].value<std::string>()); });
}

}  // namespace panel
