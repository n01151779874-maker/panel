# بيحط عنوان صفحة الإعدادات جوه صفحة ربط الواى فاى اللى بتفتح تلقائى
# يتشغل من جوه xiaozhi-esp32 بعد idf.py set-target
import shutil, sys
from pathlib import Path

src = Path("managed_components/78__esp-wifi-connect")
dst = Path("components/78__esp-wifi-connect")     # النسخة المحلية بتاخد مكان المنزلة
if not src.is_dir():
    sys.exit("مش لاقى esp-wifi-connect")
if not dst.exists():
    shutil.copytree(src, dst, ignore=shutil.ignore_patterns(".component_hash", "CHECKSUMS.json"))

frame = ('<div id="panel-url" dir="rtl" style="margin:8px;padding:12px;border-radius:12px;background:#2563eb;color:#fff;text-align:center">'
         'بعد الربط افتح صفحة الإعدادات: <b dir="ltr">http://panel.local/</b></div>')
done = 0
for page in dst.rglob("*.html"):
    if "done" in page.name:
        continue
    s = page.read_text(encoding="utf-8")
    a = s.find("<body")
    if a < 0:
        continue
    b = s.index(">", a) + 1
    if "panel-url" not in s:
        page.write_text(s[:b] + frame + s[b:], encoding="utf-8")
    done += 1
    print("portal:", page)
if not done:
    sys.exit("مش لاقى صفحة الواى فاى: " + ", ".join(str(p) for p in dst.rglob("*.htm*")))
