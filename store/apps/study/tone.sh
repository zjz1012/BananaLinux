#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p out
base=https://huggingface.co/rhasspy/piper-voices/resolve/6992629d6fdfcf57cbf19cae34e747a532a390f6/zh/zh_CN/chaowen/medium
[ -f out/voice.json ] || curl -fLsS --retry 4 "$base/zh_CN-chaowen-medium.onnx.json" -o out/voice.json
[ -f out/chaowen.onnx ] || curl -fLsS --retry 4 "$base/zh_CN-chaowen-medium.onnx" -o out/chaowen.onnx
echo '48477042ba5f07dc1f10ac535a25f21bb6a0f9c40581d2f6d0ce5f51a1d347a6  out/voice.json
83a5268616ad0aa2d3e2b67158824b5e23b24e0973473ce28859c059457b824e  out/chaowen.onnx'|sha256sum -c -
python3 -m pip install -q 'onnxruntime==1.22.1' 'scipy==1.15.3' 'numpy==2.2.6'
python3 tone_audio.py
