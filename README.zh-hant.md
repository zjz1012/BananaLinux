<p align="center">
  <img src="docs/img/readme/banner.png" width="100%" alt="BananaOS on an RG DS Plus, showing play statistics above the system library">
</p>

# BananaOS（中文維護分支）

> **語言切換**：[简体中文](README.md) | **繁體中文** | [English](README.en.md)

本倉庫 Fork 自 [JorreFog/BananaLinux](https://github.com/JorreFog/BananaLinux)，面向中文玩家持續維護與補充 **BananaOS**（適用於 Anbernic RG DS / RG DS Plus 的輕量級雙螢幕 Linux 系統）的 **簡體中文（`zh-cn`）** 與 **繁體中文（`zh-hant`）** 介面翻譯。

> [!WARNING]
> **0.7.0 注意事項**：目前純淨漢化版基於上游 **0.7.0** 建構。
> - 本倉庫的 [Releases 頁面](https://github.com/zjz1012/BananaLinux/releases/latest) 直接提供完整全量刷機映像檔（`.img.gz`）與離線增量升級包（`.update.tar`），新刷機直接燒錄對應機型的 `.img.gz`，已有舊版可直接用 `.update.tar` 升級；
> - 單一映像檔已同時內建 **簡體中文** 與 **繁體中文**，進入系統後可於設定中自由切換；
> - 如遇到開機或系統級異常，請參考 [docs/FIRST-BOOT.md](docs/FIRST-BOOT.md) 收集日誌以便排查。

---

## 漢化維護資訊

- **漢化、補充與維護**：Majirefy、Zhimiao
- **語言檔案位置**：
  - 繁體中文：[`ui/assets/lang/zh-hant.tsv`](ui/assets/lang/zh-hant.tsv)
  - 簡體中文：[`ui/assets/lang/zh-cn.tsv`](ui/assets/lang/zh-cn.tsv)
- **最新版本下載**：
  - 純淨漢化（完整映像檔與升級包）：[v0.7.0-zh.1](https://github.com/zjz1012/BananaLinux/releases/tag/v0.7.0-zh.1)
  - 可選增強外掛包：[extras-v1](https://github.com/zjz1012/BananaLinux/releases/tag/extras-v1)

## 目前更新內容（v0.7.0-zh.1）

- **同步上游 v0.7.0**：設定改為按機種分別配置；畫面大小有預設、適應、像素完美、全螢幕；非 UTF-8 的 NDS 壓縮包可以打開。完整映像檔與升級包都在 [v0.7.0-zh.1](https://github.com/zjz1012/BananaLinux/releases/tag/v0.7.0-zh.1)。
- **簡體 3291 條、繁體 3256 條**：同一映像檔內建兩種中文，可在設定裡切換。
- 上一檔純淨漢化升級包仍在 [v0.6.0.1-zh.2](https://github.com/zjz1012/BananaLinux/releases/tag/v0.6.0.1-zh.2)。

## 官方 v0.6.0 主要功能更新

- **修復 RG DS Plus 喇叭靜音問題**：擴大機隨音訊播放同步啟動，選單待機後再進遊戲雙側喇叭都能正常發聲（#272 by VektorKnight）；
- **新增 Nintendo 3DS 專區**：雙機型均支援透過 Pocket Native PC 工具套件從自有備份重建的遊戲（將套件中的 `Pocket Native` 資料夾複製到 `roms/3ds`）；
- **Commodore 64 全速運行**：RG DS Plus 上可全速運行 C64，BananaFront 支援 C64 的 50 Hz 更新率，並支援透過螢幕鍵盤在 C64 與 ZX Spectrum 遊戲中輸入；
- **雙螢幕獨立封面設定**：可為全部遊戲、單一系統或單一遊戲分別指定上螢幕與下螢幕的封面來源（libretro、TwilightBoxart 或 IGDB）；
- **應用程式商店上新**：新增 Pixelado Party（Pixelado Dev）、Banana Kana（Parzival3971）、EasyCast 與 EasyPSP（artmanul7）、PokeDaisy 及 Pocket Native；
- **社群回報修復**：修復暫停選單中的中日韓（CJK）遊戲名稱顯示、RG DS Plus 上 PortMaster 搖桿飄移、拆分互換 A/B 與互換 X/Y、遊玩時間排除闔蓋時間並支援可選排除應用程式、SuperDrastic 換螢幕後觸控、部分 PortMaster 移植無法啟動，以及 `.7z` 格式 DS/N64 遊戲支援。

## 可選增強外掛（社群適配）

本倉庫 [`extras/`](extras/README.md) 目錄與 [extras-v1 發佈頁](https://github.com/zjz1012/BananaLinux/releases/tag/extras-v1) 收錄了四項可選 `/data` 外掛（**零核心／系統分區改動，解壓複製至記憶卡即可使用**）：

- **PortMaster 防閃退與鏡像加速**（作者：**LQ**，推薦所有玩家）：[`extras/portmaster-optimize/`](extras/portmaster-optimize/README.md)（解決 GitHub 連線逾時導致 PortMaster 閃退與下載緩慢問題）；
- **armhf（32 位元）遊戲相容環境**（作者：**LQ**，進階折騰向）：[`extras/armhf-compat/`](extras/armhf-compat/README.md)（已打包完整 Ubuntu 24.04 armhf 32 位元執行庫，支援運行 32 位元 ARM 移植遊戲）；
- **Syncthing 跨裝置同步存檔**（製作人：**Zhimiao**，純 `/data` 外掛版，附像素風圖形開關）：[`extras/syncthing/`](extras/syncthing/README.md)（內建官方 ARM64 版 Syncthing，瀏覽器開啟 `掌機IP:8384` 即可多裝置同步遊戲存檔）；
- **完整拼音輸入法熱載入外掛**（核心作者：**LQ**，圖形開關與版本安全鎖：**Zhimiao**，適用 0.6.0 / 0.6.0.1）：[`extras/pinyin-loader/`](extras/pinyin-loader/README.md)（免刷機、免 SSH，於 Ports 開啟像素風開關一鍵啟用／還原原版，內建版本校驗防升級黑屏）。

## 問題回報與協作

如果你在使用過程中發現**漏翻、誤譯、排版過長或術語不統一**，歡迎直接在 [Issues](https://github.com/zjz1012/BananaLinux/issues) 中提交回報（附帶截圖或英文原文更佳），也可以直接發起 Pull Request 共同完善。

## 致謝

感謝 [JorreFog](https://github.com/JorreFog) 及所有 BananaLinux 貢獻者打造了優秀的雙螢幕掌機系統，感謝 **Majirefy** 與 **Zhimiao** 共同合作完成中文化與持續維護。本倉庫遵循原專案的開源授權條款。
