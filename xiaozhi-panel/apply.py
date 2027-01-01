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
# WakeNet Alexa الافتراضى للـ ESP32-S3 + PSRAM. إعداد defaults فقط؛ sdkconfig قديم يظل له الأولوية.
append(root / "sdkconfig.defaults", "# panel-wake-alexa",
       "# panel-wake-alexa\nCONFIG_WAKE_WORD_DISABLED=n\nCONFIG_USE_ESP_WAKE_WORD=n\nCONFIG_USE_AFE_WAKE_WORD=y\nCONFIG_USE_CUSTOM_WAKE_WORD=n\nCONFIG_SR_WN_WN9_ALEXA=y\n")
# Work around a reported v2.6.0 server-hello timeout with server-side AEC enabled.
append(root / "sdkconfig.defaults", "# panel-sockets",
       "# panel-sockets\nCONFIG_LWIP_MAX_SOCKETS=16\n")
append(root / "sdkconfig.defaults", "# panel-server-aec",
       "# panel-server-aec\nCONFIG_USE_SERVER_AEC=n\n")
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
# رد المساعد يتحفظ فى سجل الحوار
if "PanelOnReply" not in code:
    code, n = re.subn(r'(strcmp\(state->valuestring, "sentence_start"\) == 0\)\s*\{[^}]*?if \(cJSON_IsString\((\w+)\)\)\s*\{)',
                      r'\1\n                    PanelOnReply(\2->valuestring);', code, count=1)
    if n:
        code = 'extern "C" void PanelOnReply(const char* text);\n' + code
    else:
        print("::warning::مش لاقى sentence_start، ردود المساعد مش هتتحفظ")
# كتم صوت تنبيه الخطأ اللى بيتكرر لما مفيش نت
if "panel-mute-error" not in code:
    code, n = re.subn(r'if \(!sound\.empty\(\)\)',
                      'if (!sound.empty() && sound.data() != Lang::Sounds::OGG_EXCLAMATION.data() /* panel-mute-error */)', code)
    if not n:
        print("::warning::مش لاقى Alert، صوت الخطأ ما اتكتمش")
# حساسية النداء من صفحة الإعدادات (من غير إعداد محفوظ = الأصل)
hits = 0
for f in (root / "main").rglob("*.cc"):
    if "boards" in f.parts:
        continue
    w = f.read_text(encoding="utf-8")
    if "PanelWakeThreshold" in w:
        hits += 1
        continue
    w, n = re.subn(r'set_det_threshold\(([^,;]+,\s*)([^;]+?)\);', r'set_det_threshold(\1PanelWakeThreshold(\2));', w)
    if n:
        f.write_text('extern "C" float PanelWakeThreshold(float def);\n' + w, encoding="utf-8")
        print("wake threshold:", f)
        hits += n
if not hits:
    sys.exit("مش لاقى set_det_threshold، إعداد الحساسية مش هيشتغل")
# عتبة WakeNet لما النداء شغال من خلال AFE (Alexa)
afe = next((root / "main").rglob("afe_wake_word.cc"), None)
w = afe.read_text(encoding="utf-8") if afe else ""
if w and "PanelWakeNetThreshold" not in w:
    w, n = re.subn(r'((\w+)\s*=\s*(\w+)->create_from_config\([^;]*\);)',
                   r'\1\n    if (PanelWakeNetThreshold() > 0) \3->set_wakenet_threshold(\2, 1, PanelWakeNetThreshold());', w, count=1)
    if n:
        afe.write_text('extern "C" float PanelWakeNetThreshold();\n' + w, encoding="utf-8")
        print("wakenet threshold:", afe)
if not w or "PanelWakeNetThreshold" not in w:
    print("::warning::مش لاقى AFE wake word، عتبة Alexa مش هتشتغل")
# مكتبة mDNS عشان http://panel.local/
yml = root / "main" / "idf_component.yml"
y = yml.read_text(encoding="utf-8")
if "espressif/mdns" not in y:
    y, n = re.subn(r'^dependencies:\s*\n', 'dependencies:\n  espressif/mdns: "^1.4.0"\n', y, count=1, flags=re.M)
    if not n:
        sys.exit("مش لاقى dependencies فى idf_component.yml")
    yml.write_text(y, encoding="utf-8")
# البث يتقفل قبل فتح اتصال المساعد
if "PanelQuietStream" not in code:
    code, n = re.subn(r'protocol_->OpenAudioChannel\(\)', '(PanelQuietStream(), protocol_->OpenAudioChannel())', code)
    if not n:
        sys.exit("مش لاقى OpenAudioChannel فى application.cc")
    code = 'extern "C" void PanelQuietStream();\n' + code
    print("quiet stream hooks:", n)
app.write_text(code, encoding="utf-8")
# مؤقت توفير الطاقة كان بيطفى السماعة كل ثانية أثناء القرآن والراديو
svc = root / "main" / "audio" / "audio_service.cc"
a = svc.read_text(encoding="utf-8")
if "PanelPlaying" not in a:
    a, n = re.subn(r'codec_->EnableOutput\(false\);', 'if (!PanelPlaying()) codec_->EnableOutput(false);', a)
    if not n:
        sys.exit("مش لاقى EnableOutput(false) فى audio_service.cc")
    svc.write_text('extern "C" bool PanelPlaying();\n' + a, encoding="utf-8")
print("تم.")
