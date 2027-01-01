# يفحص كل روابط الأصوات اللى فى panel_more.h ويطبع الشغال والبايظ
import re, sys, urllib.request
from pathlib import Path

src = (Path(__file__).parent / "board" / "panel_more.h").read_text(encoding="utf-8")
base = re.search(r'#define SW\(f\) "([^"]+)"', src).group(1)
items = []
for title, sw, url in re.findall(r'\{"[^"]*", "([^"]+)", (?:SW\("([^"]+)"\)|"(https?://[^"]+)")', src):
    items.append((title, base + sw if sw else url))
if "--list" in sys.argv:
    print(len(items)); sys.exit()
bad = []
for title, url in items:
    try:
        req = urllib.request.Request(url, headers={"User-Agent": "ESP32 HTTP Client/1.0", "Range": "bytes=0-15"})
        with urllib.request.urlopen(req, timeout=20) as r:
            head = r.read(16)
        audio = head[:4] == b"RIFF" or head[:3] == b"ID3" or (len(head) > 1 and head[0] == 0xFF and head[1] & 0xE0 == 0xE0)
        err = "" if audio else "مش ملف صوت"
    except Exception as e:
        err = str(e)
    print(("OK   " if not err else "FAIL ") + title + ("" if not err else f"  [{err}]  {url}"), flush=True)
    if err:
        bad.append(title)
print(f"\nالشغال {len(items) - len(bad)} من {len(items)}")
if bad:
    print("البايظ: " + "، ".join(bad))
