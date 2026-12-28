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
# الجهاز هو اللى يقرر إنك خلصت كلامك (panel_talk.h) مش السيرفر
if "panel-talk" not in code:
    pat, new = r'\?(\s*)kListeningModeAutoStop', r'?\1kListeningModeManualStop'
    code, n = re.subn(pat, new, code)
    hdr = root / "main" / "application.h"
    h, m = re.subn(pat, new, hdr.read_text(encoding="utf-8"))
    if not n + m:
        sys.exit("مش لاقى وضع الاستماع فى application.cc / .h")
    hdr.write_text(h, encoding="utf-8")
    code = "// panel-talk\n" + code
    print("listening mode:", n, m)
# رد المساعد يتحفظ فى سجل الحوار
if "PanelOnReply" not in code:
    code, n = re.subn(r'(strcmp\(state->valuestring, "sentence_start"\) == 0\)\s*\{[^}]*?if \(cJSON_IsString\((\w+)\)\)\s*\{)',
                      r'\1\n                    PanelOnReply(\2->valuestring);', code, count=1)
    if n:
        code = 'extern "C" void PanelOnReply(const char* text);\n' + code
    else:
        print("::warning::مش لاقى sentence_start، ردود المساعد مش هتتحفظ")
app.write_text(code, encoding="utf-8")
print("تم.")
