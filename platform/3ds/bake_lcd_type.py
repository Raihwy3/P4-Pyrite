"""Rebuild lower-screen display lettering with librsvg, Liberation Sans and ImageMagick."""
import json
from pathlib import Path
import subprocess
import zlib

# Order follows LcdType in touch_ui.c. The same masks provide fill, keylines
# and shadows, leaving the press colours under runtime control.
titles = ["Config", "Graphics", "Controls", "UI", "Gameplay", "Stereo 3D", "System", "Shortcuts", "Weather"]
words = [(s, 32, -1.5) for s in titles] + [
    ("Back", 19, -0.5), ("B", 18, 0),
]
rects = []
data = bytearray()
for word, size, spacing in words:
    italic = "italic" if size > 18 else "normal"
    svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="320" height="96">
    <text x="12" y="70" font-family="Liberation Sans" font-size="{size}"
     letter-spacing="{spacing}" font-style="{italic}" font-weight="bold">{word}</text></svg>'''
    png = subprocess.check_output(["rsvg-convert", "-z", "5"], input=svg.encode())
    mask = subprocess.check_output(["magick", "png:-", "-alpha", "extract", "-filter",
        "Lanczos", "-resize", "320x96!", "-depth", "8", "gray:-"], input=png)
    xs = [i % 320 for i, a in enumerate(mask) if a > 12]
    ys = [i // 320 for i, a in enumerate(mask) if a > 12]
    width, height = max(xs)-min(xs)+1, max(ys)-min(ys)+1
    rects.append([len(data), width, height])
    for y in range(min(ys), max(ys)+1):
        start = y*320 + min(xs)
        data.extend(mask[start:start+width])
out = Path(__file__).with_name("lcd_type.json")
out.write_text(json.dumps(dict(rects=rects, coverage=zlib.compress(data, 9).hex()))+"\n")
