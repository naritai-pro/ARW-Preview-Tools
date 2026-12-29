# ARW Preview Tools

Italiano · [English](../README.md) · [0BSD](../LICENSE)

Visualizza le miniature e l’anteprima dei file ARW di Sony in Esplora file. Con un doppio clic puoi aprire l’immagine ad alta risoluzione in **Foto di Microsoft**.

**Requisiti** · Windows 11 x64 e Foto di Microsoft. Gli strumenti sono stati provati con la Sony α7R VI (ILCE-7RM6). La compatibilità con altri modelli Sony dipende dal formato ARW. Il programma estrae il JPEG incorporato con la risoluzione più alta disponibile, fino a 9984 × 6656 pixel su questo modello. Non esegue lo sviluppo RAW.

## Installazione

1. [Scarica il programma di installazione](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe). Il file EXE è privo di firma digitale. Prima di avviarlo, confronta il suo hash SHA-256 con quello pubblicato nella [pagina dell’ultima versione](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest).
2. Avvia `ARW-Preview-Setup-x64.exe` e installa gli strumenti per il tuo account Windows.
3. In **Impostazioni → App → App predefinite**, cerca `.arw` e scegli **ARW High Resolution Preview**.

## Sfogliare le foto

- In Esplora file scegli **Visualizza → Icone grandi**. Premi `Alt` + `P` per mostrare o nascondere il riquadro di anteprima.
- Fai doppio clic su un file ARW. Per passare alle altre foto della stessa cartella usa i tasti `←` / `→` o le frecce ai lati dell’immagine. Regola lo zoom con la rotellina del mouse.

Il programma prepara sul disco locale fino a 22 foto precedenti e 22 successive. Ogni finestra aperta può occupare diverse centinaia di MB. Se scorri le foto molto velocemente, il caricamento potrebbe richiedere qualche secondo.

Foto mostra una copia JPEG temporanea. Il file ARW originale resta intatto. Per conservare le modifiche, salvale in un’altra cartella. Alla chiusura della finestra vengono eliminate le copie temporanee non modificate.

## Disinstallazione

Ripristina prima **Foto di Microsoft** come app predefinita per `.arw`. Chiudi le finestre di Foto aperte dai file ARW e il riquadro di anteprima di Esplora file. Disinstalla **ARW Preview Tools** da **Impostazioni → App → App installate**.
