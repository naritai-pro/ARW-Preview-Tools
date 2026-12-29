# ARW Preview Tools

Polski · [English](../README.md) · [0BSD](../LICENSE)

Wyświetlaj miniatury i podgląd plików ARW z aparatów Sony w Eksploratorze plików. Kliknij dwukrotnie zdjęcie, aby otworzyć je w wysokiej rozdzielczości w aplikacji **Zdjęcia Microsoft**.

**Wymagania** · Windows 11 x64 i Zdjęcia Microsoft. Działanie sprawdzono na plikach z aparatu Sony α7R VI (ILCE-7RM6). Obsługa innych modeli Sony zależy od formatu ARW. Program odczytuje osadzony obraz JPEG o najwyższej dostępnej rozdzielczości, w tym modelu do 9984 × 6656 pikseli. Nie wywołuje plików RAW.

## Instalacja

1. [Pobierz instalator](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe). Plik EXE nie ma podpisu cyfrowego. Przed uruchomieniem porównaj jego sumę kontrolną SHA-256 z wartością podaną na [stronie najnowszej wersji](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest).
2. Uruchom `ARW-Preview-Setup-x64.exe` i zainstaluj narzędzia dla swojego konta Windows.
3. Otwórz **Ustawienia → Aplikacje → Aplikacje domyślne**, wyszukaj `.arw` i wybierz **ARW High Resolution Preview**.

## Przeglądanie zdjęć

- W Eksploratorze plików wybierz **Widok → Duże ikony**. Skrót `Alt` + `P` pokazuje lub ukrywa okienko podglądu.
- Kliknij dwukrotnie plik ARW. Przechodź między zdjęciami w tym samym folderze za pomocą klawiszy `←` / `→` lub strzałek po bokach obrazu. Użyj kółka myszy, aby zmienić powiększenie.

Program przygotowuje na dysku lokalnym do 22 poprzednich i 22 następnych zdjęć. Każde otwarte okno może zajmować kilkaset MB. Przy szybkim przewijaniu wczytanie zdjęć może potrwać kilka sekund.

Aplikacja Zdjęcia wyświetla tymczasową kopię JPEG. Oryginalny plik ARW pozostaje bez zmian. Aby zachować efekty edycji, zapisz je w innym folderze. Po zamknięciu okna program usuwa niezmienione kopie tymczasowe.

## Odinstalowanie

Najpierw przywróć **Zdjęcia Microsoft** jako domyślną aplikację dla `.arw`. Zamknij okna aplikacji Zdjęcia otwarte z plików ARW oraz okienko podglądu w Eksploratorze. Odinstaluj **ARW Preview Tools** w sekcji **Ustawienia → Aplikacje → Zainstalowane aplikacje**.
