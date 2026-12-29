# ARW Preview Tools

[English](../README.md) · [下载 Windows x64 安装程序](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe) · [最新版本与 SHA-256 校验值](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest)

在文件资源管理器中浏览索尼 ARW 照片的缩略图，双击即可在 Microsoft 照片中放大查看细节。工具读取相机嵌入 ARW 的 JPEG 图像，不对 RAW 数据进行显影，也不会修改原始 ARW 文件。

**运行环境**　Windows 11 x64 和 Microsoft 照片。已使用索尼 α7R VI（ILCE-7RM6）测试，最高可显示 9,984 × 6,656 像素的图像。实际分辨率取决于拍摄设置。其他索尼机型的 ARW 文件能否预览，取决于内嵌 JPEG 的格式。

## 安装

1. 下载 `ARW-Preview-Setup-x64.exe`。安装程序没有数字签名，请在下载文件所在的文件夹中打开 PowerShell，运行以下命令，确认结果与发布页列出的 SHA-256 校验值一致。

   ```powershell
   Get-FileHash -LiteralPath .\ARW-Preview-Setup-x64.exe -Algorithm SHA256
   ```

2. 运行安装程序。安装仅对当前 Windows 用户生效。
3. 打开 **设置 → 应用 → 默认应用**，搜索 `.arw` 并选择 **ARW High Resolution Preview**。设置后，双击文件即可在“照片”中查看高分辨率图像。

## 浏览照片

| 操作 | 方法 |
| --- | --- |
| 显示缩略图 | 在文件资源管理器中选择 **查看 → 大图标**。 |
| 打开右侧预览窗格 | 选中照片，按 `Alt + P`。 |
| 放大查看 | 双击 ARW 文件，在“照片”中滚动鼠标滚轮。 |
| 查看上一张或下一张 | 按 `←` 或 `→`，也可以将鼠标移到照片左右两侧，点击出现的箭头。 |

工具会预先读取同一文件夹中前后各最多 22 张照片。浏览期间请保持存储卡连接。快速翻页时，可能需要等几秒才会显示下一张照片。

每个查看窗口可能临时占用本地磁盘数百 MB 的空间。关闭窗口后，工具会删除未经修改的临时 JPEG 文件。**如需保留编辑结果，请将副本另存到其他文件夹。**

## 卸载

先将 `.arw` 的默认应用改回 **照片**，关闭从 ARW 打开的“照片”窗口和文件资源管理器的预览窗格，再转到 **设置 → 应用 → 已安装的应用**，卸载 **ARW Preview Tools**。

[0BSD](../LICENSE)
