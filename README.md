<p align="center">
  <img src="docs/img/readme/banner.png" width="100%" alt="BananaOS on an RG DS Plus, showing play statistics above the system library">
</p>

# BananaOS（国内中文维护分支）

> **语言切换**：**简体中文** | [繁體中文](README.zh-hant.md) | [English](README.en.md)

本仓库 Fork 自 [Bananalinux/BananaLinux](https://github.com/Bananalinux/BananaLinux)，面向中文玩家持续维护 **BananaOS**（适用于 Anbernic RG DS / RG DS Plus 的轻量级双屏 Linux 系统）的 **简体中文（`zh-cn`）** 与 **繁體中文（`zh-hant`）** 界面翻译，并提供 **中国区特供版** 与 **可选增强外挂包**。

## 快速下载导航

| 分类 | 适用人群 | 包含内容 | 下载入口 |
| :--- | :--- | :--- | :--- |
| **【中国区特供】** | **推荐大多数国内玩家** | 基于 **v0.7.0**，内置上万条中文 ROM 封面自动刮削、拼音输入法、商店与 PortMaster 国内加速、国内 OTA、Syncthing / LinkSave 存档同步、NDS 暖色着色器 | [v0.7.0-bananaosCN（Latest）](https://github.com/zjz1012/BananaLinux/releases/tag/v0.7.0-bananaosCN)（`.img.gz` 与 `.update.tar`） |
| **【纯净汉化】** | 仅需官方原版 + 完整中文 | 同步官方 **v0.7.0** 原版功能，仅合入完整简/繁双中文翻译 | [v0.7.0-zh.1](https://github.com/zjz1012/BananaLinux/releases/tag/v0.7.0-zh.1)（`.img.gz` 完整镜像与 `.update.tar` 升级包） |
| **【增强外挂】** | 使用官方系统、按需加装功能 | 零系统分区改动，解压到 TF 卡即用（PortMaster 加速 / 32 位兼容 / Syncthing / 拼音输入法 / LinkSave 存档同步 / NDS 4xLCD 暖色着色器） | [extras-v1](https://github.com/zjz1012/BananaLinux/releases/tag/extras-v1) |

> [!TIP]
> 新刷机请下载对应机型的完整镜像（`.img.gz`）；已有旧版 BananaOS 可直接下载增量升级包（`.update.tar`）离线升级。如遇开机或系统异常，请参考 [docs/FIRST-BOOT.md](docs/FIRST-BOOT.md) 收集日志。
> 原版英文说明请查看 [README.en.md](README.en.md)。

---

## 汉化维护信息

- **汉化、补充与维护**：Majirefy、Zhimiao
- **语言文件位置**：
  - 简体中文：[`ui/assets/lang/zh-cn.tsv`](ui/assets/lang/zh-cn.tsv)（已同步至 `0.7.0` 全量词条）
  - 繁體中文：[`ui/assets/lang/zh-hant.tsv`](ui/assets/lang/zh-hant.tsv)（已同步至 `0.7.0` 全量词条）

## 当前更新内容（v0.7.0）

- **中国区特供版 [`v0.7.0-bananaosCN`](https://github.com/zjz1012/BananaLinux/releases/tag/v0.7.0-bananaosCN) 发布**：基于上游 `0.7.0` 完整整合中文 ROM 封面自动刮削、内置拼音输入法、商店与 PortMaster 国内镜像加速、国内区 OTA、Syncthing 与 LinkSave 双存档同步（均收入「应用」栏）以及 NDS 暖色 4 倍子像素着色器；
- **纯净汉化版 [`v0.7.0-zh.1`](https://github.com/zjz1012/BananaLinux/releases/tag/v0.7.0-zh.1) 同步发布**：与官方原版功能完全一致，单系统内置 **简体中文（3,291 条）** 与 **繁體中文（3,256 条）**，零缺字校验；
- **6 项可选 `/data` 增强外挂**：官方系统用户可按需单独加装，零系统分区改动，详见下方「可选增强外挂」。

## 官方 v0.7.0 主要功能更新

- **新增模拟器与商店应用**：内置 **PPSSPP 1.20.4** 独立版（PSP）与 **FinalBurn Neo**（街机 / Neo Geo / CPS-1/2/3）；商店上架 B 站客户端 **Bilinana**、**PokeDaisy 1.7.0**，RG DS 同步支持 **EasyPSP**；mGBA / BananaGBA 统一 128 KB 存档防丢档；
- **按机种 / 单游戏独立配置与设置重构**：可针对每个机种或单个游戏分别设定模拟器、双屏布局、着色器、边框、画面大小（默认 / 适应 / 像素完美 / 全屏）、色彩校正与按键；设置菜单常用项前置；
- **家长控制与全新主题**：新增 PIN 码展台模式与每日游玩时长限制；新增 **Glass（浅色/深色）**、**Plaza（浅色/深色）** 主题；首页新增「随机游戏」；商店支持 3DS / DSi 风格与深色模式；列表支持触控拖拽；
- **网络、文件共享与系统稳定性**：家庭服务器新增 **RomM** 支持；新增沙盒隔离的 **SFTP** 文件共享；新增更新后 120 秒启动试运行自动回滚机制；合盖休眠彻底暂停 PortMaster 游戏；支持非 UTF-8 编码的 NDS 压缩包。

## 可选增强外挂（中国区社区适配）

本仓库 [`extras/`](extras/README.md) 目录及 [extras-v1 发布页](https://github.com/zjz1012/BananaLinux/releases/tag/extras-v1) 收录了六项可选 `/data` 外挂（**零内核/系统分区改动，解压复制到 TF 卡即可使用**）：

- **PortMaster 国内防闪退与加速**（作者：**LQ**，推荐所有玩家）：[`extras/portmaster-optimize/`](extras/portmaster-optimize/README.md)（解决国内网络打开 PortMaster 闪退及下载超时）；
- **armhf（32 位）游戏兼容环境**（作者：**LQ**，进阶折腾向）：[`extras/armhf-compat/`](extras/armhf-compat/README.md)（已打包完整 Ubuntu 24.04 armhf 32 位运行库，支持运行 32 位 ARM 移植游戏）；
- **Syncthing 跨设备同步存档**（制作人：**Zhimiao**，纯 `/data` 外挂版，带像素风图形开关）：[`extras/syncthing/`](extras/syncthing/README.md)（内置官方 ARM64 版 Syncthing，浏览器打开 `掌机IP:8384` 即可多设备同步游戏存档）；
- **完整拼音输入法热加载外挂**（核心作者：**LQ**，图形开关与版本安全锁：**Zhimiao**，适用 0.6.0 / 0.6.0.1）：[`extras/pinyin-loader/`](extras/pinyin-loader/README.md)（免刷机、免 SSH，Ports 内打开像素风开关一键启用/恢复原版，内置版本校验防升级黑屏）；
- **LinkSave 游戏内存档同步**（上游：[luguiyi/LinkSave](https://github.com/luguiyi/LinkSave)，BananaOS 外挂与像素界面：**Zhimiao**）：[`extras/linksave/`](extras/linksave/README.md)（基于 WebDAV 跨设备同步游戏内存档，按 ROM 哈希区分，支持冲突选择覆盖方向）；
- **NDS 暖色 4 倍子像素着色器**（原着色器：GammaOS `4xLCD Subpixel Warm`，移植：**Zhimiao**，适用 0.6.0 及以上含 0.7.0）：[4xlcd-subpixel-warm.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/4xlcd-subpixel-warm.zip)（解压至 `/data/banana/shaders/`，SuperDrastic 与 BananaDS 均支持）。

## 问题反馈与协作

如果你在使用过程中发现**漏翻、误译、排版过长或术语不统一**，欢迎直接在 [Issues](https://github.com/zjz1012/BananaLinux/issues) 中提交反馈（附带截图或英文原文更佳），也可以直接发起 Pull Request 共同完善。

## 致谢

感谢 [JorreFog](https://github.com/JorreFog) 及所有 BananaLinux 贡献者打造了优秀的双屏掌机系统，感谢 **Majirefy** 与 **Zhimiao** 共同合作完成简体中文汉化与持续维护。本仓库遵循原项目的开源协议。
