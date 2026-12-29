# ARW Preview Tools

[English](../README.md) · [Windows x64 版をダウンロード](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe) · [最新版と SHA-256](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest)

エクスプローラーでソニーの ARW 写真を一覧表示し、ダブルクリックで Microsoft フォトを開いて細部まで拡大できます。カメラが ARW に保存した JPEG を使用します。RAW 現像は行わず、元の ARW は変更しません。

**動作環境**　Windows 11 x64 と Microsoft フォト。ソニー α7R VI（ILCE-7RM6）で最大 9,984 × 6,656 ピクセルの表示を確認しました。解像度は撮影設定により異なります。他機種の ARW は内蔵 JPEG の形式によっては表示できません。

## インストール

1. 上のリンクから `ARW-Preview-Setup-x64.exe` をダウンロードします。インストーラーにはデジタル署名がありません。保存先のフォルダーで PowerShell を開き、以下のコマンドの結果がリリースページの SHA-256 と一致することを確認してください。

   ```powershell
   Get-FileHash -LiteralPath .\ARW-Preview-Setup-x64.exe -Algorithm SHA256
   ```

2. インストーラーを実行します。現在の Windows ユーザーにだけ適用されます。
3. **設定 → アプリ → 既定のアプリ** で `.arw` を検索し、**ARW High Resolution Preview** を選びます。これでダブルクリックした写真が高解像度でフォトに渡ります。

## GitHub のビルド証明を確認する

インストーラーを保存したフォルダーで、[GitHub CLI](https://cli.github.com/) を使って次のコマンドを実行します。

    gh attestation verify ARW-Preview-Setup-x64.exe --repo naritai-pro/ARW-Preview-Tools

[初版 v1.0.0 の証明](https://github.com/naritai-pro/ARW-Preview-Tools/attestations/88339766) は、元のビルドから保存されていた EXE と公開中の EXE が完全に一致することを、公開後に検証して発行しました。初版の証明には `verify-v1.yml`、以降のビルドには `build.yml` と表示されます。Windows のコード署名とは別の仕組みなので、SmartScreen の警告が出る場合があります。

## 写真を見る

| 操作 | 方法 |
| --- | --- |
| 一覧表示 | エクスプローラーで **表示 → 大アイコン** を選びます。 |
| 右側にプレビューを表示 | 写真を選んで `Alt + P` を押します。 |
| 拡大 | ARW をダブルクリックし、フォトでマウスホイールを回します。 |
| 前後の写真に移動 | `←` `→` キー、または写真の左右にマウスを移動すると現れる矢印を使います。 |

同じフォルダーの前後最大 22 枚ずつを先読みします。閲覧中はカードを挿したままにしてください。速く送ると、次の写真が表示されるまで数秒かかることがあります。

ウィンドウごとに PC のディスクを一時的に数百 MB 使用する場合があります。フォトを閉じると、未変更の一時 JPEG を削除します。**編集結果は別のフォルダーにコピーとして保存してください。**

## アンインストール

`.arw` の既定のアプリを **フォト** に戻します。ARW から開いたフォトのウィンドウとエクスプローラーのプレビューを閉じ、**設定 → アプリ → インストールされているアプリ** から **ARW Preview Tools** をアンインストールします。

[0BSD](../LICENSE)
