// الأشخاص ومعلوماتهم فى /people.json على الكارت
#pragma once
#include <algorithm>
#include <mutex>
#include <string>
#include "panel_tools.h"

namespace panel {

inline std::mutex people_mtx;

// من غير مسافات: "عبد الله" = "عبدالله"
inline std::string PersonKey(const std::string& s) {
    std::string k = Norm(s);
    k.erase(std::remove(k.begin(), k.end(), ' '), k.end());
    return k;
}

// action: 0 حفظ ، 1 قراءة ، 2 أسماء ، 3 مسح
inline std::string People(int action, const std::string& name, const std::string& info) {
    std::lock_guard<std::mutex> l(people_mtx);
    if (!sd_ok) return "الكارت مش شغال";
    cJSON* doc = LoadJson("/people.json");
    struct stat st;
    // ملف موجود ومش مقروء: ما نكتبش فوقه
    if (!doc && stat(Path("/people.json").c_str(), &st) == 0) return "ملف الأشخاص تالف";
    if (!doc) doc = cJSON_CreateObject();
    std::string key = PersonKey(name), out;
    cJSON* found = nullptr;
    cJSON* o;
    cJSON_ArrayForEach(o, doc) {
        if (action == 2) out += std::string(o->string) + "، ";
        else if (!key.empty() && PersonKey(o->string) == key) { found = o; break; }
    }
    if (action == 2) {
        if (out.empty()) out = "مفيش حد متسجل";
    } else if (key.empty()) {
        out = "الاسم ناقص";
    } else if (action == 1) {
        out = found && cJSON_IsString(found) ? found->valuestring : "مش متسجل";
    } else if (action == 3) {
        if (!found) out = "مش متسجل";
        else {
            cJSON_Delete(cJSON_DetachItemViaPointer(doc, found));
            out = SaveJson("/people.json", doc) ? "اتمسح" : "فشل الحفظ";
        }
    } else {
        std::string all = found && cJSON_IsString(found) ? std::string(found->valuestring) + "\n" + info : info;
        if (info.empty()) out = "مفيش معلومة أحفظها";
        else if (all.size() > 1500 || (!found && cJSON_GetArraySize(doc) >= 20)) out = "مفيش مساحة";
        else {
            if (found) cJSON_ReplaceItemInObjectCaseSensitive(doc, std::string(found->string).c_str(), cJSON_CreateString(all.c_str()));
            else cJSON_AddStringToObject(doc, name.c_str(), all.c_str());
            out = SaveJson("/people.json", doc) ? "اتحفظ" : "فشل الحفظ";
        }
    }
    cJSON_Delete(doc);
    return out;
}

inline void RegisterPeople() {
    AddGuarded("self.memory.person_set",
        "حفظ معلومة عن شخص. استخدمها لما حد يقول: افتكر إنى أو إن فلان... . name اسم الشخص. "
        "لو المتكلم مش معروف من الصوت ولا قال اسمه اسأله: اسمك إيه؟ ولا تخمن.",
        PropertyList({Property("name", kPropertyTypeString), Property("info", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue {
            return People(0, p["name"].value<std::string>(), p["info"].value<std::string>());
        });
    AddGuarded("self.memory.person_get",
        "معلومات شخص. لما تعرف اسم المتكلم (من التعرف على الصوت أو قال أنا فلان) هات بياناته ورد على أساسها.",
        PropertyList({Property("name", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue { return People(1, p["name"].value<std::string>(), ""); });
    AddGuarded("self.memory.person_list", "أسماء الأشخاص المتسجلين.", PropertyList(),
        [](const PropertyList&) -> ReturnValue { return People(2, "", ""); });
    AddGuarded("self.memory.person_forget", "مسح شخص وكل معلوماته، بس لو المستخدم طلب ده صراحة.",
        PropertyList({Property("name", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue { std::string key = PersonKey(p["name"].value<std::string>());
            if (cJSON* doc = LoadJson("/voices.json")) {
                cJSON* o;
                cJSON_ArrayForEach(o, doc)
                    if (PersonKey(o->string) == key) {
                        cJSON_Delete(cJSON_DetachItemViaPointer(doc, o));
                        SaveJson("/voices.json", doc);
                        break;
                    }
                cJSON_Delete(doc);
            }
            return People(3, p["name"].value<std::string>(), ""); });
}

}  // namespace panel
