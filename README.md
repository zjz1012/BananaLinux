# BananaOS 国内中文维护分支

面向中文玩家的 BananaOS 体验分支，适用于 Anbernic RG DS 与 RG DS Plus。上游项目是 [Bananalinux/BananaLinux](https://github.com/Bananalinux/BananaLinux)。本页只说明这个体验分支，不代表上游正式版。

简体中文与繁體中文可以在系统里切换。繁体说明见 [README.zh-hant.md](README.zh-hant.md)。

> [!WARNING]
> 这是体验版，基于上游 0.7.0，并加了国内区改动。编译测试通过后，安装包会发在**本分支自己的 Releases**，不会发到 `main`。已有系统请用对应机型的 `.update.tar` 升级，游戏、存档和设置留在数据分区。

## 这版新增

国内区直接做进系统的：

- **中文游戏名封面**：中文文件名会先对上英文原名，再去刮封面。覆盖 NDS、GBA、GBC、GB、NES、SNES、Mega Drive、PlayStation 和 N64。
- **拼音输入法**：搜索时可以直接打拼音选词，词库已放进系统。
- **商店国内加速**：打开原来的商店即可，自动尝试国内镜像，失败则回到官方直连。商店列表仍是上游的，应用由玩家自行下载。
- **国内更新源**：在线更新只看本仓库的 Releases，下载同样先走国内镜像。
- **PortMaster 国内加速**：减轻国内网络下打开闪退、列表下载超时的情况。
- **Syncthing 存档同步**：放在「应用」里，打开后可开关同步。配对仍用浏览器访问掌机的 `8384` 端口。
- **4xLCD 暖色子像素**：Nintendo DS 着色器。设置 > Nintendo DS > 着色器里选 `4xlcd-subpixel-warm（存储卡）`。RG DS Plus 上是 RGB 条纹，画面大约是原来亮度的六成。
- **LinkSave 存档同步**：放在「应用」里，用 WebDAV 同步游戏内存档。配置写在 `/data/linksave/Config/config.toml`。**不要和「家庭服务器」同时开**：两边都会改同一份内存档。已经配对家庭服务器时，LinkSave 会停用，不再同步。

一并带上的上游修正：

- Activity 能显示中文游戏名，界面文字走翻译。
- 文件管理器的按钮和说明走翻译。
- 首次设置里的时区名称走翻译。
- 游戏时长、文件和服务器页面的小时、分钟、秒走翻译。
- 封面站点列表不可用时，改从合集的 GitHub 获取。
- 开机时已插入的第二张 TF 卡会读进游戏库。
- 简体、繁体翻译与上游已合并的版本一致。

## 安装

体验包发布后，从本仓库 Releases 下载：

- 新刷机：对应机型的 `.img.gz`
- 已有 BananaOS：对应机型的 `.update.tar`，放到升级位置后在系统里安装

当前仍可使用的正式包：

- 升级包：[v0.6.0.1-zh.1](https://github.com/zjz1012/BananaLinux/releases/tag/v0.6.0.1-zh.1)
- 完整镜像：[v0.6.0-zh.2](https://github.com/zjz1012/BananaLinux/releases/tag/v0.6.0-zh.2)

开机异常时，按 [docs/FIRST-BOOT.md](docs/FIRST-BOOT.md) 收集日志。

## 仍可作为外挂使用

这些不进系统分区，解压后放到 TF 卡数据分区即可。说明在 [`extras/`](extras/README.md)，发布页是 [extras-v1](https://github.com/zjz1012/BananaLinux/releases/tag/extras-v1)。

- **32 位 ARM 游戏环境**（LQ）：体积大，继续放在数据分区，不进这次的系统包。
- 拼音输入法、PortMaster 加速、Syncthing 这三项已经做进本分支系统；外挂包仍留给还没刷这版的机器。

## 反馈

漏翻、误译或这版体验里的问题，请发到 [Issues](https://github.com/zjz1012/BananaLinux/issues)，最好附上截图。

界面翻译文件：

- 简体：[`ui/assets/lang/zh-cn.tsv`](ui/assets/lang/zh-cn.tsv)
- 繁体：[`ui/assets/lang/zh-hant.tsv`](ui/assets/lang/zh-hant.tsv)

感谢 [JorreFog](https://github.com/JorreFog) 和 BananaLinux 的贡献者。简体与繁体翻译由 Majirefy、Zhimiao 维护。本仓库沿用原项目的开源协议。
