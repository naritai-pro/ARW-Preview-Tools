# ARW Preview Tools

[English](../README.md) · [Windows x64 설치 파일 다운로드](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe) · [최신 릴리스 및 SHA-256 해시](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest)

파일 탐색기에서 소니 ARW 사진을 미리 보고, 두 번 클릭해 Microsoft 사진에서 세부를 확대할 수 있습니다. 카메라가 ARW 파일에 저장한 JPEG를 사용합니다. RAW 현상은 하지 않으며 원본 ARW 파일도 변경하지 않습니다.

**사용 환경**　Windows 11 x64와 Microsoft 사진이 필요합니다. 소니 α7R VI(ILCE-7RM6)로 촬영한 사진을 최대 9,984 × 6,656픽셀로 표시할 수 있음을 확인했습니다. 실제 해상도는 촬영 설정에 따라 달라집니다. 다른 소니 기종은 내장 JPEG 형식에 따라 미리 보기가 지원되지 않을 수 있습니다.

## 설치

1. `ARW-Preview-Setup-x64.exe`를 다운로드합니다. 설치 파일에 디지털 서명이 없습니다. 파일을 저장한 폴더에서 PowerShell을 열고 아래 명령을 실행한 다음, 결과가 릴리스 페이지의 SHA-256 해시와 일치하는지 확인하세요.

   ```powershell
   Get-FileHash -LiteralPath .\ARW-Preview-Setup-x64.exe -Algorithm SHA256
   ```

2. 설치 파일을 실행합니다. 현재 Windows 사용자 계정에만 설치됩니다.
3. **설정 → 앱 → 기본 앱**에서 `.arw`를 검색하고 **ARW High Resolution Preview**를 선택합니다. 이제 파일을 두 번 클릭하면 사진 앱에서 고해상도 이미지를 볼 수 있습니다.

## 사진 보기

| 작업 | 방법 |
| --- | --- |
| 사진 목록 보기 | 파일 탐색기에서 **보기 → 큰 아이콘**을 선택합니다. |
| 오른쪽 미리 보기 창 열기 | 사진을 선택하고 `Alt + P`를 누릅니다. |
| 확대하기 | ARW 파일을 두 번 클릭한 다음 사진 앱에서 마우스 휠을 돌립니다. |
| 이전 사진과 다음 사진 보기 | `←` 또는 `→` 키를 누르거나 사진 양쪽 가장자리에 마우스를 올리면 나타나는 화살표를 클릭합니다. |

같은 폴더에서 현재 사진을 기준으로 앞뒤 각각 최대 22장을 미리 불러옵니다. 사진을 보는 동안 메모리 카드를 연결해 두세요. 빠르게 넘기다 보면 다음 사진이 나타나기까지 몇 초 걸릴 수 있습니다.

창 하나당 로컬 디스크 공간을 일시적으로 수백 MB까지 사용할 수 있습니다. 창을 닫으면 수정하지 않은 임시 JPEG 파일이 삭제됩니다. **편집 결과를 보관하려면 다른 폴더에 복사본으로 저장하세요.**

## 제거

먼저 `.arw`의 기본 앱을 **사진**으로 되돌립니다. ARW 파일로 연 사진 앱 창과 파일 탐색기의 미리 보기 창을 닫은 다음 **설정 → 앱 → 설치된 앱**에서 **ARW Preview Tools**를 제거합니다.

[0BSD](../LICENSE)
