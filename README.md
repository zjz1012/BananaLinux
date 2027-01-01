<p align="center">
  <img src="docs/img/readme/banner.png" width="100%" alt="BananaOS on an RG DS Plus, showing play statistics above the system library">
</p>

# BananaOS（国内中文维护分支）

> **语言切换**：**简体中文** | [繁體中文](README.zh-hant.md) | [English](README.en.md)

本仓库 Fork 自 [Bananalinux/BananaLinux](https://github.com/Bananalinux/BananaLinux)，面向中文玩家持续维护 **BananaOS**（适用于 Anbernic RG DS / RG DS Plus 的轻量级双屏 Linux 系统）的 **简体中文（`zh-cn`）** 与 **繁體中文（`zh-hant`）** 界面翻译，并提供 **中国区特供版** 与 **可选增强外挂包**。

## 下载与版本选择

> [!WARNING]
> **旧卡即使升级到 0.8.1，也不会自动修复 GPT 分区表。** Windows 刷新旧卡分区表可能导致掌机无法启动。若弹出初始化、格式化或修复提示，请取消并保留原卡。建议备份游戏、存档和配置后，将 0.8.1 完整镜像写入备用卡，确认能启动和读档后再迁移数据。详见 [分区修复与离线恢复说明](docs/0.8.1.md)。

| 版本 | 适合谁 | 下载与进度 |
|---|---|---|
| **中文特供版** · [china-edition](https://github.com/zjz1012/BananaLinux/tree/china-edition) | 需要国内镜像、中文封面、拼音输入和可选应用管理的玩家 | [下载 0.8.1 正式版](https://github.com/zjz1012/BananaLinux/releases/tag/v0.8.1-bananaosCN) |
| **纯净汉化版** · [main](https://github.com/zjz1012/BananaLinux/tree/main) | 想沿用上游系统体验，使用简体或繁体中文界面的玩家 | 源码已同步 [0.8.3](docs/0.8.3.md)，对应中文镜像尚未发布 · [查看发布页](https://github.com/zjz1012/BananaLinux/releases) |
| **社区外挂包** | 想在现有系统上单独加装工具、着色器或补丁的玩家 | [下载 extras-v1](https://github.com/zjz1012/BananaLinux/releases/tag/extras-v1) · [安装说明](extras/README.md) |

**请先核对版本名称，再选机型。** 当前特供版的更新包包含中国区功能。希望保留纯净版的玩家，请等待[发布页](https://github.com/zjz1012/BananaLinux/releases)出现标有「纯净汉化」的 0.8.1。旧版固件已下架，请勿使用旧镜像重新刷卡。

### 中文特供版 0.8.1 文件下载

| 机型 | 完整镜像 · 会覆盖目标卡 | 离线升级包 · 保留原卡分区布局 | 校验文件 |
|---|---|---|---|
| **RG DS** | [banana-rgds.img.gz](https://github.com/zjz1012/BananaLinux/releases/download/v0.8.1-bananaosCN/banana-rgds.img.gz) | [banana-rgds-0.8.1.update.tar](https://github.com/zjz1012/BananaLinux/releases/download/v0.8.1-bananaosCN/banana-rgds-0.8.1.update.tar) | [SHA256SUMS-rgds.txt](https://github.com/zjz1012/BananaLinux/releases/download/v0.8.1-bananaosCN/SHA256SUMS-rgds.txt) |
| **RG DS Plus** | [banana-rgds-plus.img.gz](https://github.com/zjz1012/BananaLinux/releases/download/v0.8.1-bananaosCN/banana-rgds-plus.img.gz) | [banana-rgds-plus-0.8.1.update.tar](https://github.com/zjz1012/BananaLinux/releases/download/v0.8.1-bananaosCN/banana-rgds-plus-0.8.1.update.tar) | [SHA256SUMS-rgds-plus.txt](https://github.com/zjz1012/BananaLinux/releases/download/v0.8.1-bananaosCN/SHA256SUMS-rgds-plus.txt) |

- **完整刷机**：核对 SHA-256 后，用支持 `.img.gz` 的写卡工具将镜像写入对应机型的存储卡。刷卡前请再次确认目标盘。
- **在线升级**：旧版中文特供用户进入「设置 → 系统 → 更新 → 检查更新」。
- **离线升级**：将对应机型的 `.update.tar` 原文件放入卡上的 `banana/updates/`，再从系统更新菜单安装。升级前请备份重要数据。

启动异常时，可按[首次启动排查指南](docs/FIRST-BOOT.md)收集日志。

## 中国区应用管理

当前开发分支已将文件管理器切换为 [CananaFileManager](https://github.com/acggxx/CananaFileManager)，内置 EasyRPG 0.8.0，新增可选的 [BananOS-PC98](https://github.com/zjz1012/bananos-pc98)。RG DS 可选 10 款，RG DS Plus 可选 11 款。PocketRM 可通过商店安装。

以下清单对应已发布的 **0.8.1 特供版**。**RG DS 可选 9 款，RG DS Plus 可选 10 款**。全新安装默认勾选 NetBoost 和 BananaFileManager。安装可以离线完成，音乐、视频和同步等在线服务仍需联网。

| 用途 | 可选应用 | 使用提示 |
|---|---|---|
| 网络与传文件 | NetBoost、[BananaFileManager 2.3](https://github.com/acggxx/BananaFileManager) | 检查镜像连通性、配置局域网代理，或用手机扫描下屏二维码传文件 |
| 存档同步 | Syncthing、LinkSave | 按需选择设备间同步或 WebDAV，避免同时写入同一份存档 |
| 视觉小说与 RPG | ONScripter Yuri、[EasyRPG 0.6.4](https://github.com/xboo1985/easyrpg-banana) | 游戏分别放入 `roms/ons/` 和 `roms/easyrpg/`。EasyRPG 支持 RPG Maker 2000 / 2003 |
| 双屏影音与阅读 | [Qmunana 1.2.1](https://github.com/Majirefy/Qmunana)、[Bilinana 1.1.7](https://github.com/Majirefy/Bilinana)、[Manganana 1.0.2](https://github.com/Majirefy/Manganana) | QQ 音乐、哔哩哔哩和双页漫画阅读 |
| 遮罩切换 | BezelSwitch（仅 Plus） | 预览并切换 8 套 1024×768 边框，修复了首次使用后入口失效的问题 |

首次进入向导时，按 **A** 勾选，按 **X 或 START** 应用更改。按 **B** 或闲置 60 秒可跳过，之后在「应用 → 中国区应用管理」重新打开。

**ONScripter Yuri 更新方式**　支持商店接管的国区固件可用向导离线安装 2.0.0，之后在 CananaFileManager 的国区商店刷新目录、检查更新。旧向导的标准安装会在开机时自动登记。商店升级后，再用向导修复会优先保留较新版本。游戏仍放在 `roms/ons/`，卸载保留游戏和存档。自定义机种配置或核心可能需要手动维护。

> [!IMPORTANT]
> **取消已安装项目的勾选并确认，会卸载该项目。** 只想加装新应用时，请保留原有勾选。标为「外部安装」的应用由商店或用户自行维护。

## 汉化维护

Majirefy、Zhimiao 共同维护[简体中文](ui/assets/lang/zh-cn.tsv)和[繁體中文](ui/assets/lang/zh-hant.tsv)。欢迎在 [Issues](https://github.com/zjz1012/BananaLinux/issues) 反馈漏译、误译或文字截断，附上机型、系统版本和截图即可。

## 可选增强外挂（中国区社区适配）

请先查看各项目的适用机型及系统版本。部分补丁仅支持旧版固件，0.8.1 用户请勿强行加载。

- **国内网络检测与代理接入（外挂）**（作者：**Zhimiao**，推荐国内玩家）：[zjz1012/bananaos-net-boost](https://github.com/zjz1012/bananaos-net-boost) · [直接下载 net-boost-full.zip](https://github.com/zjz1012/bananaos-net-boost/releases/latest/download/net-boost-full.zip)（解决商店加载慢/下载失败、PortMaster 闪退与超时、在线更新拉不动三类问题；支持接入局域网 Clash/软路由并在断开时自动回退 GitHub 镜像/直连，自带像素风连通性检测界面，可一键还原）；

- **PortMaster 国内防闪退与加速**（作者：**LQ**，推荐所有玩家）：[`extras/portmaster-optimize/`](extras/portmaster-optimize/README.md)（解决国内网络打开 PortMaster 闪退及下载超时）；
- **armhf（32 位）游戏兼容环境**（作者：**LQ**，进阶折腾向）：[`extras/armhf-compat/`](extras/armhf-compat/README.md)（已打包完整 Ubuntu 24.04 armhf 32 位运行库，支持运行 32 位 ARM 移植游戏）；
- **Syncthing 跨设备同步存档**（制作人：**Zhimiao**，纯 `/data` 外挂版，带像素风图形开关）：[`extras/syncthing/`](extras/syncthing/README.md)（内置官方 ARM64 版 Syncthing，浏览器打开 `掌机IP:8384` 即可多设备同步游戏存档）；
- **完整拼音输入法热加载外挂**（核心作者：**LQ**，图形开关与版本安全锁：**Zhimiao**，适用 0.6.0 / 0.6.0.1）：[`extras/pinyin-loader/`](extras/pinyin-loader/README.md)（免刷机、免 SSH，Ports 内打开像素风开关一键启用/恢复原版，内置版本校验防升级黑屏）；
- **LinkSave 游戏内存档同步**（上游：[luguiyi/LinkSave](https://github.com/luguiyi/LinkSave)，BananaOS 外挂与像素界面：**Zhimiao**）：[`extras/linksave/`](extras/linksave/README.md)（基于 WebDAV 跨设备同步游戏内存档，按 ROM 哈希区分，支持冲突选择覆盖方向）；
- **NDS 暖色 4 倍子像素着色器**（原着色器：GammaOS `4xLCD Subpixel Warm`，移植：**Zhimiao**，适用 0.6.0 及以上版本）：[4xlcd-subpixel-warm.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/4xlcd-subpixel-warm.zip)（解压至 `/data/banana/shaders/`，SuperDrastic 与 BananaDS 均支持）；
- **NDS 原色 4 倍子像素着色器**（作者：**LQ**，中性色温原色版，适用 0.6.0 及以上版本，已内置于中国区特供版）：[4xlcd-subpixel-original.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/4xlcd-subpixel-original.zip)（解压至 `/data/banana/shaders/`，SuperDrastic 与 BananaDS 均支持）；
- **BananaOS 管理器（Windows PC 端工具）**（作者：**香香猛男**）：[BananaOS-Manager-win64.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/BananaOS-Manager-win64.zip)（Windows 64 位电脑端图形管理工具，解压后直接运行 `BananaOS管理器.exe`）；
- **GBAds 遮罩切换器（轻量化优化版）**（原开发者：**香香猛男**，实现与优化：**Zhimiao**，适用 RG DS Plus，已内置于中国区特供版）：[bezelswitch-addon.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/bezelswitch-addon.zip)（内置 8 套 1024×768 GBA DS 边框遮罩与实时预览界面，瘦身至 4.1 MB，解压至 TF 卡根目录后在「应用」栏打开）；
- **DraStic / SuperDrastic 中文补丁包**（作者：**xboo1985**，适用 BananaOS 0.7.0）：[xboo1985/DraStic_CN_BananaOS](https://github.com/xboo1985/DraStic_CN_BananaOS)（菜单、选项、按键页与金手指名称全中文，带六档倍速，支持一键安装与一键还原）；
- **Banana Player 简体中文汉化补丁**（作者：**xboo1985**）：[xboo1985/banana-player-zh](https://github.com/xboo1985/banana-player-zh)（双屏媒体播放器 Banana Player 的简体中文汉化，含 576 条词条表与预编译 aarch64 二进制）；
- **[CananaFileManager 中文文件管理器](https://github.com/acggxx/CananaFileManager)**（acggxx）支持扫码传文件、封面管理、商店管理和防休眠。同一局域网可访问 `http://掌机IP:8081/` 或 `https://掌机IP:8444/`。

  旧版用户升级后，在中国区应用管理中勾选 CananaFileManager 并应用。系统会移除识别出的旧版入口，将不再被其他入口使用的旧版程序和数据备份到 `/data/store/backup/bananafilemanager`（重名时追加时间戳），保留自定义脚本。新版使用独立的数据目录。商店可按 START 刷新。

## 社区贡献者与致谢

感谢 [JorreFog](https://github.com/JorreFog) 及所有 BananaLinux 贡献者打造了优秀的双屏掌机系统，也感谢以下中文社区开发者共同完善汉化、外挂与生态：

<table>
  <tr>
    <td align="center"><a href="https://github.com/zjz1012"><img src=".github/contributors/zjz1012.svg" width="56" height="56" alt="Zhimiao" /><br /><sub><b>Zhimiao</b></sub></a><br /><sub>汉化 / 特供版 / 外挂</sub></td>
    <td align="center"><a href="https://github.com/Majirefy"><img src=".github/contributors/Majirefy.svg" width="56" height="56" alt="Majirefy" /><br /><sub><b>Majirefy</b></sub></a><br /><sub>汉化维护 / 原生应用</sub></td>
    <td align="center"><a href="https://github.com/acggxx"><img src=".github/contributors/acggxx.svg" width="56" height="56" alt="LQ (acggxx)" /><br /><sub><b>LQ (acggxx)</b></sub></a><br /><sub>PortMaster / 拼音 / 文件服务</sub></td>
    <td align="center"><a href="https://github.com/xboo1985"><img src=".github/contributors/xboo1985.svg" width="56" height="56" alt="xboo1985" /><br /><sub><b>xboo1985</b></sub></a><br /><sub>DraStic / 播放器汉化</sub></td>
    <td align="center"><a href="https://github.com/luguiyi"><img src=".github/contributors/luguiyi.svg" width="56" height="56" alt="luguiyi" /><br /><sub><b>luguiyi</b></sub></a><br /><sub>LinkSave 上游</sub></td>
  </tr>
</table>

本仓库遵循原项目的开源协议。
