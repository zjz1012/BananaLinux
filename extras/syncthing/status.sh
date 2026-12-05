#!/bin/sh
PIDFILE=/data/syncthing/syncthing.pid
IP=$(ip -4 addr show wlan0 2>/dev/null | awk '/inet / {print $2}' | cut -d/ -f1 | head -n1)
if [ -f "$PIDFILE" ] && kill -0 "$(cat "$PIDFILE")" 2>/dev/null; then
  echo "Syncthing: RUNNING (PID $(cat "$PIDFILE"))"
  [ -n "$IP" ] && echo "Web UI: http://$IP:8384"
else
  echo "Syncthing: STOPPED"
fi
