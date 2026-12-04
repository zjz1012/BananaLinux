<p align="center">
  <img src="docs/img/readme/banner.png" width="100%" alt="BananaOS on an RG DS Plus, showing play statistics above the system library">
</p>

# BananaOS（国内中文维护分支）

> **语言切换**：**简体中文** | [繁體中文](README.zh-hant.md) | [English](README.en.md)

本仓库 Fork 自 [JorreFog/BananaLinux](https://github.com/JorreFog/BananaLinux)，面向中文玩家持续维护与补充 **BananaOS**（适用于 Anbernic RG DS / RG DS Plus 的轻量级双屏 Linux 系统）的 **简体中文（`zh-cn`）** 与 **繁體中文（`zh-hant`）** 界面翻译。

> [!WARNING]
> **Beta 0.6.0 注意事项**：当前版本基于官方 **Beta 0.6.0** 构建，仍处于 Beta 测试阶段。
> - 本仓库的 [Releases 页面](https://github.com/zjz1012/BananaLinux/releases/latest) 直接提供了完整全量刷机镜像（`.img.gz`）和离线增量升级包（`.update.tar`），新刷机直接烧录对应机型的 `.img.gz`，已有旧版可直接用 `.update.tar` 升级；
> - 如遇到开机或系统级异常，请参考 [docs/FIRST-BOOT.md](docs/FIRST-BOOT.md) 收集日志以便排查。

> 原版英文说明请查看 [README.en.md](README.en.md)。

---

## 汉化维护信息

- **汉化、补充与维护**：Majirefy、Zhimiao
- **语言文件位置**：
  - 简体中文：[`ui/assets/lang/zh-cn.tsv`](ui/assets/lang/zh-cn.tsv)
  - 繁體中文：[`ui/assets/lang/zh-hant.tsv`](ui/assets/lang/zh-hant.tsv)
- **最新版本下载**：[v0.6.0-zh.2（含简/繁双中文）](https://github.com/zjz1012/BananaLinux/releases/tag/v0.6.0-zh.2)

## 当前更新内容（v0.6.0-zh.2）

- **新增完整繁體中文（`zh-hant`，共 2,844 条）**：覆盖 BananaOS 0.6.0 全部界面模块，逐字比对内置像素字体完成零缺字校验，单镜像同时内置简/繁双中文可自由切换；
- **升级至官方 v0.6.0 底子**：同步上游最新特性与修复（包含中文垂直基线对齐修复、拼音首字母搜索等），保持零源码改动；
- **全模块汉化补全（2,844 条）**：完整补齐 `0.6.0` 新增的扬声器均衡器（Speaker EQ）、DS CPU 速度、整数缩放、Game Boy 配色、GBC 色彩校正、游戏面板主题、RetroAchievements / IGDB、布局主题、文件管理、Bshare、宝可梦伴侣与成就列表等全部界面词条。

## 官方 v0.6.0 主要功能更新

- **修复 RG DS Plus 扬声器静音问题**：功放随音频播放同步启动，菜单待机后再进游戏两侧扬声器都能正常发声（#272 by VektorKnight）；
- **新增 Nintendo 3DS 专区**：双机型均支持通过 Pocket Native PC 工具套件从自有备份重建的游戏（将套件中的 `Pocket Native` 文件夹复制到 `roms/3ds`）；
- **Commodore 64 全速运行**：RG DS Plus 上可全速运行 C64，BananaFront 支持 C64 的 50 Hz 刷新率，并支持通过屏幕键盘在 C64 和 ZX Spectrum 游戏中输入；
- **双屏独立封面设置**：可为全部游戏、单个系统或单个游戏分别指定上屏与下屏的封面来源（libretro、TwilightBoxart 或 IGDB）；
- **应用商店上新**：新增 Pixelado Party（Pixelado Dev）、Banana Kana（Parzival3971）、EasyCast 与 EasyPSP（artmanul7）、PokeDaisy 及 Pocket Native；
- **社区反馈修复**：修复暂停菜单中的中日韩（CJK）游戏名显示、RG DS Plus 上 PortMaster 摇杆漂移、拆分互换 A/B 与互换 X/Y、游玩时长排除合盖时间并支持可选排除应用、SuperDrastic 换屏后触控、部分 PortMaster 移植无法启动，以及 `.7z` 格式 DS/N64 游戏支持。

## 可选增强外挂（中国区社区适配）

本仓库 [`extras/`](extras/README.md) 目录额外收录了由 **LQ** 制作的两项可选 `/data` 外挂（**零内核/系统分区改动，按需拷贝至 TF 卡即可使用**）：

- **PortMaster 国内防闪退与加速**：[`extras/portmaster-optimize/`](extras/portmaster-optimize/README.md)（解决国内网络打开 PortMaster 闪退及下载超时）；
- **armhf（32 位）游戏兼容环境**：[`extras/armhf-compat/`](extras/armhf-compat/README.md)（支持运行 32 位 ARM PortMaster 移植游戏）。

## 问题反馈与协作

如果你在使用过程中发现**漏翻、误译、排版过长或术语不统一**，欢迎直接在 [Issues](https://github.com/zjz1012/BananaLinux/issues) 中提交反馈（附带截图或英文原文更佳），也可以直接发起 Pull Request 共同完善。

## 致谢

感谢 [JorreFog](https://github.com/JorreFog) 及所有 BananaLinux 贡献者打造了优秀的双屏掌机系统，感谢 **Majirefy** 与 **Zhimiao** 共同合作完成简体中文汉化与持续维护。本仓库遵循原项目的开源协议。
