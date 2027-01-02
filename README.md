<p align="center">
  <img src="docs/img/readme/banner.png" width="100%" alt="BananaOS on an RG DS Plus, showing play statistics above the system library">
</p>

# BananaOS 0.8.3（国内中文维护分支）

> **语言切换**：**简体中文** | [繁體中文](README.zh-hant.md) | [English](README.en.md)

本仓库 Fork 自 [Bananalinux/BananaLinux](https://github.com/Bananalinux/BananaLinux)，面向中文玩家持续维护 **BananaOS**（适用于 Anbernic RG DS / RG DS Plus 的轻量级双屏 Linux 系统）的 **简体中文（`zh-cn`）** 与 **繁體中文（`zh-hant`）** 界面翻译，并提供 **中国区特供版** 与 **可选增强外挂包**。

## 下载与版本选择

> [!TIP]
> **已刷入中文特供版 0.8.1 的玩家，现在可直接 OTA 升级至 0.8.3，无需重新刷卡。** 进入「设置 → 系统 → 更新 → 检查更新」即可。没有网络时，也可使用对应机型的离线升级包。
>
> 重新刷卡的提示针对 0.8.1 的旧卡 GPT 分区表修复。OTA 会更新系统，保留原有分区布局。仍在使用旧分区表的玩家请参考[分区修复与离线恢复说明](docs/0.8.1.md)，遇到 Windows 初始化或格式化提示请取消。

| 版本 | 适合谁 | 下载与进度 |
|---|---|---|
| **中文特供版 0.8.3** · [china-edition](https://github.com/zjz1012/BananaLinux/tree/china-edition) | 需要国内镜像、中文封面、拼音输入和可选应用管理的玩家 | [下载正式版](https://github.com/zjz1012/BananaLinux/releases/tag/v0.8.3-bananaosCN) · 支持 OTA |
| **纯净汉化版 0.8.3** · [main](https://github.com/zjz1012/BananaLinux/tree/main) | 想沿用上游系统体验，使用简体或繁体中文界面的玩家 | **敬请期待，近期发布。** |
| **社区外挂包** | 想在现有系统上单独加装工具、着色器或补丁的玩家 | [下载 extras-v1](https://github.com/zjz1012/BananaLinux/releases/tag/extras-v1) · [安装说明](extras/README.md) |

**请先核对版本，再选机型。** 纯净汉化版保留上游系统体验。中文特供版另含国区商店、拼音输入和文件管理工具。希望保留纯净版的玩家，请使用对应的纯净汉化版升级包。

### 中文特供版 0.8.3 文件下载

| 机型 | 完整镜像 · 会覆盖目标卡 | 离线升级包 · 保留原卡分区布局 | 校验文件 |
|---|---|---|---|
| **RG DS** | [banana-rgds.img.gz](https://github.com/zjz1012/BananaLinux/releases/download/untagged-52693b2cc684355dd167/banana-rgds.img.gz) | [banana-rgds-0.8.3.update.tar](https://github.com/zjz1012/BananaLinux/releases/download/untagged-52693b2cc684355dd167/banana-rgds-0.8.3.update.tar) | [SHA256SUMS-rgds.txt](https://github.com/zjz1012/BananaLinux/releases/download/untagged-52693b2cc684355dd167/SHA256SUMS-rgds.txt) |
| **RG DS Plus** | [banana-rgds-plus.img.gz](https://github.com/zjz1012/BananaLinux/releases/download/untagged-52693b2cc684355dd167/banana-rgds-plus.img.gz) | [banana-rgds-plus-0.8.3.update.tar](https://github.com/zjz1012/BananaLinux/releases/download/untagged-52693b2cc684355dd167/banana-rgds-plus-0.8.3.update.tar) | [SHA256SUMS-rgds-plus.txt](https://github.com/zjz1012/BananaLinux/releases/download/untagged-52693b2cc684355dd167/SHA256SUMS-rgds-plus.txt) |

**可按以下方式安装，操作前请备份重要数据。**

- **完整刷机**：核对 SHA-256 后，用支持 `.img.gz` 的写卡工具将镜像写入对应机型的存储卡。刷卡前请再次确认目标盘。
- **在线升级**：旧版中文特供用户进入「设置 → 系统 → 更新 → 检查更新」。
- **离线升级**：将对应机型的 `.update.tar` 原文件放入卡上的 `banana/updates/`，再从系统更新菜单安装。升级前请备份重要数据。

启动异常时，可按[首次启动排查指南](docs/FIRST-BOOT.md)收集日志。

### 0.8.3 更新亮点

- **系统与模拟器**：改善合盖休眠、唤醒后的无线重连和低电量处理，更新 BananaDS 至 0.6.0、EasyPSP 至 0.0.5、EasyCast 至 0.3.3。详见[上游版本说明](docs/0.8.3.md)。
- **中文界面**：补齐简体和繁体中文的主题设置翻译，主题预览也会跟随界面语言。
- **国区商店**：本次整理了 [37 款应用的中文简介](https://github.com/zjz1012/BananaLinux/blob/china-edition/store/catalog.zh-CN.json)。掌机和 CFM 网页端均可按需安装应用，实际清单以联网刷新结果为准。

## 中国区应用管理

### 国区常驻内置应用 · CananaFileManager（CFM 1.2.1）

**从 0.8.3 起，中文特供版将持续内置 [CananaFileManager](https://github.com/acggxx/CananaFileManager)。** 首次启动或 OTA 升级后，系统自动安装或迁移 CFM，保留已安装的更高版本。网页服务由你按需开启。

在掌机上打开「应用 → CananaFileManager」，按 **A** 启动服务。手机连接同一 Wi-Fi 后扫描下屏二维码，电脑也可直接访问 `http://掌机IP:8081/`。

| 功能 | 使用方法 |
|---|---|
| **文件管理** | 在浏览器中管理两张卡上的游戏和存档，支持断点续传、文件夹打包下载和在线编辑文本。传输进度可在下屏查看。 |
| **USB 直连** | 用 USB 数据线连接掌机和电脑，在 CFM 开启 USB 有线模式（RNDIS）。电脑识别 USB 网卡后，按掌机显示的地址打开网页，无需 Wi-Fi 即可传文件。 |
| **网页版商店** | 读取国区商店目录，查看安装状态，安装、更新或卸载应用。也可导入本地应用和 Ports 压缩包。 |
| **主题管理** | 在线浏览 [BananaThemes](https://github.com/zjz1012/BananaThemes) 或批量导入本地 ZIP，在本地主题库预览上下屏效果并应用主题。 |
| **LinkRom 在线封面刮削（试用）** | 刮削游戏，跳过已有封面，在线补齐缺失封面并写回游戏所在卡。也可直接匹配本地封面。每人每天100点刮削额度，刮削库持续更新中 |

> [!NOTE]
> CFM 网页默认无需登录，请只在可信局域网使用，用完再按 **A** 关闭服务。**LinkRom 在线刮削目前为试用服务**，首次绑定时会上传芯片序列号和 Wi-Fi MAC 地址，刮削额度以服务页面显示为准。

### 首次安装向导与中国区应用管理

两款机型都随系统提供以下 **4 款工具**。CFM 在向导启动前自动安装，因此首次开机只需选择另外 3 款。进入「应用 → 中国区应用管理」可查看全部 4 款。

| 软件 | 用途 | 首次安装方式 |
|---|---|---|
| CananaFileManager（CFM） | 文件、应用、主题与游戏封面管理 | 自动安装，无需勾选 |
| NetBoost | 网络自检与代理接入 | 默认勾选 |
| Syncthing | 跨设备同步存档 | 按需勾选 |
| LinkSave | 通过 WebDAV 同步游戏内存档 | 按需勾选 |

首次进入向导时，按 **A** 勾选，按 **X 或 START** 应用更改。按 **B** 或闲置 60 秒可跳过，之后在「应用 → 中国区应用管理」重新打开。

> [!IMPORTANT]
> **取消已安装项目的勾选并确认，会卸载该项目。** 只想加装新应用时，请保留原有勾选。标为「外部安装」的应用由商店或用户自行维护。

### 国区商店软件列表（37 款）

以下为 0.8.3 整理时的[国区商店目录](https://github.com/zjz1012/BananaLinux/blob/china-edition/store/catalog.json)，包含部分系统内置应用。可在掌机商店或 CFM 网页版商店查看，具体以当前机型刷新后的清单为准。

| 分类 | 软件名称 |
|---|---|
| 模拟器与游戏运行工具（13） | GBA DS、EasyCast、EasyPSP、Peel 3DS、Pocket Native、PokeDaisy、Neroli、PocketMZ、EasyRPG、BananOS-DOS、BananOS-PC98、PocketRM、ONScripter Yuri |
| 影音、直播与阅读（8） | Qmunana、eReaderDS、Banana Player、Bilinana、Manganana、Banana Air、Twinana、CMP |
| 文件、存档与系统工具（6） | SaveDeck、Poketool、Bshare、PortMaster、CananaFileManager、RG DS SSH |
| 浏览、通信与串流（4） | BananaBrowser、BananaDeck、Moonlight、BananaChat |
| 游戏与学习（6） | Pixelado Party、Banana Kana、Döda Kvarter、TOUGE Pocket、仙剑奇侠传四 · OpenPAL4、Balatro Native |

## 汉化维护

Majirefy、Zhimiao 共同维护[简体中文](ui/assets/lang/zh-cn.tsv)和[繁體中文](ui/assets/lang/zh-hant.tsv)。欢迎在 [Issues](https://github.com/zjz1012/BananaLinux/issues) 反馈漏译、误译或文字截断，附上机型、系统版本和截图即可。

## 可选增强外挂（中国区社区适配）

请先查看各项目的适用机型及系统版本。部分补丁仅支持旧版固件，0.8.3 用户请勿强行加载。

- **国内网络检测与代理接入（外挂）**（作者：**Zhimiao**，推荐国内玩家）：[zjz1012/bananaos-net-boost](https://github.com/zjz1012/bananaos-net-boost) · [直接下载 net-boost-full.zip](https://github.com/zjz1012/bananaos-net-boost/releases/latest/download/net-boost-full.zip)（解决商店加载慢/下载失败、PortMaster 闪退与超时、在线更新拉不动三类问题；支持接入局域网 Clash/软路由并在断开时自动回退 GitHub 镜像/直连，自带像素风连通性检测界面，可一键还原）；

- **PortMaster 国内防闪退与加速**（作者：**LQ**，推荐所有玩家）：[`extras/portmaster-optimize/`](extras/portmaster-optimize/README.md)（解决国内网络打开 PortMaster 闪退及下载超时）；
- **armhf（32 位）游戏兼容环境**（作者：**LQ**，进阶折腾向）：[`extras/armhf-compat/`](extras/armhf-compat/README.md)（已打包完整 Ubuntu 24.04 armhf 32 位运行库，支持运行 32 位 ARM 移植游戏）；
- **Syncthing 跨设备同步存档**（制作人：**Zhimiao**，纯 `/data` 外挂版，带像素风图形开关）：[`extras/syncthing/`](extras/syncthing/README.md)（内置官方 ARM64 版 Syncthing，浏览器打开 `掌机IP:8384` 即可多设备同步游戏存档）；
- **完整拼音输入法热加载外挂**（核心作者：**LQ**，图形开关与版本安全锁：**Zhimiao**，适用 0.6.0 / 0.6.0.1）：[`extras/pinyin-loader/`](extras/pinyin-loader/README.md)（免刷机、免 SSH，Ports 内打开像素风开关一键启用/恢复原版，内置版本校验防升级黑屏）；
- **LinkSave 游戏内存档同步**（上游：[luguiyi/LinkSave](https://github.com/luguiyi/LinkSave)，BananaOS 外挂与像素界面：**Zhimiao**）：[`extras/linksave/`](extras/linksave/README.md)（基于 WebDAV 跨设备同步游戏内存档，按 ROM 哈希区分，支持冲突选择覆盖方向）；
- **NDS 暖色 4 倍子像素着色器**（原着色器：GammaOS `4xLCD Subpixel Warm`，移植：**Zhimiao**，适用 0.6.0 及以上版本）：[4xlcd-subpixel-warm.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/4xlcd-subpixel-warm.zip)（解压至 `/data/banana/shaders/`，SuperDrastic 与 BananaDS 均支持）；
- **NDS 原色 4 倍子像素着色器**（作者：**LQ**，中性色温原色版，适用 0.6.0 及以上版本，已内置于中国区特供版）：[4xlcd-subpixel-original.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/4xlcd-subpixel-original.zip)（解压至 `/data/banana/shaders/`，SuperDrastic 与 BananaDS 均支持）；
- **BananaOS 管理器（Windows PC 端工具）**（作者：**香香猛男**）：[BananaOS-Manager-win64.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/BananaOS-Manager-win64.zip)（Windows 64 位电脑端图形管理工具，解压后直接运行 `BananaOS管理器.exe`）；
- **GBAds 遮罩切换器（轻量化优化版）**（原开发者：**香香猛男**，实现与优化：**Zhimiao**，适用 RG DS Plus）：[bezelswitch-addon.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/bezelswitch-addon.zip)（内置 8 套 1024×768 GBA DS 边框遮罩与实时预览界面，瘦身至 4.1 MB，解压至 TF 卡根目录后在「应用」栏打开）；
- **DraStic / SuperDrastic 中文补丁包**（作者：**xboo1985**，适用 BananaOS 0.7.0）：[xboo1985/DraStic_CN_BananaOS](https://github.com/xboo1985/DraStic_CN_BananaOS)（菜单、选项、按键页与金手指名称全中文，带六档倍速，支持一键安装与一键还原）；
- **Banana Player 简体中文汉化补丁**（作者：**xboo1985**）：[xboo1985/banana-player-zh](https://github.com/xboo1985/banana-player-zh)（双屏媒体播放器 Banana Player 的简体中文汉化，含 576 条词条表与预编译 aarch64 二进制）；
- **CananaFileManager 文件管理器**（作者：**LQ / acggxx**）：[acggxx/CananaFileManager](https://github.com/acggxx/CananaFileManager)（中文特供版已内置，支持文件管理、USB 直连、网页版商店、主题管理和 LinkRom 在线封面刮削（试用））。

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
