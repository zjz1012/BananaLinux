#!/bin/sh
# 在 64 位 BananaOS 上用 32 位（armhf）兼容根启动 God of War Collection。
#   顶屏：把底屏 DSI-1 强制 disconnected，32 位 SDL 就只会枚举到顶屏 DSI-2
#   声音：asound.conf 指向扬声器功放 card 1（48k/S16/立体声）
R=/data/a32root
A=/data/a32
BINDS="usr/bin usr/sbin usr/share usr/libexec usr/local bin sbin etc var root dev proc sys run tmp"
LOG=/data/gow-run.log
exec >>"$LOG" 2>&1
echo "================ launch $(date) ================"

screen_only_top() { echo off    > /sys/class/drm/card0-DSI-1/status 2>/dev/null; }
screen_restore()  { echo detect > /sys/class/drm/card0-DSI-1/status 2>/dev/null; }
screen_only_top
echo "-- DSI-1: $(cat /sys/class/drm/card0-DSI-1/status 2>/dev/null)  DSI-2: $(cat /sys/class/drm/card0-DSI-2/status 2>/dev/null)"

unm() {
    [ -d "$R" ] || return 0
    for m in usr/lib/arm-linux-gnueabihf lib64 lib data/roms data/a32 \
             $(echo $BINDS | tr " " "\n" | sort -r); do
        mountpoint -q "$R/$m" 2>/dev/null && umount -l "$R/$m" 2>/dev/null
    done
    return 0
}

ready() {
    [ -x "$R/lib/ld-linux-armhf.so.3" ] &&
    [ -d "$R/usr/lib/arm-linux-gnueabihf/dri" ] &&
    [ -x "$R/usr/bin/sh" ]
}

if ! ready; then
    "$A/mkroot.sh" >/dev/null || { echo "a32: 32 位环境准备失败" >&2; screen_restore; exit 1; }
else
    for d in $BINDS; do
        [ -d "/$d" ] || continue
        mountpoint -q "$R/$d" || mount --bind "/$d" "$R/$d" 2>/dev/null
    done
    mkdir -p "$R/usr/lib/arm-linux-gnueabihf" "$R/data/roms" "$R/data/a32"
    mountpoint -q "$R/usr/lib/arm-linux-gnueabihf" || \
        mount --bind "$A/lib/arm-linux-gnueabihf" "$R/usr/lib/arm-linux-gnueabihf"
    mountpoint -q "$R/data/roms" || mount --bind /data/roms "$R/data/roms"
    mountpoint -q "$R/data/a32"  || mount --bind "$A" "$R/data/a32"
    sh "$A/bindusr.sh" 2>/dev/null || true
fi

trap unm EXIT INT TERM

chroot "$R" /usr/bin/env -i \
    PATH=/bin:/sbin:/usr/bin:/usr/sbin HOME=/root TERM=linux LANG=C \
    SDL_VIDEODRIVER=kmsdrm SDL_KMSDRM_REQUIRE_DRM_MASTER=0 \
    SDL_AUDIODRIVER=alsa GOW_VITA_FMV_PLANES=0 \
    CFW_NAME=BananaOS __EGL_VENDOR_LIBRARY_FILENAMES=/data/a32/glvnd/50_mesa.json \
    ALSA_CONFIG_PATH=/data/a32/asound.conf \
    /bin/bash -l -c "cd /data/roms/ports; exec sh /data/roms/ports/gow-collection-vita/start-inner.sh"
RC=$?
unm
screen_restore
echo "================ exit $RC ================"
exit $RC
