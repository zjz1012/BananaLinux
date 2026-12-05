# BananaOS 中文社区可选增强外挂（Extras）

本目录收录面向国内玩家的可选用户态外挂增强工具。**全部运行于 TF 卡 `/data` 数据分区，不修改 BananaOS 内核或只读系统分区**，系统刷机升级后依然有效，可按需自取。

- **外挂原作者**：**LQ**
- **打包下载页**：[Releases — extras-v1](https://github.com/zjz1012/BananaLinux/releases/tag/extras-v1)

## 一键下载与说明

| 外挂包 | 适用人群 | 一键下载 | 使用说明 |
| --- | --- | --- | --- |
| **PortMaster 国内防闪退与加速** | 推荐所有国内玩家 | [portmaster-optimize.zip](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/portmaster-optimize.zip) | [查看部署说明](portmaster-optimize/README.md) |
| **armhf（32 位）游戏兼容环境（含完整运行库）** | 进阶折腾向（需 SSH） | [armhf-compat-full.tar.gz](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/armhf-compat-full.tar.gz)（83 MB） | [查看部署说明](armhf-compat/README.md) |

### 简要说明
- **`portmaster-optimize.zip`**：通过 `PYTHONPATH` 注入 `sitecustomize.py`，自动将 GitHub 请求转发至国内镜像并统一捕获超时异常，解决国内网络下打开 PortMaster 闪退及下载极慢问题。
- **`armhf-compat-full.tar.gz`**：已内置从 Ubuntu 24.04 armhf 提取的完整 32 位运行库（含 Mesa Panfrost、SDL2、ALSA）与全部脚本，解压到 TF 卡 `/data/` 得到 `/data/a32/` 后，SSH 执行 `sh /data/a32/mkroot.sh` 即可构建 32 位兼容环境。
