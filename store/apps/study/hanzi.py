"""Produce a simplified lookup index. Keep MOE wording in its own file."""
import collections
import json
import lzma
import re
import unicodedata
import zipfile
from pathlib import Path

out = Path('out/package/store/apps/study')
radicals = {}
for line in Path('out/radicals.txt').read_text().splitlines():
    if line and line[0].isdigit():
        key, _, cp = line.split(';')
        radicals[key] = chr(int(cp, 16))

simple, radical, strokes, pronunciation = {}, {}, {}, {}
with zipfile.ZipFile('out/uni.zip') as source:
    for table in ('Variants', 'IRGSources', 'Readings'):
        for raw in source.open('Unihan_'+table+'.txt'):
            if not raw.startswith(b'U+'):
                continue
            code, prop, value = raw.decode().strip().split('\t', 2)
            ch = chr(int(code[2:],16))
            first = value.split()[0]
            if prop=='kSimplifiedVariant':
                simple[ch] = chr(int(first.split('<')[0][2:],16))
            elif prop=='kRSUnicode':
                radical[ch] = radicals.get(first.split('.')[0], '')
            elif prop=='kTotalStrokes':
                strokes[ch] = int(first)
            elif prop=='kMandarin':
                pronunciation[ch] = first

common = collections.Counter()
for line in (out/'lessons.tsv').read_text().splitlines():
    level, word, *_ = line.split('\t')
    common.update({ch: 7-int(level) for ch in word})

idioms = set()
for line in (out/'cedict.tsv').read_text().splitlines():
    simp, trad, _, _, en, _ = line.split('\t')
    if '(idiom)' in en:
        idioms.add(trad)

def pinyin(text):
    keys = []
    for syl in re.findall(r'[a-züāáǎàēéěèīíǐìōóǒòūúǔùǖǘǚǜ]+', text.lower()):
        norm=unicodedata.normalize('NFD',syl).replace('u\u0308','v')
        base=''.join(c for c in norm if 'a'<=c<='z')
        tone=next((str(i+1) for i,a in enumerate('\u0304\u0301\u030c\u0300') if a in norm),'5')
        keys.append(base+tone)
    return ''.join(keys)

def details(h):
    for d in h['definitions']:
        yield ('【'+d['type']+'】' if d.get('type') else '')+d['def']
        for field, prefix in [('example',''),('quote',''),('link',''),('synonyms','近义：'),('antonyms','反义：')]:
            values=d.get(field,[])
            if isinstance(values,str):values=[values]
            for value in values:
                yield prefix+value

items=[]
covered=set()
with (out/'definitions.bin').open('wb') as body:
    def insert(alias, title, py, kind, text):
        one=len(alias)==1
        rad=radical.get(alias,'') if one else ''
        count=strokes.get(alias,0) if one else 0
        data=text.encode()
        row=[alias,title,py,pinyin(py),rad,count,kind,body.tell(),len(data)]
        items.append(row)
        body.write(data)
    for rec in json.load(lzma.open('out/moe.xz')):
        title=rec['title']
        if not re.fullmatch(r'[\u3400-\u9fff]+',title):continue
        alias=''.join(simple.get(ch,ch) for ch in title)
        for h in rec['heteronyms']:
            py=h.get('pinyin','')
            if not py or not h['definitions']:continue
            insert(alias,title,py,'字' if len(alias)==1 else '成' if title in idioms else '词','\n'.join(details(h)))
            covered.update((alias,title))
    # A shape without a MOE definition remains searchable and traceable.
    for line in Path('out/graphics.txt').open():
        ch=json.loads(line)['character']
        if ch not in covered:
            insert(ch,ch,pronunciation.get(ch,''),'字','本字暂无中文释义。')

items.sort(key=lambda r:(len(r[0])>1,-common[r[0]],r[0],r[1]!=r[0]))
with (out/'hanzi.tsv').open('w') as f:
    for row in items:
        assert not any('\t' in str(s) or '\n' in str(s) for s in row)
        print(*row,sep='\t',file=f)
print('Dictionary:',collections.Counter(row[6] for row in items),len(set(row[0] for row in items)))
