# Building ARW Preview Tools

[Back to the user guide](../README.md)

## Requirements

Use 64-bit Windows, Visual Studio Build Tools with the **Desktop development with C++** workload, and a Windows SDK. The release was built with MSVC 19.29 and Windows SDK 10.0.19041.0. The project uses C++17 and statically links the C++ runtime. No package manager or third-party image library is needed. Only the test script needs PowerShell 7.

From a regular x64 PowerShell 7 session in the repository root, run

```powershell
.\build.cmd
.\tests\Smoke.ps1
```

The build script locates MSVC via vswhere. It also supports a preconfigured x64 developer prompt. The combined installer is produced at `build\ARW-Preview-Setup-x64.exe`. Running the build does not install the software. To work on the components separately, use `build.cmd components` and `tests\Smoke.ps1 -ComponentsOnly`.

## Code map

| Source | Responsibility |
| --- | --- |
| [explorer](../explorer) | Native x64 COM thumbnail provider and preview handler, Windows Imaging Component JPEG decoding, orientation, scaling and pane painting |
| [viewer](../viewer) | Embedded JPEG extraction, local session storage, Microsoft Photos launch and neighboring-file preloading |
| [installer](../installer) | Per-user setup and uninstall, carrying both compiled components as resources |
| [tests](../tests) | Synthetic TIFF/JPEG fixtures, native extraction checks, Explorer and off-screen preview diagnostics |

## Verification

The smoke test builds synthetic ARW-like files under a unique directory in `build`. It checks orientation, full-size and fallback JPEG selection, compressed data preservation, rejected malformed input, thumbnail aspect ratio and off-screen preview rendering. The installer’s `--self-test` uses temporary files and an isolated registry tree. No camera photos are required.

To test a real photograph locally before installation, point the diagnostics at your own file.

```powershell
.\build\Check.exe local 'D:\Pictures\example.ARW'
.\build\Check.exe large 'D:\Pictures\example.ARW'
```

After installation, `Check.exe shell` exercises the registered Windows handlers. `Check.exe prime` asks the Windows shell to regenerate a thumbnail. Use only test files you have permission to access. These tools are developer diagnostics and are not bundled into the end-user installer.

For an end-to-end manual test, use a folder with multiple landscape and portrait ARWs. Verify Explorer thumbnails, resize the preview pane, open a file with the helper, check the dimensions in Photos, navigate past the first batch in both directions and close the window. Check the original files and confirm cleanup. A desktop session and Microsoft Photos are required for this last step.

## Release checklist

1. Build and test from a clean checkout, and review the files included by Git.
2. Confirm the installer version and test installation and removal on a clean Windows user account.
3. Publish the installer and a SHA-256 checksum on the matching GitHub Release. Keep the filename stable so the latest-download links continue to work.
4. Verify an anonymous download against the published checksum. Never add test photos, credentials or local build output to Git.
