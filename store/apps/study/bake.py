"""Compile the pinned ECDICT CSV into a sorted English index and tagged decks."""
import csv
import re
import struct
import unicodedata
from pathlib import Path

out = Path("out/package/store/apps/study")
tags = "zk gk cet4 cet6 ky ielts toefl gre".split()
basic = dict(line.split() for line in Path("words.txt").read_text().splitlines())
records = []
decks = [set() for _ in range(9)]
chars = set(Path("study.cpp").read_text() + Path("mandarin.h").read_text())
chars.update(Path("hanzi.h").read_text())
for source in ("lessons.tsv","cedict.tsv","hanzi.tsv","definitions.bin"):
    chars.update((out/source).read_text())
with open("out/ecdict.csv", encoding="utf-8-sig") as source:
    for row in csv.DictReader(source):
        word = " ".join(row["word"].split())
        key = re.sub("[^a-z]", "", unicodedata.normalize("NFKD", word.lower()))
        meaning = " ".join(row["translation"].replace(r"\n", "  ").split())
        if not key or not meaning:
            continue
        ipa = " ".join(row["phonetic"].split())
        mask = 0
        if word.lower() == key and 3 <= len(key) <= 20:
            levels = [key in basic] + [t in row["tag"].split() for t in tags]
            mask = sum((1 << i) for i, yes in enumerate(levels) if yes)
        records.append((key, word, ipa, meaning, mask))

records.sort(key=lambda r: (r[0], r[1] != r[0], r[1].lower() != r[0], r[1]))
with (out / "dictionary.tsv").open("w") as f:
    for key, word, ipa, meaning, mask in records:
        for i, deck in enumerate(decks):
            if mask & (1 << i):
                if key in deck:
                    mask ^= 1 << i
                deck.add(key)
        print(key, word, ipa, meaning, mask, sep="\t", file=f)
        chars.update(word + ipa + meaning)
print("Entries", len(records), "Decks", [len(d) for d in decks])
assert len(records) > 600000 and all(len(d) >= 100 for d in decks)
if __name__ == "__main__":
    from PIL import Image, ImageDraw, ImageFont
    font = ImageFont.truetype("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
                              29, index=2, layout_engine=ImageFont.Layout.BASIC)
    latin = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                               24, layout_engine=ImageFont.Layout.BASIC)
    with (out / "glyphs.bin").open("wb") as f:
        for ch in sorted(chars | set(chr(i) for i in range(32,127))):
            if ord(ch) < 0x530:
                tile = Image.new("L", (32,32))
                ImageDraw.Draw(tile).text((16,24), ch, fill=255, font=latin, anchor="ms")
                mask = tile
            else:
                mask = font.getmask(ch, mode="L")
            w,h = mask.size
            if w > 32 or h > 32:
                continue
            f.write(struct.pack("<IBB",ord(ch),w,h))
            f.write(mask.tobytes() if isinstance(mask, Image.Image) else bytes(mask))
