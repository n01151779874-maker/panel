# الاستخدام:  python apply.py <مسار xiaozhi-esp32 نضيف v2.6.0>
import re, shutil, sys
from pathlib import Path

if len(sys.argv) != 2:
    sys.exit("python apply.py <xiaozhi-esp32>")
root = Path(sys.argv[1])
dst = root / "main" / "boards" / "bread-compact-wifi"
if not (dst / "compact_wifi_board.cc").exists():
    sys.exit(f"مش لاقى لوحة bread-compact-wifi فى {dst}")
for f in (Path(__file__).parent / "board").iterdir():
    shutil.copy(f, dst / f.name)

def append(path, mark, text):
    s = path.read_text(encoding="utf-8") if path.exists() else ""
    if mark not in s:
        path.write_text(s + "\n" + text, encoding="utf-8")

append(root / "main" / "CMakeLists.txt", "# panel-sd",
       "# panel-sd\nidf_component_optional_requires(PRIVATE fatfs sdmmc esp_driver_sdspi esp_netif mbedtls esp_http_server esp-tls app_update esp_wifi esp_rom esp_timer lwip)\n")
append(root / "sdkconfig.defaults", "# panel-sd",
       "# panel-sd\nCONFIG_MBEDTLS_CERTIFICATE_BUNDLE=y\nCONFIG_FATFS_LFN_HEAP=y\nCONFIG_FATFS_API_ENCODING_UTF_8=y\n")
# مهم: من غير ده تحديث xiaozhi الرسمى ممكن يمسح فيرموير اللوحة
app = root / "main" / "application.cc"
code, n = re.subn(r"if \(([\w>.\-]*)HasNewVersion\(\)\)", r"if (false && \1HasNewVersion())",
                  app.read_text(encoding="utf-8"))
if not n:
    sys.exit("مش قادر أوقف التحديث التلقائى فى application.cc")
# النص اللى اتقال: عشان «رد / اغلق» وقت الرنين
if "PanelOnStt" not in code:
    code, n = re.subn(r'(strcmp\(type->valuestring, "stt"\) == 0\)\s*\{[^}]*?if \(cJSON_IsString\((\w+)\)\)\s*\{)',
                      r'\1\n                PanelOnStt(\2->valuestring);', code, count=1)
    if not n:
        sys.exit("مش لاقى معالج stt فى application.cc")
    code = 'extern "C" void PanelOnStt(const char* text);\n' + code
# بعد تنفيذ أمر: المحادثة تتقفل وتستنى كلمة النداء
if "PanelKeepListening" not in code:
    code, n = re.subn(r'(strcmp\(state->valuestring, "stop"\) == 0[\s\S]{0,600}?)listening_mode_ == kListeningModeManualStop',
                      r'\1(listening_mode_ == kListeningModeManualStop || !PanelKeepListening())', code, count=1)
    if not n:
        sys.exit("مش لاقى نهاية كلام المساعد فى application.cc")
    code = 'extern "C" bool PanelKeepListening();\n' + code
# رد النداء المحلى بدل صفارة popup وبدل رد السيرفر على كلمة النداء
if "PanelLocalWake" not in code:
    code, a = re.subn(r'[\w.\->]*PlaySound\(\s*Lang::Sounds::OGG_POPUP\s*\)', 'PanelLocalWake("")', code)
    code, b = re.subn(r'protocol_->SendWakeWordDetected\(([^;]+?)\);',
                      r'if (!PanelLocalWake(std::string(\1).c_str())) protocol_->SendWakeWordDetected(\1);', code)
    if not b:
        sys.exit("مش لاقى SendWakeWordDetected فى application.cc")
    code = 'extern "C" bool PanelLocalWake(const char* word);\n' + code
    print("wake hooks:", a, b)
# رد المساعد يتحفظ فى سجل الحوار
if "PanelOnReply" not in code:
    code, n = re.subn(r'(strcmp\(state->valuestring, "sentence_start"\) == 0\)\s*\{[^}]*?if \(cJSON_IsString\((\w+)\)\)\s*\{)',
                      r'\1\n                    PanelOnReply(\2->valuestring);', code, count=1)
    if n:
        code = 'extern "C" void PanelOnReply(const char* text);\n' + code
    else:
        print("::warning::مش لاقى sentence_start، ردود المساعد مش هتتحفظ")
# صوت كلمة النداء نفسه ما يروحش للسيرفر (عشان ما يردش عليه)
if "panel-no-wake-audio" not in code:
    code, n = re.subn(r'(PopWakeWordPacket\(\)\)\s*\{)\s*protocol_->SendAudio\(std::move\(packet\)\);',
                      r'\1 /* panel-no-wake-audio */', code)
    print("wake audio:", n)
# كتم صوت تنبيه الخطأ اللى بيتكرر لما مفيش نت
if "panel-mute-error" not in code:
    code, n = re.subn(r'if \(!sound\.empty\(\)\)',
                      'if (!sound.empty() && sound.data() != Lang::Sounds::OGG_EXCLAMATION.data() /* panel-mute-error */)', code)
    if not n:
        print("::warning::مش لاقى Alert، صوت الخطأ ما اتكتمش")
# حساسية كلمة النداء من صفحة الإعدادات
ww = root / "main" / "audio" / "wake_words" / "custom_wake_word.cc"
w = ww.read_text(encoding="utf-8") if ww.is_file() else ""
if "PanelWakeThreshold" not in w:
    w, n = re.subn(r'set_det_threshold\((\s*[\w>.\-]+\s*,\s*)([^;]+?)\);', r'set_det_threshold(\1PanelWakeThreshold(\2));', w)
    if n:
        ww.write_text('extern "C" float PanelWakeThreshold(float def);\n' + w, encoding="utf-8")
    else:
        print("::warning::مش لاقى set_det_threshold، الحساسية من الصفحة مش هتشتغل")
# اسم النداء من صفحة الإعدادات
w = ww.read_text(encoding="utf-8") if ww.is_file() else ""
if "PanelWakeName" not in w:
    lines, a, b = [], 0, 0
    for line in w.split("\n"):
        if not line.lstrip().startswith("#"):        # سطور #if ما تتلمسش
            line, x = re.subn(r'\bCONFIG_CUSTOM_WAKE_WORD_DISPLAY\b', 'PanelWakeName(CONFIG_CUSTOM_WAKE_WORD_DISPLAY)', line)
            line, y = re.subn(r'(?<!PanelWakeName\()\bCONFIG_CUSTOM_WAKE_WORD\b', 'PanelWakeCommand(CONFIG_CUSTOM_WAKE_WORD)', line)
            a, b = a + x, b + y
        lines.append(line)
    w = "\n".join(lines)
    if a and b:
        ww.write_text('extern "C" const char* PanelWakeName(const char* def);\n'
                      'extern "C" const char* PanelWakeCommand(const char* def);\n' + w, encoding="utf-8")
    else:
        print("::warning::مش لاقى كلمة النداء فى custom_wake_word.cc، الاسم من الصفحة مش هيشتغل")
# مكتبة mDNS عشان http://panel.local/
yml = root / "main" / "idf_component.yml"
y = yml.read_text(encoding="utf-8")
if "espressif/mdns" not in y:
    y, n = re.subn(r'^dependencies:\s*\n', 'dependencies:\n  espressif/mdns: "^1.4.0"\n', y, count=1, flags=re.M)
    if not n:
        sys.exit("مش لاقى dependencies فى idf_component.yml")
    yml.write_text(y, encoding="utf-8")
app.write_text(code, encoding="utf-8")
print("تم.")
