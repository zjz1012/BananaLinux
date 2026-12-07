#!/bin/bash
# PortMaster 网络自检：不开显示，只跑启动时那段 HarbourMaster 初始化，看能不能拿到移植列表。
#   sh /data/portmaster-fix/check.sh
# 正常输出最后两行：
#   HarbourMaster OK in N s
#   ports total: 1587        （数字会随 PortMaster 更新变化）
T=/data/portmaster-fix
echo "镜像: $(grep -v '^#' $T/mirror.conf | grep -v '^$' | tr '\n' ' ')"
echo "github.com 解析: $(nslookup github.com 2>/dev/null | tail -2 | tr '\n' ' ')"
cd /tmp || exit 1
BANANA_PMFIX=1 PYTHONPATH=$T timeout 400 python3 $T/hm_check.py 2>&1 | grep -vE "shader cache|HM_DEFAULT" | tail -12
