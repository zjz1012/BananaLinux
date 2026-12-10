# BananaOS 中文維護分支

面向中文玩家的 BananaOS 體驗分支，適用於 Anbernic RG DS 與 RG DS Plus。上游專案是 [JorreFog/BananaLinux](https://github.com/JorreFog/BananaLinux)。本頁只說明這個體驗分支，不代表上游正式版。

簡體中文與繁體中文可以在系統裡切換。簡體說明見 [README.md](README.md)。

> [!WARNING]
> 這是體驗版，基於上游 Beta 0.6.0，並加了國內區改動。編譯測試通過後，安裝包會發在**本分支自己的 Releases**，不會發到 `main`。已有系統請用對應機型的 `.update.tar` 升級，遊戲、存檔和設定留在資料分割區。

## 這版新增

直接做進系統的：

- **中文遊戲名封面**：中文檔名會先對上英文原名，再去刮封面。涵蓋 NDS、GBA、GBC、GB、NES、SNES、Mega Drive、PlayStation 與 N64。
- **拼音輸入法**：搜尋時可以直接打拼音選詞，詞庫已放進系統。
- **商店國內加速**：打開原來的商店即可，自動嘗試國內鏡像，失敗則回到官方直連。商店列表仍是上游的，應用由玩家自行下載。
- **國內更新源**：線上更新只看本倉庫的 Releases，下載同樣先走國內鏡像。
- **PortMaster 國內加速**：減輕國內網路下開啟閃退、列表下載逾時的情況。
- **Syncthing 存檔同步**：放在「應用程式」裡，打開後可開關同步。配對仍用瀏覽器存取掌機的 `8384` 連接埠。
- **4xLCD 暖色子像素**：Nintendo DS 著色器。設定 > Nintendo DS > 著色器裡選 `4xlcd-subpixel-warm（儲存卡）`。RG DS Plus 上是 RGB 條紋，畫面大約是原來亮度的六成。
- **LinkSave 存檔同步**：放在「應用程式」裡，用 WebDAV 同步遊戲記憶體存檔。設定寫在 `/data/linksave/Config/config.toml`。**不要和「家庭伺服器」同時開**：兩邊都會改同一份記憶體存檔。已經配對家庭伺服器時，LinkSave 會停用，不再同步。

一併帶上的上游修正：

- Activity 能顯示中文遊戲名，介面文字走翻譯。
- 檔案總管的按鈕和說明走翻譯。
- 初次設定裡的時區名稱走翻譯。
- 遊戲時長、檔案和伺服器頁面的小時、分鐘、秒走翻譯。
- 封面站點列表不可用時，改從合集的 GitHub 取得。
- 開機時已插入的第二張 TF 卡會讀進遊戲庫。
- 簡體、繁體翻譯與上游已合併的版本一致。

## 安裝

體驗包發布後，從本倉庫 Releases 下載：

- 新刷機：對應機型的 `.img.gz`
- 已有 BananaOS：對應機型的 `.update.tar`，放到升級位置後在系統裡安裝

目前仍可使用的正式包：

- 升級包：[v0.6.0.1-zh.1](https://github.com/zjz1012/BananaLinux/releases/tag/v0.6.0.1-zh.1)
- 完整映像檔：[v0.6.0-zh.2](https://github.com/zjz1012/BananaLinux/releases/tag/v0.6.0-zh.2)

開機異常時，按 [docs/FIRST-BOOT.md](docs/FIRST-BOOT.md) 收集日誌。

## 仍可作為外掛使用

這些不進系統分割區，解壓後放到 TF 卡資料分割區即可。說明在 [`extras/`](extras/README.md)，發布頁是 [extras-v1](https://github.com/zjz1012/BananaLinux/releases/tag/extras-v1)。

- **32 位元 ARM 遊戲環境**（LQ）：體積大，繼續放在資料分割區，不進這次的系統包。
- 拼音輸入法、PortMaster 加速、Syncthing 這三項已經做進本分支系統；外掛包仍留給還沒刷這版的機器。

## 回饋

漏翻、誤譯或這版體驗裡的問題，請發到 [Issues](https://github.com/zjz1012/BananaLinux/issues)，最好附上截圖。

介面翻譯檔案：

- 繁體：[`ui/assets/lang/zh-hant.tsv`](ui/assets/lang/zh-hant.tsv)
- 簡體：[`ui/assets/lang/zh-cn.tsv`](ui/assets/lang/zh-cn.tsv)

感謝 [JorreFog](https://github.com/JorreFog) 和 BananaLinux 的貢獻者。簡體與繁體翻譯由 Majirefy、Zhimiao 維護。本倉庫沿用原專案的開源協議。
