#pragma once
#include <vector>
#include <atomic>
#include <functional>
#include <string>
#include <esp_system.h>
#include <esp_timer.h>
#include <esp_wifi.h>
#include <esp_netif.h>
#include "mcp_server.h"
#include "panel_devices.h"
#include "panel_reminders.h"
#include "panel_media.h"
#include "panel_info.h"
#include "panel_extra.h"
#include "panel_rec.h"
#include "panel_more.h"
#include "panel_sched.h"
#include "panel_ai.h"

namespace panel {

// فى وضع الضيف: المعلومات والإيقاف بس
inline std::atomic<bool> cmd_done{false};   // أمر اتنفذ: نقفل المحادثة بعد الرد

// أوامر التنفيذ بس؛ الأسئلة والقوايم والدروس المحادثة بتفضل مفتوحة
inline bool IsCommand(const std::string& n) {
    for (const char* c : {"panel.set_device", "panel.all_off", "media.", "reminder.add", "reminder.stop", "schedule.add",
                          "schedule.delete", "saved.delete", "call.dial", "call.answer", "call.hangup", "call.message",
                          "msg.email", "recording.play", "prayer.alarm", "guest.", "mic.", "note.add", "memory.add",
                          "memory.delete", "list.add", "list.remove", "alias.set", "match.follow"})
        if (n.rfind(std::string("self.") + c, 0) == 0) return true;
    return false;
}

// السيرفر حده 32 أداة: بنجمع أدواتنا فى كام أداة، كل واحدة فيها action و args
struct ToolDef {
    std::string name, desc;
    PropertyList props;
    std::function<ReturnValue(const PropertyList&)> cb;
};
inline std::vector<ToolDef> tool_defs;

inline void AddGuarded(const std::string& name, const std::string& desc, const PropertyList& props,
                       std::function<ReturnValue(const PropertyList&)> cb) {
    bool open = name == "self.media.stop" || name == "self.reminder.stop" || name == "self.clock.now" ||
                name.rfind("self.info.", 0) == 0 || name.rfind("self.guest.", 0) == 0;
    bool command = IsCommand(name);
    tool_defs.push_back({name.substr(5), desc, props, [open, command, cb](const PropertyList& p) -> ReturnValue {
        if (!open && guest_on) return std::string("وضع الضيف شغال، الأمر ده ممنوع");
        ReturnValue result = cb(p);
        if (command) cmd_done = true;
        return result;
    }});
}

inline ReturnValue RunTool(const std::string& action, const std::string& args) {
    for (auto& t : tool_defs) {
        if (t.name != action && "self." + t.name != action) continue;
        PropertyList props = t.props;
        cJSON* j = cJSON_Parse(args.c_str());
        std::string bad;
        for (auto& p : props) {
            cJSON* v = cJSON_GetObjectItem(j, p.name().c_str());
            if (p.type() == kPropertyTypeBoolean && cJSON_IsBool(v)) p.set_value<bool>(cJSON_IsTrue(v));
            else if (p.type() == kPropertyTypeInteger && cJSON_IsNumber(v)) {
                if (p.has_range() && (v->valueint < p.min_value() || v->valueint > p.max_value())) bad = p.name();
                else p.set_value<int>(v->valueint);
            } else if (p.type() == kPropertyTypeString && cJSON_IsString(v)) p.set_value<std::string>(v->valuestring);
            else if (!p.has_default_value()) bad = p.name();
        }
        cJSON_Delete(j);
        if (!bad.empty()) return "القيمة دى ناقصة أو غلط: " + bad;
        return t.cb(props);
    }
    return std::string("مفيش action بالاسم ده");
}

// تتنده مرة واحدة بعد كل التسجيلات
inline void RegisterGroups() {
    struct Group { const char* name; const char* title; const char* prefixes; };
    const Group groups[] = {
        {"self.house.panel", "الأجهزة والمفاتيح ووضع الضيف والمايك، وعنوان IP ورابط صفحة الإعدادات", "panel. alias. log. guest. mic. wake."},
        {"self.house.media", "تشغيل الصوت: قرآن وإذاعة وأصوات وتسجيلات", "media. recording. quran."},
        {"self.house.info", "معلومات: أخبار وطقس وأسعار وبحث وماتشات", "info. match. clock. prayer."},
        {"self.house.plan", "تذكيرات ومواعيد", "reminder. schedule. saved."},
        {"self.house.memory", "ملاحظات وقوايم وذاكرة وسجل الحوار", "note. list. memory. chat. habits"},
        {"self.house.more", "دروس واتصال ورسايل", "lesson. call. msg."},
    };
    for (const Group& g : groups) {
        std::vector<std::string> parts(1);
        std::string prefixes = std::string(" ") + g.prefixes;
        for (auto& t : tool_defs) {
            std::string head = " " + t.name.substr(0, t.name.find('.')) + (t.name.find('.') == std::string::npos ? "" : ".");
            if (prefixes.find(head) == std::string::npos) continue;
            std::string line = "\n- " + t.name + "(";
            for (auto& p : t.props)
                line += p.name() + (p.has_default_value() ? "?" : "") +
                        (p.type() == kPropertyTypeInteger ? ":int," : p.type() == kPropertyTypeBoolean ? ":bool," : ":str,");
            line += "): " + t.desc;
            if (parts.back().size() + line.size() > 5000 && !parts.back().empty()) parts.emplace_back();
            parts.back() += line;
        }
        for (size_t i = 0; i < parts.size(); i++) {
            if (parts[i].empty()) continue;
            std::string name = g.name + (i ? std::to_string(i + 1) : std::string());
            McpServer::GetInstance().AddTool(name,
                std::string(g.title) + ". اختار action من القايمة وابعت قيمه فى args كـ JSON، مثال {\"minutes\":5}." + parts[i],
                PropertyList({Property("action", kPropertyTypeString), Property("args", kPropertyTypeString, std::string("{}"))}),
                [](const PropertyList& p) -> ReturnValue {
                    return RunTool(p["action"].value<std::string>(), p["args"].value<std::string>());
                });
        }
    }
}

inline void RegisterTools() {
    std::string aliases = AliasText();       // قايمة الأدوات ليها حد حجم، فالوصف مختصر
    if (aliases.size() > 1500) aliases.erase(aliases.rfind('\n', 1500) + 1);
    std::string names;
    for (int i = 0; i < kCh; i++) names += std::to_string(i + 1) + "=" + ch_name[i] + "، ";

    AddGuarded("self.panel.ip",
        "عنوان IP للوحة ورابط صفحة الإعدادات. استخدمها لما يسأل: الآى بى كام، أو أدخل الإعدادات إزاى.", PropertyList(),
        [](const PropertyList&) -> ReturnValue {
            esp_netif_ip_info_t ip = {};
            esp_netif_t* n = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
            if (!n || esp_netif_get_ip_info(n, &ip) != ESP_OK || !ip.ip.addr)
                return std::string("اللوحة مش متصلة بالراوتر");
            char b[16];
            esp_ip4addr_ntoa(&ip.ip, b, sizeof(b));
            return std::string("عنوان اللوحة ") + b + "، وصفحة الإعدادات http://" + b +
                   "/ أو http://panel.local/ من نفس الشبكة. انطق العنوان رقم رقم وقول «نقطة» بين الأجزاء.";
        });
    AddGuarded("self.panel.devices", "حالة كل الأجهزة.", PropertyList(),
        [](const PropertyList&) -> ReturnValue {
            std::string s;
            for (int i = 0; i < kCh; i++)
                s += std::to_string(i + 1) + " " + ch_name[i] + (ch_on[i] ? ": شغال\n" : ": مقفول\n");
            return s;
        });
    AddGuarded("self.panel.set_device",
        "تشغيل/فتح (on=true) أو إطفاء/قفل جهاز. after_minutes=0 للتنفيذ حالا، أو عدد دقايق للتأجيل. "
        "الأرقام: " + names,
        PropertyList({Property("channel", kPropertyTypeInteger, 1, kCh),
                      Property("on", kPropertyTypeBoolean),
                      Property("after_minutes", kPropertyTypeInteger, 0, 0, 2880)}),
        [](const PropertyList& p) -> ReturnValue {
            std::lock_guard<std::recursive_mutex> l(dev_mtx);
            int i = p["channel"].value<int>() - 1;
            int m = p["after_minutes"].value<int>();
            off_at[i] = m * 60;
            timer_target[i] = p["on"].value<bool>();
            if (!m) SetCh(i, timer_target[i]);
            return true;
        });
    AddGuarded("self.panel.all_off", "إطفاء وقفل كل الأجهزة.", PropertyList(),
        [](const PropertyList&) -> ReturnValue {
            std::lock_guard<std::recursive_mutex> l(dev_mtx);
            for (int i = 0; i < kCh; i++) { off_at[i] = 0; SetCh(i, false, false); }
            SaveState();
            return true;
        });

    AddGuarded("self.clock.now", "الوقت والتاريخ فى القاهرة. استخدمها قبل أى منبه أو تذكير.",
        PropertyList(), [](const PropertyList&) -> ReturnValue {
            return Now() ? Fmt(Now()) : std::string("الساعة لسه ما اتظبطتش");
        });
    AddGuarded("self.clock.hijri", "التاريخ الهجرى النهارده (ممكن يفرق يوم عن الرؤية الرسمية).",
        PropertyList(), [](const PropertyList&) -> ReturnValue {
            if (!Now()) return std::string("الساعة لسه ما اتظبطتش");
            std::string d = Fmt(Now());      // YYYY-MM-DD HH:MM
            std::string r = HttpGet("https://api.aladhan.com/v1/gToH/" + d.substr(8, 2) + "-" +
                                    d.substr(5, 2) + "-" + d.substr(0, 4), 4000);
            cJSON* j = cJSON_Parse(r.c_str());
            cJSON* h = cJSON_GetObjectItem(cJSON_GetObjectItem(j, "data"), "hijri");
            std::string day = Str(h, "day"), year = Str(h, "year");
            std::string month = Str(cJSON_GetObjectItem(h, "month"), "ar");
            cJSON_Delete(j);
            return day.empty() ? std::string("مش قادر أجيب التاريخ الهجرى") : day + " " + month + " " + year;
        });
    AddGuarded("self.media.sleep_timer",
        "مؤقت النوم: يوقف القرآن أو الإذاعة أو أى صوت بعد عدد دقايق. 0 يلغيه.",
        PropertyList({Property("minutes", kPropertyTypeInteger, 0, 240)}),
        [](const PropertyList& p) -> ReturnValue {
            sleep_left = p["minutes"].value<int>() * 60;
            return true;
        });
    AddGuarded("self.log.set", "تشغيل أو وقف سجل الجمل المسموعة على الكارت.",
        PropertyList({Property("on", kPropertyTypeBoolean)}),
        [](const PropertyList& p) -> ReturnValue { return SetLog(p["on"].value<bool>()); });
    AddGuarded("self.alias.set",
        "اختصار أوامر: لما المستخدم يقول phrase اعمل meaning. meaning فاضى للمسح. "
        "ينفع كمان لتصحيح كلمة بتتسمع غلط. قبل أى اختصار بيفتح باب أو سخان خد موافقة. "
        "الاختصارات المحفوظة، طبقها لما تسمعها:\n" + aliases,
        PropertyList({Property("phrase", kPropertyTypeString), Property("meaning", kPropertyTypeString, std::string(""))}),
        [](const PropertyList& p) -> ReturnValue {
            return SetAlias(p["phrase"].value<std::string>(), p["meaning"].value<std::string>());
        });
    AddGuarded("self.alias.list", "الاختصارات المحفوظة. ناديها لو المستخدم قال جملة شكلها اختصار.",
        PropertyList(), [](const PropertyList&) -> ReturnValue { return AliasText(); });
    AddGuarded("self.info.think",
        "وضع التفكير: لما المستخدم يقول فكر وابحث أو فكر كويس أو فكر بعمق. "
        "query = سؤاله بعد إعادة صياغته كجملة بحث قصيرة، query2 = زاوية تانية للتأكد أو فاضى. "
        "بعدها قارن النتايج ورد رد مرتب وقول لو المصادر مختلفة.",
        PropertyList({Property("query", kPropertyTypeString), Property("query2", kPropertyTypeString, std::string(""))}),
        [](const PropertyList& p) -> ReturnValue {
            std::string out = WebSearch(p["query"].value<std::string>());
            std::string q2 = p["query2"].value<std::string>();
            if (!q2.empty()) out += "\n---\n" + WebSearch(q2);
            return out;
        });
    AddGuarded("self.panel.status", "حالة اللوحة: مدة التشغيل، الواى فاى، الكارت، الذاكرة.",
        PropertyList(), [](const PropertyList&) -> ReturnValue {
            int64_t up = esp_timer_get_time() / 60000000;
            wifi_ap_record_t ap = {};
            std::string wifi = esp_wifi_sta_get_ap_info(&ap) == ESP_OK
                ? std::to_string(ap.rssi) + " dBm" : std::string("مش متصل");
            return "شغالة من " + std::to_string(up / 60) + " ساعة و " + std::to_string(up % 60) +
                   " دقيقة. إشارة الواى فاى: " + wifi + ". الكارت: " + (sd_ok ? "سليم" : "فيه مشكلة") +
                   ". الذاكرة الفاضية: " + std::to_string(esp_get_free_heap_size() / 1024) + " KB";
        });
    AddGuarded("self.reminder.add",
        "منبه أو تذكير. datetime بتوقيت القاهرة بصيغة YYYY-MM-DD HH:MM. "
        "لو قال فكرنى أو ذكرنى: alarm=false. لو قال اضبط المنبه: alarm=true. بعد مدة: هات الوقت من clock.now. repeat_hours: 0 مرة واحدة، 12 للدوا كل 12 ساعة، 24 يوميا. "
        "days: مدة التكرار بالأيام (مثلا دوا لمدة 7 أيام)، 0 لحد ما يتمسح.",
        PropertyList({Property("text", kPropertyTypeString),
                      Property("datetime", kPropertyTypeString),
                      Property("alarm", kPropertyTypeBoolean, false),
                      Property("repeat_hours", kPropertyTypeInteger, 0, 0, 744),
                      Property("days", kPropertyTypeInteger, 0, 0, 365)}),
        [](const PropertyList& p) -> ReturnValue {
            struct tm tm = {};
            if (sscanf(p["datetime"].value<std::string>().c_str(), "%d-%d-%d %d:%d",
                       &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour, &tm.tm_min) != 5)
                return std::string("فشل: صيغة الوقت غلط");
            tm.tm_year -= 1900; tm.tm_mon -= 1; tm.tm_isdst = -1;
            int64_t due = mktime(&tm);
            if (!Now() || due <= Now()) return std::string("فشل: الساعة مش مظبوطة أو الميعاد فات");
            bool alarm = p["alarm"].value<bool>();
            {   // "فكرنى" = تذكير بالكلام حتى لو الموديل اختار منبه
                std::lock_guard<std::mutex> l(user_stt_mtx);
                std::string said = Norm(last_user_stt);
                for (const char* w : {"فكرني", "ذكرني", "فكريني"})
                    if (said.find(w) != std::string::npos) alarm = false;
            }
            int id = AddItem(0, due, p["text"].value<std::string>(), alarm,
                             p["repeat_hours"].value<int>() * 3600, p["days"].value<int>());
            return id ? "اتحفظ برقم " + std::to_string(id) : std::string("فشل الحفظ على الكارت");
        });
    AddGuarded("self.reminder.list", "كل المنبهات والتذكيرات.", PropertyList(),
        [](const PropertyList&) -> ReturnValue { return ListItems(0); });
    AddGuarded("self.reminder.stop", "إيقاف رنين المنبه الحالى.", PropertyList(),
        [](const PropertyList&) -> ReturnValue {
            ring_left = 0;
            if (playing_alarm) Stop();
            return true;
        });
    AddGuarded("self.saved.delete", "مسح منبه أو تذكير أو ملاحظة برقمه.",
        PropertyList({Property("id", kPropertyTypeInteger, 1, 65535)}),
        [](const PropertyList& p) -> ReturnValue { return Delete(p["id"].value<int>()); });

    AddGuarded("self.note.add", "حفظ ملاحظة.",
        PropertyList({Property("title", kPropertyTypeString), Property("body", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue {
            std::string body = p["body"].value<std::string>();
            if (body.size() > 6000) return std::string("فشل: الملاحظة طويلة");
            std::lock_guard<std::recursive_mutex> l(rem_mtx);
            mkdir(Path("/rec").c_str(), 0775);
            int id = AddItem(2, 0, p["title"].value<std::string>(), false, 0);
            if (!id) return std::string("فشل الحفظ");
            if (!WriteText("/rec/n" + std::to_string(id) + ".txt", body)) {
                Delete(id);
                return std::string("فشل الحفظ");
            }
            return "اتحفظت برقم " + std::to_string(id);
        });
    AddGuarded("self.note.list", "عناوين الملاحظات.", PropertyList(),
        [](const PropertyList&) -> ReturnValue { return ListItems(2); });
    AddGuarded("self.note.read", "قراءة ملاحظة برقمها.",
        PropertyList({Property("id", kPropertyTypeInteger, 1, 65535)}),
        [](const PropertyList& p) -> ReturnValue {
            std::string s = ReadText("/rec/n" + std::to_string(p["id"].value<int>()) + ".txt", 6000);
            return s.empty() ? std::string("مش لاقيها") : s;
        });
    AddGuarded("self.media.quran",
        "تشغيل سورة قرآن مسجلة بصوت قارئ، وليس إذاعة مباشرة. لو المستخدم قال عايز يسمع قرآن ولم يحدد السورة، "
        "اسأله أولاً بالنص: (تحب تسمع سورة إيه؟). بعد ما يذكر السورة، لو لم يذكر القارئ اسأله: "
        "(تحب تسمعها بصوت الشيخ مين؟). لا تستدع الأداة إلا بعد معرفة السورة والقارئ، ولا تخمن أيًّا منهما. "
        "بعدها حوّل اسم السورة لرقمها من 1 إلى 114، وreciter جزء واضح من اسم القارئ بالعربي. "
        "لو قال إذاعة القرآن الكريم أو طلب راديو من غير تحديد محطة، استخدم media.quran_radio ولا تسأله عن سورة أو قارئ. "
        "لا تبدأ أي إذاعة ولا تفترض القاهرة أو غيرها من نفسك؛ اطلب اختيار البلد أولاً.",
        PropertyList({Property("reciter", kPropertyTypeString), Property("surah", kPropertyTypeInteger, 1, 114)}),
        [](const PropertyList& p) -> ReturnValue {
            return PlayQuran(p["reciter"].value<std::string>(), p["surah"].value<int>());
        });
    AddGuarded("self.media.quran_radio",
        "إذاعة القرآن الكريم مباشرة. إذا طلب المستخدم راديو أو إذاعة القرآن من غير أن يختار بلداً في كلامه الحالي، "
        "اسأله حرفيًا: (تحب تسمع إذاعة القرآن الكريم من القاهرة ولا السعودية ولا الجزائر؟). انتظر إجابته ولا تختر بلداً من نفسك. "
        "لا تستدع الأداة للتشغيل إلا إذا ذكر المستخدم في آخر جملة بلداً واحداً بوضوح؛ لو ذكر أكثر من بلد أو لم يذكر أيّاً منها، "
        "اسأله من جديد. country يجب أن يطابق البلد الذي قاله المستخدم. لا تستخدمها لقراءة سورة بصوت قارئ.",
        PropertyList({Property("country", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue {
            std::string country = p["country"].value<std::string>();
            if (!RadioCountryWasExplicit(country))
                return std::string("لم يحدد المستخدم بلداً واحداً في آخر جملة. اسأله: تحب تسمع إذاعة القرآن الكريم من القاهرة ولا السعودية ولا الجزائر؟ ولا تشغل أي محطة الآن.");
            return PlayRadio(country);
        });
    AddGuarded("self.media.shaarawy",
        "تفسير الشعراوى. surah رقم السورة، ayah رقم الآية أو 0، part رقم الحلقة اللى اختارها المستخدم، وسيبه 0 لو ما اختارش.",
        PropertyList({Property("surah", kPropertyTypeInteger, 1, 114),
                      Property("ayah", kPropertyTypeInteger, 0, 0, 286),
                      Property("part", kPropertyTypeInteger, 0, 0, 400)}),
        [](const PropertyList& p) -> ReturnValue {
            return Shaarawy(p["surah"].value<int>(), p["ayah"].value<int>(), p["part"].value<int>());
        });
    AddGuarded("self.media.shaarawy_next", "حلقة الشعراوى التالية.", PropertyList(),
        [](const PropertyList&) -> ReturnValue { return ShaarawyNext(); });
    AddGuarded("self.media.animal_sound",
        "شغّل فوراً الصوت الحقيقي لحيوان أو طائر عند طلب المستخدم سماعه أو قوله (مثل: عايز أسمع صوت الأسد، اسمعني صوت القطة، شغّل صوت العصفور). "
        "يشمل ذلك خصوصاً: القرد والغوريلا والبقرة والجاموسة والضفدع والبومة والصقر والنسر والحمار والذئب أو الديب والنمر والفهد والدب والحوت والدولفين والديك والفرخة والطاووس والنعام والحمام واليمام والبطريق والبجعة والعصفور والببغاء. "
        "animal = اسم الحيوان فقط بالعربية. يستخدم رابطاً سحابياً مناسباً إن توفر، وإلا يشغّل تسجيل بطاقة SD للحيوان؛ لا تكتفِ بوصف الصوت ولا تقلّده بالكلام.",
        PropertyList({Property("animal", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue { return PlayAnimalSound(p["animal"].value<std::string>()); });
    AddGuarded("self.media.stop", "إيقاف أى صوت شغال. استدعيها لما يقول: وقف، خلاص، كفاية، اسكت، بس، أو أى معنى إيقاف.", PropertyList(),
        [](const PropertyList&) -> ReturnValue { Stop(); return true; });

    AddGuarded("self.recording.list", "تسجيلاتك الصوتية المحفوظة.", PropertyList(),
        [](const PropertyList&) -> ReturnValue { return ListItems(1); });
    AddGuarded("self.recording.play", "تشغيل تسجيل صوتى برقمه.",
        PropertyList({Property("id", kPropertyTypeInteger, 1, 65535)}),
        [](const PropertyList& p) -> ReturnValue {
            Play("/rec/m" + std::to_string(p["id"].value<int>()) + ".wav");
            return true;
        });

    AddGuarded("self.prayer.times", "مواقيت الصلاة بالقاهرة. days=0 النهارده، 1 بكرة.",
        PropertyList({Property("days", kPropertyTypeInteger, 0, 0, 30)}),
        [](const PropertyList& p) -> ReturnValue {
            if (!Now()) return std::string("الساعة لسه ما اتظبطتش");
            const char* n[6] = {"الفجر", "الشروق", "الظهر", "العصر", "المغرب", "العشاء"};
            std::string s;
            for (int w = 0; w < 6; w++) s += std::string(n[w]) + " " + Fmt(PrayerEpoch(p["days"].value<int>(), w)) + "\n";
            return s;
        });
    AddGuarded("self.prayer.alarm",
        "منبه مربوط بصلاة. prayer: 0 فجر، 1 شروق، 2 ظهر، 3 عصر، 4 مغرب، 5 عشاء. "
        "offset_minutes سالب = قبل الصلاة. بيتظبط لأقرب ميعاد جاى.",
        PropertyList({Property("prayer", kPropertyTypeInteger, 0, 5),
                      Property("offset_minutes", kPropertyTypeInteger, 0, -180, 180)}),
        [](const PropertyList& p) -> ReturnValue {
            if (!Now()) return std::string("الساعة لسه ما اتظبطتش");
            for (int d = 0; d < 3; d++) {
                int64_t due = PrayerEpoch(d, p["prayer"].value<int>()) + p["offset_minutes"].value<int>() * 60;
                if (due <= Now()) continue;
                return AddItem(0, due, "منبه الصلاة", true, 0) ? "المنبه " + Fmt(due) : std::string("فشل الحفظ");
            }
            return std::string("فشل");
        });

    AddGuarded("self.info.weather",
        "طقس مدينة الشروق النهارده (JSON). انطق الحرارة والرياح وانصح بلبس مناسب.", PropertyList(),
        [](const PropertyList&) -> ReturnValue { return Weather(); });
    AddGuarded("self.info.news",
        "عناوين أخبار. اقرأ للمستخدم من 5 لـ 10 عناوين كاملة واحد واحد من غير ما تلخصها أو تختصرها. لأخبار سياسية أو اقتصادية أو رياضية من كذا مصدر استخدم mix_politics أو mix_economy أو mix_sports واذكر اسم المصدر. "
        "مصدر واحد: skynews أو france24 أو rt. وكمان section: urgent, accidents, governorates, sports, economy (اليوم السابع) أو bbc أو aljazeera أو culture (ثقافة) أو aj_sports (رياضة الجزيرة) أو aj_egypt (الجزيرة عن مصر). "
        "from=0 وبعدين 10 لو المستخدم قال كمل.",
        PropertyList({Property("section", kPropertyTypeString), Property("from", kPropertyTypeInteger, 0, 0, 90)}),
        [](const PropertyList& p) -> ReturnValue {
            return News(p["section"].value<std::string>(), p["from"].value<int>());
        });

    AddGuarded("self.info.matches",
        "ماتشات ونتايج الكورة. league: egy.1 المصرى، eng.1 الإنجليزى، esp.1 الإسبانى، ita.1 الإيطالى، "
        "ksa.1 السعودى، uefa.champions، caf.champions. date بصيغة YYYYMMDD أو فاضى للحالى. المواعيد UTC حولها للقاهرة.",
        PropertyList({Property("league", kPropertyTypeString), Property("date", kPropertyTypeString, std::string(""))}),
        [](const PropertyList& p) -> ReturnValue {
            return Matches(p["league"].value<std::string>(), p["date"].value<std::string>());
        });
    AddGuarded("self.info.search", "بحث على الويب عن معلومة حديثة.",
        PropertyList({Property("query", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue { return WebSearch(p["query"].value<std::string>()); });
    AddGuarded("self.info.earthquakes", "الزلازل القريبة من الشروق خلال آخر 24 ساعة.", PropertyList(),
        [](const PropertyList&) -> ReturnValue {
            std::string s = Quakes("2.5_day.geojson", nullptr);
            return s.empty() ? std::string("مش قادر أجيب البيانات") : s;
        });
    AddGuarded("self.guest.on", "تشغيل وضع الضيف فوراً من غير ما تطلب باسورد. password سيبه فاضى إلا لو المستخدم قال باسورد جديد بنفسه.",
        PropertyList({Property("password", kPropertyTypeString, std::string(""))}),
        [](const PropertyList& p) -> ReturnValue { return GuestOn(p["password"].value<std::string>()); });
    AddGuarded("self.guest.off",
        "إلغاء وضع الضيف. لازم المستخدم يقول الباسورد بنفسه: لو ما قالوش اسأله عنه، وما تخمنوش أبداً.",
        PropertyList({Property("password", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue { return GuestOff(p["password"].value<std::string>()); });

    AddGuarded("self.recording.start", "تسجيل رسالة صوتية جديدة بمايك اللوحة.",
        PropertyList({Property("title", kPropertyTypeString), Property("seconds", kPropertyTypeInteger, 20, 3, 60)}),
        [](const PropertyList& p) -> ReturnValue {
            return RecStart(p["title"].value<std::string>(), p["seconds"].value<int>());
        });
    AddGuarded("self.quran.ayah",
        "آية واحدة بصوت الحصرى للتحفيظ. شغلها وسيب المستخدم يردد، وكررها أو انتقل للى بعدها لما يطلب.",
        PropertyList({Property("surah", kPropertyTypeInteger, 1, 114), Property("ayah", kPropertyTypeInteger, 1, 286)}),
        [](const PropertyList& p) -> ReturnValue {
            char u[80];
            snprintf(u, sizeof(u), "https://everyayah.com/data/Husary_128kbps/%03d%03d.mp3",
                     p["surah"].value<int>(), p["ayah"].value<int>());
            Play(u, false, kQuran);
            return true;
        });

    AddGuarded("self.info.prices", "سعر الدولار والريال واليورو وجرام الذهب بالجنيه المصرى.", PropertyList(),
        [](const PropertyList&) -> ReturnValue { return Prices(); });
    AddGuarded("self.info.wikipedia", "ملخص من ويكيبيديا العربية.",
        PropertyList({Property("query", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue { return Wikipedia(p["query"].value<std::string>()); });
    AddGuarded("self.memory.add", "احفظ معلومة دائمة لما المستخدم يقول: افتكر أو احفظ إن ...",
        PropertyList({Property("text", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue {
            return AddItem(3, 0, p["text"].value<std::string>(), false, 0) ? std::string("اتحفظت")
                                                                           : std::string("الحفظ فشل أو الذاكرة اتملت");
        });
    AddGuarded("self.memory.list", "المعلومات المحفوظة. نادها لما المستخدم يسأل عن حاجة قالها قبل كده.", PropertyList(),
        [](const PropertyList&) -> ReturnValue { return ListItems(3); });
    AddGuarded("self.memory.delete", "مسح معلومة محفوظة برقمها من القايمة.",
        PropertyList({Property("id", kPropertyTypeInteger)}),
        [](const PropertyList& p) -> ReturnValue {
            return Delete(p["id"].value<int>()) ? std::string("اتمسحت") : std::string("مش لاقيها");
        });
    AddGuarded("self.schedule.add",
        "جدولة دائمة على الكارت. استخدمها لأى حاجة فى ساعة معينة أو كل يوم أو قبل/بعد الصلاة كل يوم. "
        "action: on أو off (target = رقم الجهاز)، ring منبه بصوت المنبه (text = سببه)، remind تذكير بيتقال بالصوت (لما يقول فكرنى أو ذكرنى، text = التذكير)، "
        "recording تشغيل تسجيل (target = رقمه)، radio إذاعة قرآن (text = البلد). "
        "hour و minute بتوقيت القاهرة، أو prayer (0 فجر، 1 شروق، 2 ظهر، 3 عصر، 4 مغرب، 5 عشاء) مع "
        "offset_minutes (سالب = قبلها). date = YYYY-MM-DD أو فاضى. days: 1 مرة واحدة، 0 كل يوم، N لمدة N يوم. "
        "weekdays لأيام معينة (كل جمعة، من الأحد للخميس): مجموع الأحد=1 الاثنين=2 الثلاثاء=4 الأربعاء=8 الخميس=16 الجمعة=32 السبت=64، "
        "ومعاها days=0. لو مش محتاجها 0. "
        "فتح الأبواب أو تشغيل السخان المجدول لازم موافقة صريحة. الأجهزة: " + names,
        PropertyList({Property("action", kPropertyTypeString),
                      Property("target", kPropertyTypeInteger, 0, 0, 65535),
                      Property("text", kPropertyTypeString, std::string("")),
                      Property("hour", kPropertyTypeInteger, -1, -1, 23),
                      Property("minute", kPropertyTypeInteger, 0, 0, 59),
                      Property("prayer", kPropertyTypeInteger, -1, -1, 5),
                      Property("offset_minutes", kPropertyTypeInteger, 0, -180, 180),
                      Property("date", kPropertyTypeString, std::string("")),
                      Property("days", kPropertyTypeInteger, 1, 0, 365),
                      Property("weekdays", kPropertyTypeInteger, 0, 0, 127)}),
        [](const PropertyList& p) -> ReturnValue {
            std::string a = p["action"].value<std::string>(), text = p["text"].value<std::string>();
            int t = p["target"].value<int>();
            if (a == "on" || a == "off") {
                if (t < 1 || t > kCh) return std::string("رقم الجهاز غلط");
                t--;
            } else if (a == "recording") {
                a = "rec";
                text = ItemTitle(t);
                if (text.empty()) return std::string("مفيش تسجيل بالرقم ده");
            } else if (a != "ring" && a != "remind" && a != "radio") {
                return std::string("action غلط");
            }
            return SchedAdd(a, t, text, p["hour"].value<int>(), p["minute"].value<int>(),
                            p["prayer"].value<int>(), p["offset_minutes"].value<int>(),
                            p["date"].value<std::string>(), p["days"].value<int>(),
                            p["weekdays"].value<int>());
        });
    AddGuarded("self.schedule.list", "كل المواعيد المجدولة.", PropertyList(),
        [](const PropertyList&) -> ReturnValue { return SchedList(); });
    AddGuarded("self.schedule.delete", "إلغاء موعد مجدول برقمه من self.schedule.list.",
        PropertyList({Property("id", kPropertyTypeInteger, 1, 65535)}),
        [](const PropertyList& p) -> ReturnValue { return SchedDelete(p["id"].value<int>()); });
    AddGuarded("self.saved.delete_after",
        "مسح ملاحظة أو تسجيل أو معلومة تلقائيا بعد عدد أيام. بعد ما تحفظ رسالة أو ملاحظة اسأل: دائمة ولا لمدة؟",
        PropertyList({Property("id", kPropertyTypeInteger, 1, 65535),
                      Property("days", kPropertyTypeInteger, 1, 365)}),
        [](const PropertyList& p) -> ReturnValue {
            int id = p["id"].value<int>();
            std::string title = ItemTitle(id);
            if (title.empty() || !Now()) return std::string("فشل: الرقم غلط أو الساعة مش مظبوطة");
            time_t t = Now() + p["days"].value<int>() * 86400;
            struct tm tm;
            localtime_r(&t, &tm);
            return SchedAdd("delete", id, title, tm.tm_hour, tm.tm_min, -1, 0,
                            Fmt(t).substr(0, 10), 1);
        });
    AddGuarded("self.list.add", "إضافة حاجة لقايمة (مشتريات، مهام، ...).",
        PropertyList({Property("list", kPropertyTypeString), Property("item", kPropertyTypeString)}),
        [](const PropertyList& p) -> ReturnValue {
            return ListOp(1, p["list"].value<std::string>(), p["item"].value<std::string>());
        });
    AddGuarded("self.list.show", "عرض قايمة، أو كل القوايم لو list فاضى.",
        PropertyList({Property("list", kPropertyTypeString, std::string(""))}),
        [](const PropertyList& p) -> ReturnValue { return ListOp(0, p["list"].value<std::string>(), ""); });
    AddGuarded("self.list.remove", "مسح حاجة من قايمة، أو القايمة كلها لو item فاضى (بعد موافقة المستخدم).",
        PropertyList({Property("list", kPropertyTypeString), Property("item", kPropertyTypeString, std::string(""))}),
        [](const PropertyList& p) -> ReturnValue {
            return ListOp(2, p["list"].value<std::string>(), p["item"].value<std::string>());
        });
}

}  // namespace panel
