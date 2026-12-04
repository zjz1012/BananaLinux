# BananaOS 中文社区可选增强外挂（Extras）

本目录收录面向国内玩家的可选用户态外挂增强工具。**全部运行于 TF 卡 `/data` 数据分区，不修改 BananaOS 内核或只读系统分区**，系统刷机升级后依然有效，可按需自取。

- **外挂原作者**：**LQ**

## 收录列表

| 目录 | 作用说明 | 使用说明 |
| --- | --- | --- |
| [`portmaster-optimize/`](portmaster-optimize/) | **PortMaster 国内网络防闪退与加速**：通过 `PYTHONPATH` 注入 `sitecustomize.py`，自动将 GitHub 请求转发至国内镜像并统一捕获超时异常，解决国内网络下打开 PortMaster 闪退及下载极慢问题。 | [查看部署说明](portmaster-optimize/README.md) |
| [`armhf-compat/`](armhf-compat/) | **armhf（32 位）兼容环境**：在 `/data/a32root` 构建 32 位 `chroot` 兼容根，让纯 64 位 BananaOS 也能运行标记 `PORT_32BIT="Y"` 的 32 位 ARM 移植游戏（如《战神 1+2 合集》等）。 | [查看部署说明](armhf-compat/README.md) |
