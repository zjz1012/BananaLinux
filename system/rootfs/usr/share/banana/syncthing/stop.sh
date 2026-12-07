#!/bin/sh
PIDFILE=/data/syncthing/syncthing.pid
if [ -f "$PIDFILE" ]; then
  PID=$(cat "$PIDFILE")
  if kill -0 "$PID" 2>/dev/null; then
    kill "$PID"
    echo "Syncthing stopped (PID $PID)."
  else
    echo "Syncthing is not running."
  fi
  rm -f "$PIDFILE"
else
  killall syncthing 2>/dev/null && echo "Syncthing stopped." || echo "Syncthing is not running."
fi
