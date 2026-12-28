"""Build a standalone Mandarin study pack from pinned source data."""
import json, re, struct, sys, unicodedata
from pathlib import Path

root = Path("out")
output = root / "zh"
output.mkdir(exist_ok=True)
phones = json.loads((root / "voice.json").read_text())["phoneme_id_map"]
strokes = {}
for line in (root / "graphics.txt").open():
    item = json.loads(line)
    strokes[item["character"]] = item["medians"]

def syllable(text):
    text = text.lower().replace("u:", "v").replace("ü", "v")
    m = re.fullmatch(r"(zh|sh|ch|[bpmfdtnlgkhjqxrzcsyw])?([a-z]+)([1-5])?", text)
    if m:
        initial, final, tone = m.groups()
        if final in phones:
            return [initial or "Ø",final,tone or "5"]

def ids(parts):
    symbols = ["^"]
    for i,(a,b,t) in enumerate(parts):
        if i+1 < len(parts):
            after = parts[i+1][2]
            if t == after == "3" or (a,b,t,after)==("b","u","4","4"):
                t = "2"
            elif (a,b,t)==("y","i","1"):
                t = "2" if after=="4" else "4"
        symbols.extend((a,b,t,"_"))
    symbols.extend(("。","_","$"))
    return [phones[s][0] for s in symbols]

rows = []
for item in json.loads((root / "hsk.json").read_text()):
    levels = [int(tag[-1]) for tag in item["level"] if tag.startswith("old-")]
    word = item["simplified"]
    if not levels or not all(c in strokes for c in word):
        continue
    forms = sorted(item["forms"], key=lambda f: (
        word=="吗" and f["transcriptions"]["numeric"]!="ma5",
        f["transcriptions"]["numeric"][0].isupper(),
        f["meanings"][0].lower().startswith(("surname ","variant ","used in "))))
    for f in forms:
        trans = f["transcriptions"]
        parts = [syllable(p) for p in trans["numeric"].split()]
        if not parts or not all(parts) or len(parts)!=len(word):
            continue
        english = unicodedata.normalize("NFKD", f["meanings"][0]).encode("ascii","ignore").decode()
        english = " ".join(english.split())
        if not english:
            continue
        rows.append((levels[0],word,trans["pinyin"].lower(),english,parts))
        break
# A small conversation deck, separate from the HSK lists.
for line in Path("dialogue.tsv").read_text().splitlines():
    word, py, english, numeric = line.split("\t")
    parts = [syllable(p) for p in numeric.split()]
    assert all(parts) and len(parts)==len(word) and all(c in strokes for c in word), word
    rows.append((0,word,py,english,parts))
rows.sort(key=lambda r: (r[0], r[1]!="水" if r[0]==1 else False))
print("Deck sizes", [sum(row[0]==n for row in rows) for n in range(7)],flush=True)
assert len(rows)>4800
with (output/"paths.txt").open("w") as file:
    for ch in sorted(set("".join(row[1] for row in rows))):
        lines=strokes[ch]
        print(ord(ch),len(lines),file=file)
        for line in lines:
            print(len(line),*(v for x,y in line for v in (x,900-y)),file=file)
if "--validate" in sys.argv:
    for row in rows: ids(row[-1])
    print(rows[:2],next(r for r in rows if r[1]=="水"))
    sys.exit()
import numpy as np
import onnxruntime as ort
from scipy.signal import resample_poly
import wave
options=ort.SessionOptions()
options.intra_op_num_threads=2
options.inter_op_num_threads=1
model=ort.InferenceSession("out/chaowen.onnx", options, providers=["CPUExecutionProvider"])
with (output/"zh.tsv").open("w") as index, (output/"zh.pcm").open("wb") as audio:
    for i,(level,word,py,english,parts) in enumerate(rows):
        seq=ids(parts)
        samples=model.run(None,{"input":np.array([seq],dtype=np.int64),
            "input_lengths":np.array([len(seq)],dtype=np.int64),
            "scales":np.array([0.5,1.06,0.333],dtype=np.float32)})[0].flatten()
        samples=resample_poly(samples, 1, 2)
        peak=np.max(abs(samples))
        assert peak>0.001 and len(samples)>1000
        samples=samples/peak*0.85
        # G.711-like signed log companding. Decode locally without a codec library.
        compressed=np.rint(np.sign(samples)*127*np.log1p(255*abs(samples))/np.log(256)).astype("i1")
        print(level,word,py,english,audio.tell(),len(compressed),sep="\t",file=index)
        audio.write(compressed.tobytes())
        if i%250==0: print(i,word,flush=True)
