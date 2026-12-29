# ARW Preview Tools

Nederlands · [English](../README.md) · [0BSD](../LICENSE)

Bekijk miniaturen en voorbeelden van Sony ARW-bestanden in Verkenner. Dubbelklik op een foto om deze in hoge resolutie te openen in **Microsoft Foto’s**.

**Vereisten** · Windows 11 x64 en Microsoft Foto’s. De software is getest met de Sony α7R VI (ILCE-7RM6). Ondersteuning voor andere Sony-camera’s hangt af van het ARW-formaat. De software leest de ingesloten JPEG met de hoogste beschikbare resolutie uit, op dit model tot 9984 × 6656 pixels. De RAW-gegevens worden niet ontwikkeld.

## Installatie

1. [Download het installatieprogramma](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe). Het EXE-bestand is niet digitaal ondertekend. Vergelijk vóór het starten de SHA-256-hash met de waarde op de [pagina van de nieuwste versie](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest).
2. Start `ARW-Preview-Setup-x64.exe` en installeer de software voor je Windows-account.
3. Ga naar **Instellingen → Apps → Standaard-apps**, zoek naar `.arw` en kies **ARW High Resolution Preview**.

## Door foto’s bladeren

- Kies in Verkenner **Beeld → Grote pictogrammen**. Druk op `Alt` + `P` om het voorbeeldvenster te tonen of te verbergen.
- Dubbelklik op een ARW-bestand. Gebruik de toetsen `←` / `→` of de pijlen aan de zijkanten van de foto om door de foto’s in dezelfde map te bladeren. Zoom in en uit met het muiswiel.

Het programma zet maximaal 22 vorige en 22 volgende foto’s klaar op de lokale schijf. Dat kan per venster enkele honderden MB kosten. Als je snel bladert, kan het laden even duren.

Foto’s toont een tijdelijke JPEG-kopie. Het oorspronkelijke ARW-bestand blijft intact. Bewaar bewerkingen in een andere map. Zodra je het venster sluit, verwijdert het programma de ongewijzigde tijdelijke kopieën.

## Verwijderen

Stel **Microsoft Foto’s** eerst weer in als standaard-app voor `.arw`. Sluit de vensters van Foto’s die je vanuit ARW-bestanden hebt geopend en het voorbeeldvenster van Verkenner. Verwijder **ARW Preview Tools** via **Instellingen → Apps → Geïnstalleerde apps**.
