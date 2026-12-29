# ARW Preview Tools

Español · [English](../README.md) · [0BSD](../LICENSE)

Consulta las miniaturas y la vista previa de tus archivos ARW de Sony en el Explorador de archivos. Haz doble clic para abrir la imagen en alta resolución en **Fotos de Microsoft**.

**Requisitos** · Windows 11 x64 y Fotos de Microsoft. Las herramientas se han probado con la Sony α7R VI (ILCE-7RM6). La compatibilidad con otras cámaras Sony depende del formato ARW. El programa extrae el JPEG de mayor resolución disponible dentro del archivo, de hasta 9984 × 6656 píxeles en este modelo. No realiza el revelado RAW.

## Instalación

1. [Descarga el instalador](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe). El archivo EXE no lleva firma digital. Antes de ejecutarlo, compara su suma de comprobación SHA-256 con la publicada en la [página de la última versión](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest).
2. Ejecuta `ARW-Preview-Setup-x64.exe` e instala las herramientas para tu cuenta de Windows.
3. En **Configuración → Aplicaciones → Aplicaciones predeterminadas**, busca `.arw` y selecciona **ARW High Resolution Preview**.

## Ver las fotos

- En el Explorador, selecciona **Ver → Iconos grandes**. Pulsa `Alt` + `P` para mostrar u ocultar el panel de vista previa.
- Haz doble clic en un archivo ARW. Usa las teclas `←` / `→` o las flechas a los lados de la imagen para recorrer las fotos de la misma carpeta. Gira la rueda del ratón para ajustar el zoom.

El programa prepara en el disco local hasta 22 fotos anteriores y 22 posteriores. Cada ventana puede ocupar varios cientos de MB. Si avanzas muy rápido, es posible que las imágenes tarden unos segundos en aparecer.

Fotos muestra una copia JPEG temporal. El ARW original permanece intacto. Para conservar tus ediciones, guárdalas en otra carpeta. Al cerrar la ventana se eliminan las copias temporales sin modificar.

## Desinstalación

Primero vuelve a elegir **Fotos de Microsoft** como aplicación predeterminada para `.arw`. Cierra las ventanas de Fotos que abriste desde archivos ARW y el panel de vista previa del Explorador. Desinstala **ARW Preview Tools** en **Configuración → Aplicaciones → Aplicaciones instaladas**.
