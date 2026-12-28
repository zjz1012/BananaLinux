#!/bin/sh
set -eux
cd "$(dirname "$0")"
mkdir -p out/preview out/package/store/apps/study
fetch(){
  if ! echo "$2  out/$1" | sha256sum -c -; then
    curl -fLsS --retry 4 "$3" -o "out/$1"
    echo "$2  out/$1" | sha256sum -c -
  fi
}
fetch flite.deb ca9a3972acfa842d96387af4fe109da5c8a766e7fcc9d0232609db9ddf177cfe https://deb.debian.org/debian/pool/main/f/flite/flite1-dev_2.2-5_arm64.deb
fetch alsa.deb 9fa889400fcee4b92c8f4a2fafbb7f2cd33444d9ec1665a71002ab67c06114bb https://deb.debian.org/debian/pool/main/a/alsa-lib/libasound2_1.2.8-1+b1_arm64.deb
fetch ecdict.csv d1ecbdf9ee2b920afb6f430ca6b6bb9f559588cf0dff86e04bd255f9390843cc https://raw.githubusercontent.com/skywind3000/ECDICT/39cfb9672c0906b63569e0453c2e6abfb9ab182a/ecdict.csv
dpkg-deb -x out/flite.deb out
dpkg-deb -x out/alsa.deb out
app=out/package/store/apps/study
mkdir -p out/usr/include
cp -r /usr/include/alsa out/usr/include/
aarch64-linux-gnu-g++ -Iout/usr/include -O2 -std=c++17 -static-libstdc++ -static-libgcc -s study.cpp -o "$app/banana-study" \
 -Lout/usr/lib/aarch64-linux-gnu -Wl,--start-group -lflite_cmu_us_slt -lflite_usenglish -lflite_cmulex -lflite -Wl,--end-group -l:libasound.so.2 -lm
fetch graphics.txt a28c478b5178e98f67f510b2d52fde08a69dc664654ef43498253b9b764d46ee https://raw.githubusercontent.com/skishore/makemeahanzi/bddc96d41bef78427ed0e034e9f7e31d71fd1b92/graphics.txt
cp out/zh/zh.pcm out/tones/tones.pcm "$app/"
python3 lexicon.py
fetch moe.xz 5cc4ec0efd7e549621edf9b46d261989230c1729d9dc2c8e2056f4b21c8a93da https://raw.githubusercontent.com/g0v/moedict-data/a6dc997417507eb510fc29822bc514de2c92728c/dict-revised.json.xz
fetch uni.zip b8f000df69de7828d21326a2ffea462b04bc7560022989f7cc704f10521ef3e0 https://www.unicode.org/Public/16.0.0/ucd/Unihan.zip
fetch radicals.txt 4a96507f4644bbbb11b423edb436e05cee84dadd57413e7571b5af67321474f1 https://www.unicode.org/Public/16.0.0/ucd/CJKRadicals.txt
python3 hanzi.py
python3 bake.py
touch "$app/Study.app"
cp Hanzi-NOTICE Unicode-LICENSE Arphic-LICENSE HSK-LICENSE CC-CEDICT-LICENSE Mandarin-NOTICE systems.conf.example README.md ../../../LICENSE ECDICT-LICENSE out/package/
cp out/usr/share/doc/flite1-dev/copyright out/package/Flite-LICENSE
cp /usr/share/doc/fonts-noto-cjk/copyright out/package/Noto-LICENSE
cp /usr/share/doc/fonts-dejavu-core/copyright out/package/DejaVu-LICENSE
echo 'pcm.default { type null }' > out/null.conf
export ALSA_CONFIG_PATH=$PWD/out/null.conf
lib=$PWD/out/usr/lib/aarch64-linux-gnu
cd out/preview
timeout 240 qemu-aarch64 -L /usr/aarch64-linux-gnu -E LD_LIBRARY_PATH="$lib" ../package/store/apps/study/banana-study --test
for f in *.ppm; do convert "$f" "${f%.ppm}.png"; done
python3 -c 'import wave,struct; w=wave.open("banana.wav"); assert w.getnframes()>3000 and max(struct.iter_unpack("<h",w.readframes(w.getnframes())))[0]>100'
