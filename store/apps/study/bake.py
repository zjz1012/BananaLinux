from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

words = [line.split() for line in Path('words.txt').read_text().splitlines()]
assert words == sorted(words) and len(dict(words)) == len(words)
chars = sorted(set(Path('study.cpp').read_text() + Path('words.txt').read_text()))
font = ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc', 42, index=2)
for header in ("array", "map", "string", "utility"):
    print(f"#include <{header}>")
print('static const std::pair<std::string,std::string> words[] = {')
for key, value in words:
    print('{"%s","%s"},' % (key, value))
print('}; static const std::map<unsigned,const char*> glyphs = {')
for ch in chars:
    if ord(ch) < 128:
        continue
    im = Image.new('L', (48,48))
    draw = ImageDraw.Draw(im)
    l,t,r,b = draw.textbbox((0,0), ch, font=font)
    draw.text(((48-r-l)//2,(48-b-t)//2), ch, font=font, fill=255)
    pixels = ''.join('\\%03o' % b for b in im.tobytes())
    print('{%d,"%s"},' % (ord(ch), pixels))
print('};')
