# BananaOS 纯 `/data` 外挂版 Syncthing（跨设备同步存档）

- **制作人**：**Zhimiao**
- 无需改动 BananaOS 内核或系统分区，刷机升级后配置与同步关系完全保留。

## 怎么用（两步即可）
1. 下载 [`syncthing-addon.zip`](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/syncthing-addon.zip)（已内置官方 ARM64 版 Syncthing 可执行文件与脚本），解压得到 `syncthing` 文件夹，整个复制到 TF 卡数据分区根目录（即掌机内的 **`/data/syncthing/`**）。
2. SSH 连上掌机执行启动命令：
   ```sh
   sh /data/syncthing/start.sh
   ```
   然后用电脑或手机浏览器打开终端里显示的 **`http://掌机IP:8384`**，即可添加设备并选择同步 `/data/saves`（游戏存档）或 `/data/roms`。

## 常用命令
- 启动：`sh /data/syncthing/start.sh`
- 停止：`sh /data/syncthing/stop.sh`
- 查看状态与网页地址：`sh /data/syncthing/status.sh`
- 查看日志：`tail -30 /data/syncthing/syncthing.log`

> 提示：首次打开网页建议在右上角「操作 → 设置 → 图形用户界面」中设置用户名和密码。
