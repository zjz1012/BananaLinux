# BananaOS 完整拼音输入法热加载外挂（带图形开关与版本安全锁）

- **核心补丁与热加载作者**：**LQ**
- **图形开关与版本安全锁**：**Zhimiao**
- **适用系统版本**：BananaOS **0.6.0 / 0.6.0.1**（内置版本校验，未来升到未适配大版本会自动锁定防止黑屏）

## 怎么用（免刷机、免 SSH，两步即可）
1. 下载 [`pinyin-loader-full.zip`](https://github.com/zjz1012/BananaLinux/releases/download/extras-v1/pinyin-loader-full.zip)（已内置编译好的 `banana-ui-pinyin`、`pinyin-ui` 与词库 `ime.dict`）：
   - 将解压后的 `pinyin-loader` 文件夹整个复制到 TF 卡数据分区根目录（即掌机内的 **`/data/pinyin-loader/`**）；
   - 将里面的 **`拼音输入法.sh`** 复制到 TF 卡数据分区的 **`roms/ports/`** 文件夹。
2. 在掌机主界面进入 **Ports**，打开 **`拼音输入法`** 即可看到像素风开关界面：
   - 按 **`A`** 一键启用拼音输入法（或恢复官方原版 UI），界面短暂重启 1–2 秒后自动回到主菜单；
   - 按 **`B`** 返回主菜单。
