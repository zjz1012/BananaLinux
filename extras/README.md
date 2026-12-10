# BananaOS 中文社区可选增强外挂（Extras）

本目录收录面向国内玩家的可选 `/data` 外挂（**不改内核、不改系统分区**，刷机升级后依然有效）。
- **外挂作者**：`portmaster-optimize` & `armhf-compat`（**LQ**）、`syncthing` 外挂版（**Zhimiao**）
- **打包下载页**：[Releases — extras-v1](https://github.com/zjz1012/BananaLinux/releases/tag/extras-v1)

---

## 1. PortMaster 国内防闪退与加速（推荐所有玩家）
- **下载**：[portmaster-optimize.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/portmaster-optimize.zip)
- **怎么用（复制两处即可）**：
  1. 解压后，将 `sitecustomize.py`、`mirror.conf`、`hm_check.py`、`check.sh` 复制到 TF 卡数据分区的 **`portmaster-fix/`** 文件夹（没有就新建一个）；
  2. 将 `PortMaster.sh` 复制到 TF 卡数据分区的 **`roms/ports/`** 文件夹，覆盖原文件即可。

> 详细原理与换镜像方法见 [portmaster-optimize/README.md](portmaster-optimize/README.md)。

---

## 2. armhf 32 位游戏兼容环境（进阶折腾向）
- **下载**：[armhf-compat-full.tar.gz](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/armhf-compat-full.tar.gz)（83 MB，已内置完整 32 位运行库）
- **怎么用**：
  1. 解压后得到 `a32` 文件夹，整个复制到 TF 卡数据分区的根目录（即掌机内的 **`/data/a32/`**）；
  2. 电脑 SSH 连上掌机执行一次 `sh /data/a32/mkroot.sh` 初始化，之后通过 `sh /data/a32/launch.sh` 启动 32 位移植游戏。

> 详细技术文档见 [armhf-compat/README.md](armhf-compat/README.md)。

---

## 3. Syncthing 跨设备同步存档（纯 `/data` 外挂版）
- **下载**：[syncthing-addon.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/syncthing-addon.zip)（已内置官方 ARM64 版 Syncthing）
- **怎么用（免 SSH）**：
  1. 解压得到 `syncthing` 文件夹复制到 TF 卡数据分区根目录（`/data/syncthing/`），并把其中的 `Syncthing.sh` 复制到 `roms/ports/`；
  2. 在掌机 **Ports** 列表点一下 `Syncthing` 开启（再点一下关闭），手机/电脑浏览器打开 **`http://掌机IP:8384`** 即可配对同步 `/data/saves`。

> 详细命令见 [syncthing/README.md](syncthing/README.md)。

---

## 4. 完整拼音输入法热加载外挂（带图形开关 + 版本安全锁）
- **核心补丁与热加载作者**：**LQ** ｜ **图形开关与版本安全锁**：**Zhimiao**
- **下载**：[pinyin-loader-full.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/pinyin-loader-full.zip)（适用 BananaOS 0.6.0 / 0.6.0.1）
- **怎么用（免刷机、免 SSH）**：
  1. 解压得到 `pinyin-loader` 文件夹复制到 TF 卡数据分区根目录（`/data/pinyin-loader/`），并把其中的 `拼音输入法.sh` 复制到 `roms/ports/`；
  2. 在掌机 **Ports** 列表打开 `拼音输入法`，按 `A` 一键启用或恢复原版 UI（未来升到未适配大版本会自动锁定防黑屏）。

> 详细说明见 [pinyin-loader/README.md](pinyin-loader/README.md)。

---

## 5. LinkSave 游戏内存档同步（WebDAV · 纯 `/data` 外挂版）
- **同步程序上游**：[luguiyi/LinkSave](https://github.com/luguiyi/LinkSave)（**luguiyi**，GPL-3.0）｜**BananaOS 外挂与像素界面**：**Zhimiao**
- **下载**：[linksave-addon.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/linksave-addon.zip)
- **怎么用**：
  1. 解压得到 `linksave` 文件夹复制到 TF 卡数据分区根目录（`/data/linksave/`），并把里面的 `LinkSave.sh` 复制到 `roms/ports/`；
  2. 编辑 `/data/linksave/Config/config.toml` 填写 WebDAV 信息，在掌机 **Ports** 打开 `LinkSave` 按 `A` 同步游戏内存档。

> 详细说明见 [linksave/README.md](linksave/README.md)。

---

## 6. NDS 暖色 4 倍子像素着色器（4xLCD Subpixel Warm）
- **原着色器**：GammaOS 4xLCD Subpixel Warm ｜**BananaOS 移植**：**Zhimiao**
- **下载**：[4xlcd-subpixel-warm.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/4xlcd-subpixel-warm.zip)（适用 0.6.0 及以上，含 0.7.0，SuperDrastic 与 BananaDS 通用）
- **怎么用**：
  1. 解压后将 `4xlcd-subpixel-warm.frag` 复制到 TF 卡 **`/data/banana/shaders/`**（没有就新建）；
  2. 在掌机 **设置 > Nintendo DS > 着色器** 中选择 **4xlcd-subpixel-warm（存储卡）** 即可。
