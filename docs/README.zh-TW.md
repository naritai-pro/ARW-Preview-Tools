# ARW Preview Tools

[English](../README.md) · [下載 Windows x64 安裝程式](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe) · [最新版本與 SHA-256 雜湊值](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest)

在檔案總管瀏覽 Sony ARW 相片的縮圖，按兩下就能在 Microsoft 相片中放大查看細節。本工具讀取相機嵌入 ARW 的 JPEG 影像，不進行 RAW 顯影，也不會修改原始 ARW 檔。

**系統需求**　Windows 11 x64 和 Microsoft 相片。已使用 Sony α7R VI（ILCE-7RM6）測試，最高可顯示 9,984 × 6,656 像素的影像。實際解析度取決於拍攝設定。其他 Sony 機型的 ARW 檔能否預覽，視內嵌 JPEG 的格式而定。

## 安裝

1. 下載 `ARW-Preview-Setup-x64.exe`。安裝程式沒有數位簽章，請在檔案所在的資料夾開啟 PowerShell，執行下列命令，確認結果與版本發布頁面列出的 SHA-256 雜湊值相符。

   ```powershell
   Get-FileHash -LiteralPath .\ARW-Preview-Setup-x64.exe -Algorithm SHA256
   ```

2. 執行安裝程式。只會為目前的 Windows 使用者安裝。
3. 開啟 **設定 → 應用程式 → 預設應用程式**，搜尋 `.arw` 並選取 **ARW High Resolution Preview**。設定完成後，按兩下檔案即可在「相片」中檢視高解析度影像。

## 瀏覽相片

| 操作 | 方法 |
| --- | --- |
| 顯示縮圖 | 在檔案總管選取 **檢視 → 大圖示**。 |
| 開啟右側預覽窗格 | 選取相片後按 `Alt + P`。 |
| 放大檢視 | 按兩下 ARW 檔，在「相片」中捲動滑鼠滾輪。 |
| 查看上一張或下一張 | 按 `←` 或 `→`，也可以將滑鼠移到相片左右兩側，按一下出現的箭頭。 |

工具會預先讀取同一資料夾中前後各最多 22 張相片。瀏覽期間請保持記憶卡連線。快速切換相片時，可能需要等幾秒才能看到下一張。

每個檢視視窗可能會暫時占用數百 MB 的本機磁碟空間。關閉視窗後，工具會刪除未經修改的 JPEG 暫存檔。**如要保留編輯結果，請將複本另存到其他資料夾。**

## 解除安裝

先將 `.arw` 的預設應用程式改回 **相片**，關閉從 ARW 開啟的「相片」視窗和檔案總管的預覽窗格。再到 **設定 → 應用程式 → 已安裝的應用程式**，解除安裝 **ARW Preview Tools**。

[0BSD](../LICENSE)
