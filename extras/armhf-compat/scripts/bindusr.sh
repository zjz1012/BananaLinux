#!/bin/sh
# 把 64 位 /usr/lib 下的条目逐个绑定进兼容根，但跳过 arm-linux-gnueabihf。
R=/data/a32root
[ -d "$R/usr/lib" ] || exit 0
for f in /usr/lib/*; do
    b=${f##*/}
    [ "$b" = "arm-linux-gnueabihf" ] && continue
    t="$R/usr/lib/$b"
    if [ -d "$f" ]; then
        [ -d "$t" ] || mkdir -p "$t"
    else
        [ -e "$t" ] || : > "$t"
    fi
    mountpoint -q "$t" 2>/dev/null || mount --bind "$f" "$t" 2>/dev/null
done
if [ -d /usr/lib64 ]; then
    mkdir -p "$R/usr/lib64"
    mountpoint -q "$R/usr/lib64" || mount --bind /usr/lib64 "$R/usr/lib64" 2>/dev/null
fi
