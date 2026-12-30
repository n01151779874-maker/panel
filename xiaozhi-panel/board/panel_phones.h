// تشغيل وإيقاف مايك موبايل معين بالاسم
#pragma once
#include "panel_net.h"
#include "panel_tools.h"

namespace panel {

inline std::string CanonPhone(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c += 32;
    static const char* const map[][2] = {{"انفينيكس", "infinix"}, {"انفنكس", "infinix"}, {"انفنيكس", "infinix"},
        {"انفنس", "infinix"}, {"اوبو", "oppo"}, {"أوبو", "oppo"}, {"سامسونج", "samsung"}, {"شاومي", "xiaomi"},
        {"شاومى", "xiaomi"}, {"ريدمي", "redmi"}, {"ريدمى", "redmi"}, {"فيفو", "vivo"}, {"تكنو", "tecno"},
        {"ريلمي", "realme"}, {"ريلمى", "realme"}, {"هواوي", "huawei"}, {"هواوى", "huawei"}, {"هونر", "honor"}};
    for (auto& m : map) {
        size_t at = s.find(m[0]);
        if (at != std::string::npos) s.replace(at, strlen(m[0]), m[1]);
    }
    return s;
}

inline bool PhoneMatch(const std::string& ask, const std::string& name) {
    std::string q = CanonPhone(ask), n = CanonPhone(name);
    if (q.size() < 2 || n.size() < 2) return false;
    if (q.find(n) != std::string::npos || n.find(q) != std::string::npos) return true;
    for (const char* b : {"infinix", "oppo", "samsung", "xiaomi", "redmi", "vivo", "tecno", "realme", "huawei", "honor"})
        if (q.find(b) != std::string::npos && n.find(b) != std::string::npos) return true;
    return false;
}

inline std::string PhoneMic(const std::string& action, const std::string& ask) {
    std::string out, saved;
    {
        std::lock_guard<std::mutex> l(ring_mtx);
        int64_t now = esp_timer_get_time();
        std::vector<int> live, hit;
        std::vector<std::string> names;
        for (int i = 0; i < kPhones; i++) {
            Phone& p = phones[i];
            if (!p.ring || now - p.seen >= 6000000) continue;
            live.push_back(i);
            names.push_back(p.name[0] ? std::string(p.name) : "Phone-" + std::to_string(p.id));
            if (ask == "all" || PhoneMatch(ask, names.back())) hit.push_back((int)live.size() - 1);
        }
        if (live.empty()) return "مفيش موبايل متوصل دلوقتى";
        std::string list;
        for (size_t k = 0; k < live.size(); k++)
            list += names[k] + (phones[live[k]].on ? " (شغال)\n" : " (مقفول)\n");
        if (action == "list") return list;
        if (action != "on" && action != "off") return "action غير معروف";
        if (hit.empty()) return "مش لاقى الموبايل ده. المتوصلين:\n" + list;
        if (ask != "all" && hit.size() > 1) return "أكتر من موبايل مطابق، حدد الاسم:\n" + list;
        for (int k : hit) {
            Phone& p = phones[live[k]];
            p.on = action == "on";
            p.head = p.count = 0;
            phones_off.erase(std::remove(phones_off.begin(), phones_off.end(), p.id), phones_off.end());
            if (!p.on) phones_off.push_back(p.id);
            out += names[k] + " ";
        }
        for (uint16_t id : phones_off) saved += std::to_string(id) + " ";
    }
    bool ok = false;                            // الكتابة على الكارت بره القفل
    if (FILE* f = fopen(Path("/phones_off.txt").c_str(), "wb")) {
        ok = fwrite(saved.data(), 1, saved.size(), f) == saved.size();
        ok = fclose(f) == 0 && ok;
    }
    return (action == "on" ? "اتشغل مايك " : "اتقفل مايك ") + out + (ok ? "" : "(بس الحفظ على الكارت فشل)");
}

inline void RegisterPhones() {
    AddGuarded("self.mic.phone",
        "مايكات الموبايلات. action: list أو on أو off. name اسم الموبايل أو ماركته (زى oppo أو samsung) أو all للكل.",
        PropertyList({Property("action", kPropertyTypeString), Property("name", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue {
            return PhoneMic(p["action"].value<std::string>(), p["name"].value<std::string>());
        });
}

}  // namespace panel
