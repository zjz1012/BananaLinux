#!/bin/sh
# BananaOS Syncthing 一键开关（放置于 TF 卡 roms/ports/Syncthing.sh）
# 点一下开启后台同步，再点一下关闭；手机/电脑浏览器访问 http://掌机IP:8384
PIDFILE=/data/syncthing/syncthing.pid
if [ -f "$PIDFILE" ] && kill -0 "$(cat "$PIDFILE")" 2>/dev/null; then
  sh /data/syncthing/stop.sh
else
  sh /data/syncthing/start.sh
fi
