# LinkSave 存档同步（BananaOS 纯 /data 外挂）

界面和 Syncthing 外挂是同一套像素框：标题、状态、地址、底下 A / B。

- **同步程序上游**：[luguiyi/LinkSave](https://github.com/luguiyi/LinkSave)（作者 luguiyi，GPL-3.0）
- **BananaOS 纯 /data 外挂与像素界面**：Zhimiao

## 怎么用

1. 把解压出的 `linksave` 文件夹放到 TF 卡 `/data/linksave/`。
2. 把里面的 `LinkSave.sh` 复制到 `/data/roms/ports/`。
3. 在电脑上编辑 `/data/linksave/Config/config.toml`，填 WebDAV 的 `url`、`username`、`password`、`remote_root`。没有这个文件时，先在掌机里打开一次，会生成模板。
4. 主界面进入 Ports，打开 LinkSave。按 A 同步游戏内存档，按 B 返回。

冲突时画面停住，不写文件。按 A 用本地覆盖云端，按 X 或 Y 改为下载云端。

## 同步范围

只传游戏内存档。即时存档留在掌机。

- 多数系统：`/data/saves/<游戏名>.srm`
- GBA：`/data/saves/gba/<游戏名>.srm`
- NDS：`/data/saves/nds/<游戏名>.sav`（DraStic 的 `.dsv` 仍由系统启动游戏时自己对齐）

云端按 ROM 全文哈希区分。汉化版和原版是两份存档。
