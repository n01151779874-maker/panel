// التحكم فى مستويات الصوت بالكلام
#pragma once
#include <string>
#include "panel_tools.h"
#include "panel_audio.h"
#include "panel_player.h"

namespace panel {

inline void RegisterVolume() {
    AddGuarded("self.media.volume",
        "مستويات الصوت المنفصلة. target: general (العام) أو chat (صوت المساعد) أو quran أو radio أو shaarawy "
        "أو sounds (أصوات وتسجيلات) أو call (المكالمات) أو alarm (المنبه) أو current (آخر حاجة اتشغلت) أو all (اعرض الكل). "
        "level من 0 لـ 100 لو المستخدم قال رقم، وإلا change (علّى = 15، وطّى = -15). من غيرهم بيرجع المستوى.",
        PropertyList({Property("target", kPropertyTypeString),
                      Property("level", kPropertyTypeInteger, -1, -1, 100),
                      Property("change", kPropertyTypeInteger, 0, -100, 100)}),
        [](const PropertyList& p) -> ReturnValue {
            std::string t = p["target"].value<std::string>();
            int level = p["level"].value<int>(), change = p["change"].value<int>();
            auto codec = Board::GetInstance().GetAudioCodec();
            if (t == "current")
                t = play_kind == kQuran ? "quran" : play_kind == kRadio ? "radio"
                  : play_kind == kShaarawy ? "shaarawy" : "sounds";
            std::atomic<int>* v = t == "chat" ? &vol_chat : t == "quran" ? &vol_quran : t == "radio" ? &vol_radio
                : t == "shaarawy" ? &vol_shaarawy : t == "sounds" ? &vol_media : t == "call" ? &vol_call
                : t == "alarm" ? &vol_alarm : nullptr;
            if (t != "all" && t != "general" && !v) return std::string("مفيش نوع صوت بالاسم ده");
            if (t != "all" && (level >= 0 || change)) {
                int low = t == "chat" || t == "call" || t == "alarm" ? 10 : 0;
                int now = v ? (int)*v : codec->output_volume();
                int n = level >= 0 ? level : now + change;
                n = n < low ? low : n > 100 ? 100 : n;
                if (v) {
                    *v = n;
                    cJSON* a = AudioJson();
                    SaveJson("/audio.json", a);
                    cJSON_Delete(a);
                } else {
                    Application::GetInstance().Schedule([n]() { Board::GetInstance().GetAudioCodec()->SetOutputVolume(n); });
                }
            }
            // الإذاعة اللى وقفت عشان تسمعك ترجع تانى
            std::string back;
            {
                std::lock_guard<std::mutex> l(play_mtx);
                if (!cut_radio.empty() && esp_timer_get_time() - cut_at < 40000000) back = cut_radio;
            }
            if (!back.empty()) Play(back, false, kRadio);
            auto s = [](int x) { return std::to_string(x) + "٪"; };
            if (v) return t + " = " + s(*v);
            if (t == "general" && (level >= 0 || change))
                return std::string("اتغير الصوت العام");
            return "العام " + s(codec->output_volume()) + "، المساعد " + s(vol_chat) + "، القرآن " + s(vol_quran) +
                   "، الإذاعة " + s(vol_radio) + "، الشعراوى " + s(vol_shaarawy) + "، الأصوات " + s(vol_media) +
                   "، المكالمات " + s(vol_call) + "، المنبه " + s(vol_alarm);
        });
}

}  // namespace panel
