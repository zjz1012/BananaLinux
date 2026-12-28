"""Create independent, tone-specific syllables for dictionary entries outside HSK."""
import gzip, json, re
from pathlib import Path

import numpy as np
import onnxruntime as ort
from scipy.signal import resample_poly

tone_dir=Path("out/tones")
tone_dir.mkdir(exist_ok=True)
phones=json.load(open("out/voice.json"))["phoneme_id_map"]
syllables=set()
for line in gzip.open("cc-cedict.txt.gz","rt"):
    py=re.search(r' \[(.*?)\] /',line)
    if py:
        syllables.update(py[1].lower().replace("u:","v").split())
opts=ort.SessionOptions()
opts.intra_op_num_threads=2
opts.inter_op_num_threads=1
session=ort.InferenceSession("out/chaowen.onnx",opts,providers=["CPUExecutionProvider"])
with (tone_dir/"tones.pcm").open("wb") as f:
    for token in sorted(syllables):
        match=re.fullmatch(r"(zh|sh|ch|[bpmfdtnlgkhjqxrzcsyw])?([a-z]+)([1-5])",token)
        if not match:continue
        a,b,t=match.groups()
        if b not in phones:continue
        ids=[phones[k][0] for k in ["^",a or "Ø",b,t,"_","。","_","$"]]
        data=session.run(None,{"input":np.array([ids],dtype=np.int64),
             "input_lengths":np.array([len(ids)],dtype=np.int64),
             "scales":np.array([0.45,1.02,0.33],dtype=np.float32)})[0].flatten()
        data=resample_poly(data,1,2)
        samples=data/(max(abs(data))+1e-6)*0.85
        valid=np.nonzero(abs(samples)>.025)[0]
        if not len(valid):continue
        samples=samples[max(0,valid[0]-500):valid[-1]+900]
        buf=np.rint(np.sign(samples)*127*np.log1p(255*abs(samples))/np.log(256)).astype("i1")
        f.write(f"{token} {len(buf)}\n".encode())
        f.write(buf.tobytes())
