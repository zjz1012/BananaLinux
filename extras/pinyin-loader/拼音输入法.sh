#!/bin/sh
# BananaOS 拼音输入法图形开关（放置于 TF 卡 roms/ports/拼音输入法.sh）
if [ -x /data/pinyin-loader/pinyin-ui ]; then
  exec /data/pinyin-loader/pinyin-ui
else
  # 回退：直接切换
  if grep -q " /usr/bin/banana-ui " /proc/mounts 2>/dev/null; then
    sh /data/pinyin-loader/toggle.sh disable
  else
    sh /data/pinyin-loader/toggle.sh enable
  fi
fi
