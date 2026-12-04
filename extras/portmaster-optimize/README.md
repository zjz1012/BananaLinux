# BananaOS 上的 PortMaster 优化方案

解决两个问题：**① 点 PortMaster 闪退；② 下载慢/超时**。已在 RG DS Plus（BananaOS 0.5.3.4 → 0.6.0）真机验证，刷机升级后依然有效。

## 一、根因

1. **DNS 污染**：这台机器的网络里 `github.com` 被解析到 `20.6.7.17`，直连一律 connect timeout。
2. **异常没接住**：PortMaster 的 HarbourMaster `fetch()` 只捕获 `requests.exceptions.ConnectionError`，
   `ReadTimeout` 漏到顶层直接把 pugwash 打死 → 表现就是**启动画面闪一下回主界面**。
3. 日志在 `/data/roms/ports/PortMaster/log.txt`，每个请求卡 20 秒就是典型症状。

## 二、方案：PYTHONPATH 注入 sitecustomize，不改 PortMaster 自身文件

Python 启动时会自动 import `sitecustomize`。把修复放在 `/data/portmaster-fix/sitecustomize.py`，
再让 PortMaster 入口脚本 export `PYTHONPATH=/data/portmaster-fix`，即可在 pugwash 进程里：

- 把 `github.com` 的请求转发到镜像（默认 `ghfast.top`，`mirror.conf` 可改，按顺序试）；
- 把所有 `requests` 异常统一包装成 `ConnectionError`，让原代码的 `except` 接得住。

**好处**：完全不碰 PortMaster 自己的文件，它自我更新后修复依然有效。删掉 `/data/portmaster-fix` 和入口里的 export 即可还原。

## 三、文件说明

| 文件 | 作用 |
|---|---|
| `sitecustomize.py` | 核心修复：GitHub 请求走镜像 + 异常归一。只在 pugwash 进程生效 |
| `PortMaster.sh` | 替换后的站点入口：加 `export PYTHONPATH=/data/portmaster-fix`，再 exec 原 `PortMaster.sh` |
| `mirror.conf` | 镜像列表，一行一个，按顺序试；也可用环境变量 `BANANA_GH_MIRROR` 覆盖 |
| `check.sh` | 免显示自检：跑 HarbourMaster 初始化，看能否拿到移植列表 |
| `hm_check.py` | `check.sh` 调用的初始化脚本 |
| `bench.py` | 镜像测速（ghfast / jsdelivr / raw-ip / ghproxy 对比） |

`sitecustomize.py` 里的 `_wanted()` 只在 `sys.argv[0]` 是 `pugwash` 或环境变量 `BANANA_PMFIX=1` 时生效，
**不会污染其他 Python 程序**。

## 四、部署

### 4.1 首次部署

```bash
# 1. 放修复文件
mkdir -p /data/portmaster-fix
cp sitecustomize.py mirror.conf hm_check.py check.sh /data/portmaster-fix/

# 2. 备份并替换入口脚本
cp /data/roms/ports/PortMaster.sh /data/roms/ports/PortMaster.sh.bananaos-bak
cp PortMaster.sh /data/roms/ports/PortMaster.sh
chmod +x /data/roms/ports/PortMaster.sh

# 3. 验证（不开显示，约 1-3 分钟）
sh /data/portmaster-fix/check.sh
# 正常结尾：
#   HarbourMaster OK in N s
#   ports total: 1587
```

注意：站点入口 `/data/roms/ports/PortMaster.sh` 是 BananaOS 装系统时放的，
**从商店重装 PortMaster 可能被重写**，届时要补回那行 `export PYTHONPATH=...`。

### 4.2 换镜像 / 排查

```bash
# 改镜像（按顺序试，第一行优先）
vi /data/portmaster-fix/mirror.conf

# 看走了哪个镜像、哪些请求失败
tail -30 /data/portmaster-fix/mirror.log

# 测哪个镜像最快
python3 /data/portmaster-fix/bench.py
```

当前配置 `https://ghfast.top/`。可用备选：`https://gh-proxy.com/`、
`https://cdn.jsdelivr.net/gh/...`（jsdelivr 要改 URL 拼接，见 `bench.py`）。

### 4.3 还原

```bash
mv /data/roms/ports/PortMaster.sh.bananaos-bak /data/roms/ports/PortMaster.sh
rm -rf /data/portmaster-fix
```

## 五、关于 32 位 Ports（重要提醒）

这套修复只解决**网络与启动**问题，**不改变架构兼容性**。

BananaOS 是纯 64 位系统，缺 32 位用户空间（`ld-linux-armhf.so.3`、`/lib32`、`/usr/lib32`）
和 32 位 Mali 驱动。标记 `PORT_32BIT="Y"` 的移植（比如 God of War Collection）即使 PortMaster
能正常打开，启动仍会卡在 `nxpm-nextos: cannot execute: required file not found`（status=84）。

我们在战神上走通的办法是：**自己搭一套 32 位 armhf 兼容根 + 打 GPU 白名单补丁**（见另一个包
`gow-patch-reusable.zip`），跟 PortMaster 无关。纯 32 位的普通 PortMaster 游戏在这台机器上依然跑不了。

## 六、实测记录

- 2026-11-15 首次部署：闪退 → 正常进菜单，pugwash 能拉到 1587 个移植。
- 2026-11-15 至 12-04：经历 0.5.3.4 → 0.5.3.6 → 0.6.0 多次 A/B 槽刷机，修复文件在 `/data` 分区，
  **刷机后全部保留**，入口脚本未被改写，PortMaster 正常。
- 2026-12-04 复核：`/data/portmaster-fix/` 六个文件齐全，入口 `export PYTHONPATH` 在，
  `/roms/ports/PortMaster/exlibs` 存在（sitecustomize 能找到 requests）。
