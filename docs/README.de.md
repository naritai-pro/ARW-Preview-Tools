# ARW Preview Tools

Deutsch · [English](../README.md) · [0BSD](../LICENSE)

Im Explorer sehen Sie Miniaturansichten und eine Vorschau Ihrer Sony-ARW-Dateien. Per Doppelklick öffnen Sie die Fotos in hoher Auflösung in **Microsoft Fotos**.

**Voraussetzungen** · Windows 11 x64 und Microsoft Fotos. Getestet mit der Sony α7R VI (ILCE-7RM6). Bei anderen Sony-Kameras hängt die Unterstützung vom ARW-Format ab. Das Programm liest das größte verfügbare eingebettete JPEG aus, bei der α7R VI bis zu 9984 × 6656 Pixel. Eine RAW-Entwicklung findet dabei nicht statt.

## Installation

1. [Installationsdatei herunterladen](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe). Die EXE ist nicht digital signiert. Vergleichen Sie vor dem Start die SHA-256-Prüfsumme mit der Angabe auf der [Release-Seite](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest).
2. Starten Sie `ARW-Preview-Setup-x64.exe` und installieren Sie die Tools für Ihr Windows-Benutzerkonto.
3. Öffnen Sie **Einstellungen → Apps → Standard-Apps**, suchen Sie nach `.arw` und wählen Sie **ARW High Resolution Preview**.

## Fotos ansehen

- Wählen Sie im Explorer **Ansicht → Große Symbole**. Mit `Alt` + `P` blenden Sie das Vorschaufenster ein oder aus.
- Öffnen Sie eine ARW-Datei per Doppelklick. Mit `←` / `→` oder den Pfeilen am Bildrand wechseln Sie zwischen den Aufnahmen im selben Ordner. Mit dem Mausrad zoomen Sie.

Für jedes geöffnete Fenster speichert das Programm bis zu 22 vorherige und 22 nachfolgende Aufnahmen im Voraus auf der lokalen Festplatte. Dafür können mehrere hundert MB pro Fenster anfallen. Beim schnellen Blättern kann das Nachladen kurz dauern.

In Fotos bearbeiten Sie eine temporäre JPEG-Kopie. Die ARW-Datei bleibt unverändert. Speichern Sie Bearbeitungen in einem eigenen Ordner. Beim Schließen des Fensters entfernt das Programm unveränderte temporäre Kopien.

## Deinstallation

Legen Sie zuerst **Microsoft Fotos** wieder als Standard-App für `.arw` fest. Schließen Sie die zugehörigen Fotofenster und die Vorschau im Explorer. Entfernen Sie **ARW Preview Tools** unter **Einstellungen → Apps → Installierte Apps**.
