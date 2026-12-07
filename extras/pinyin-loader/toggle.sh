#!/bin/sh
# BananaOS 拼音输入法热加载切换脚本（带版本安全锁）
# 用法: sh /data/pinyin-loader/toggle.sh enable | disable | status
set -e

LOADER_DIR=/data/pinyin-loader
BIN="$LOADER_DIR/banana-ui-pinyin"
DICT_SRC="$LOADER_DIR/ime.dict"
DICT_DST=/data/banana/ime.dict
LOG="$LOADER_DIR/loader.log"
TARGET=/usr/bin/banana-ui

SYS_VER=$(cat /etc/banana/version 2>/dev/null | tr -d '\r\n ')

is_compatible() {
  case "$SYS_VER" in
    0.6.0|0.6.0.1) return 0 ;;
    *) return 1 ;;
  esac
}

is_enabled() {
  grep -q " $TARGET " /proc/mounts 2>/dev/null
}

case "${1:-status}" in
  status)
    echo "version=$SYS_VER"
    is_compatible && echo "compatible=1" || echo "compatible=0"
    is_enabled && echo "enabled=1" || echo "enabled=0"
    ;;
  enable)
    if ! is_compatible; then
      echo "[$(date)] BLOCKED: unsupported version $SYS_VER" >> "$LOG"
      exit 2
    fi
    if [ ! -f "$BIN" ]; then
      echo "[$(date)] ERROR: $BIN missing" >> "$LOG"
      exit 3
    fi
    mkdir -p /data/banana
    [ -f "$DICT_SRC" ] && [ ! -f "$DICT_DST" ] && cp "$DICT_SRC" "$DICT_DST"
    chmod +x "$BIN" 2>/dev/null || true
    echo "[$(date)] Enabling pinyin UI (version=$SYS_VER)..." >> "$LOG"
    (
      sleep 0.3
      killall -9 banana-ui 2>/dev/null || true
      sleep 1
      is_enabled && umount "$TARGET" 2>/dev/null || true
      mount --bind "$BIN" "$TARGET"
      echo "[$(date)] Enabled OK" >> "$LOG"
    ) >/dev/null 2>&1 &
    ;;
  disable)
    echo "[$(date)] Disabling pinyin UI..." >> "$LOG"
    (
      sleep 0.3
      killall -9 banana-ui 2>/dev/null || true
      sleep 1
      is_enabled && umount "$TARGET" 2>/dev/null || true
      echo "[$(date)] Disabled OK" >> "$LOG"
    ) >/dev/null 2>&1 &
    ;;
esac
