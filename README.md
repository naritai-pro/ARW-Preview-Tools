# ARW Preview Tools

Browse Sony RAW photos in **Windows File Explorer** and zoom into the camera’s full-size JPEG in **Microsoft Photos**. Double-click an `.ARW` and use the arrow keys to move through the shoot.

[**Download the Windows 11 x64 installer**](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe) · [Release notes & SHA-256](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest) · [Build from source](docs/BUILD.md)

[日本語](docs/README.ja.md) · [简体中文](docs/README.zh-CN.md) · [繁體中文](docs/README.zh-TW.md) · [한국어](docs/README.ko.md) · [Deutsch](docs/README.de.md) · [Español](docs/README.es.md) · [Français](docs/README.fr.md) · [Italiano](docs/README.it.md) · [Português (Brasil)](docs/README.pt-BR.md) · [Nederlands](docs/README.nl.md) · [Polski](docs/README.pl.md) · [Türkçe](docs/README.tr.md) · [Українська](docs/README.uk.md) · [Русский](docs/README.ru.md) · [العربية](docs/README.ar.md) · [हिन्दी](docs/README.hi.md) · [Bahasa Indonesia](docs/README.id.md) · [Tiếng Việt](docs/README.vi.md) · [ไทย](docs/README.th.md)

![Illustration of the same mountain photograph as an ARW thumbnail, in the Explorer preview pane, and as a full-size preview with navigation arrows](docs/overview.svg)

## Get started

1. On **Windows 11 x64**, make sure Microsoft Photos is installed. Download `ARW-Preview-Setup-x64.exe` above. The installer has **no Windows Authenticode signature**. Check the SHA-256 against the release page before running it. [How to verify the download](#verify-the-download)
2. Run the installer with your regular Windows account and select **Install**. Both components install for your account. The Explorer preview works independently of your default editor.
3. For double-click viewing, open **Settings → Apps → Default apps**, search for `.arw`, and select **ARW High Resolution Preview**. You can also use **Open with** for a single photo. Windows keeps the final choice with you.

| What you want to see | How to see it |
| --- | --- |
| A grid of thumbnails | In Explorer, select **View → Large icons** or **Extra large icons**. Press **F5** if a folder was already open. |
| A larger preview next to the grid | Select a photo and press **Alt + P**. Drag the pane divider to resize it. |
| Fine detail | Double-click an ARW and use the mouse wheel or the actual-size control in Photos. |
| The next or previous shot | Press **←** or **→**, or move the pointer near an edge of the photo and click the arrow. |

## Image quality and compatibility

The tools read the JPEG previews a Sony camera stores inside its ARW files. Explorer can quickly show a smaller preview. The Photos helper picks the largest supported embedded JPEG, preserves its compressed image data and supplies the original orientation. **There is no RAW development step.** Use a RAW editor for exposure adjustments, newly developed images or final export.

- **Tested camera** — Sony α7R VI (ILCE-7RM6). Test images included 9,984 × 6,656 and 6,528 × 4,352 previews. Available resolution depends on the file.
- **Other Sony cameras** — the parser supports a specific little-endian TIFF layout. Some files may only have a small preview or may not work. The tools do not add a system-wide RAW decoder.
- **Supported platform** — 64-bit Windows 11 on Intel or AMD. The viewer uses the Microsoft Photos app. Explorer previews do not require Photos, PowerShell or a separately installed RAW codec.
- **Independent project** — unaffiliated with Sony and Microsoft. The software is provided [as is](LICENSE).

## What happens to my files?

The original ARWs are opened for reading. **In Photos you are looking at a temporary JPEG.** Deleting it does not delete the ARW. Save edits as a copy in another folder if you want to keep them. Camera metadata and RAW adjustments are not carried across in full.

Keep the memory card connected while browsing. The helper reads nearby ARWs from the same folder in natural filename order. It prepares up to 22 images on each side in batches and follows the filename shown by the relevant Photos window. Photos controls the final order and can take a few seconds to show new neighbors when you advance rapidly.

Each viewer window can use several hundred MB under `%LOCALAPPDATA%\ArwPhotoBridge`. There is no login task or always-on service. The helper normally exits when you close its window and removes unchanged preview copies. A later run can clean up abandoned sessions. Windows may keep its standard thumbnail cache. These tools do not upload your photos or send telemetry. The separate Microsoft Photos app uses your own settings.

## Verify the download

[GitHub attestations](https://github.com/naritai-pro/ARW-Preview-Tools/attestations) let you check which workflow produced a specific file. With a current [GitHub CLI](https://cli.github.com/) and the installer in your working directory, run

    gh attestation verify ARW-Preview-Setup-x64.exe --repo naritai-pro/ARW-Preview-Tools

You can also pass the downloaded bundle with `--bundle ARW-Preview-Setup-x64.exe.jsonl`. Check the workflow in the result. New builds use `build.yml`. For [v1.0.0](https://github.com/naritai-pro/ARW-Preview-Tools/attestations/88339766), `verify-v1.yml` attested a byte-for-byte match between the original build archive and the published EXE after release. [Review the verification run](https://github.com/naritai-pro/ARW-Preview-Tools/actions/runs/52511348617).

This proof of origin is separate from Windows Authenticode. Windows may still display a SmartScreen warning.

In PowerShell, open the download directory and run

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\ARW-Preview-Setup-x64.exe
```

Compare the entire value with the [release checksum](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest). A checksum helps detect a changed download. It does not authenticate the publisher. If the values differ, do not run the file.

## Troubleshooting and removal

- **Blank thumbnails** — enable thumbnails in Explorer’s Folder Options, switch to Large icons, and reopen the folder. Check that another ARW handler is not taking precedence.
- **The photo looks small or the arrows are missing** — reopen the original ARW with **ARW High Resolution Preview**. Opening an individual JPEG or an ARW directly in Photos can follow a different path. Confirm there are neighboring supported ARWs in the folder and allow time for Photos to refresh.
- **To remove both tools**, choose Photos or another app for `.arw` first. Close the affected Photos windows and Explorer preview panes. Open **Settings → Apps → Installed apps → ARW Preview Tools → Uninstall**.

[Report an issue](https://github.com/naritai-pro/ARW-Preview-Tools/issues) with the camera model, RAW mode, Windows build and Photos version. Avoid posting private photos, personal folder paths or GPS metadata in public issues.

## License

[Zero-Clause BSD (0BSD)](LICENSE). You may use, modify, distribute and sell the software without an attribution requirement. The license covers this project's code and artwork. Microsoft Photos is installed separately and remains subject to its own terms.
