#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p out
get() {
  curl -fLsS --retry 4 "$3" -o "out/$1"
  echo "$2  out/$1" | sha256sum -c -
}
get hsk.json c869a0ce353279c9333d9b42c31fc3549785e8b40673dab57ee42bc99cd14131 https://raw.githubusercontent.com/drkameleon/complete-hsk-vocabulary/ca50123cd46c251820c2969a9657879a550df292/complete.json
get graphics.txt a28c478b5178e98f67f510b2d52fde08a69dc664654ef43498253b9b764d46ee https://raw.githubusercontent.com/skishore/makemeahanzi/bddc96d41bef78427ed0e034e9f7e31d71fd1b92/graphics.txt
base=https://huggingface.co/rhasspy/piper-voices/resolve/6992629d6fdfcf57cbf19cae34e747a532a390f6/zh/zh_CN/chaowen/medium
get voice.json 48477042ba5f07dc1f10ac535a25f21bb6a0f9c40581d2f6d0ce5f51a1d347a6 "$base/zh_CN-chaowen-medium.onnx.json"
get chaowen.onnx 83a5268616ad0aa2d3e2b67158824b5e23b24e0973473ce28859c059457b824e "$base/zh_CN-chaowen-medium.onnx"
python3 -m pip install -q 'onnxruntime==1.22.1' 'scipy==1.15.3' 'numpy==2.2.6'
python3 mandarin.py
