#!/bin/sh
set -e
DIR=/data/syncthing
BIN="$DIR/syncthing"
[ -x "$BIN" ] || BIN=/usr/bin/syncthing
PIDFILE="$DIR/syncthing.pid"
LOG="$DIR/syncthing.log"

if [ ! -x "$BIN" ]; then
  chmod +x "$BIN" 2>/dev/null || true
fi

if [ -f "$PIDFILE" ] && kill -0 "$(cat "$PIDFILE")" 2>/dev/null; then
  echo "Syncthing is already running (PID $(cat "$PIDFILE"))."
  exit 0
fi

mkdir -p "$DIR/config"
export STNOUPGRADE=1
nohup "$BIN" serve \
  --home="$DIR/config" \
  --gui-address=0.0.0.0:8384 \
  --no-browser \
  --no-default-folder \
  >>"$LOG" 2>&1 &

echo $! > "$PIDFILE"
IP=$(ip -4 addr show wlan0 2>/dev/null | awk '/inet / {print $2}' | cut -d/ -f1 | head -n1)
echo "Syncthing started (PID $!)."
if [ -n "$IP" ]; then
  echo "Web UI: http://$IP:8384"
else
  echo "Web UI: http://<掌机IP>:8384"
fi
