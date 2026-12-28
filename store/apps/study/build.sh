#!/bin/sh
set -eux
cd "$(dirname "$0")"
mkdir -p out/preview out/package/store/apps/study
python3 bake.py > out/data.h
app=out/package/store/apps/study
aarch64-linux-gnu-g++ -Iout -O2 -std=c++17 -static -s study.cpp -o "$app/banana-study"
touch "$app/Study.app"
cp systems.conf.example README.md ../../../LICENSE out/package/
cp /usr/share/doc/fonts-noto-cjk/copyright out/package/Noto-LICENSE
cd out/preview
timeout 60 qemu-aarch64 ../package/store/apps/study/banana-study --test
for f in *.ppm; do convert "$f" "${f%.ppm}.png"; done
