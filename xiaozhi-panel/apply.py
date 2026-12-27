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
# بعد ما المساعد يخلص كلامه يسكت ويستنى النداء (إلا وقت الدروس)
if "PanelKeepListening" not in code:
    code, n = re.subn(r'(strcmp\(state->valuestring, "stop"\) == 0[\s\S]{0,600}?)listening_mode_ == kListeningModeManualStop',
                      r'\1(listening_mode_ == kListeningModeManualStop || !PanelKeepListening())', code, count=1)
    if not n:
        sys.exit("مش لاقى نهاية كلام المساعد فى application.cc")
    code = 'extern "C" bool PanelKeepListening();\n' + code
app.write_text(code, encoding="utf-8")
print("تم.")
