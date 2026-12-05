#!/bin/sh
# BananaOS Syncthing 图形开关（放置于 TF 卡 roms/ports/Syncthing.sh）
if [ -x /data/syncthing/syncthing-ui ]; then
  exec /data/syncthing/syncthing-ui
else
  # 回退：无界面时静默切换开关
  PIDFILE=/data/syncthing/syncthing.pid
  if [ -f "$PIDFILE" ] && kill -0 "$(cat "$PIDFILE")" 2>/dev/null; then
    sh /data/syncthing/stop.sh
  else
    sh /data/syncthing/start.sh
  fi
fi
