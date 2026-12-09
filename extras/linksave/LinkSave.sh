#!/bin/sh
# 放到 TF 卡 roms/ports/LinkSave.sh
UI=/data/linksave/linksave-ui
if [ -f "$UI" ]; then
  chmod +x "$UI" 2>/dev/null || true
  if "$UI" --version >/dev/null 2>&1; then
    exec "$UI"
  fi
  exec /lib/ld-linux-aarch64.so.1 "$UI"
fi
echo "LinkSave UI is not installed" >&2
exit 1
