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

## 5. 已做进国区特供系统的两项

LinkSave 和 4xLCD 暖色子像素已经在特供分支的系统里，不用再解压外挂。

- Nintendo DS 着色器选 `4xlcd-subpixel-warm（存储卡）`。
- LinkSave 在「应用」里。**不要和家庭服务器同时开**，两边都会改游戏内存档。已配对家庭服务器时，LinkSave 会停用。
