#!/bin/sh
# 建立 32 位（armhf）兼容根。只读固件不动，全部位于 /data。
#
# 安全设计（针对曾经发生过的一次误删）：
#   1. 只把 /data/roms 和 /data/a32 绑定进根，绝不再整体绑定 /data；
#   2. 删除旧根前先 mv —— 只要根里还有任何挂载，mv 会因 EBUSY 直接失败，
#      因此不可能顺着挂载点删到 /data 里去。
set -e
R=/data/a32root
A=/data/a32
die() { echo "a32: $*" >&2; exit 1; }

unm() {
    n=0
    while mount 2>/dev/null | grep -q " on $R/"; do
        n=$((n + 1))
        [ $n -gt 80 ] && die "挂载卸不净，放弃重建"
        for p in $(mount | sed -n "s/.* on \(.*\) type.*/\1/p" | grep "^$R/" | sort -r); do
            umount -l "$p" 2>/dev/null || umount -f "$p" 2>/dev/null || true
        done
    done
}

[ -d "$A/lib/arm-linux-gnueabihf" ] || die "缺少 32 位运行库 $A"
[ -f "$A/lib/ld-linux-armhf.so.3" ] || die "缺少 32 位加载器"

unm
if [ -d "$R" ]; then
    mv "$R" "$R.stale" || die "旧根仍被占用（挂载未清），已放弃删除"
    rm -rf "$R.stale"
fi

mkdir -p "$R/lib" "$R/lib64" "$R/tmp" "$R/proc" "$R/sys" "$R/dev" "$R/run" "$R/root"
mkdir -p "$R/usr/bin" "$R/usr/sbin" "$R/usr/share" "$R/usr/lib" "$R/usr/libexec" "$R/usr/local"
mkdir -p "$R/bin" "$R/sbin" "$R/etc" "$R/var" "$R/data/roms" "$R/data/a32"
mkdir -p "$R/usr/lib/arm-linux-gnueabihf" "$R/usr/lib/alsa-lib"
chmod 1777 "$R/tmp" 2>/dev/null || true

# 64 位系统库：本机加载器默认搜索 /lib64:/usr/lib64，两份都放
for f in /lib/*; do
    b=${f##*/}
    case $b in firmware|modules|arm-linux-gnueabihf) continue ;; esac
    cp -aL "$f" "$R/lib/" 2>/dev/null || true
    cp -aL "$f" "$R/lib64/" 2>/dev/null || true
done
cp -a "$A/lib/ld-linux-armhf.so.3" "$R/lib/"

# 64 位系统目录按需绑定
for d in usr/bin usr/sbin usr/share usr/libexec usr/local bin sbin etc var root dev proc sys run tmp; do
    [ -d "/$d" ] || continue
    mkdir -p "$R/$d"
    mountpoint -q "$R/$d" || mount --bind "/$d" "$R/$d"
done

# 32 位库放在 Mesa / ALSA 编译期期望的位置
mountpoint -q "$R/usr/lib/arm-linux-gnueabihf" || \
    mount --bind "$A/lib/arm-linux-gnueabihf" "$R/usr/lib/arm-linux-gnueabihf"

# 只挂游戏目录，不挂整个 /data
mountpoint -q "$R/data/roms" || mount --bind /data/roms "$R/data/roms"
mountpoint -q "$R/data/a32" || mount --bind "$A" "$R/data/a32"

# 64 位 /usr/lib 下的条目逐个绑定（跳过 arm-linux-gnueabihf）
sh "$A/bindusr.sh" 2>/dev/null || true
echo "root ready"
