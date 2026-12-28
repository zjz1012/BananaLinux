"""Build the CC-CEDICT search index separately from the HSK study decks."""
from pathlib import Path
import gzip, re, unicodedata, struct

def marked(s):
    m=re.fullmatch(r'([a-zü]+)([1-5])',s)
    if not m:
        return s
    base,tone=m.groups()
    if tone=='5':return base
    place=next((base.index(c) for c in ['a','e','ou'] if c in base),None)
    if place is None:
        place=max((i for i,ch in enumerate(base) if ch in 'iuoü'),default=len(base)-1)
    return unicodedata.normalize('NFC',base[:place+1]+'\u0304\u0301\u030c\u0300'[int(tone)-1]+base[place+1:])

def strip_tones(py):
    return ''.join(c for c in unicodedata.normalize('NFD',py.replace("ü","v")) if c.isascii() and c.isalpha())

def build():
    out=Path("out/package/store/apps/study")
    out.mkdir(exist_ok=True,parents=True)
    count=0
    with gzip.open("cc-cedict.txt.gz","rt") as f,(out/"cedict.tsv").open("w") as dst:
        for row in f:
            m=re.fullmatch(r'(\S+) (\S+) \[(.*?)\] /(.*)/',row.strip())
            if not m:continue
            trad,simp,raw,gloss=m.groups()
            parts=raw.lower().replace('u:','ü').split()
            numeric=''.join(parts).replace('ü','v')
            py=' '.join(map(marked,parts))
            print(simp,trad,py,numeric,gloss.replace('/', '; ').replace('\t',' '),int(raw[0:1].isupper()),sep='\t',file=dst)
            count+=1
    print('CC-CEDICT:',count)
    assert count>=125000
    zh=Path("out/zh")
    with (out/"lessons.tsv").open("w") as dst:
        for row in (zh/"zh.tsv").read_text().splitlines():
            level,word,py,gloss,start,length=row.split('\t')
            syllables=py.split()
            tones=''.join(next((str(i+1) for i,c in enumerate('\u0304\u0301\u030c\u0300')
                                if c in unicodedata.normalize('NFD',syllable)),'5') for syllable in syllables)
            if len(tones)!=len(word):continue
            print(level,word,py,gloss,strip_tones(py),tones,start,length,sep='\t',file=dst)
    # Adapt Make Me a Hanzi medians to a top-left origin. Arphic license.
    with (out/"paths.bin").open("wb") as dst:
        import json
        for line in Path("out/graphics.txt").open():
            item=json.loads(line)
            curves=item["medians"]
            if not curves or any(not c for c in curves):continue
            dst.write(struct.pack("<II",ord(item["character"]),len(curves)))
            for c in curves:
                dst.write(struct.pack("<I"+"hh"*len(c),len(c),*(round(v) for x,y in c for v in (x,900-y))))
if __name__=="__main__":build()
